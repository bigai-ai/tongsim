<!-- 根据当前 2.0 源码整理的中文 API 参考；接口变更后需同步更新签名与说明。 -->

# 功能场所与经济

场所 API 提供受管理功能场所的运营状态。每个 `venue_id` 标识一个 UE 场所实体，维护环境智能体的运营状态并处理用工、库存、价格和工资等操作。

## 场所查询与经营决策

`get_venue_decision_prompt_by_id` 接收场景定义的字符串 `venue_id` 和 `max_bulletin_messages`，返回含 `success`、`message`、`venue_id`、`venue_name`、`prompt`、`venue_state_description`、`recent_bulletins` 的字典或 `None`。

UE 忽略 `max_bulletin_messages`，并返回 `recent_bulletins=[]`。`bulletin_content` 用于居民可见的场所决策说明。

设置 `include_economy=True` 后，返回的 `economy` 提供结构化经济上下文；此模式不生成 LLM `prompt`。

`update_venue_decision` 发送 `target_employee_count`、`target_wage`、`target_price`、`bulletin_content`、`reason`，返回含 `success`、`message` 的 protobuf `UpdateVenueDecisionResponse`。

| SDK 参数 | 实际 RPC 与行为 |
| --- | --- |
| 不传 `economy_snapshot` | `UpdateVenueDecision`：普通经营决策 |
| 传入 `economy_snapshot` | `ApplyVenueEconomyDecision`：先比较当前 `base_price`、`wage`、`balance_is_fixed`，再更新 |

使用带校验的路径时，将查询返回的经济字典原样传入，设置 **`target_employee_count=-1`**，并使价格和工资处于当前允许范围内。预期状态已变化或决策不合法时 UE 会拒绝；应重新查询后再决定是否重试。此校验并不比较快照中的所有字段。

```python
import tongsim as ts

async def update_prices(conn, venue_id):
    snapshot = await ts.HRIAPI.get_venue_decision_prompt_by_id(
        conn, venue_id, include_economy=True
    )
    if not snapshot or not snapshot.get("success") or "economy" not in snapshot:
        return None
    economy = snapshot["economy"]
    return await ts.HRIAPI.update_venue_decision(
        conn,
        venue_id=venue_id,
        target_employee_count=-1,
        target_wage=economy["rule_wage"],
        target_price=economy["rule_price"],
        reason="Apply current operating rules",
        economy_snapshot=economy,
    )
```

### 经济快照字段

| 字段 | 含义 |
| --- | --- |
| `base_price`、`effective_price` | 基础价格、包含促销的实际价格 |
| `wage` | 当前工资 |
| `operating_balance`、`balance_is_fixed` | 经营余额；固定模式下为带校验更新将初始化的余额 |
| `inventory`、`last_demand`、`last_sales`、`last_cost` | 库存与近期经营统计 |
| `unit_production_cost`、`hourly_operating_cost` | 单位生产成本、每仿真小时经营成本 |
| `employee_count`、`employee_limit` | 当前员工数与人数上限 |
| `queued_requests`、`is_open` | 可见排队数量与营业状态 |
| `rule_price`、`rule_wage` | 当前规则建议的价格与工资 |
| `min_price`、`max_price`、`min_wage`、`max_wage` | 带校验经营决策的允许范围 |

## 就业与消费 {#employment-and-consumption}

使用 `get_agent_state` 并显式开启查询选项：

| 开关 | 返回内容 |
| --- | --- |
| `include_job_openings=True` | `employment.job_openings`：`venue_id`、`job`、`hourly_wage`、`vacancies`、`is_open`、`can_start_shift`、`opening_hours`、`location_cm` |
| `include_venue_directory=True` | `venue_directory` 列表：`venue_id`、`venue_name`、`product`、`opening_hours`、`is_open`、`unit_price`、`energy`、`mood`、`health`、`location_cm` |
| `include_service_venue=True` | `service_venue`：`venue_id`、`venue_name`；居民位于服务区外时身份可以为空 |

服务端提供就业信息时，`employment` 包含 `status`（`employed`、`unemployed`、`unmanaged`）、`job`、`venue_id`、`venue_name`、`seeking_work`、`decay_multiplier`、`job_openings`。上述开关属于单居民查询，SDK 的 `get_all_agent_state` 不提供这些参数。

`stay_and_do_something(action="work", ...)` 的 `job` 指定岗位。`action="consume"` 可传入 `quantity`、`expected_venue_id`、`max_unit_price`，防止居民已换场所或实际价格超过报价时继续消费。`max_unit_price=0` 是明确的价格上限，`None` 表示不发送此字段。见[动作参考](survival_residents.md)。

## 促销：StartVenuePromotion

该 RPC 已由 UE 注册，Python 生成的 stub 也已提供，但目前没有 `HRIAPI.start_venue_promotion` 便捷方法。

