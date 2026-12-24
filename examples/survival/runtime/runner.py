"""Create a simulation session and manage all resident task lifetimes."""

from __future__ import annotations

import asyncio
from contextlib import asynccontextmanager
from datetime import UTC, datetime

from ..agents.agent import SurvivalAgent
from ..agents.profile import load_profiles
from ..common.config import RunConfig
from ..communication.bus import MessageBus
from ..environment.body import AgentBody
from ..environment.maps import SceneMap
from ..environment.persistence import (
    RuntimeStore,
    pause_sim_time,
    restore_sim_time,
    restore_stay_action,
    start_sim_time,
)


async def run_agents(agents: list[SurvivalAgent]) -> None:
    """Keep inboxes alive until all body loops finish; fail fast on task errors."""
    tasks: list[asyncio.Task] = []
    survival_tasks: list[asyncio.Task] = []
    survival_group = None
    try:
        # Register every inbox before any resident can initiate a message.
        for agent in agents:
            agent.agent_body.message_bus.register_npc_message_inbox(
                agent.agent_id, asyncio.get_running_loop(), agent.npc_inbox
            )
            agent.log(
                "started",
                friends=agent.agent_body.profile.friends,
                log_path=agent.log_path,
            )
        for agent in agents:
            for name in (
                "poll_loop",
                "npc_loop",
                "proactive_loop",
                "vr_loop",
            ):
                tasks.append(
                    asyncio.create_task(
                        getattr(agent, name)(), name=f"{agent.agent_id}:{name}"
                    )
                )
            survival_tasks.append(
                asyncio.create_task(
                    agent.survival_loop(), name=f"{agent.agent_id}:survival"
                )
            )
        # A resident reaching its action budget stays online for the others.
        survival_group = asyncio.gather(*survival_tasks)
        done, _ = await asyncio.wait(
            [survival_group, *tasks], return_when=asyncio.FIRST_COMPLETED
        )
        for task in done:
            task.result()  # Surface background failures instead of silently hanging.
            if task is not survival_group:
                raise RuntimeError(
                    f"Background task unexpectedly stopped: {task.get_name()}"
                )
    finally:
        if survival_group is not None:
            survival_group.cancel()
        for task in [*tasks, *survival_tasks]:
            task.cancel()
        await asyncio.gather(
            *tasks,
            *survival_tasks,
            *([survival_group] if survival_group is not None else []),
            return_exceptions=True,
        )
        for agent in agents:
            agent.agent_body.message_bus.unregister_npc_message_inbox(
                agent.agent_id, agent.npc_inbox
            )


async def run(config: RunConfig) -> None:
    config.validate()
    config.llm.validate()
    profiles = load_profiles(config.profiles, config.agent_ids)
    scene_map = SceneMap(config.maps_dir)
    for profile in profiles:
        if profile.home_id not in scene_map.areas:
            raise ValueError(
                f"Unknown home area for agent {profile.agent_id}: {profile.home_id}"
            )
        if profile.work_place and profile.work_place not in scene_map.areas:
            raise ValueError(
                f"Unknown workplace for agent {profile.agent_id}: {profile.work_place}"
            )
    log_dir = config.output_dir / datetime.now(UTC).strftime("%Y%m%dT%H%M%S_%fZ")
    log_dir.mkdir(parents=True, exist_ok=True)
    store = RuntimeStore(config.runtime_state_path, resume=config.resume)
    snapshot = store.load()
    bus = MessageBus()
    world_lock = asyncio.Lock()
    agents = []
    async with connect_world(config.grpc_endpoint) as ue:
        try:
            for profile in profiles:
                body = AgentBody(profile, ue, scene_map, store, bus)
                agents.append(SurvivalAgent(body, config, world_lock, log_dir))
            await restore_agents(agents, snapshot, config)
            await run_agents(agents)
        finally:
            if not config.no_start_sim_time and any(
                agent.agent_body.spawned for agent in agents
            ):
                try:
                    await run_sync(pause_sim_time, agents[0].agent_body)
                except Exception as exc:
                    for agent in agents:
                        agent.log("cleanup_error", error=f"Clock pause failed: {exc}")
            for agent in agents:
                await close_agent(agent, bus)


async def restore_agents(agents, snapshot: dict, config: RunConfig) -> None:
    if not config.no_start_sim_time:
        await run_sync(pause_sim_time, agents[0].agent_body)
        await run_sync(restore_sim_time, agents[0].agent_body)
    for agent in agents:
        saved = snapshot.get(agent.agent_id, {})
        await run_sync(agent.agent_body.spawn, saved)
        agent.log(
            "runtime_restore",
            mode="resume" if saved else "new",
            state_path=str(config.runtime_state_path),
            resampled_area=saved.get("current_area_id"),
        )
        if saved and not config.no_start_sim_time:
            result = await run_sync(
                restore_stay_action,
                agent.agent_body,
                saved,
                snapshot.get("current_time"),
            )
            agent.log("action_restore", **result)
    if not config.no_start_sim_time:
        await run_sync(start_sim_time, agents[0].agent_body)


async def close_agent(agent: SurvivalAgent, bus: MessageBus) -> None:
    try:
        if not agent.agent_body.spawned:
            return
        state = await agent.world_io(agent.agent_body.get_state)
        if state:
            await agent.world_io(agent.agent_body.save_state, state)
    except Exception as exc:
        agent.log("cleanup_error", error=f"{type(exc).__name__}: {exc}")
    finally:
        if agent.agent_body.spawned:
            try:
                await agent.world_io(agent.agent_body.stop_move)
            except Exception as exc:
                agent.log("cleanup_error", error=f"{type(exc).__name__}: {exc}")
        bus.unregister_npc_message_inbox(agent.agent_id, agent.npc_inbox)
        agent.log("stopped")
        agent.close()


async def run_sync(function, *args, **kwargs):
    """Drain in-flight synchronous I/O before allowing cleanup to start."""
    worker = asyncio.create_task(asyncio.to_thread(function, *args, **kwargs))
    try:
        return await asyncio.shield(worker)
    except asyncio.CancelledError:
        await worker
        raise


@asynccontextmanager
async def connect_world(endpoint: str):
    import tongsim as ts

    creation = asyncio.create_task(
        asyncio.to_thread(ts.TongSim, grpc_endpoint=endpoint)
    )
    try:
        connection = await asyncio.shield(creation)
        yield connection
    finally:
        try:
            connection = await creation
        except Exception:
            connection = None
        if connection is not None:
            await run_sync(connection.close)
