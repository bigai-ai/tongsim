# :material-virtual-reality: VR Avatar开发

`BP_VRCharacter` 是具身社会仿真中的 VR 角色蓝图。它继承自 `ATongSimVRCharacterAgent`，将头显和手柄的追踪数据、Enhanced Input 输入事件与居民交互接口连接起来。设备连接、启动命令和操作示例见 [VR接入](../examples/resident_agent_survival/vr.md)。

---

## :material-puzzle-outline: 运行架构

![BP_VRCharacter 将追踪和 Enhanced Input 路由到动画、移动、抓取、语音识别和场所动作。](../assets/vr/interactions-en.svg)

| 组件 | 职责 | 相关配置与代码 |
| --- | --- | --- |
| `BP_CoreHriGM` | 选择 Pawn 类并生成用户控制的 VR 角色 | 游戏模式的 `Default Pawn Class` 和 `TongSimHRIPlayers.cpp` |
| `ATongSimVRPlayerController` | 注册和恢复本地输入映射 | `DefaultMappingContexts` 和 `IMC_VRInputContext` |
| `BP_VRCharacter` | 采集位姿、处理输入动作、控制场景中的交互面板 | 追踪函数、手部检测和输入事件 |
| `ABP_VRCharacter` | 将追踪目标转换为骨骼姿态 | `CR_VRCharacter`、`CR_ElbowsTwist` 和 `BS_Move` |
| `ATongSimVRCharacterAgent` | 同步居民档案，提供场所交互接口 | C++ 请求函数和蓝图委托 |
| `UVoskComponent` | 发送麦克风音频并接收转写结果 | `VoskComponent.cpp` 和蓝图委托 |

单机模式下，本地游戏模式根据 `Default Pawn Class` 生成角色。联机模式下，服务器在 VR 用户登录时直接加载 `BP_VRCharacter` 并生成角色。若要在联机时使用自定义角色，请修改 `TongSimHRIPlayers.cpp` 中的类路径，并将对应蓝图打包到服务端。

---

## :material-gamepad-variant: Enhanced Input 输入映射 {#input-and-tracking}

`ATongSimVRPlayerController` 以优先级 **0** 注册 `/Game/VR_Control/Input/IMC_VRInputContext`。该资源将设备按键映射到输入动作，`BP_VRCharacter` 统一处理动作事件。

| 输入动作 | 蓝图处理逻辑 |
| --- | --- |
| `IA_LeftThumbAxis`, `IA_RightThumbAxis` | 根据场所面板的显示状态，将轴值传给移动逻辑或列表控件。 |
| `IA_Run`, `IA_Jump` | 更新移动速度或调用角色跳跃逻辑。 |
| `IA_LeftGrab`, `IA_RightGrab` | 根据手部目标调用 `GripObjectServer` 或 `DropObjectServer`。 |
| `IA_LeftTrigger`, `IA_RightTrigger` | 分发控件指针事件，或将对话事件交给目标 NPC 和语音组件。 |
| `IA_X`, `IA_Y`, `IA_A` | 默认仅绑定 Oculus Touch 按键，适配其他手柄时需补充对应映射。 |

### 为新手柄添加映射

1. 在内容浏览器中打开 **VR_Control → Input → IMC_VRInputContext**，展开 **Mappings**，找到 `IA_X`。
2. 在该动作下添加一条按键映射，选择新手柄上尚未使用的 **Click** 按键。保留原有的 `OculusTouch_Left_X_Click` 映射。
3. 保存映射，在 `BP_VRCharacter` 的 `IA_X` 事件上设置断点，确认两种设备配置都能触发同一个事件。

新增动作时，创建 **Input Action**，按钮选 **Digital (bool)**，二维摇杆选 **Axis2D**。在映射上下文中绑定按键，再到 `BP_VRCharacter` 处理对应事件。

!!! note ":material-refresh: 保留额外的映射上下文"
    进入游戏、客户端重启或无缝切换关卡时，`ReapplyVRInputMappings_Robust` 会清空并重建映射。需要持续生效的上下文应加入控制器的 `DefaultMappingContexts`。

---

## :material-human: 追踪、动画与抓取 {#animation-and-gripping}

### 姿态同步与上半身 IK

1. `GatherRelativeTrackingData` 每帧采集相机、左手运动控制器和右手运动控制器的相对变换，并发送到服务器。
2. 远端 Pawn 通过 `OnRep_RelativeVRTransforms` 接收更新。本地和远端都调用 `SolvePoseFromRelativeTransforms` 对齐角色。
3. `ABP_VRCharacter` 将目标位姿传给 `CR_VRCharacter` 解算上半身 IK，移动时混合 `BS_Move` 动画。更换网格体时，检查骨骼轴向和 `MidCameraSocket`。

### 可抓取物体

可抓取物体继承 `BP_VRMesh`，网格体设为 **Movable**，并启用查询碰撞和抓取。`GetNearestGripObject` 在手部周围 10 厘米内检测目标，首个命中组件或其所属 Actor 需实现 `VRGripInterface`。

---

## :material-message-text-outline: NPC 对话 {#npc-dialogue}

`BP_VRCharacter` 通过 `UVoskComponent` 采集麦克风音频，经 WebSocket 发送给本地 Vosk 服务进行语音识别。

![NPC 对话时序图，展示 Vosk 如何将转写结果返回给 BP_VRCharacter。](../assets/vr/dialogue-en.svg)

1. **建立连接**。调用 `Initialize` 后，等待 `OnConnectedToServer` 触发再开始采集。
2. **采集语音**。调用 `BeginCapture` 以 16 kHz 采样。调用 `FinishCapture` 停止采集后，通过 `RequestFinalResult` 请求最终转写结果。
3. **接收文本**。蓝图通过 `OnFinalResultReceived` 接收最终文本，结果为空时使用 `DefaultSendText`。如需实时显示中间结果，可绑定 `OnPartialResultReceived`。

会话结束时，调用 `Uninitialize` 关闭连接。

---

## :material-briefcase-outline: 场所界面

| 阶段 | 入口 | 处理流程 |
| --- | --- | --- |
| 打开面板 | `RequestVenueSnapshot` | 收到 `OnVenueSnapshotReceived` 后，从 `LastReceivedVenueSnapshot` 读取目标场所信息。 |
| 分发界面事件 | `WBP_Root` 和 `WBP_AreaInteractionMenu` | 将事件分发到 `WBP_SubMenu_Work`、`WBP_SubMenu_Consume` 或 `WBP_SubMenu_Rest`。 |
| 提交请求 | `RequestVenueWork`、`RequestVenueConsume`、`RequestVenueRest` | 单机时直接在本地执行请求。联机时，客户端通过 `ServerRequestVenueInteraction` 发送请求，服务器调用 `ExecuteVenueInteractionAction` 执行请求。 |
| 显示结果 | `OnVenueInteractionResultReceived` | 核对目标场所和动作类型，再从 `LastReceivedVenueInteractionResult` 读取 `bSuccess` 和 `Message`。 |

单机模式可能同步返回请求结果，因此需在提交前绑定结果委托。动作完成时机由对应的结束事件标识，例如 `OnWorkEnd`。

### 修改默认职业 {#occupation}

在 **BP_VRCharacter → Class Defaults → Agent Properties → Profile** 中修改 `Job`，默认值为 `FruitSeller`。按 `examples/survival/configs/area_label.json` 中目标场所的 `roles` 设置 **Education Level** 和 **Ability Profile**。录用条件与结算方式见[场所规则](../examples/resident_agent_survival/configuration.md#venue-actions-and-settlement)。
