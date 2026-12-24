# VR接入

用户通过 VR 以居民身份参与仿真，与自主居民共享同一个持续演化的环境。无论是本地 VR 预览还是多人联机，用户都可以与其他居民交谈，在场所内工作、消费或休息。

先按[快速开始](../../quickstart/residents.md)第 1 步准备场景资源、Python 环境和模型服务。第 2 步改用本页的 VR 启动方式。

## 连接头显 {#connect-the-headset}

本示例使用 PICO 4 Ultra 和 Windows 电脑。[PICO Connect](https://www.picoxr.com/global/software/pico-link?product=PICO+4+Ultra) 将电脑渲染的画面串流到头显，SteamVR 为 Unreal 提供 OpenXR 运行时。

1. 在电脑和头显上打开 PICO Connect。使用 USB 数据线连接头显，或将两台设备接入同一无线局域网。在头显中选择要连接的电脑。
2. 看到电脑桌面后，启动 SteamVR，确认头显和两只手柄均已被识别，且追踪正常。
3. 打开 **SteamVR → Settings → OpenXR**。如果 **Current OpenXR Runtime** 显示的不是 SteamVR，选择 **Set SteamVR as OpenXR Runtime**。

[![连接 USB 数据线的 PICO 4 Ultra 头显及左右手柄。](../../assets/vr/pico-4-ultra.jpg){ width="440" loading=lazy }](../../assets/vr/pico-4-ultra.jpg)

*图 1. 连接 USB 数据线的 PICO 4 Ultra 头显及左右手柄。*

### Windows 语音配置 {#speech-configuration-on-windows}

项目已启用麦克风采集和语音识别。如需与居民语音对话，启动前请确认连接头显的电脑上有以下文件，路径相对于 `unreal/Content/`。

| 路径 | 用途 |
| --- | --- |
| `VoskModels/vosk-language-server/asr_server.exe` | Windows 语音服务程序，运行时依赖库应与可执行文件放在一起 |
| `VoskModels/vosk-model-cn-0.22/` | 蓝图默认选择的中文识别模型 |

## 启动场景与居民程序 {#start-the-scene-and-residents}

本地运行时，等 SteamVR 就绪后再启动或重启 Unreal Editor。如果使用独立服务器，跳过本地预览，按[联机运行](#run-a-server-and-a-vr-client)中的步骤启动。

1. 打开 `/Game/Maps/TongSIM_HRI`，在 **World Settings → GameMode Override** 中选择 `/Game/VR_Control/BP_CoreHriGM`。
2. 打开该游戏模式的 **Class Defaults**，将 **Default Pawn Class** 设为 `BP_VRCharacter`，编译并保存。
3. 选择 **Play → VR Preview**。转头并抬起双手，确认视角和角色双手跟随你的动作。

保持场景运行，按[快速开始第 3 步](../../quickstart/residents.md#3)配置模型，启动编号为 1、2、3 的居民。等 Python 终端输出 `started` 后，再靠近一名居民。

## 手柄操作 {#controls}

用左摇杆移动，右摇杆转向。按住左摇杆可奔跑，按一下右摇杆可跳跃。将手靠近可抓取的物体，按住握持键抓起物体，松开即可放下。

下文按键采用 Oculus Touch 布局。若按键无响应，请检查 SteamVR 当前的手柄绑定和[输入映射](../../guides/vr.md#input-and-tracking)。

## 与居民对话 {#talk-to-a-resident}

VR 客户端启动 Vosk 后会等待约 10 秒，再尝试连接 `127.0.0.1:8080`。初始化可能需要更久，请等到出现 **STT Ready** 再说话。

1. 用右手柄指向 NPC。目标高亮后，核对其头顶的姓名和职业，按下右手柄的扳机。

    [![右手指针指向 Alice 时，角色呈黄色高亮，头顶显示姓名和职业。](../../assets/vr/resident-highlight.jpg){ width="720" loading=lazy }](../../assets/vr/resident-highlight.jpg)

    *图 2. 右手指针指向 Alice 时，角色呈黄色高亮，头顶显示姓名和职业。*

2. 等待 NPC 接受邀请。如果对方拒绝，对话会自动关闭。
3. 按住左手柄的扳机，看到 **Listening** 后说话，松开扳机发送。

    [![出现 Listening 提示时，麦克风正在采集语音。](../../assets/vr/dialogue-listening.jpg){ width="720" loading=lazy }](../../assets/vr/dialogue-listening.jpg)

    *图 3. 出现 Listening 提示时，麦克风正在采集语音。*

4. 在气泡中查看语音转写结果，等待居民回复。再次按住左扳机可继续交谈，按 **Y** 结束对话。

    [![居民邀请你一起喝咖啡，回复显示在角色头顶。](../../assets/vr/dialogue-reply.jpg){ width="720" loading=lazy }](../../assets/vr/dialogue-reply.jpg)

    *图 4. 居民邀请你一起喝咖啡，回复显示在角色头顶。*

如果向居民借过钱，可以在结束对话后用右手柄指向对方，按 **A** 打开还款键盘。用扳机逐位输入还款金额并确认，然后查看转账结果和余额。确认前再次按 **A** 可取消。

## 场所交互 {#venue-interactions}

1. 进入场所服务区，按左手柄 **X** 查看可用动作。

    [![Office 场所面板显示当前工资、招聘名额和 Work 按钮。](../../assets/vr/office-work.jpg){ width="720" loading=lazy }](../../assets/vr/office-work.jpg)

    *图 5. Office 场所面板显示当前工资、招聘名额和 Work 按钮。*

2. 选择 **Work**、**Consume** 或 **Rest**。用摇杆选择持续时间或数量，再用扳机确认。
3. 查看面板提示。如果请求被拒绝，面板会显示原因。如果请求获批，移动和其他交互将暂停，期间可按 **X** 再次查看结果。动作结束后，面板自动关闭，移动和交互恢复。

各项动作的准入条件、效果和结算规则见[场景与运行配置](../../guides/human_interaction.md#venue-actions-and-settlement)。

体验结束后，先停止 Python 进程，再结束 VR 预览。

## 联机运行 {#run-a-server-and-a-vr-client}

只有客户端需要头显和 SteamVR。在服务器上打开 `/Game/Maps/TongSIM_HRI`，将 **GameMode Override** 设为 `BP_CoreHriGM`，将 **Default Pawn Class** 设为 **None**，编译并保存。

确保两台电脑的 `PATH` 均包含 `UnrealEditor.exe` 所在目录。分别在仓库根目录运行对应命令，先启动服务器。

```powershell
$project = (Resolve-Path .\unreal\TongSim_Lite.uproject).Path
UnrealEditor.exe $project /Game/Maps/TongSIM_HRI -server -port=7777 -log
```

**VR 客户端** — 将 `192.0.2.10:7777` 替换为服务器地址和游戏端口。保留启动参数 `-clientmode=vr` 和连接地址中的 `?clientmode=vr`，服务器从连接地址读取模式。

```powershell
$project = (Resolve-Path .\unreal\TongSim_Lite.uproject).Path
UnrealEditor.exe $project "192.0.2.10:7777?clientmode=vr" -game -vr -clientmode=vr -log
```

在服务器日志中找到本次连接的 `[TongSim][HRI] Login:` 记录，确认模式为 `::VR`。在服务器上按[快速开始第 3 步](../../quickstart/residents.md#3)启动居民程序，然后回到客户端，继续尝试[手柄操作](#controls)。

## 故障排查 {#troubleshooting}

- **头显里只看到桌面**。在 Unreal 的 **Output Log** 中查找 `Initialized OpenXR on SteamVR/OpenXR`。如果没有这条记录，重新[检查运行时](#connect-the-headset)并重启 Unreal。
- **联机后进入观察模式**。确认连接地址包含 `?clientmode=vr`，并检查服务器登录日志中的模式是否为 `::VR`。
- **持续显示 `STT Not Ready`**。检查客户端的 [Vosk 文件](#speech-configuration-on-windows)、麦克风权限和 8080 端口。
- **居民没有回复**。确认居民程序已启动且包含该居民，并检查 Python 终端中是否有模型连接错误。

## 参考硬件与软件

![PICO 4 Ultra 通过 PICO Connect 和 SteamVR/OpenXR 向 Unreal 传递头部及手部输入，渲染画面再串流回头显。](../../assets/vr/pcvr-en.svg)

*图 6. PICO 4 Ultra、SteamVR 与 Unreal 之间的串流和追踪数据传输*

以下是有线串流时使用的设备和软件版本。

| 组件 | 参考配置 |
| --- | --- |
| 头显与输入 | PICO 4 Ultra、左右手柄，PICO OS 5.15.8 |
| 头显硬件 | Snapdragon XR2 Gen 2、12 GB 内存、256 GB 存储、每眼 2160 × 2160 分辨率、90 Hz。[PICO 产品规格](https://www.picoxr.com/global/products/pico4-ultra/specs) |
| 串流 | PC 和头显均使用 PICO Connect 10.6.6，PC 记录到 USB 有线连接 |
| 运行时与引擎 | SteamVR/OpenXR 2.19.6、Unreal Engine 5.6.1、UE OpenXR 插件、D3D12 |
| PC 操作系统与主板 | Windows 11 Pro 26H2 x64（26300.9974）、ASUS ROG STRIX Z790-A GAMING WIFI S |
| CPU 与内存 | Intel Core i9-14900K、64 GB |
| 显卡 | Unreal 使用 NVIDIA GeForce RTX 4090（24 GB），驱动 621.47。Windows 同时识别到 Intel UHD Graphics 770 |
