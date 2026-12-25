# Embodied Social Simulation

`HRIAPI` and `HRIService` expose entity state and actions, functional-place operations, economic settlement, dialogue, and simulation time. The protocol is defined in `protobuf/tongsim_lite_protobuf/hri.proto`. Python wrappers are implemented in `src/tongsim/connection/grpc/hri_api.py`.

## Requirements and invocation

For a complete first run, see [Resident Agent Survival Quick Start](../examples/resident_agent_survival/quick_start.md). Configuration is covered in the [usage guide](../examples/resident_agent_survival/configuration.md), policy changes in the [tutorial](../examples/resident_agent_survival/task_overview.md), and task ownership in [architecture](../overview/architecture/human_interaction.md).

Run a UE server with `TongSimProtoHRI` and a compatible town scene with resident, venue, and simulation-time managers initialized. Economic operations also depend on the scene's economy configuration. Installing the Python SDK does not start UE.

All `HRIAPI` methods are asynchronous. Synchronous scripts can use `WorldContext.sync_run`; raw stub calls must also execute on the connection's event loop. Positions use UE centimeters, `continue_time` uses simulation hours, and RPC `timeout` uses wall-clock seconds.

```python
import tongsim as ts

with ts.TongSim("127.0.0.1:5726") as sim:
    state = sim.context.sync_run(
        ts.HRIAPI.get_agent_state(sim.context.conn, agent_id=1)
    )
    if state is not None:
        print(state["current_location"], state["energy_value"])
```

## Results and errors

SDK return values vary: protobuf responses, dictionaries, booleans, or lists. Check `response.success`, `result["success"]`, or the actual value as appropriate. Most methods use `safe_async_rpc`, which logs exceptions and returns the method's declared fallback, such as `None`, `False`, or a failure response. Absence of an exception does not establish success. Raw stubs bypass this decorator and raise gRPC errors.

Successful action dispatch does not establish completion. Poll state to determine whether navigation, work, or rest has finished.

## RPC coverage index

The table covers all **29 active protocol RPCs**. The SDK has **27 public methods**: one method selects between two venue RPCs, and the additional `get_town_checkpoint` helper reuses `GetAllAgentState`. `StartVenuePromotion` and `SettleEconomicTransaction` currently require raw stub calls.

| RPC | SDK method / entry point | Reference |
| --- | --- | --- |
| `SpawnAgent` | `spawn_agent` | [Autonomous Social Entities](survival_residents.md) |
| `DeleteAgent` | `delete_agent` | [Autonomous Social Entities](survival_residents.md) |
| `GetAgentState` | `get_agent_state` | [Autonomous Social Entities](survival_residents.md) |
| `GetAllAgentState` | `get_all_agent_state` / `get_town_checkpoint` | [Autonomous Social Entities](survival_residents.md), [town state snapshots](survival_time.md#town-checkpoints) |
| `UpdateAgentGoal` | `update_agent_goal` | [Autonomous Social Entities](survival_residents.md) |
| `UpdateAgentLongTermGoal` | `update_agent_long_term_goal` | [Autonomous Social Entities](survival_residents.md) |
| `StopMove` | `stop_move` | [Autonomous Social Entities](survival_residents.md) |
| `StayAndDoSomething` | `stay_and_do_something` | [Autonomous Social Entities](survival_residents.md) |
| `GetAgentAreaSnapshot` | `get_agent_area_snapshot` | [Autonomous Social Entities](survival_residents.md) |
| `RequestHealthAid` | `request_health_aid` | [Autonomous Social Entities](survival_residents.md) |
| `GetVenueDecisionPromptById` | `get_venue_decision_prompt_by_id` | [Functional Places and Economy](survival_venues.md) |
| `UpdateVenueDecision` | `update_venue_decision` | [Functional Places and Economy](survival_venues.md) |
| `ApplyVenueEconomyDecision` | `update_venue_decision` (`economy_snapshot=...`) | [Functional Places and Economy](survival_venues.md) |
| `StartVenuePromotion` | `HRIServiceStub.StartVenuePromotion` | [Functional Places and Economy](survival_venues.md) |
| `SettleEconomicTransaction` | `HRIServiceStub.SettleEconomicTransaction` | [Functional Places and Economy](survival_venues.md) |
| `LLMAccept` | `llm_accept` | [Dialogue and VR Interaction](survival_dialogue.md) |
| `LLMReject` | `llm_reject` | [Dialogue and VR Interaction](survival_dialogue.md) |
| `LLMSpeak` | `llm_speak` | [Dialogue and VR Interaction](survival_dialogue.md) |
| `LendMoneyToVRCharacter` | `lend_money_to_vr_character` | [Dialogue and VR Interaction](survival_dialogue.md) |
| `DlgRequest` | `dlg_request` | [Dialogue and VR Interaction](survival_dialogue.md) |
| `DlgAccept` | `dlg_accept` | [Dialogue and VR Interaction](survival_dialogue.md) |
| `DlgReject` | `dlg_reject` | [Dialogue and VR Interaction](survival_dialogue.md) |
| `DlgMessage` | `dlg_message` | [Dialogue and VR Interaction](survival_dialogue.md) |
| `DlgEnd` | `dlg_end` | [Dialogue and VR Interaction](survival_dialogue.md) |
| `UpdateNpcMessageDisplay` | `update_npc_message_display` | [Dialogue and VR Interaction](survival_dialogue.md) |
| `GetSimTime` | `get_sim_time` | [Simulation State](survival_time.md) |
| `SetSimTime` | `set_sim_time` | [Simulation State](survival_time.md) |
| `SetSimTimePause` | `set_sim_time_pause` | [Simulation State](survival_time.md) |
| `RestoreTownCheckpoint` | `restore_town_checkpoint` | [Simulation State](survival_time.md) |
