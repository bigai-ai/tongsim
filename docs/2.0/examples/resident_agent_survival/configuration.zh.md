# 场景与运行配置

完成[居民生存示例快速开始](quick_start.md)后，可按本指南设置运行参数、居民角色、场所与地图，并查看常见问题。SDK 签名和协议字段见[具身社会生存](../../api/survival.md)。

## 运行脚本与参数

### 选择配置文件

运行脚本为 `examples/survival/scripts/run_survival.py`。配置文件决定本次启动哪些居民、连接哪个模型、使用哪些运行参数，以及结果保存到哪里。

| 启动时怎么写 | 程序读取哪个文件 |
| --- | --- |
| 不写 `--config` | 仓库中的 `examples/survival/configs/default.json` |
| 写 `--config examples/survival/configs/default.json` | 同一个 `examples/survival/configs/default.json`（在仓库根目录执行命令时） |

本页和快速开始的命令均显式指定仓库已有的 `examples/survival/configs/default.json`。运行参数直接在这个文件里修改。文件中没有填写的字段使用程序默认值，下文会列出主要默认值。若需要使用自己的配置文件，可将 `--config` 后的路径替换为该文件的实际路径。

**同一个设置在多处填写时，最终用哪个值？**

| 设置 | 最终采用哪个值 |
| --- | --- |
| 居民选择、动作次数、输出目录等运行选项 | 命令行里写了就用命令行的值；没有写则用选中 JSON 的值；JSON 也没写则用程序默认值 |
| 模型名称、地址和密钥 | 当前终端设置了对应的 `SURVIVAL_*` 环境变量，就采用环境变量的值；没有设置时读取 JSON 的 `llm` 字段 |
| UE 地址 | 依次查找 `--grpc-endpoint`、`SURVIVAL_GRPC_ENDPOINT`、JSON 的 `grpc_endpoint`，使用第一个已填写的值；都没填时用 `127.0.0.1:5726` |

例如 JSON 写了 `"max_actions": 10`，启动时又写 `--max-actions 20`，最终每名居民使用 20 次额度。如果终端已经设置 `SURVIVAL_MODEL`，只修改 JSON 中的 `llm.model` 不会切换模型，需要修改该环境变量，或从当前终端移除它后再启动。

JSON 内的相对路径从**该 JSON 所在目录**开始计算；命令行中的相对路径从**执行命令时所在目录**开始计算。例如，`default.json` 中的 `"profiles": "profiles.json"` 指向同目录的 `examples/survival/configs/profiles.json`；在仓库根目录使用命令行时，要写 `--profiles examples/survival/configs/profiles.json` 才是同一个文件。输出目录可直接用 `--output-dir runs/survival` 指定。

配置在启动时读取，修改后需重新启动 Python。程序不会自动读取 `.env` 文件；使用环境变量时，应在运行命令的同一个终端中设置。

以下命令可查看命令行参数，不会连接 UE 或模型：

```powershell
uv run --group survival python examples/survival/scripts/run_survival.py --help
```

### 从 IDE 启动

打开 `examples/survival/scripts/run_survival.py`，选择项目的 Python 环境，并将工作目录设为仓库根目录。先完成环境配置和 Python Protobuf 绑定生成，通过 JSON 或 IDE 的环境变量设置模型，并保持 UE 处于 Play。
无需填写脚本参数：启动器默认读取内置的 `default.json`，选择角色配置中的前三个居民；不足三个时选择全部居民。可选命令行参数遵循上面的配置规则。脚本也支持其他工作目录：默认资源路径相对于源码位置解析，默认输出目录则相对于当前工作目录。

### 连接 UE 与模型

UE 地址用于连接正在运行的仿真场景；模型地址用于请求居民决策和对话。两者连接不同的服务，需要分别填写。

