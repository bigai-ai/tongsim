# 快速开始

## 1. 准备场景资源与模型服务

在 Windows PowerShell 中进入仓库根目录。完成[安装](../../quickstart/install.md)中的城镇资源检查，并按[环境配置](../../quickstart/environment.md)安装 gRPC 依赖、构建 Unreal 工程和配置 Python SDK。准备 OpenAI 兼容模型服务、模型名称、基础地址及所需密钥。

!!! info "资产更新预告 — Coming soon"
    TongSIM 2.0 地图及相关资产正在优化中，后续将在 Hugging Face 发布。资源就绪后，将在此补充下载说明。运行 `resident_agent_survival` 示例前，请在资源发布后下载并将其放入 `unreal/Content/`。启动场景前请先查看[安装](../../quickstart/install.md)中的资产发布状态。

在仓库根目录执行 `uv sync --group survival`，并确认编辑器已启用 **TongSimHRI**、**TongSimGrpc**、**TongSimCore** 和 **Model View ViewModel**。

## 2. 启动仿真场景 {#2-start-the-town}

1. 在 Unreal Editor 的 **内容浏览器（Content Browser）** 中打开 `/All/Game/Maps/TongSIM_HRI`。该地图的 Unreal 资源路径为 `/Game/Maps/TongSIM_HRI`。
2. 在 **World Settings → GameMode Override** 中选择 `/Game/VR_Control` 下的 `BP_CoreHriGM`。
3. 在该 GameMode 蓝图的 **Class Defaults** 中，将 **Default Pawn Class** 设为 **None**，使用桌面观察模式。编译并保存蓝图。
4. 在工具栏的 **Play** 菜单中选择 **Selected Viewport**，然后点击绿色三角形 **Play** 或按 **Alt+P**，在当前关卡编辑器视口中启动 Play In Editor（PIE）。运行 Python 示例时保持 PIE 会话运行。若 Windows 弹出防火墙提示，请允许 Unreal Editor 访问网络。

使用 VR Preview 或多人连接时，参见 [VR 启动说明](vr.md)。场所和模型设置见[场景与运行配置](configuration.md)。

本机 gRPC 地址为 `127.0.0.1:5726`。

为方便快速看到持续动作的效果，将仿真设为 **60 倍速**，半小时动作约需 30 秒实际时间：

```powershell
uv run --group survival python -c "from tongsim import TongSim, HRIAPI; sim = TongSim(); print(sim.context.sync_run(HRIAPI.set_sim_time_pause(sim.context.conn, pause=False, time_scale=60))); sim.close()"
```

确认响应中有 `'success': True` 和 `'time_scale': 60.0`，然后保持 UE 处于 Play。

## 3. 配置模型并启动自主社会本体

运行配置使用仓库已有的 `examples/survival/configs/default.json`。在同一个 PowerShell 终端设置模型服务的实际名称和地址。需要认证时，将最后一行的空字符串替换为自己的密钥。

```powershell
$env:SURVIVAL_MODEL = 'your-served-model-name'
$env:SURVIVAL_BASE_URL = 'http://127.0.0.1:8001/v1'
$env:SURVIVAL_API_KEY = ''
```

客户端会在基础地址后追加 `/chat/completions`。上述环境变量会覆盖 `default.json` 中对应的模型连接字段；其他运行参数可直接在该文件中修改。

启动居民：

```powershell
uv run --group survival python examples/survival/scripts/run_survival.py --config examples/survival/configs/default.json --agent-ids 1 2 3 --max-actions 0 --output-dir runs/survival
```

`--agent-ids 1 2 3` 选择三个内置自主社会本体；`--max-actions 0` 不限制具身动作下发次数，使用 **Ctrl+C** 停止。`uv run --group survival` 会自动准备仿真所需的 Python 依赖。

## 4. 观察自主社会本体与对话

终端应先出现 `started`，随后出现 `action_dispatch`、`action_completion`。居民根据状态与场所条件选择移动、工作、休息或消费。

先点击游戏视口使其获得键盘焦点，再使用**非 VR 观察模式**的按键：

| 按键 | 功能 |
| --- | --- |
| `[` | 跟踪上一个 NPC |
| `]` | 跟踪下一个 NPC |
| `\` | 退出跟踪，恢复原视角 |

跟踪居民后可查看状态；居民之间的对话记录在各自日志的 `dialog` 事件中。默认每 30 秒实际时间检查主动消息，并需等待模型回复。

日志保存在 `runs/survival/`。该目录由程序自动创建。在终端按 **Ctrl+C**，再停止 UE Play。重新从头运行时，重启 Play，并换一个输出目录，例如 `runs/survival_2`。

## 选择全新运行或续跑

在启动命令后添加 `--resume` 可启用续跑，添加 `--no-resume` 可从初始状态开始。也可在 `examples/survival/configs/default.json` 或 `--config` 指定的 JSON 中设置 `resume`，默认 false，命令行优先。

启用 `--resume` 并复用同一个 `--output-dir` 可以续跑；关闭续跑后首次保存会替换旧状态。保留旧实验时请选择新输出目录，全新世界应重启 UE Play。

## 某一步失败时

| 问题 | 处理方法 |
| --- | --- |
| 地图或控件检查为 `False` | 安装匹配的完整 HRI Content，编译不会生成这些资源 |
| 右键没有生成 VS 项目选项 | 通过 **Switch Unreal Engine version** 将工程关联到 UE 5.6，再生成 |
| 编译提示缺少 gRPC 工具或库 | 按[环境配置](../../quickstart/environment.md)安装 gRPC 依赖后重新编译 |
| 无法连接或超时 | 保持 UE 处于 Play，检查地址与防火墙 |
| `llm_error` 或 HTTP 401/404 | 检查密钥、模型名称、基础地址 |
| 持续动作迟迟没有完成 | 确认 60 倍速设置返回成功，且 UE 仍在运行 |
| 快捷键无效 | 点击游戏视口，并使用非 VR Play 会话 |

要研究提示词如何影响居民行为，可以从[运行基线策略](baseline.md)开始。
