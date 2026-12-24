<!-- 根据当前 2.0 源码整理的中文 API 参考；接口变更后需同步更新签名与说明。 -->

# 自主社会本体

本页接口用于管理 Unreal 中的自主社会本体，以及查询或控制其状态。示例使用移动、工作、消费和休息四种动作；健康救助、自主就业等接口需由应用另行接入。

## 创建与配置

`spawn_agent` 使用整数 `agent_id`、厘米坐标系下的 `Transform` 和可选的居民角色配置、移动、初始数值配置。ID 应与场景保持一致。`delete_agent` 按 ID 删除居民。

| 配置类 | 字段与含义 |
| --- | --- |
| `AgentProfileConfig` | `type` 类型、`skin` 外观、`name` 名称、`group_id` 分组、`role` 岗位、`education_level` 教育等级、`ability` 能力、`motivation` 动机、`mbti` 性格类型、`long_term_goal` 长期目标、`autonomous_employment` 自主就业开关 |
| `AgentMovementConfig` | `sample_position` 为位置采样开关；`social_force_factor`、`goal_force_factor`、`obstacle_force_factor`、`other_force_factor` 为移动力权重 |
| `AgentStateConfig` | 初始能量 `energy_value`、心情 `mood_value`、财富 `wealth_value`、健康 `health_value`、声誉 `reputation_value` |
| `AgentAbilityProfileConfig` | `physical` 体能、`cognitive` 认知、`social` 社交、`service` 服务／共情、`professional` 专业、`creativity` 创造力、`skill` 技能类别 |
| `AgentMotivationProfileConfig` | `work_life_balance` 工作生活平衡、`curiosity` 好奇心、`social_tendency` 社交倾向、`prestige_motivation` 声望动机、`self_actualization` 自我实现、`social_contribution` 社会贡献 |

额外关键字参数包括 `reuse_resident`、`health_care`、`resident_decay`；后两者为字典，转换成协议消息。创建响应包含 `success`、`message`、`health_care_enabled`、`resident_environment_supported`。

### 健康与衰减策略字典

| 协议消息 | 字段 |
| --- | --- |
| `HealthCarePolicy` | `patrol_delay_sim_seconds`、`treatment_sim_seconds`、`discharge_health`、`witness_radius_cm`、`aid_duration_sim_seconds`、`resident_aid_enabled` |
| `ResidentDecayPolicy` | `enabled`、`energy_per_hour`、`mood_per_hour`、`wealth_per_hour`、`moving_energy_per_hour`、`moving_mood_per_hour`、`depleted_health_per_hour`、`unemployed_multiplier`、`interval_sim_seconds` |

时间后缀表示仿真时间，半径采用厘米，衰减速率按仿真小时计算。不传策略与传入部分字典不同：字典内遗漏字段使用 protobuf 默认值，建议明确给出所需策略值。

## 状态查询与返回字典

状态解析封装不会保留协议中的 `success` 字段。处理 RPC 异常时会返回 `None`，但非 `None` 本身不等于显式的服务端成功标志。如果集成逻辑需要区分，应调用生成的 `HRIServiceStub.GetAgentState` / `GetAllAgentState`，先检查响应再使用状态字段。

`get_agent_state` 返回解析后的字典或 `None`。`get_all_agent_state` 返回同类字典组成的列表，每行额外包含 `agent_id`，失败时可返回 `None`。解析器将内部状态变量展开到顶层，不返回嵌套的 `existence_state`。

| 字段 | 含义 |
| --- | --- |
| `sim_time`、`current_location` | 仿真时间字符串、厘米单位的 SDK `Vector3` |
| `energy_value`、`mood_value`、`wealth_value`、`health_value`、`reputation_value` | 当前内部状态变量 |
| `dialog_state` | `type`、`content`、`sender_id`、`receiver_id`、`dialog_id`、`is_on_talking` |
| `long_term_goal` | 服务端提供此可选字段时返回 |
| `employment` | 服务端提供时返回的就业信息，见[功能场所与经济](survival_venues.md) |
| `venue_directory`、`service_venue` | 可选的公共服务目录、当前服务区域身份 |
| `health_care` | 可选的健康事件状态，详见下文 |

`health_care` 包含 `phase`（`active`、`awaiting_aid`、`in_care`）、`episode`、`onset_at`、`admitted_at`、`recovered_at`、`helper_id`、`care_site`、`assisting_until`、`accompanied`、`getting_up`、`onset_location`（厘米坐标元组）。协议用 `helper_id=-1` 表示机构救助。

