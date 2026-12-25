# 安装

准备 TongSIM 源码及与目标版本配套的 Unreal 资产。获取源码前请安装 Git，并准备 Python `>=3.12,<3.14` 用于资源下载。

## :material-download: 获取代码（Git）

```powershell
git clone https://github.com/bigai-ai/tongsim
cd tongsim
```

## :material-package-down: 下载 Unreal Engine 资源（`unreal/Content`）

`unreal/Content` 不在 Git 仓库中。

!!! info "资产更新预告 — Coming soon"
    TongSIM 2.0 地图及相关资产正在优化中，后续将在 Hugging Face 发布。资源就绪后，将在此补充下载说明。运行 `resident_agent_survival` 示例前，请在资源发布后下载并将其放入 `unreal/Content/`。

Hugging Face：[Unreal Content 数据集](https://huggingface.co/datasets/bigai/tongsim-unreal-content)。请等待 TongSIM 2.0 资产更新及下载说明发布后，再执行以下下载命令：

```powershell
python -m pip install -U huggingface_hub
python scripts/fetch_unreal_content.py
```

## 城镇资源

资产更新发布后，请将与当前版本配套的完整城镇资源包安装到 `unreal/Content/`。在仓库根目录检查地图与观测控件。

```powershell
Test-Path unreal/Content/Maps/TongSIM_HRI.umap
Test-Path unreal/Content/UI/WBP_NPC.uasset
Test-Path unreal/Content/UI/WBP_RadarChart.uasset
```

三个结果都应为 `True`。复制完整配套资源及依赖，不要只复制地图或控件文件。正确目录是 `unreal/Content/Maps/...`，不要多套一层 `Content/Content/`。

下载完成后，按[环境配置](environment.md)安装 gRPC 依赖、构建 Unreal 工程并配置 Python SDK。