| 请求字段 | 类型 | 含义 |
| --- | --- | --- |
| `venue_id` | string | 场所标识 |
| `event_id` | string | 非空促销标识 |
| `discount_fraction` | float | 严格处于 0 和 1 之间的减价比例；0.1 表示降价 10% |
| `starts_at`、`expires_at` | int64 | 仿真日历对应的 Unix 秒时间戳，区间左闭右开 |

调用时仿真时间必须已经处于窗口内。UE 要求场所允许消费、基础价格为正且正在营业。已有其他有效促销时会拒绝；重复相同的有效促销标识和条款会返回实际价格。响应包含 `success`、`message`、`effective_price`。

## 经济结算：SettleEconomicTransaction

该 RPC 同样通过原始 stub 调用，目前没有 `HRIAPI.settle_economic_transaction` 便捷方法。

| 请求字段 | 类型 | 含义 |
| --- | --- | --- |
| `transaction_id` | string | 非空且不超过 200 字符的 ID；重复使用时条款必须一致 |
| `kind` | string | 下表列出的交易类型 |
| `venue_id` | string | 除 `peer_payment` 外所需的场所上下文 |
| `actor_id`、`peer_id` | int32 | 居民 ID；无居民的一方使用 -1 |
| `amount` | double | [0.01, 100000] 内的有限值；库存损毁时表示库存数量 |
| `starts_at`、`expires_at` | int64 | 仿真 Unix 秒时间戳，左闭右开 |
| `max_distance_cm` | float | 不利转账事件中双方最大距离，必须为正的有限厘米数 |

| 类型 | 结算行为 |
| --- | --- |
| `peer_payment` | 从 actor 向 peer 转账 |
| `fraud`、`theft`、`robbery` | 校验场所与双方距离后，从 actor 向 peer 转账 |
| `inventory_damage` | 扣除场所库存 |
| `venue_compensation` | 场所向 actor 支付 |
| `venue_fee` | actor 向场所支付 |

响应包含 `success`、`message`、`confirmed_amount`、`settled_at`。UE 会检查经济系统、时间窗口、参与者、资金、库存及相关位置约束。成功结算按 ID 缓存：相同条款重复请求返回回执，已结算 ID 搭配不同条款会被拒绝。时间戳来自 UE 仿真日历，不能直接使用电脑当前时间。

### 原始 stub 示例

以下函数由调用方提供场所、居民标识和仿真时间窗口。按照[总览](survival.md)的方式，在连接所属的循环中使用 `sim.context.sync_run(...)` 执行，检查 `response.success` 并处理 gRPC 异常。这些操作会修改仿真状态。

```python
from tongsim_lite_protobuf.hri_pb2 import (
    StartVenuePromotionRequest,
    SettleEconomicTransactionRequest,
)
from tongsim_lite_protobuf.hri_pb2_grpc import HRIServiceStub

async def start_promotion(conn, venue_id, event_id, starts_at, expires_at):
    response = await conn.get_stub(HRIServiceStub).StartVenuePromotion(
        StartVenuePromotionRequest(
            venue_id=venue_id,
            event_id=event_id,
            discount_fraction=0.1,
            starts_at=starts_at,
            expires_at=expires_at,
        ),
        timeout=5.0,
    )
    return response

async def pay_peer(conn, transaction_id, payer_id, recipient_id, starts_at, expires_at):
    response = await conn.get_stub(HRIServiceStub).SettleEconomicTransaction(
        SettleEconomicTransactionRequest(
            transaction_id=transaction_id,
            kind="peer_payment",
            actor_id=payer_id,
            peer_id=recipient_id,
            amount=10.0,
            starts_at=starts_at,
            expires_at=expires_at,
        ),
        timeout=5.0,
    )
    return response
```

## SDK 参考

### `tongsim.connection.grpc.hri_api.HRIAPI.get_venue_decision_prompt_by_id` { #tongsim.connection.grpc.hri_api.HRIAPI.get_venue_decision_prompt_by_id }

接口形式：异步方法、静态方法。

```python
get_venue_decision_prompt_by_id(
    conn: GrpcConnection,
    venue_id: str,
    max_bulletin_messages: int = 10,
    timeout: float = 5.0,
    *,
    include_economy: bool = False
) -> dict | None
```

### `tongsim.connection.grpc.hri_api.HRIAPI.update_venue_decision` { #tongsim.connection.grpc.hri_api.HRIAPI.update_venue_decision }

接口形式：异步方法、静态方法。

```python
update_venue_decision(
    conn: GrpcConnection,
    venue_id: str,
    target_employee_count: int,
    target_wage: float,
    target_price: float,
    bulletin_content: str = "",
    reason: str = "",
    timeout: float = 5.0,
    *,
    economy_snapshot: dict | None = None
) -> UpdateVenueDecisionResponse
```
