<!-- 根据当前 2.0 源码整理的中文 API 参考；接口变更后需同步更新签名与说明。 -->

# 仿真状态

## 仿真时钟

| 方法 | 参数与实际返回值 |
| --- | --- |
| `get_sim_time` | 返回包含 `sim_time` 字符串的 protobuf 响应或 `None`；占位参数不是时间设置 |
| `set_sim_time` | 参数为 `year`、`month`、`day`、`hour`、`minute`、`second`；返回含 `success`、`message` 的字典或 `None` |
| `set_sim_time_pause` | `pause=True` 暂停，`False` 恢复；可选关键字 `time_scale`；返回 `success`、`message`，传入且服务端支持时额外返回 `time_scale`，失败可返回 `None` |

当前 `set_sim_time` 的签名注解是 protobuf 响应，但实际实现返回字典。仿真日历字符串及经济 RPC 使用的 Unix 时间戳均表示仿真时间，RPC 超时仍按实际秒数计算。

## 城镇状态快照与恢复 {#town-checkpoints}

检查点是服务端对居民和场所状态的一次快照。快照中的数据可用于在兼容场景中恢复受支持的场所状态、就业绑定与健康事件。

`get_town_checkpoint` 通过 **`GetAllAgentState(include_checkpoint=True)`** 实现，不是独立 RPC。返回字典或 `None`：

| 字段 | 含义 |
| --- | --- |
| `agents` | 包含 `agent_id` 的居民解析字典；内部状态变量与居民查询一样展开到顶层 |
| `town` | 解码后的场所快照 JSON；响应未包含场所快照时为 `None` |
| `time_scale` | 快照中的时钟倍率；无扩展时为 `None` |
| `unsettled` | 是否存在尚未结算的动作；无扩展时为 `None` |

请原样保留返回的场所数据，恢复前检查 `unsettled`。仿真时钟通过时钟接口单独恢复。

`restore_town_checkpoint(conn, town, residents)` 调用 `RestoreTownCheckpoint`。预期流程是：暂停兼容的新城镇、创建所需居民、恢复绑定与场所值，最后在准备好后恢复运行。返回 `{"success": bool, "message": str}` 或 `None`。

居民不能已绑定其他就业场所。恢复保存的工作时，应创建 Worker 类型居民并设置 `AgentProfileConfig.autonomous_employment=True`，使其处于求职状态，保存的场所与岗位也必须存在于目标场景。场所恢复还会校验快照版本、场所集合、市场标识和未结算动作。被拒绝时检查 `message`；若提示恢复已部分执行失败，应重启关卡后再尝试。

`residents` 是按居民 ID 索引的字典，不是 `agents` 列表。每项必须包含三维厘米坐标 `current_location`。封装可选恢复 `employment.venue_id`、`employment.job`，以及健康字段 `episode`、`phase`、`onset_at`、`admitted_at`、`recovered_at`、`helper_id`、`care_site`、`assisting_until`、`accompanied`、`onset_location`。它不会转发所有查询字段，初始内部状态变量应在创建居民时传入。按需通过时钟接口恢复仿真日历与保存的时间倍率。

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

## API 参考

### `tongsim.connection.grpc.hri_api.HRIAPI.get_sim_time` { #tongsim.connection.grpc.hri_api.HRIAPI.get_sim_time }

接口形式：异步方法、静态方法。

```python
get_sim_time(
    conn: GrpcConnection,
    place_holed: int = 0,
    timeout: float = 5.0,
) -> GetSimTimeResponse
```

获取当前仿真时间。

### `tongsim.connection.grpc.hri_api.HRIAPI.set_sim_time` { #tongsim.connection.grpc.hri_api.HRIAPI.set_sim_time }

接口形式：异步方法、静态方法。

```python
set_sim_time(
    conn: GrpcConnection,
    year: int = 2026,
    month: int = 1,
    day: int = 1,
    hour: int = 0,
    minute: int = 0,
    second: int = 0,
    timeout: float = 5.0,
) -> SetSimTimeResponse
```

设置当前仿真时间。

### `tongsim.connection.grpc.hri_api.HRIAPI.set_sim_time_pause` { #tongsim.connection.grpc.hri_api.HRIAPI.set_sim_time_pause }

接口形式：异步方法、静态方法。

```python
set_sim_time_pause(
    conn: GrpcConnection,
    pause: bool = False,
    timeout: float = 5.0,
    *,
    time_scale: float | None = None
) -> dict | None
```

设置当前仿真时间是否停止。

### `tongsim.connection.grpc.hri_api.HRIAPI.get_town_checkpoint` { #tongsim.connection.grpc.hri_api.HRIAPI.get_town_checkpoint }

接口形式：异步方法、静态方法。

```python
get_town_checkpoint(
    conn: GrpcConnection, timeout: float = 8.0
) -> dict | None
```

请求一份居民与场所状态一致的联合采样。

### `tongsim.connection.grpc.hri_api.HRIAPI.restore_town_checkpoint` { #tongsim.connection.grpc.hri_api.HRIAPI.restore_town_checkpoint }

接口形式：异步方法、静态方法。

```python
restore_town_checkpoint(
    conn: GrpcConnection,
    town: dict | None,
    residents: dict,
    timeout: float = 12.0,
) -> dict | None
```

在已暂停的城镇中生成居民后，恢复就业信息、健康事件及场所数值。
