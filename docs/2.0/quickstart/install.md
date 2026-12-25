# Installation

Get the TongSIM source and Unreal assets that match the release you plan to run. Install Git for the checkout and Python `>=3.12,<3.14` for the asset downloader.

## :material-download: Get the repository

```powershell
git clone https://github.com/bigai-ai/tongsim
cd tongsim
```

## :material-package-down: Download Unreal Engine assets (`unreal/Content`)

`unreal/Content` is intentionally not stored in Git.

!!! info "Assets — Coming soon"
    TongSIM 2.0 maps and related assets are being optimized and will be released on Hugging Face. Download instructions will be added here when the assets are available. To run the `resident_agent_survival` example, download these assets once available and place them in `unreal/Content/`.

Hugging Face: [Unreal Content dataset](https://huggingface.co/datasets/bigai/tongsim-unreal-content). Wait for the TongSIM 2.0 asset update and download instructions before using the commands below:

```powershell
python -m pip install -U huggingface_hub
python scripts/fetch_unreal_content.py
```

## Town assets

After the updated assets are released, install the complete town Content bundle that matches this version under `unreal/Content/`. Check the map and observation widgets from the repository root.

```powershell
Test-Path unreal/Content/Maps/TongSIM_HRI.umap
Test-Path unreal/Content/UI/WBP_NPC.uasset
Test-Path unreal/Content/UI/WBP_RadarChart.uasset
```

All three results must be `True`. Copy the complete supplied Content, including its dependencies, rather than individual map/widget files. The correct layout is `unreal/Content/Maps/...`, not `unreal/Content/Content/Maps/...`.

Continue with [Environment Setup](environment.md) to install gRPC dependencies, build the Unreal project, and configure the Python SDK.
