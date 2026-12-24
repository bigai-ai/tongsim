<!-- 根据当前 2.0 源码整理的中文 API 参考；接口变更后需同步更新签名与说明。 -->

# Arena

Arena API 通过 `UnaryAPI` 暴露多关卡（streaming）生命周期与 arena-local 坐标系下的 actor 工具。

## 主要功能

- `load_arena`：按关卡资产路径加载一个 arena，并返回 arena GUID。
- `reset_arena` / `destroy_arena`：重置或销毁指定 GUID 的 arena。
- `list_arenas`：列出当前已加载的 arena（包含可见性与 actor 数量等）。
- `set_arena_visible`：切换某个 arena 是否参与渲染与逻辑。
- `spawn_actor_in_arena`：在 arena-local 坐标系中生成 actor。
- `set_actor_pose_local` / `get_actor_pose_local`：读写 arena-local transform。
- `local_to_world` / `world_to_local`：arena-local 与 world 的 transform 转换。
- `arena_simple_move_towards`：在 arena-local 坐标系下的移动 helper。
- `arena_destroy_actor`：销毁 arena 内生成的 actor。

## API 参考

## `tongsim.connection.grpc.unary_api.UnaryAPI.load_arena` { #tongsim.connection.grpc.unary_api.UnaryAPI.load_arena }

接口形式：异步方法、静态方法。

```python
load_arena(
    conn: GrpcConnection,
    level_asset_path: str,
    anchor: Transform,
    make_visible: bool = True,
) -> str
```

动态加载一个 Level（Arena 实例），并返回 arena_id（GUID 字符串）。

## `tongsim.connection.grpc.unary_api.UnaryAPI.reset_arena` { #tongsim.connection.grpc.unary_api.UnaryAPI.reset_arena }

接口形式：异步方法、静态方法。

```python
reset_arena(conn: GrpcConnection, arena_id: str) -> bool
```

重置指定 Arena

## `tongsim.connection.grpc.unary_api.UnaryAPI.destroy_arena` { #tongsim.connection.grpc.unary_api.UnaryAPI.destroy_arena }

接口形式：异步方法、静态方法。

```python
destroy_arena(conn: GrpcConnection, arena_id: str) -> bool
```

销毁指定 Arena 实例。

## `tongsim.connection.grpc.unary_api.UnaryAPI.list_arenas` { #tongsim.connection.grpc.unary_api.UnaryAPI.list_arenas }

接口形式：异步方法、静态方法。

```python
list_arenas(conn: GrpcConnection) -> list[dict]
```

列出当前所有 Arena 实例（包含资源、锚点、可见/加载状态、Actor 数等）。

## `tongsim.connection.grpc.unary_api.UnaryAPI.set_arena_visible` { #tongsim.connection.grpc.unary_api.UnaryAPI.set_arena_visible }

接口形式：异步方法、静态方法。

```python
set_arena_visible(
    conn: GrpcConnection, arena_id: str, visible: bool
) -> bool
```

设置 Arena 可见性。

## `tongsim.connection.grpc.unary_api.UnaryAPI.spawn_actor_in_arena` { #tongsim.connection.grpc.unary_api.UnaryAPI.spawn_actor_in_arena }

接口形式：异步方法、静态方法。

```python
spawn_actor_in_arena(
    conn: GrpcConnection,
    arena_id: str,
    class_path: str,
    local_transform: Transform,
    timeout: float = 5.0,
) -> dict | None
```

在指定 Arena 的局部坐标系下生成一个 Actor（蓝图/类路径）。
返回 {"id","name","class_path"}。

## `tongsim.connection.grpc.unary_api.UnaryAPI.set_actor_pose_local` { #tongsim.connection.grpc.unary_api.UnaryAPI.set_actor_pose_local }

接口形式：异步方法、静态方法。

```python
set_actor_pose_local(
    conn: GrpcConnection,
    arena_id: str,
    actor_id: str,
    local_transform: Transform,
    reset_physics: bool = True,
) -> bool
```

将 `actor_id` 放到该 Arena 的局部 Transform（内部转换为世界坐标并 Teleport）。

## `tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_pose_local` { #tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_pose_local }

接口形式：异步方法、静态方法。

```python
get_actor_pose_local(
    conn: GrpcConnection, arena_id: str, actor_id: str
) -> Transform | None
```

读取 `actor_id` 在该 Arena 局部坐标系下的 Transform。

## `tongsim.connection.grpc.unary_api.UnaryAPI.local_to_world` { #tongsim.connection.grpc.unary_api.UnaryAPI.local_to_world }

接口形式：异步方法、静态方法。

```python
local_to_world(
    conn: GrpcConnection,
    arena_id: str,
    local_transform: Transform,
) -> Transform | None
```

将 Arena 局部 Transform 转为世界 Transform。

## `tongsim.connection.grpc.unary_api.UnaryAPI.world_to_local` { #tongsim.connection.grpc.unary_api.UnaryAPI.world_to_local }

接口形式：异步方法、静态方法。

```python
world_to_local(
    conn: GrpcConnection,
    arena_id: str,
    world_transform: Transform,
) -> Transform | None
```

将世界 Transform 转为 Arena 局部 Transform。

## `tongsim.connection.grpc.unary_api.UnaryAPI.arena_simple_move_towards` { #tongsim.connection.grpc.unary_api.UnaryAPI.arena_simple_move_towards }

接口形式：异步方法、静态方法。

```python
arena_simple_move_towards(
    conn: GrpcConnection,
    arena_id: str,
    target_local_location: Vector3,
    orientation_mode: int = 0,
    given_forward: Vector3 | None = None,
    timeout: float = 3600.0,
) -> tuple[dict | None, dict | None]
```

## `tongsim.connection.grpc.unary_api.UnaryAPI.arena_destroy_actor` { #tongsim.connection.grpc.unary_api.UnaryAPI.arena_destroy_actor }

接口形式：异步方法、静态方法。

```python
arena_destroy_actor(
    conn: GrpcConnection, arena_id: str, actor_id: str
) -> bool
```
