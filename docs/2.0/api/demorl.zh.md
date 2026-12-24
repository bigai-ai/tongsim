<!-- 根据当前 2.0 源码整理的中文 API 参考；接口变更后需同步更新签名与说明。 -->

# 基础控制

本页描述 TongSIM Lite 的**基础控制 API**：用于与 UE 世界中的 actor 交互，包括状态查询、生成/销毁、导航辅助、射线检测与控制台命令等。

!!! note ":material-information-outline: 命名说明"
    协议层这些方法由 `DemoRLService` 实现（见 `protobuf/tongsim_lite_protobuf/demo_rl.proto`）。尽管名字包含 “DemoRL”，但在 TongSIM Lite 中它承担的是**通用控制面**的角色。

## 主要功能

- `query_info`：获取当前世界中已追踪 actor 的状态快照列表。
- `reset_level`：重载当前关卡（触发 map travel）。
- `get_actor_state`：按 GUID 查询 actor 的位置、朝向向量、标签等元数据。
- `get_actor_transform` / `set_actor_transform`：读取/设置 actor 的 world transform。
- `spawn_actor` / `destroy_actor`：在当前世界中生成/销毁 actor。
- `simple_move_towards`：以恒速将 actor 朝目标点移动。
- `query_navigation_path`：查询两点间的 NavMesh 路径。
- `navigate_to_location`：使用 UE NavMesh 驱动角色移动到目标点。
- `pick_up_object` / `drop_object`：面向任务的交互 helper（需要关卡支持）。
- `exec_console_command`：执行 UE 控制台命令。
- `single_line_trace_by_object` / `multi_line_trace_by_object`：批量射线检测并返回命中信息。

## API 参考

## `tongsim.connection.grpc.unary_api.UnaryAPI.query_info` { #tongsim.connection.grpc.unary_api.UnaryAPI.query_info }

接口形式：异步方法、静态方法。

```python
query_info(conn: GrpcConnection) -> list[dict]
```

获取当前 Demo RL 场景中所有 Actor 状态信息。

返回值：

| 类型 | 说明 |
| --- | --- |
| `list[dict]` | list[dict]: 每个元素包含： { "id": , "name": str, "class_path": str, "location": {...}, "unit_forward_vector": {...}, "unit_right_vector": {...}, "bounding_box": {"min": {...}, "max": {...}}, "tag": str, } |

## `tongsim.connection.grpc.unary_api.UnaryAPI.reset_level` { #tongsim.connection.grpc.unary_api.UnaryAPI.reset_level }

接口形式：异步方法、静态方法。

```python
reset_level(
    conn: GrpcConnection, timeout: float = 60.0
) -> bool
```

重置当前关卡。

## `tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_state` { #tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_state }

接口形式：异步方法、静态方法。

```python
get_actor_state(
    conn: GrpcConnection,
    actor_id: str,
    component_tag: str | None = None,
    *,
    missing_ok: bool = False
) -> dict | None
```

通过 ObjectId 获取 ActorState。

missing_ok=True 时，对象或组件不存在返回 None，不打印异常堆栈。

## `tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_transform` { #tongsim.connection.grpc.unary_api.UnaryAPI.get_actor_transform }

接口形式：异步方法、静态方法。

```python
get_actor_transform(
    conn: GrpcConnection,
    actor_id: str,
    component_tag: str | None = None,
    *,
    missing_ok: bool = False
) -> Transform | None
```

通过 ObjectId 获取 Transform。

missing_ok=True 时，对象或组件不存在返回 None，不打印异常堆栈。

## `tongsim.connection.grpc.unary_api.UnaryAPI.set_actor_transform` { #tongsim.connection.grpc.unary_api.UnaryAPI.set_actor_transform }

接口形式：异步方法、静态方法。

```python
set_actor_transform(
    conn: GrpcConnection,
    actor_id: bytes | str | dict,
    transform: Transform,
    component_tag: str | None = None,
) -> bool
```

设置 Actor 的 Transform（TeleportPhysics）。

## `tongsim.connection.grpc.unary_api.UnaryAPI.spawn_actor` { #tongsim.connection.grpc.unary_api.UnaryAPI.spawn_actor }

接口形式：异步方法、静态方法。

```python
spawn_actor(
    conn: GrpcConnection,
    blueprint: str,
    transform: Transform,
    name: str | None = None,
    tags: list[str] | None = None,
    timeout: float = 5.0,
) -> dict | None
```

使用蓝图默认配置生成 Actor；标签不控制物理行为。

## `tongsim.connection.grpc.unary_api.UnaryAPI.destroy_actor` { #tongsim.connection.grpc.unary_api.UnaryAPI.destroy_actor }

接口形式：异步方法、静态方法。

```python
destroy_actor(
    conn: GrpcConnection,
    actor_id: bytes | str | dict,
    *,
    missing_ok: bool = False
) -> bool
```

销毁 Actor；`missing_ok` 表示目标已不存在时也视为成功。

## `tongsim.connection.grpc.unary_api.UnaryAPI.simple_move_towards` { #tongsim.connection.grpc.unary_api.UnaryAPI.simple_move_towards }

接口形式：异步方法、静态方法。

```python
simple_move_towards(
    conn: GrpcConnection,
    target_location: Vector3,
    actor_id: bytes | str | dict,
    orientation_mode: RLDemoOrientationMode = ORIENTATION_KEEP_CURRENT,
    given_forward: Vector3 | None = None,
    timeout: float = 3600.0,
    speed_uu_per_sec: float = 300.0,
    tolerance_uu: float = 5.0,
) -> tuple[dict | None, dict | None]
```