| JSON 配置项 | 也可以在哪里设置 | 填写什么 |
| --- | --- | --- |
| `grpc_endpoint` | `--grpc-endpoint` 或 `SURVIVAL_GRPC_ENDPOINT` | UE 的 `主机:端口`，默认 `127.0.0.1:5726`；不加 `http://` |
| `llm.model` | `SURVIVAL_MODEL` | 模型服务实际提供的模型名称 |
| `llm.base_url` | `SURVIVAL_BASE_URL` | 模型服务的 HTTP(S) 基础地址，例如 `http://127.0.0.1:8001/v1`；客户端会在后面追加 `/chat/completions` |
| `llm.api_key` | `SURVIVAL_API_KEY` | 模型服务要求的认证密钥；无需认证时可为空。共享配置时使用环境变量提供密钥 |
| `llm.temperature` | 仅 JSON | 模型生成温度，控制输出的随机性；一般保持模型服务适用的设置 |
| `llm.max_tokens` | 仅 JSON | 每次模型请求允许生成的最多 token 数，必须为正整数；不限制整次仿真的总用量 |
| `llm.timeout` | 仅 JSON | 一次模型请求的超时时间，单位为实际秒，必须为正数；例如 `60.0` 表示 60 秒 |

`llm.model` 等写法表示 JSON 的 `llm` 对象里的字段，例如 `"llm": {"model": "your-served-model-name"}`。完整配置见下方示例。

### 选择居民与地图文件

先确定从哪个角色文件读取居民，再通过 ID 选择本次要运行的居民。使用内置居民和城镇时，只需设置 `agent_ids`；角色文件和地图目录可以保持默认。

| JSON 配置项 | 命令行写法 | 用途和默认行为 |
| --- | --- | --- |
| `agent_ids` | `--agent-ids 1 3` | 选择角色文件中 `agent_id` 为 1 和 3 的两名居民。JSON 写作 `"agent_ids": ["1", "3"]`；未设置时按角色文件顺序选择前三名，不足三名时选择全部 |
| `profiles` | `--profiles 路径` | 居民角色 JSON **文件**，默认 `examples/survival/configs/profiles.json`。其中每条记录定义一名居民的 ID、名称、住所、岗位、初始状态等 |
| `maps_dir` | `--maps-dir 路径` | Python 地图资源**目录**，默认 `examples/survival/assets/maps`。目录中包含区域说明 `areas.json` 和导航采样图 `sampling.png`；提供 `1F.png` 时使用它作为采样图 |

`agent_ids` 必须非空、不能重复，并且每个 ID 都要出现在所选 `profiles` 文件中。它选择的是居民记录，不会自动创建新的角色配置。本次选中的居民会互相加入联系人列表；只启动一名居民时，没有其他 NPC 可供聊天，仍可与 VR 用户交互。

`maps_dir` 指向 Python 读取的地图文件目录，不是 Unreal 的 `.umap` 关卡。选择它不会切换 UE 场景；请先在 UE 中打开相应关卡，并确保地图中的区域 ID、住所和导航位置与场景一致。自定义路径也遵循上面的相对路径规则。

例如，沿用快速开始配置但只运行居民 1 和 3：

```powershell
uv run --group survival python examples/survival/scripts/run_survival.py --config examples/survival/configs/default.json --agent-ids 1 3
```

