# 具身社会生存

`HRIAPI` 与 `HRIService` 提供自主社会本体状态与动作、功能场所运营、经济结算、对话和仿真时间接口。协议定义位于 `protobuf/tongsim_lite_protobuf/hri.proto`，Python 封装位于 `src/tongsim/connection/grpc/hri_api.py`。

## 运行条件与调用方式

完整启动流程见[居民生存示例快速开始](../examples/resident_agent_survival/quick_start.md)，配置见[使用指南](../examples/resident_agent_survival/configuration.md)，策略修改见[教程](../examples/resident_agent_survival/task_overview.md)，任务归属见[架构说明](../overview/architecture/human_interaction.md)。

需要启动包含 `TongSimProtoHRI` 的 UE 服务和兼容城镇场景，并初始化居民、场所、仿真时间等管理器。经济接口还依赖场景中的经济系统配置。安装 Python SDK 本身不会启动 UE。

所有 `HRIAPI` 方法均为异步方法。同步脚本可以使用 `WorldContext.sync_run`；原始 stub 调用也必须在该连接所属的事件循环中执行。位置采用 UE 厘米，`continue_time` 采用仿真小时，RPC 的 `timeout` 采用实际秒数。

```python
import tongsim as ts

with ts.TongSim("127.0.0.1:5726") as sim:
    state = sim.context.sync_run(
        ts.HRIAPI.get_agent_state(sim.context.conn, agent_id=1)
    )
    if state is not None:
        print(state["current_location"], state["energy_value"])
```

## 返回值与错误

SDK 返回值并不统一：部分是 protobuf 响应，部分是字典、布尔值或列表。分别检查 `response.success`、`result["success"]` 或实际返回值。多数方法使用 `safe_async_rpc`，异常时记录日志并返回各自声明的默认值，例如 `None`、`False` 或失败响应；不能将“没有抛异常”视为成功。原始 stub 不经过此装饰器，会抛出 gRPC 错误。

动作接口返回成功通常表示命令派发成功；移动、工作、休息等是否完成，需要后续查询状态确认。

## 接口覆盖索引

以下逐项列出协议中全部 **29 个有效 RPC**。SDK 有 **27 个公开方法**：一个方法按参数选择两种经营 RPC，另有 `get_town_checkpoint` 复用 `GetAllAgentState`。`StartVenuePromotion`、`SettleEconomicTransaction` 当前仅提供原始 stub 调用。

| RPC | SDK 方法 / 调用入口 | 文档 |
| --- | --- | --- |
| `SpawnAgent` | `spawn_agent` | [自主社会本体](survival_residents.md) |
| `DeleteAgent` | `delete_agent` | [自主社会本体](survival_residents.md) |
| `GetAgentState` | `get_agent_state` | [自主社会本体](survival_residents.md) |
| `GetAllAgentState` | `get_all_agent_state` / `get_town_checkpoint` | [自主社会本体](survival_residents.md)、[城镇状态快照](survival_time.md#town-checkpoints) |
| `UpdateAgentGoal` | `update_agent_goal` | [自主社会本体](survival_residents.md) |
| `UpdateAgentLongTermGoal` | `update_agent_long_term_goal` | [自主社会本体](survival_residents.md) |
| `StopMove` | `stop_move` | [自主社会本体](survival_residents.md) |
| `StayAndDoSomething` | `stay_and_do_something` | [自主社会本体](survival_residents.md) |
| `GetAgentAreaSnapshot` | `get_agent_area_snapshot` | [自主社会本体](survival_residents.md) |
| `RequestHealthAid` | `request_health_aid` | [自主社会本体](survival_residents.md) |
| `GetVenueDecisionPromptById` | `get_venue_decision_prompt_by_id` | [功能场所与经济](survival_venues.md) |
| `UpdateVenueDecision` | `update_venue_decision` | [功能场所与经济](survival_venues.md) |
| `ApplyVenueEconomyDecision` | `update_venue_decision` (`economy_snapshot=...`) | [功能场所与经济](survival_venues.md) |
| `StartVenuePromotion` | `HRIServiceStub.StartVenuePromotion` | [功能场所与经济](survival_venues.md) |
| `SettleEconomicTransaction` | `HRIServiceStub.SettleEconomicTransaction` | [功能场所与经济](survival_venues.md) |
| `LLMAccept` | `llm_accept` | [对话与 VR 交互](survival_dialogue.md) |
| `LLMReject` | `llm_reject` | [对话与 VR 交互](survival_dialogue.md) |
| `LLMSpeak` | `llm_speak` | [对话与 VR 交互](survival_dialogue.md) |
| `LendMoneyToVRCharacter` | `lend_money_to_vr_character` | [对话与 VR 交互](survival_dialogue.md) |
| `DlgRequest` | `dlg_request` | [对话与 VR 交互](survival_dialogue.md) |
| `DlgAccept` | `dlg_accept` | [对话与 VR 交互](survival_dialogue.md) |
| `DlgReject` | `dlg_reject` | [对话与 VR 交互](survival_dialogue.md) |
| `DlgMessage` | `dlg_message` | [对话与 VR 交互](survival_dialogue.md) |
| `DlgEnd` | `dlg_end` | [对话与 VR 交互](survival_dialogue.md) |
| `UpdateNpcMessageDisplay` | `update_npc_message_display` | [对话与 VR 交互](survival_dialogue.md) |
| `GetSimTime` | `get_sim_time` | [仿真状态](survival_time.md) |
| `SetSimTime` | `set_sim_time` | [仿真状态](survival_time.md) |
| `SetSimTimePause` | `set_sim_time_pause` | [仿真状态](survival_time.md) |
| `RestoreTownCheckpoint` | `restore_town_checkpoint` | [仿真状态](survival_time.md) |
