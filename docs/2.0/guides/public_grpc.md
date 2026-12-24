# Public gRPC services

The gRPC services provide camera capture, actor management and navigation.
See [Embodied Social Simulation](../api/survival.md) for resident and town state APIs.

## Build and install

Build `TongSim_LiteEditor` using UE 5.6, Development Editor / Win64. The existing
gRPC dependency bundle must be installed. The UE build regenerates the C++
Protobuf bindings. Install the Python SDK in editable mode and manually generate
the Python bindings from the repository root:

```powershell
uv sync
uv run python scripts/generate_pb2.py
```

After a protocol update, run the generation command again.

## RPC dispatch

The default endpoint is `0.0.0.0:5726`; pass `-TongSimGrpcPort=5727` to UE
to select another port. Invalid ports and failed server startup disable RPC
dispatch. The game-thread console variables are:

| Variable | Default | Meaning |
| --- | --- | --- |
| `tongsim.Grpc.DispatchBudgetMs` | 2 | Time budget per frame; nonpositive disables the time limit |
| `tongsim.Grpc.MaxEventsPerTick` | 256 | Event budget per frame; nonpositive disables the count limit |

Queued events retain FIFO order. A running handler is never interrupted, so one
slow call can exceed the time budget. Handlers taking at least 100 ms are logged.
The server publishes a shutdown notification before releasing streams and joins
completion-queue workers explicitly.

## Capture

`CaptureAPI.capture_snapshot` accepts `include_instance` and
`include_visible_objects`. UE submits an asynchronous
capture and replies when the requested frame is ready. Only one pending snapshot
is accepted per camera; concurrent requests return `ALREADY_EXISTS`. Post-process
capture must be enabled. A frame timeout returns `DEADLINE_EXCEEDED`.

Snapshots can include RGB, depth, uint32 instance IDs, visible-object metadata,
affordance tags and capture timing. Camera parameter dictionaries accept a nested
`performance` dictionary; `camera_performance_profile` provides `legacy`,
`balanced` and `performance` presets. These are per-camera settings.

```python
from tongsim import CaptureAPI, camera_performance_profile

# When creating/updating a camera, include:
params = {
    "width": 640, "height": 480, "fov_degrees": 90,
    "enable_post_process": True,
    "performance": camera_performance_profile("balanced"),
}
# With an existing GrpcConnection and camera ID:
frame = await CaptureAPI.capture_snapshot(
    conn, camera_id, include_instance=True, include_visible_objects=True,
    timeout_seconds=2.0,
)
```

`SharedMemoryCaptureStream` uses Start/KeepAlive/StopSharedMemoryCapture RPCs for
session management and a local shared buffer for frames. Use it as an async
context manager so heartbeats, mappings and server sessions are closed together.
Shared-memory transport supports **Linux only**, with both processes on the same
host and able to access the mapping. Windows returns `UNIMPLEMENTED`; use
`CaptureAPI.capture_snapshot` there. The stream helper does not automatically
switch transport.

## DemoRL and actor state

`UnaryAPI` methods include `batch_get_actor_data`, `query_actors_by_tag`,
`get_static_mesh_bounds`, `set_actor_static_mesh`, `batch_set_actor_physics`, and
`sample_navigation_point`. Batch actor reads use at most 256 IDs per RPC.
Transform/state requests can address tagged components; component transforms
are relative, whereas Actor transforms use UE world coordinates.

`NavigateToLocation` and `PickUpObject` use asynchronous C++ reactors and have
matching SDK methods. `DropObject` is a placeholder endpoint.

To avoid conflicting controllers, transform/mesh/physics/destroy operations
reject actors with a pending movement or pickup action,
including the pickup target. Finish or cancel that action before mutation.

Sale stickers on mesh replacement are optional and require the
`/Game/AGIDemo/Prefab/Material/M_Sale` asset. Basic mesh replacement does not
require stickers.