更换角色文件时，在运行配置中填写 `profiles` 的路径；修改居民的名称、性格或初始数值时，则编辑这个角色文件中的对应记录，见下文[居民角色配置](#resident-profiles)。

### 控制动作次数与主动聊天

以下字段设置在运行配置 JSON 的顶层，不填写在 `profiles.json` 中。同一个设置应用于本次启动的所有居民，但每个居民分别计数、分别计时。这里的秒均为实际经过的秒数，不随 UE 仿真时间加速。

| 配置项 | 对应命令行参数 | 说明与默认值 |
| --- | --- | --- |
| `max_actions` | `--max-actions` | 每个居民本次运行最多尝试下发多少次移动、工作、消费、休息动作；非负整数，默认 `0` 表示不限次数 |
| `proactive_interval` | `--proactive-interval` | 每次检查是否主动联系朋友后，等待多少实际秒再检查；默认 `30`，设为 `0` 关闭主动发起，不能为负 |
| `peer_cooldown` | `--peer-cooldown` | 自己成功主动联系某位朋友后，再次主动联系此人前至少等待多少实际秒；默认 `180`，设为 `0` 取消此冷却，不能为负 |

`max_actions` 用于短时测试或固定动作次数的实验。例如 `--agent-ids 1 2 3 --max-actions 20` 表示三名居民各有 20 次下发额度。下发失败也占一次；模型返回无效决策、动作被 VR 交互取消而未下发时不计数。聊天消息不计入，也不限制模型总调用次数。成功下发的最后一个动作仍会等待完成；某位居民用完额度后停止自主动作循环，但仍可参与聊天，直到其他居民的动作循环也结束，随后整个运行程序退出。本次启动重新计数。

`proactive_interval` 控制多久考虑一次主动社交，不保证每次都发消息。有可联系的朋友、没有待处理回复且未处于 VR 对话等条件满足时，检查可能调用模型，再由模型决定是否发送。首次检查会在居民之间错开；之后的实际检查间隔还包含模型请求等耗时。设为 `0` 后，居民仍会处理收到的 NPC 消息和 VR 交互。

`peer_cooldown` 只限制自己主动发起联系，不限制回复，也不限制对方主动联系自己。例如 A 在 12:00 成功主动联系 B，默认至少到 12:03，A 才能再次主动联系 B；不是从聊天结束时开始计时。到期后还要等下一次主动检查，并由模型决定是否联系，因此不保证恰好 180 秒后发送。

主动检查间隔与联系人冷却共同控制主动联系的频率。程序另有固定的单会话回复上限，防止双方一直互相追问；它不限制跨会话的总消息量，也不影响 VR 对话。正常收尾仍通过是否需要回复来判断。

### 调整历史记录与状态检查

以下参数只在运行配置 JSON 顶层设置，没有对应命令行选项，也不列入默认配置模板。一般保持默认即可。

| 配置项 | 默认值与取值 | 作用和例子 |
| --- | --- | --- |
| `memory_limit` | `12`，正整数 | 每个居民提供给模型的最近动作记录条数。成功下发和动作完成各占一条，一次完整动作通常占两条，因此 12 条不等于 12 次动作 |
| `dialog_memory_limit` | `40`，正整数 | 每个居民提供给模型的最近对话收发记录条数。NPC 聊天与 VR 对话共享此历史，接收和发送分别计数；40 条不等于 40 段会话 |
| `poll_interval` | `0.2` 实际秒，必须为有限正数 | 每轮查询 UE 状态后等待的时间。检查到达、移动卡住或超时、动作完成、死亡及 VR 交互；设为 `1.0` 会减少查询，但发现变化更慢 |

历史记录超过上限时移除最旧记录，以控制模型上下文长度和请求开销；完整 JSONL 日志不因此删除。这些历史仅在本次 Python 运行中保留，不通过 `--resume` 恢复。当前 VR 会话还会单独保留用于会话结束处理的记录，不能用 `dialog_memory_limit` 限制整段 VR 对话长度。

轮询每名居民独立进行，但访问 UE 时共享锁。实际两轮检查之间还包含查询耗时及等待锁的时间，因此 `0.2` 不是严格每秒查询五次。轮询本身不调用模型、不决定新的自主动作，也不控制 UE 的仿真速度。缩短间隔可以更快发现变化，同时增加查询开销。

例如，下面的片段把模型可见历史改为 20 条动作记录、60 条对话记录，并将轮询等待设为 0.5 秒：

```json
{
  "memory_limit": 20,
  "dialog_memory_limit": 60,
  "poll_interval": 0.5
}
```

### 对话语言

内置提示词、模型指令、备用回复、居民角色配置和区域描述使用英文。NPC 本地消息路由识别英文问题、请求、确认和问候，无需额外请求模型。UE 返回内容可能包含本地化文本，快照适配器会统一英文字段名和本地化标签。近期 NPC 与 VR 对话会纳入后续生存决策。

### 配置示例与启动命令

打开仓库已有的 `examples/survival/configs/default.json`，将 `llm` 中的模型名称和地址改为实际值。下面仅展示需要填写的模型连接字段，文件中的其他运行设置保持不变。认证密钥使用环境变量 `SURVIVAL_API_KEY` 提供。

```json
{
  "llm": {
    "model": "your-served-model-name",
    "base_url": "http://127.0.0.1:8001/v1"
  }
}
```

```powershell
uv run --group survival python examples/survival/scripts/run_survival.py --config examples/survival/configs/default.json --agent-ids 1 --output-dir runs/survival
```

此例使用 `default.json` 中指定的角色文件和地图目录，只运行居民 1，输出到自动创建的 `runs/survival/`。动作次数和主动聊天间隔等按该配置文件设置。当前终端已设置的模型环境变量会覆盖文件中的模型名称和地址。

### 保存日志与继续运行 {#resume-a-resident-run}

| 配置项 | 对应命令行参数 | 说明 |
| --- | --- | --- |
| `output_dir` | `--output-dir` | 统一保存日志与状态的目录，默认 `./runs/survival` |
| `resume` | `--resume` / `--no-resume` | 是否恢复保存的居民状态、时间和未完成的工作／休息，默认 `false` |
| `no_start_sim_time` | `--no-start-sim-time` | 高级时钟选项，默认 `false`；设为 `true` 时把时钟管理交给外部程序，详见下文 |

`--resume` 与 `--no-resume` 分别开启和关闭状态恢复。`--no-start-sim-time` 将 `no_start_sim_time` 设为 `true`；若要关闭该选项，需在 JSON 中设为 `false` 并省略此开关。

日志写入 `<output_dir>/<UTC 时间戳>/agent_<id>.jsonl`，状态保存到 `<output_dir>/runtime_state.json`。每次启动创建新的日志子目录；恢复状态时复用同一个 `output_dir` 即可。

| 运行方式 | 设置与效果 |
| --- | --- |
| 全新运行 | 默认 `resume: false`，或传入 `--no-resume`。从角色配置中的初始数值和住所采样点启动；重新进入 UE Play 并选择新输出目录，可从头运行并保留旧记录。 |
| 恢复运行 | 设置 `resume: true`，或传入 `--resume`，并复用原 `output_dir`。恢复保存的时间、居民数值和所在区域；位置会在保存区域内重新采样。 |

```powershell
uv run --group survival python examples/survival/scripts/run_survival.py --config examples/survival/configs/default.json --agent-ids 1 --output-dir runs/survival --resume
```

默认由本程序管理时钟：启动时先暂停，再恢复保存的时间（若有），恢复居民及未完成的工作／休息，最后解除暂停。工作与休息按剩余时长重新申请；消费、中断的移动及对话重新规划。正常退出时暂停时钟并保存居民状态。

只有在 UE 或其他程序负责时钟时才使用 `--no-start-sim-time`。此时跳过启动时的时钟暂停、时间恢复、未完成动作恢复及解除暂停，也跳过退出时的时钟暂停；仍会读取居民快照（启用 `resume` 时）、保存居民状态，动作改为重新规划。该开关不会主动暂停或启动时钟。

运行状态文件不包含完整场所经济状态；城镇状态采集与恢复接口见[仿真状态 API](../../api/survival_time.md)。从头运行时选择新的 `output_dir`，避免覆盖旧状态。

## 居民角色配置 {#resident-profiles}

`examples/survival/configs/profiles.json` 是居民角色的配置列表。使用 `agent_ids` 或 `--agent-ids` 选择要启动的居民。

| 字段 | 含义与填写方式 |
| --- | --- |
| `agent_id`、`name` | 唯一非负整数 ID 与显示名称；启动参数按 ID 选择居民。 |
| `agent_type`、`skin` | 居民类型与外观编号；默认类型 `0` 为 Worker，外观应使用场景支持的编号。 |
| `home_id`、`room_id` | 住所区域 ID 和可选房间号，对应 `areas.json` 的区域与 `rooms`。 |
| `work_place`、`role` | 工作区域 ID 与岗位枚举名称；岗位应在该场所的 `roles` 中配置。 |
| `init_energy_value`、`init_mood_value`、`init_health_value`、`init_wealth_value` | 全新运行时的能量、心情、健康和财富，默认均为 `100`。 |
| `education_level`、`skill` | 教育等级与技能类别，对应岗位的 `Edu`、`Skill` 要求。 |
| `physical`、`cognitive`、`social`、`empathy`、`professional`、`creativity` | 体能、认知、社交、共情、专业与创造能力等级，对应岗位的六项能力要求。 |
| `motivation_profile` | 动机对象，各值为 0–1：`work_life_balance`（工作生活平衡）、`curiosity`（好奇心）、`social_tendency`（社交倾向）、`prestige_motivation`（声望动机）、`self_actualization`（自我实现）、`social_contribution`（社会贡献）。 |
| `goal_force_factor`、`other_force_factor` | 移动控制权重，默认均为 `1.0`；一般保持默认即可。 |

最简单的修改方式是复制一条已有角色配置，保留其住所、岗位和资格字段，再调整名称与初始数值。例如，下面列出一条角色配置中可修改的部分，不是完整角色配置：

```json
{
  "agent_id": 1,
  "name": "Alice",
  "home_id": "Hospital",
  "work_place": "Convenient Store",
  "role": "StoreCashier",
  "init_energy_value": 35.0,
  "init_wealth_value": 60.0
}
```

使用 `--no-resume` 时按角色配置中的初始数值启动；使用 `--resume` 且有保存状态时，已保存的居民状态数值优先。修改角色配置后需重启 Python。

## 场所与地图配置

### 配置文件与对应关系

Python 读取 `assets/maps/areas.json` 和 `sampling.png`，用于描述区域和采样导航目标。确保区域 ID、导航采样位置与关卡及场所服务区一致。

| 输入 | 职责 |
| --- | --- |
| 角色配置中的 `home_id`、`work_place`、`role` | 住所、指定工作场所与岗位 |
| Python 使用的地图资源 | 区域描述与米单位的导航采样 |
| UE 场所配置 | 容量、工资、营业时间与场所行为 |
| UE 场景 | 居民、场所、时间管理器，服务区域、导航与视觉资源 |

SDK 坐标为厘米，地图坐标为米，应用在调用 RPC 前进行转换。动作持续时间为仿真小时；轮询、模型超时和消息冷却按实际秒数计算。

### 场所初始化配置 {#venue-initialization}

启用 `ATongSimVenueManager` 及启动时自动发现后，管理器在 BeginPlay 发现并注册关卡中的场所，再读取相对于 Unreal 工程目录的 `../examples/survival/configs/area_label.json`。保留 `unreal/` 与 `examples/` 的相对位置，确保 Unreal 能找到文件。

文件顶层是“场所名称或 ID → 场所配置”的 JSON 对象，例如 `"Activity Center": {...}`。管理器先用场所 Actor 的 `VenueId` 匹配**顶层键**，找不到时再用 `VenueName` 匹配。条目内的 `id`、`name` 不参与这一步匹配，也不会重命名 UE 中的场所。

#### UE 启动时读取的字段

| 字段 | 类型与示例 | 含义及生效方式 |
| --- | --- | --- |
| `MaxEmployeeCount` | 整数，如 `4` | 场所总用工容量，不是当前已雇人数。当前 UE 实现将值限制在 0–10；岗位仍有各自的名额限制。 |
| `Wage` | 数值，如 `31` | 场所基础时薪，按仿真小时计算。仅对未配置市场配置的场所应用；有市场配置时使用对应的市场工资配置，实际收入还受岗位与能力等结算规则影响。 |
| `opening_hour` | 字符串，如 `"08:00-21:00"` | 仿真时间下的营业时段，写入场所服务区的开放时间；`"00:00-24:00"` 表示全天开放。请使用完整的 `HH:MM-HH:MM` 格式。 |
| `roles` | 对象，如 `{"EventStaff": {...}}` | 岗位 ID 到招聘要求的映射。提供该字段会替换场所蓝图中的整个岗位列表；`{}` 表示清空岗位。 |

`roles` 下的键必须使用 UE 已定义的岗位枚举名称，例如 `EventStaff`、`Barista`、`RestaurantCook`。仅在 JSON 中添加新名称不会创建新岗位类型。每个岗位的字段如下：

| 岗位字段 | 含义 | 示例 |
| --- | --- | --- |
| `Edu` | 最低教育等级，使用居民角色配置对应的等级数值 | `1` |
| `Physical` | 最低体能等级 | `3` |
| `Cognitive` | 最低认知能力等级 | `3` |
| `Social` | 最低社交能力等级 | `4` |
| `Empathy` | 最低共情能力等级 | `4` |
| `Professional` | 最低专业能力等级 | `3` |
| `Creativity` | 最低创造能力等级 | `3` |
| `Skill` | 所需技能类别，使用 UE 技能枚举名称，如 `Service`、`Cook`、`HealthCare` | `"Service"` |
| `MaxEmployeeCount` | 该岗位的招聘名额，对应 `RecruitmentCount`；与场所总用工容量分别配置 | `4` |

例如，当前活动中心的配置包含以下内容。这里省略了地图和动作描述字段，便于查看直接作用于 UE 的部分：

```json
{
  "Activity Center": {
    "MaxEmployeeCount": 4,
    "Wage": 31,
    "opening_hour": "08:00-21:00",
    "roles": {
      "EventStaff": {
        "Edu": 1,
        "Physical": 3,
        "Cognitive": 3,
        "Social": 4,
        "Empathy": 4,
        "Professional": 3,
        "Creativity": 3,
        "Skill": "Service",
        "MaxEmployeeCount": 4
      }
    }
  }
}
```

这表示活动中心在每天仿真时间 08:00–21:00 开放，总用工容量为 4，活动工作人员岗位的招聘名额为 4。符合资格只是工作条件之一，还需要场所支持工作、存在可用工作交互点，并通过运行时校验。工作交互点在 UE 场所 Actor 的 `WorkInteractionObjects` 中配置，其 Actor Tag 应与岗位 ID 对应。

#### 地图标注与动作说明字段

同一文件还保存了地图和动作的静态描述。**当前 UE 场所初始化函数不读取下列字段。** Python 运行程序加载的是 `examples/survival/assets/maps/areas.json`，不是直接加载 `area_label.json`；涉及 Python 地图的数据也需要同步到实际使用的 `areas.json`。

| 字段 | 格式与用途 | 当前使用边界 |
| --- | --- | --- |
| `id`、`name` | 区域标识与名称，如 `"Activity Center"` | 用于区域语义描述；UE 场所匹配使用顶层键，Python 导航查找使用 `areas.json` 的顶层区域 ID。 |
| `sign` | 地图上的字母标记，如 `"A"` | 用于对应地图图例，不决定服务区或岗位。 |
| `scene_vertex` | 米单位的 XY 矩形范围，如 `[[-84.6, 46.9], [-48.0, 81.55]]`；也支持多个矩形 | Python 使用 `areas.json` 中的此字段判断位置属于哪个区域，不会据此创建 UE 碰撞区或导航网格。 |
| `pixel_vertex` | 地图图像中的矩形范围，单位为像素 | 地图标注数据；当前 Python 目标采样通过颜色匹配，不直接按此范围采样。 |
| `color` | RGB 三元组，如 `[137, 68, 171]` | Python 用 `areas.json` 中的颜色匹配采样图像素，取得该区域的可采样位置；颜色必须与实际采样图一致。 |
| `gray` | 灰度标记值，如 `100` | 地图标注数据；当前 Python 采样器使用 RGB 颜色，不使用该值。 |
| `Floor` | 楼层高度列表，单位为米，如 `[0.8]` | Python 无指定房间时，取 `areas.json` 中列表的第一项再加 `0.44` 米作为采样高度；不会自动选择其他楼层。 |
| `rooms` | 房间号到 `[像素 x, 像素 y, 米单位 z]` 的映射 | 指定房间采样时使用 `areas.json` 中的固定位置；XY 按地图标定转换为米，Z 直接使用配置值。 |
| `action` | 动作名称列表，如 `["work", "consume", "rest"]` | 描述场所支持的活动；修改此列表不会启用或禁用 UE 中的实际服务。 |
| `action_effect` | 按动作组织的数值变化，见下文 | 静态效果描述，不会由场所初始化函数写入 UE 的恢复、消耗或交易参数。 |
| `action_effect_str` | 对动作可用性和效果的文字说明 | 静态说明文字，不是结算依据；应用收到可解析的实时场所说明后会更新其内存中的描述。 |

`action_effect` 中，`energy`、`mood`、`wealth` 和可选的 `health` 分别表示能量、心情、财富和健康变化。正值表示增加，负值表示减少。静态标注中，`work`、`rest` 的变化按仿真小时描述，`consume` 按每单位消费描述。例如，活动中心的 `consume` 标注为能量 `+6`、心情 `+35`、财富 `-32`，表示每单位消费的预设收益与支出。实际价格、可用库存、动作效果和结算结果以当前 UE 场所及经济系统为准，单改这些标注不会改变运行时数值。

修改营业时间、用工容量或岗位要求后，需要重新开始 Play，管理器才会再次读取文件；修改 Python 地图后需要重新启动 Python 运行程序。若要改变消费服务、价格、恢复效果或工作位置，还需修改对应的 UE 场所、市场配置或交互点配置，并保持地图描述一致。读取或解析 `area_label.json` 失败时，可在 Unreal 的 Output Log 中查找 `[AreaLabel]`。

### 场所动作与结算 {#venue-actions-and-settlement}

场所收到动作请求时，会检查居民状态和当前场所条件。请求成功后动作开始，由仿真时钟推进，经济系统按规则结算效果。

| 动作 | 条件与效果 |
| --- | --- |
| 工作（Work） | 空闲的 Worker 需要匹配的岗位和资质，完整班次须在营业时间内，还需要空缺、正的有效场所余额和带对应岗位 Actor Tag 的可用工作对象。场所占用工作对象并计入员工，工作结束时结算工资及累计的能量、心情变化。 |
| 消费（Consume） | 符合条件且空闲的顾客需要位于营业中的服务区内，并满足资金、库存和单次数量限制。接受请求时按单价乘数量扣费并预留库存。600 仿真秒后需求可进入经济结算，动作可能在收益到账前回到 Idle。 |
| 休息（Rest） | 空闲居民需要在营业时段内休息，场所须有可用休息对象，居民财富须足以支付预估费用和自然财富衰减。休息期间自然衰减继续，动作结束时结算累计场所效果和费用，能量与心情仍可能低于起始值。 |
| 等待（Wait） | 场所 API 将有效居民设为 Idle，在服务区外也可调用。当前持续时间参数未使用。 |

Rest 与 Idle 使用相同的基础衰减率，净效果由居民衰减与场所配置共同决定。例如，休息一小时损失 2 点能量，结束时场所效果增加 1 点，最终比开始时少 1 点。

Work 和 Rest 会占用配置的交互对象，使其他居民暂时无法使用。工作对象配置在 `WorkInteractionObjects`，其 Actor Tag 应与岗位 ID 一致。坐点或躺点配置在 `RestInteractionObjects`。同时在场所 Actor 中启用相应动作并配置服务区，消费还需要配置顾客类型、价格和库存。

HRI 城镇从 07:00 开始，默认 `TimeScale=1` 且时间运行。半小时工作约需 30 分钟实际时间，设为 `TimeScale=60` 后约需 30 秒。自定义场景需要放置 `TongSimTimeManager` 并检查 `bTimePaused`。原生时钟默认暂停，可调用 `ResumeTime` 启动。

### 工资 {#venue-wages}

工作消耗的能量和心情按场所配置，时薪还取决于岗位和居民的专业能力。没有市场配置时，`ProfessionalWageBonusPerLevel` 默认为 0.1，计算如下。

```text
超出等级 = max(0, 专业能力 - 岗位要求的专业能力)
时薪 = 基础工资 × (1 + 超出等级 × ProfessionalWageBonusPerLevel)
```

配置市场模型的场所可以按岗位工资调整基础工资，专业能力加成上限为 30%。SDK 动作接口见[居民动作](../../api/survival_residents.md)，场所观测与运营决策见[功能场所与经济](../../api/survival_venues.md)。

## 观察面板资源

观察功能加载 `/Game/UI/WBP_NPC`。请随场景保留其工程资源依赖：`UI/WBP_RadarChart`、`UI/NPCStatBlock`、`UI/radar` 和 `Prefab/plant/Texture/3d66model2019-A026-195-365133_2_2_Tex_Norm`。工程已为该组件启用 UE 的 `ModelViewViewModel` 插件；添加 UI 资源或启用插件后，请重启 UE。

## 常见问题

| 现象 | 处理方向 |
| --- | --- |
| 居民、住所或工作地点不存在 | 检查居民选择与地图区域 ID |
| 移动失败或一直不完成 | 检查 NavMesh、目标点、时钟推进与 `poll_error` |
| 工作或消费被拒绝 | 检查当前服务区、营业时间、岗位、资金及场所服务 |
| 重复出现 `invalid_survival_response` | 保留精确的动作名称和 JSON 结构，检查模型配置 |
| 模型 HTTP 错误 | 检查基础地址及所需的 `/v1`、模型名称、认证 |
| 面板缺失 | 检查配套 Content 资源、`ModelViewViewModel` 插件、协议和 UI 构建版本；补齐资源或启用插件后重启 UE |
| 状态未按预期重置 | 使用新的 `output_dir`，同时重置 UE 世界 |
| 时钟意外恢复运行 | 默认启动会解除暂停，启用状态恢复时还会恢复保存的时间；自行管理时使用 `--no-start-sim-time` |

运行流程见[架构说明](../../overview/architecture/human_interaction.md)，可选的提示词修改见[运行基线策略](baseline.md#edit-decision-prompt)，场所运营接口见[场所 API](../../api/survival_venues.md)。