`request_health_aid` 接收 `helper_id`、`patient_id`、当前健康事件的 `episode` 和可选的 `accompany`，返回布尔值或 `None`。应从患者当前状态获取事件编号，避免使用已过期的编号。

## 移动、动作与观察

| 方法 | 行为与返回 |
| --- | --- |
| `update_agent_goal` | 派发厘米坐标下的移动目标；返回含 `success`、`message`、`sim_time` 的 protobuf 响应 |
| `update_agent_long_term_goal` | 更新 NPC 观察面板中的长期目标；返回布尔值 |
| `stop_move` | 停止居民移动；返回含 `success`、`message`、`sim_time` 的 protobuf 响应 |
| `stay_and_do_something` | 派发持续动作；返回含 `success`、`message`、`sim_time` 的字典或 `None` |
| `get_agent_area_snapshot` | 返回 `success`、`message`、`meta_state`（字符串到布尔值的映射），可选返回 `venue_id`、`venue_name` |

动作决策使用 `go_to`、`rest`、`work`、`consume`。`go_to` 是应用层动作，通过 `update_agent_goal` 实现；原地动作使用 `stay_and_do_something`。`continue_time` 为仿真小时，`quantity` 为消费数量，`job` 用于工作，`reason_brief` 记录决策原因。消费的场所和报价校验见[功能场所与经济](survival_venues.md#employment-and-consumption)。调用返回并不表示动作已经完成。

`get_agent_area_snapshot` 在 `message` 中返回场所事实，在 `meta_state` 中返回动作可用性，并返回场所身份。UE 忽略其 `max_bulletin_messages` 参数。经营提示词使用 `get_venue_decision_prompt_by_id` 查询；返回的 `recent_bulletins` 为空列表。

## 配置类参考

### `tongsim.connection.grpc.hri_api.AgentProfileConfig` { #tongsim.connection.grpc.hri_api.AgentProfileConfig }

```python
@dataclass
class AgentProfileConfig:
    type: int = 0
    skin: int = 0
    name: str = 'Agent'
    group_id: int = -1
    role: str = ''
    education_level: int = 0
    ability: AgentAbilityProfileConfig | None = None
    motivation: AgentMotivationProfileConfig | None = None
    mbti: str = ''
    long_term_goal: str = ''
    autonomous_employment: bool = False
```

接口形式：数据类。

### `tongsim.connection.grpc.hri_api.AgentMovementConfig` { #tongsim.connection.grpc.hri_api.AgentMovementConfig }

```python
@dataclass
class AgentMovementConfig:
    sample_position: bool = False
    social_force_factor: float = 1.0
    goal_force_factor: float = 1.0
    obstacle_force_factor: float = 1.0
    other_force_factor: float = 1.0
```

接口形式：数据类。

### `tongsim.connection.grpc.hri_api.AgentStateConfig` { #tongsim.connection.grpc.hri_api.AgentStateConfig }

```python
@dataclass
class AgentStateConfig:
    energy_value: float = 100.0
    mood_value: float = 100.0
    wealth_value: float = 100.0
    health_value: float = 100.0
    reputation_value: float = 0.0
```

接口形式：数据类。

### `tongsim.connection.grpc.hri_api.AgentAbilityProfileConfig` { #tongsim.connection.grpc.hri_api.AgentAbilityProfileConfig }

```python
@dataclass
class AgentAbilityProfileConfig:
    physical: int = 0
    cognitive: int = 0
    social: int = 0
    service: int = 0
    professional: int = 0
    creativity: int = 0
    skill: str = ''
```

接口形式：数据类。

### `tongsim.connection.grpc.hri_api.AgentMotivationProfileConfig` { #tongsim.connection.grpc.hri_api.AgentMotivationProfileConfig }

```python
@dataclass
class AgentMotivationProfileConfig:
    work_life_balance: float = 0.5
    curiosity: float = 0.5
    social_tendency: float = 0.5
    prestige_motivation: float = 0.5
    self_actualization: float = 0.5
    social_contribution: float = 0.5
```

接口形式：数据类。

## 方法参考

### `tongsim.connection.grpc.hri_api.HRIAPI.spawn_agent` { #tongsim.connection.grpc.hri_api.HRIAPI.spawn_agent }

接口形式：异步方法、静态方法。

```python
spawn_agent(
    conn: GrpcConnection,
    agent_id: int,
    transform: Transform,
    profile: AgentProfileConfig | None = None,
    movement: AgentMovementConfig | None = None,
    state: AgentStateConfig | None = None,
    timeout: float = 5.0,
    *,
    health_care: dict | None = None,
    reuse_resident: bool = False,
    resident_decay: dict | None = None
) -> AgentSpawnResponse
```

生成 Actor（若无 RL_Agent 标签，会在服务器端默认附加）。

### `tongsim.connection.grpc.hri_api.HRIAPI.delete_agent` { #tongsim.connection.grpc.hri_api.HRIAPI.delete_agent }

接口形式：异步方法、静态方法。

```python
delete_agent(
    conn: GrpcConnection,
    agent_id: int,
    timeout: float = 5.0,
) -> DeleteAgentResponse
```

删除 Actor 通过 agent_id。

### `tongsim.connection.grpc.hri_api.HRIAPI.get_agent_state` { #tongsim.connection.grpc.hri_api.HRIAPI.get_agent_state }

接口形式：异步方法、静态方法。

```python
get_agent_state(
    conn: GrpcConnection,
    agent_id: int = -1,
    timeout: float = 15.0,
    *,
    include_job_openings: bool = False,
    include_venue_directory: bool = False,
    include_service_venue: bool = False
) -> dict | None
```

获取 Agent 的状态信息。

### `tongsim.connection.grpc.hri_api.HRIAPI.get_all_agent_state` { #tongsim.connection.grpc.hri_api.HRIAPI.get_all_agent_state }

接口形式：异步方法、静态方法。

```python
get_all_agent_state(
    conn: GrpcConnection,
    place_hold: int = 0,
    timeout: float = 15.0,
) -> list[dict] | None
```

获取所有 Agent 的状态信息。

### `tongsim.connection.grpc.hri_api.HRIAPI.update_agent_goal` { #tongsim.connection.grpc.hri_api.HRIAPI.update_agent_goal }

接口形式：异步方法、静态方法。

```python
update_agent_goal(
    conn: GrpcConnection,
    agent_id: int = -1,
    position: Vector3 = Vector3(0, 0, 0),
    reason_brief="",
    timeout: float = 5.0,
) -> UpdateAgentGoalReponse
```

更新 Agent 的目标位置为当前任务目标位置。

### `tongsim.connection.grpc.hri_api.HRIAPI.update_agent_long_term_goal` { #tongsim.connection.grpc.hri_api.HRIAPI.update_agent_long_term_goal }

接口形式：异步方法、静态方法。

```python
update_agent_long_term_goal(
    conn: GrpcConnection,
    agent_id: int,
    long_term_goal: str,
    timeout: float = 2.0,
) -> bool
```

更新观察到的 NPC 面板中显示的居民目标。

### `tongsim.connection.grpc.hri_api.HRIAPI.stop_move` { #tongsim.connection.grpc.hri_api.HRIAPI.stop_move }

接口形式：异步方法、静态方法。

```python
stop_move(
    conn: GrpcConnection,
    agent_id: int,
    timeout: float = 5.0,
) -> StopMoveResponse
```

### `tongsim.connection.grpc.hri_api.HRIAPI.stay_and_do_something` { #tongsim.connection.grpc.hri_api.HRIAPI.stay_and_do_something }

接口形式：异步方法、静态方法。

```python
stay_and_do_something(
    conn: GrpcConnection,
    agent_id: int,
    action: str,
    continue_time: float,
    quantity: int = 0,
    reason_brief="",
    job: str = "",
    timeout: float = 5.0,
    *,
    expected_venue_id: str = "",
    max_unit_price: float | None = None
) -> dict | None
```

### `tongsim.connection.grpc.hri_api.HRIAPI.get_agent_area_snapshot` { #tongsim.connection.grpc.hri_api.HRIAPI.get_agent_area_snapshot }

接口形式：异步方法、静态方法。

```python
get_agent_area_snapshot(
    conn: GrpcConnection,
    agent_id: int,
    max_bulletin_messages: int = 10,
    timeout: float = 5.0,
) -> dict | None
```

### `tongsim.connection.grpc.hri_api.HRIAPI.request_health_aid` { #tongsim.connection.grpc.hri_api.HRIAPI.request_health_aid }

接口形式：异步方法、静态方法。

```python
request_health_aid(
    conn: GrpcConnection,
    helper_id: int,
    patient_id: int,
    episode: int,
    *,
    accompany: bool = False
) -> bool | None
```
