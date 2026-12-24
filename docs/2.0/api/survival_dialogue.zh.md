<!-- 根据当前 2.0 源码整理的中文 API 参考；接口变更后需同步更新签名与说明。 -->

# 对话与 VR 交互

本页介绍 VR 参与者与自主社会本体之间的对话和借款，以及自主社会本体之间的对话。

## VR 对话与借款

`llm_accept`、`llm_reject`、`llm_speak` 均接收 `agent_id`、`text`、可选的 `reason_brief` 和实际秒数 `timeout`，返回对应的 protobuf 响应，包含 `success`、`message`、`sim_time`。它们参与 UE 的 VR 对话握手，不会自行调用模型。

`lend_money_to_vr_character` 接收 `crowd_agent_id`、`vr_character_agent_id`、`amount`，返回含 `success`、`message`、`sim_time` 的字典或 `None`。应使用已接受会话中正确的双方 ID，确认响应后再更新本地记录。仿真运行程序会在 VR 交互期间暂停新的动作决策，这部分协调由应用层负责。

## 居民对话协议

`dlg_request`、`dlg_accept`、`dlg_reject`、`dlg_message`、`dlg_end` 实现 UE 对话协议。均接收 `speaker_id`、`receiver_id`、`content`、`reason_brief` 和可选 `timeout`，返回对应的 protobuf 响应，包含 `success`、`message`、`sim_time`。

这些接口与 仿真运行程序的进程内 `MessageBus` 是不同机制。后者在同一个 Python 会话内的 Agent 之间投递 NPC 消息，投递本身不会自动调用 `Dlg*` RPC，也不连接独立 Python 进程。

## NPC 展示快照

展示快照用于在 Unreal 中存储 NPC 消息与会话数据。survival 应用通过 Python 消息总线投递 NPC 对话，并将对话记录在居民日志中。

`update_npc_message_display` 更新存储的显示数据，不会创建面板，也不负责投递对话、触发 VR 或执行具身动作。参数包括 `agent_id`、`send_text`、`receive_text`、可选的 `timeout`，以及仅限关键字的 `conversations`、`resident_reputation`。返回 `{"success": bool, "message": str}` 或 `None`。

| 结构 | 字段 |
| --- | --- |
| 会话 | `peer_id`、`peer_name`、`messages`、`total_message_count`、`is_friend`、可选 `peer_skin`、`relationship`、`heard_reputation` |
| 消息 | `message_id`、`content`、`sim_time`、`sequence`、`outgoing` |
| 关系分数 | `trust`、`affinity`、`familiarity` |
| 声誉 | 可选 `score`，以及 `kept`、`missed`、`sources` |

`total_message_count` 包含已从保留快照中裁剪的消息。`outgoing` 以当前观察居民为参照。可选声誉分数缺失与分数为零不同。

`conversations=None` 时只发送 `send_text` 和 `receive_text`；传入列表（包括 `[]`）表示显式提供结构化快照，并允许同时发送 `resident_reputation`。仅传 `resident_reputation` 而不传 `conversations` 时，当前封装不会发送该声誉字段。

## API 参考

### `tongsim.connection.grpc.hri_api.HRIAPI.llm_accept` { #tongsim.connection.grpc.hri_api.HRIAPI.llm_accept }

接口形式：异步方法、静态方法。

```python
llm_accept(
    conn: GrpcConnection,
    agent_id: int,
    text: str,
    reason_brief="",
    timeout: float = 5.0,
) -> LLMAcceptResponse
```

### `tongsim.connection.grpc.hri_api.HRIAPI.llm_reject` { #tongsim.connection.grpc.hri_api.HRIAPI.llm_reject }

接口形式：异步方法、静态方法。

```python
llm_reject(
    conn: GrpcConnection,
    agent_id: int,
    text: str,
    reason_brief="",
    timeout: float = 5.0,
) -> LLMRejectResponse
```

### `tongsim.connection.grpc.hri_api.HRIAPI.llm_speak` { #tongsim.connection.grpc.hri_api.HRIAPI.llm_speak }

接口形式：异步方法、静态方法。

```python
llm_speak(
    conn: GrpcConnection,
    agent_id: int,
    text: str,
    reason_brief="",
    timeout: float = 5.0,
) -> LLMSpeakResponse
```

### `tongsim.connection.grpc.hri_api.HRIAPI.lend_money_to_vr_character` { #tongsim.connection.grpc.hri_api.HRIAPI.lend_money_to_vr_character }

接口形式：异步方法、静态方法。

```python
lend_money_to_vr_character(
    conn: GrpcConnection,
    crowd_agent_id: int,
    vr_character_agent_id: int,
    amount: float,
    timeout: float = 5.0,
) -> dict | None
```

### `tongsim.connection.grpc.hri_api.HRIAPI.dlg_request` { #tongsim.connection.grpc.hri_api.HRIAPI.dlg_request }

接口形式：异步方法、静态方法。

```python
dlg_request(
    conn: GrpcConnection,
    speaker_id: int,
    receiver_id: int,
    content: str,
    reason_brief: str,
    timeout: float = 5.0,
) -> DlgRequestResponse
```

### `tongsim.connection.grpc.hri_api.HRIAPI.dlg_accept` { #tongsim.connection.grpc.hri_api.HRIAPI.dlg_accept }

接口形式：异步方法、静态方法。

```python
dlg_accept(
    conn: GrpcConnection,
    speaker_id: int,
    receiver_id: int,
    content: str,
    reason_brief: str,
    timeout: float = 5.0,
) -> DlgAcceptResponse
```

### `tongsim.connection.grpc.hri_api.HRIAPI.dlg_reject` { #tongsim.connection.grpc.hri_api.HRIAPI.dlg_reject }

接口形式：异步方法、静态方法。

```python
dlg_reject(
    conn: GrpcConnection,
    speaker_id: int,
    receiver_id: int,
    content: str,
    reason_brief: str,
    timeout: float = 5.0,
) -> DlgRejectResponse
```

### `tongsim.connection.grpc.hri_api.HRIAPI.dlg_message` { #tongsim.connection.grpc.hri_api.HRIAPI.dlg_message }

接口形式：异步方法、静态方法。

```python
dlg_message(
    conn: GrpcConnection,
    speaker_id: int,
    receiver_id: int,
    content: str,
    reason_brief: str,
    timeout: float = 5.0,
) -> DlgMessageResponse
```

### `tongsim.connection.grpc.hri_api.HRIAPI.dlg_end` { #tongsim.connection.grpc.hri_api.HRIAPI.dlg_end }

接口形式：异步方法、静态方法。

```python
dlg_end(
    conn: GrpcConnection,
    speaker_id: int,
    receiver_id: int,
    content: str,
    reason_brief: str,
    timeout: float = 5.0,
) -> DlgEndResponse
```

### `tongsim.connection.grpc.hri_api.HRIAPI.update_npc_message_display` { #tongsim.connection.grpc.hri_api.HRIAPI.update_npc_message_display }

接口形式：异步方法、静态方法。

```python
update_npc_message_display(
    conn: GrpcConnection,
    agent_id: int,
    send_text: str,
    receive_text: str,
    timeout: float = 2.0,
    *,
    conversations: list[dict] | None = None,
    resident_reputation: dict[str, int] | None = None
) -> dict | None
```

更新 NPC 聊天显示，不触发 VR 或身体动作。
