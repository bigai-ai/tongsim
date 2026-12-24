# 发布说明

## TongSIM 2.0

TongSIM 2.0 新增具身社会仿真交互。自主社会本体与 VR 参与者可以在同一个 Unreal Engine 城镇中活动。室内导航和协作强化学习教程继续提供。

| 模块 | 更新 |
| --- | --- |
| 自主社会本体 | 语言模型根据观测和近期历史选择动作。可跟踪居民移动、查看状态，并在日志中查看居民之间的对话。[自主社会本体快速开始](quickstart/residents.md) |
| 功能场所 | 可查询场所状态，并提交用工、价格、工资和促销等运营决策。场所服务支持工作、消费与经济结算。[功能场所与经济](api/survival_venues.md) |
| VR 参与 | 通过追踪化身进入城镇，与居民对话、使用场所服务，并进行借款与还款。[VR 教程](tutorial/resident_agents/vr.md) |
| 仿真状态 | 可设置仿真时钟，采集或恢复受支持的城镇状态。本体运行器也会保存用于续跑的本地快照。[仿真状态](api/survival_time.md) · [续跑配置](guides/human_interaction.md#resume-a-resident-run) |

可从[环境配置](quickstart/environment.md)开始准备平台，或按[自主社会本体快速开始](quickstart/residents.md)运行 TongSIM

## 资产发布说明

!!! info "资产更新预告 — Coming soon"
    TongSIM 2.0 地图等相关资产正在优化中，后续将上传更新至 Hugging Face，并在发布后同步下载说明。城镇、居民与 VR 示例需要配套的 Content 资源包，详见[安装](quickstart/install.md)。