## `tongsim.connection.grpc.unary_api.UnaryAPI.query_navigation_path` { #tongsim.connection.grpc.unary_api.UnaryAPI.query_navigation_path }

接口形式：异步方法、静态方法。

```python
query_navigation_path(
    conn: GrpcConnection,
    start: Vector3,
    end: Vector3,
    allow_partial: bool = True,
    require_navigable_end_location: bool = False,
    cost_limit: float | None = None,
    timeout: float = 2.0,
) -> dict | None
```

查询从 start 到 end 的导航路径。

详细说明待补充。

返回值：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `dict` | `dict \| None` | 路径数据：points（list[Vector3]）为世界坐标系中的路径点；is_partial（bool）表示是否为不完整路径；path_cost（float）为引擎计算的路径代价；path_length（float）为路径总长度。 |

## `tongsim.connection.grpc.unary_api.UnaryAPI.navigate_to_location` { #tongsim.connection.grpc.unary_api.UnaryAPI.navigate_to_location }

接口形式：异步方法、静态方法。

```python
navigate_to_location(
    conn: GrpcConnection,
    actor_id: bytes | str | dict,
    target_location: Vector3,
    accept_radius: float,
    allow_partial: bool = True,
    speed_uu_per_sec: float | None = None,
    timeout: float = 3600.0,
) -> dict | None
```

使用 UE NavMesh 将 Character 导航至指定位置，由服务端异步 Reactor 处理。

返回值：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `dict` | `dict \| None` | 返回 `success`（是否成功）、`message`（结果消息）、`final_location`（最终位置）和 `is_partial`（是否为不完整路径）。 |

## `tongsim.connection.grpc.unary_api.UnaryAPI.pick_up_object` { #tongsim.connection.grpc.unary_api.UnaryAPI.pick_up_object }

接口形式：异步方法、静态方法。

```python
pick_up_object(
    conn: GrpcConnection,
    actor_id: bytes | str | dict,
    target_object_id: bytes | str | dict,
    target_object_location: Vector3 | None = None,
    hand: RLDemoHandType = HAND_RIGHT,
    timeout: float = 5.0,
) -> dict
```

请求 UE 服务端拾取指定的目标 Actor。

## `tongsim.connection.grpc.unary_api.UnaryAPI.drop_object` { #tongsim.connection.grpc.unary_api.UnaryAPI.drop_object }

接口形式：异步方法、静态方法。

```python
drop_object(
    conn: GrpcConnection,
    actor_id: bytes | str | dict,
    target_drop_location: Vector3,
    hand: RLDemoHandType = HAND_RIGHT,
    enable_physics: bool = False,
    timeout: float = 5.0,
) -> dict
```

请求 UE 服务端放下物体；此 Reactor 端点目前为占位实现。

## `tongsim.connection.grpc.unary_api.UnaryAPI.exec_console_command` { #tongsim.connection.grpc.unary_api.UnaryAPI.exec_console_command }

接口形式：异步方法、静态方法。

```python
exec_console_command(
    conn: GrpcConnection,
    command: str,
    write_to_log: bool = True,
    timeout: float = 2.0,
) -> bool
```

执行 UE 控制台命令（如 'stat fps'、'r.Streaming.PoolSize 4000' 等）。

返回值：

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `bool` | `bool` | 是否提交成功（无法返回控制台输出文本）。 |

## `tongsim.connection.grpc.unary_api.UnaryAPI.single_line_trace_by_object` { #tongsim.connection.grpc.unary_api.UnaryAPI.single_line_trace_by_object }

接口形式：异步方法、静态方法。

```python
single_line_trace_by_object(
    conn: GrpcConnection,
    jobs: list[dict],
    timeout: float = 5.0,
) -> list[dict]
```

批量 SingleLineTraceByObject（每条线返回 0/1 次命中）。
jobs: [
{
"start": Vector3, "end": Vector3,
"object_types": [CollisionObjectType.OBJECT_WORLD_STATIC, ...],
"trace_complex": bool | None,
"actors_to_ignore": [actor_id, ...] | None,
},
...
]

## `tongsim.connection.grpc.unary_api.UnaryAPI.multi_line_trace_by_object` { #tongsim.connection.grpc.unary_api.UnaryAPI.multi_line_trace_by_object }

接口形式：异步方法、静态方法。

```python
multi_line_trace_by_object(
    conn: GrpcConnection,
    jobs: list[dict],
    timeout: float = 5.0,
    *,
    enable_debug_draw: bool = False
) -> list[dict]
```

批量 MultiLineTraceByObject（每条线返回 0..N 次阻挡命中；已按距离升序）。
jobs: [
{
"start": Vector3, "end": Vector3,
"object_types": [CollisionObjectType.OBJECT_WORLD_STATIC, ...],
"trace_complex": bool | None,
"actors_to_ignore": [actor_id, ...] | None,
},
...
]
enable_debug_draw: 是否在 UE 中进行 Debug Draw

返回值：

| 类型 | 说明 |
| --- | --- |
| `list[dict]` | list[dict]：每项对应一个输入任务，包含 job_index（int，任务在输入列表中的索引）和 hits（list[dict]，命中记录列表）。每条命中记录包含 distance（float，距离）、impact_point（Vector3，碰撞点）、impact_normal（Vector3，碰撞法线）和 actor_state（dict \| None，Actor 状态）。 |
