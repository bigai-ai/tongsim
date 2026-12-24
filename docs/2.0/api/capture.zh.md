<!-- 根据当前 2.0 源码整理的中文 API 参考；接口变更后需同步更新签名与说明。 -->

# :material-camera: 图像采集

**Capture API** 提供基于 Snapshot 的 RGB/Depth 采集能力。

- 协议：`protobuf/tongsim_lite_protobuf/capture.proto`
- SDK 封装：`tongsim.connection.grpc.capture_api.CaptureAPI`

!!! tip ":material-book-open-variant: 使用指南"
    可参考 [TongSim Capture](../guides/capture.md) 获取端到端示例与解码说明。

---

## 主要功能

- `list_cameras`：列出当前会话中创建的采集相机。
- `create_camera`：生成采集相机 actor，并应用参数。
- `set_camera_pose` / `attach_camera`：移动相机或挂到父 actor。
- `update_camera_params`：更新参数（相机捕获中会失败）。
- `capture_snapshot`：采集单帧（color/depth 可选）。
- `get_status`：查询采集状态。
- `destroy_camera`：销毁相机并清理资源。

---

## API 参考

## `tongsim.connection.grpc.capture_api.CaptureAPI.list_cameras` { #tongsim.connection.grpc.capture_api.CaptureAPI.list_cameras }

接口形式：异步方法、静态方法。

```python
list_cameras(conn: GrpcConnection) -> list[dict[str, Any]]
```

## `tongsim.connection.grpc.capture_api.CaptureAPI.create_camera` { #tongsim.connection.grpc.capture_api.CaptureAPI.create_camera }

接口形式：异步方法、静态方法。

```python
create_camera(
    conn: GrpcConnection,
    *,
    transform: Transform,
    params: dict[str, Any],
    capture_name: str | None = None,
    attach_parent: ObjectIdLike | None = None,
    attach_socket: str = "",
    keep_world: bool = True
) -> bytes | None
```

创建采集相机，可选择将其附加到 Actor 组件。

`transform` 指定相机的初始世界变换。`keep_world` 控制附加时保留该变换，还是对齐到附加目标。

## `tongsim.connection.grpc.capture_api.CaptureAPI.destroy_camera` { #tongsim.connection.grpc.capture_api.CaptureAPI.destroy_camera }

接口形式：异步方法、静态方法。

```python
destroy_camera(
    conn: GrpcConnection,
    camera_id: ObjectIdLike,
    force_stop: bool = True,
) -> bool
```

## `tongsim.connection.grpc.capture_api.CaptureAPI.set_camera_pose` { #tongsim.connection.grpc.capture_api.CaptureAPI.set_camera_pose }

接口形式：异步方法、静态方法。

```python
set_camera_pose(
    conn: GrpcConnection,
    camera_id: ObjectIdLike,
    transform: Transform,
) -> bool
```

## `tongsim.connection.grpc.capture_api.CaptureAPI.update_camera_params` { #tongsim.connection.grpc.capture_api.CaptureAPI.update_camera_params }

接口形式：异步方法、静态方法。

```python
update_camera_params(
    conn: GrpcConnection,
    camera_id: ObjectIdLike,
    params: dict[str, Any],
) -> bool
```

## `tongsim.connection.grpc.capture_api.CaptureAPI.attach_camera` { #tongsim.connection.grpc.capture_api.CaptureAPI.attach_camera }

接口形式：异步方法、静态方法。

```python
attach_camera(
    conn: GrpcConnection,
    camera_id: ObjectIdLike,
    parent_id: ObjectIdLike,
    socket_name: str = "",
    keep_world: bool = True,
) -> bool
```

## `tongsim.connection.grpc.capture_api.CaptureAPI.capture_snapshot` { #tongsim.connection.grpc.capture_api.CaptureAPI.capture_snapshot }

接口形式：异步方法、静态方法。

```python
capture_snapshot(
    conn: GrpcConnection,
    camera_id: ObjectIdLike,
    *,
    include_color: bool = True,
    include_depth: bool = True,
    include_instance: bool = False,
    include_visible_objects: bool = False,
    timeout_seconds: float = 0.5
) -> dict[str, Any] | None
```

## `tongsim.connection.grpc.capture_api.CaptureAPI.get_status` { #tongsim.connection.grpc.capture_api.CaptureAPI.get_status }

接口形式：异步方法、静态方法。

```python
get_status(
    conn: GrpcConnection, camera_id: ObjectIdLike
) -> dict[str, Any] | None
```
