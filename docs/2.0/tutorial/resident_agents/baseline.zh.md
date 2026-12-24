# 运行基线策略

先完成[快速开始](../../quickstart/residents.md)，沿用其中的模型环境变量，并保持 UE 场景处于 Play。以下命令均从仓库根目录执行。

## 启动居民 {#prepare-experiment}

使用仓库已有的 `examples/survival/configs/default.json`，先运行一名居民：

```powershell
uv run --group survival python examples/survival/scripts/run_survival.py --config examples/survival/configs/default.json --agent-ids 1 --max-actions 0 --no-resume --output-dir runs/resident_baseline
```

居民会根据当前状态选择移动、工作、消费或休息。在 UE 中使用 `[`、`]` 切换跟踪对象，在日志中查看消息。单居民运行时没有其他居民可供对话；需要观察居民之间的对话时，将参数改为 `--agent-ids 1 2 3`。

## 查看运行结果

终端出现 `started` 表示居民已启动；`action_dispatch` 和 `action_completion` 分别记录动作下发与完成结果。跟踪居民即可观察移动和场所活动，日志保存在 `runs/resident_baseline/`。

在终端按 **Ctrl+C** 停止 Python，再停止 UE Play。重新从头运行时，重新进入 Play，并使用新的输出目录。

## 可选：修改决策提示词 {#edit-decision-prompt}

打开 `examples/survival/agents/prompts/survival.py`，在 `build_survival_prompt` 返回字符串的 `Rules:` 下增加一条规则，保留现有动作名称和输出格式：

```text
- For a recovery purchase, choose quantity=1 first and observe its result before purchasing again.
```

这条规则要求居民先消费一个单位，再决定是否继续。保存文件，重新启动 UE Play 和 Python，将命令中的输出目录改为 `runs/resident_modified`，观察居民的消费选择和执行结果。

提示词只能改变决策偏好，实际服务条件与数值结算由 UE 场景决定。现有提示词中“休息不恢复数值”是策略假设；场所休息的实际效果由 UE 配置与自然衰减共同决定。

居民角色配置、场所及续跑选项见[场景与运行配置](../../guides/human_interaction.md)；动作接口见[自主社会本体 API](../../api/survival_residents.md)。
