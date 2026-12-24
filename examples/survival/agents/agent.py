"""One resident with independent survival, NPC, VR, and world-poll tasks."""

from __future__ import annotations

import asyncio
import json
from collections import OrderedDict, deque
from collections.abc import Callable
from pathlib import Path
from typing import Any

from ..common.config import RunConfig
from ..common.events import ActionFailEvent
from ..common.logging import close_logger, create_logger, log_record
from ..environment.actions import make_actions
from ..environment.body import AgentBody
from ..environment.navigation import poll_navigation, poll_stay_success
from ..environment.observation import observe
from ..environment.persistence import clear_persisted_stay_action
from ..llm.client import LLMClient, create_client
from ..llm.parsing import parse_json_object
from .npc_dialogue import NpcDialogueBehavior
from .survival import SurvivalBehavior
from .vr_dialogue import VrDialogueBehavior


class SurvivalAgent(SurvivalBehavior, NpcDialogueBehavior, VrDialogueBehavior):
    """Own a resident's state; behavior modules supply its concurrent tasks."""

    def __init__(
        self,
        body: AgentBody,
        args: RunConfig,
        world_lock: asyncio.Lock,
        log_dir: Path,
        llm: LLMClient | None = None,
    ) -> None:
        self.agent_body = body
        self.args = args
        self.agent_id = str(body.profile.agent_id)
        self.world_lock = world_lock
        self.llm = llm or create_client(args.llm)
        self.npc_llm = llm or create_client(args.llm)
        self.vr_llm = llm or create_client(args.llm)
        self.actions = make_actions(body)
        self.area_ids = list(body.area_by_id)
        self.memory = deque(maxlen=args.memory_limit)
        self.dialogs = deque(maxlen=args.dialog_memory_limit)
        self.npc_llm_lock = asyncio.Lock()
        self.npc_reply_busy = False
        self.state = {}
        self.area_facts = ""
        self.active_action = None
        self.dead = False
        self.completions = asyncio.Queue()
        self.npc_inbox = asyncio.Queue()
        self.vr_inbox = asyncio.Queue()
        self.vr_idle = asyncio.Event()
        self.vr_idle.set()
        self.vr_peer = ""
        self.vr_pending_peer = ""
        self.vr_epoch = 0
        self.vr_session = []
        self.last_dialog_id = ""
        self.last_proactive_at = {}
        self.thread_send_counts = OrderedDict()
        self.log_path = log_dir / f"agent_{self.agent_id}.jsonl"
        self.logger = create_logger(self.log_path)

    def log(self, event: str, **values: Any) -> None:
        log_record(
            self.logger,
            {
                "agent_id": self.agent_id,
                "event": event,
                "time": self.state.get("current_time", "unknown_time"),
                **values,
            },
        )

    def remember(self, entry: dict) -> None:
        self.memory.append(entry)

    def observe(self) -> tuple[dict, str]:
        return observe(self.agent_body)

    def close(self) -> None:
        close_logger(self.logger)

    async def world_io(self, fn: Callable, *values: Any, guard: Callable | None = None):
        async with self.world_lock:
            if guard is not None and not guard():
                return None
            worker = asyncio.create_task(asyncio.to_thread(fn, *values))
            try:
                return await asyncio.shield(worker)
            except asyncio.CancelledError:
                # A cancelled to_thread RPC still runs. Finish it before cleanup
                # stops the body or another resident touches the shared state file.
                await worker
                raise

    async def complete(self, llm: LLMClient, prompt: str) -> dict[str, Any]:
        try:
            response = await asyncio.to_thread(llm.complete, prompt)
            return parse_json_object(str(response)) or {}
        except Exception as exc:
            self.log("llm_error", error=f"{type(exc).__name__}: {exc}")
            return {}

    def dialog_context(self) -> str:
        return json.dumps(list(self.dialogs), ensure_ascii=False, default=str)

    def poll_world(self) -> tuple[dict, Any]:
        state = self.agent_body.get_state() or {}
        if not state:
            return state, None
        self.agent_body.checkpoint(state)
        health = (state.get("existence_state") or {}).get("health_value")
        if health is not None and float(health) <= 0:
            return state, ActionFailEvent(
                time=state.get("current_time"),
                tool_name="agent_death",
                tool_kwargs={},
                tool_output={"reason": "health_value reached 0"},
            )
        event = poll_navigation(self.agent_body, state)
        if event is None and self.agent_body.stay_watch:
            event = poll_stay_success(self.agent_body, state)
        return state, event

    async def poll_loop(self) -> None:
        while True:
            try:
                state, event = await self.world_io(self.poll_world)
                if state:
                    self.state = state
                if event is not None and event.tool_name == "agent_death":
                    if not self.dead:
                        self.dead = True
                        self.vr_idle.set()
                        await self.stop_body()
                        self.completions.put_nowait(event)
                        self.log("agent_death")
                elif not self.dead:
                    self.route_vr(state)
                    if event is not None:
                        self.completions.put_nowait(event)
            except Exception as exc:
                self.log("poll_error", error=f"{type(exc).__name__}: {exc}")
            await asyncio.sleep(self.args.poll_interval)

    def reset_motion_and_stay_state(self) -> bool:
        # StopMove switches UE to Idle for movement and timed venue actions.
        self.agent_body.stop_move()
        self.agent_body.nav_watch = None
        self.agent_body.stay_watch = None
        clear_persisted_stay_action(self.agent_body)
        return True

    async def stop_body(self) -> None:
        await self.world_io(self.reset_motion_and_stay_state)

    def record_dialog(self, direction: str, channel: str, **values: Any) -> None:
        record = {
            "time": self.state.get("current_time", "unknown_time"),
            "direction": direction,
            "channel": channel,
            **values,
        }
        self.dialogs.append(record)
        self.log("dialog", **record)
