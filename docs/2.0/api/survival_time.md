# Simulation State

## Simulation clock

| Method | Inputs and actual return value |
| --- | --- |
| `get_sim_time` | Protobuf response with `sim_time` string, or `None`; the placeholder parameter is not a clock setting |
| `set_sim_time` | Calendar `year`, `month`, `day`, `hour`, `minute`, `second`; returns a dictionary with `success`, `message`, or `None` |
| `set_sim_time_pause` | `pause=True` pauses, `False` resumes; optional keyword `time_scale`; returns `success`, `message`, and when supplied and supported, `time_scale`, or `None` |

The current implementation of `set_sim_time` returns a dictionary even though its signature annotates a protobuf response. Simulation calendar strings and Unix timestamps used by economic RPCs describe simulation time. RPC timeouts remain wall-clock seconds.

## Town state snapshots and restoration {#town-checkpoints}

A checkpoint is a server-side snapshot of resident and venue state. It contains data for restoring supported venue values, employment bindings, and health episodes in a compatible scene.

`get_town_checkpoint` calls **`GetAllAgentState(include_checkpoint=True)`**, not a separate RPC. It returns a dictionary or `None`:

| Key | Meaning |
| --- | --- |
| `agents` | Parsed resident dictionaries including `agent_id`; same flattened scores as the resident queries |
| `town` | Decoded venue checkpoint JSON; `None` if the response contains no venue checkpoint |
| `time_scale` | Checkpoint clock multiplier; `None` without the extension |
| `unsettled` | Whether the checkpoint reports unsettled actions; `None` without the extension |

Keep the returned venue data intact. Check `unsettled` before restoring it, and restore the simulation clock separately through the clock methods.

`restore_town_checkpoint(conn, town, residents)` invokes `RestoreTownCheckpoint`. The intended sequence is to pause a compatible fresh town, spawn the required residents, restore bindings and venue values, then resume when ready. It returns `{"success": bool, "message": str}` or `None`.

Residents must not already have employment bindings. To restore a saved job, spawn a Worker resident with `AgentProfileConfig.autonomous_employment=True` so it is seeking employment; the saved workplace and job must exist in the target scene. Venue restore also validates the snapshot version, venue set, market identity, and unsettled venue actions. Inspect a rejected response's `message`; if restore reports a partial application failure, restart the level before retrying.

`residents` is a dictionary keyed by resident ID, not the `agents` list. Each resident needs `current_location` with three centimeter coordinates. The wrapper optionally restores `employment.venue_id` and `employment.job`, and health fields `episode`, `phase`, `onset_at`, `admitted_at`, `recovered_at`, `helper_id`, `care_site`, `assisting_until`, `accompanied`, `onset_location`. It does not forward every query field; initial internal state values should be supplied when spawning. Restore simulation calendar time and the saved time scale through the clock methods as appropriate.

```python
import tongsim as ts

async def restore_bindings(conn, checkpoint):
    # Required residents must already exist in a compatible, paused town.
    if not checkpoint or not checkpoint.get("town") or not checkpoint.get("agents"):
        raise ValueError("A town checkpoint with venue data and residents is required")
    if checkpoint.get("unsettled") is not False:
        raise ValueError("Checkpoint must confirm that all actions are settled")
    residents = {
        str(row["agent_id"]): row
        for row in checkpoint["agents"]
    }
    result = await ts.HRIAPI.restore_town_checkpoint(
        conn, town=checkpoint["town"], residents=residents
    )
    if not result or not result.get("success"):
        raise RuntimeError(str(result))
    return result
```

## API references

::: tongsim.connection.grpc.hri_api.HRIAPI.get_sim_time

::: tongsim.connection.grpc.hri_api.HRIAPI.set_sim_time

::: tongsim.connection.grpc.hri_api.HRIAPI.set_sim_time_pause

::: tongsim.connection.grpc.hri_api.HRIAPI.get_town_checkpoint

::: tongsim.connection.grpc.hri_api.HRIAPI.restore_town_checkpoint
