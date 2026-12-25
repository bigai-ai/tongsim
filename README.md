# TongSIM 2.0

**An interactive 3D platform for embodied social simulation and human–agent interaction.**

[![Homepage](https://img.shields.io/badge/Home-TongSIM-blue)](https://tongsim-platform.github.io/tongsim/)
[![Assets Coming Soon](https://img.shields.io/badge/Hugging%20Face-Assets%20Coming%20Soon-yellow?logo=huggingface)](https://huggingface.co/datasets/bigai/TongSIM-Asset)
[![Paper](https://img.shields.io/badge/arXiv-2512.20206-red)](https://arxiv.org/abs/2512.20206)
[![Python](https://img.shields.io/badge/Python-%3E%3D3.12%2C%3C3.14-blue)](pyproject.toml)
[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.6-purple)](unreal/TongSim_Lite.uproject)
[![License](https://img.shields.io/badge/License-Apache%202.0-blue)](LICENSE)

[Documentation](docs/2.0/index.md) · [简体中文文档](docs/2.0/index.zh.md) · [Release notes](docs/2.0/overview/release_notes.md) · [Resident Agent Survival quickstart](docs/2.0/examples/resident_agent_survival/quick_start.md) · [VR Integration](docs/2.0/examples/resident_agent_survival/vr.md)

## What's New in 2.0

**TongSIM 2.0** brings autonomous agents and people into a shared, persistent 3D social world. It combines physical interaction, multimodal perception, and evolving social and economic dynamics to support research on long-horizon behavior and human–agent interaction. Researchers can control the simulation through Python, observe residents from the desktop, or participate directly in VR.

![Residents and functional venues in the TongSIM town](docs/2.0/assets/2_0.png)

## Highlights

- **Persistent Embodied Social Environment:** Interactive town with economic rules, time control, and continuous state management.
- **Autonomous Virtual Humans & Human Coexistence:** Virtual residents with distinct personas, observations, and behavior generation coexisting with human VR avatars in a shared space for locomotion, action interaction, dialogue, and transactions.

See the [architecture guide](docs/2.0/overview/architecture/human_interaction.md) for how Unreal, the resident application, and VR clients exchange actions and observations.

## Repository Layout

```text
.
|-- unreal/                 # Unreal project, simulation plugins, and VR integration
|-- src/
|   `-- tongsim/            # Python SDK and simulation interfaces
|-- protobuf/               # gRPC service and message definitions
|-- examples/               # SDK demos and reinforcement learning examples
|   `-- survival/           # Resident simulation runtime, prompts, profiles, and configuration
|-- scripts/                # Asset download and Python binding generation
`-- docs/                   # Versioned documentation
    |-- 1.0/                # Archived documentation
    `-- 2.0/                # Current documentation
```

## Getting Started

Run the commands below in Windows PowerShell from the repository root. For complete setup instructions, see the [Resident Agent Survival quickstart](docs/2.0/examples/resident_agent_survival/quick_start.md).

### 1. Prepare the Environment and Assets

Follow the [environment guide](docs/2.0/quickstart/environment.md) to install Unreal Engine **5.6**, Visual Studio **2022**, Python `>=3.12,<3.14`, uv, and the gRPC dependency bundle. You can prepare the Python environment now:

```powershell
uv sync --group survival
uv run python scripts/generate_pb2.py
```

After the updated assets are released on Hugging Face, follow the [installation guide](docs/2.0/quickstart/install.md#town-assets) to install the matching Content bundle into `unreal/Content/` and verify the town map and observation widgets before continuing.

### 2. Configure the Scene and Model

Open [TongSim_Lite.uproject](unreal/TongSim_Lite.uproject), build the project, and open `/Game/Maps/TongSIM_HRI`. Follow the [Resident Agent Survival quickstart](docs/2.0/examples/resident_agent_survival/quick_start.md) to configure the game mode and model service. Run settings are in [examples/survival/configs/default.json](examples/survival/configs/default.json). Start UE **Play** and keep it running.

### 3. Launch and Observe Residents

In the same terminal used to configure the model, start the three bundled residents:

```powershell
uv run --group survival python examples/survival/scripts/run_survival.py --config examples/survival/configs/default.json --agent-ids 1 2 3 --max-actions 0 --output-dir runs/survival
```

This command reads the bundled `default.json`, selects residents 1, 2, and 3 from the profile file, and saves logs and state under `runs/survival/`. `--max-actions 0` leaves action attempts unlimited. Edit `examples/survival/configs/default.json` to change settings; explicit command-line options override its run settings, while `SURVIVAL_MODEL`, `SURVIVAL_BASE_URL`, and `SURVIVAL_API_KEY` override its model connection fields. See the [configuration guide](docs/2.0/examples/resident_agent_survival/configuration.md) for resident selection, paths, and optional settings.

The terminal should show `started`, followed by `action_dispatch` and `action_completion`. Click the UE viewport and use `[` / `]` to follow residents and inspect their status. NPC conversations are recorded as `dialog` events in `runs/survival/<UTC timestamp>/agent_<id>.jsonl`. Press **Ctrl+C** to stop Python, then stop UE Play.

For headset setup, see [Connect the headset](docs/2.0/examples/resident_agent_survival/vr.md#connect-the-headset). For connection or model errors, see [troubleshooting](docs/2.0/examples/resident_agent_survival/quick_start.md#if-a-step-fails).

## Examples and Documentation

| What you want to do | Start here |
| --- | --- |
| Run autonomous residents | [Task overview](docs/2.0/examples/resident_agent_survival/task_overview.md) · [Resident Agent Survival quickstart](docs/2.0/examples/resident_agent_survival/quick_start.md) |
| Configure residents and venues | [Scene and runtime configuration](docs/2.0/examples/resident_agent_survival/configuration.md) |
| Run the baseline and edit its prompt | [Run the baseline policy](docs/2.0/examples/resident_agent_survival/baseline.md) |
| Join the town in VR | [VR tutorial](docs/2.0/examples/resident_agent_survival/vr.md) |
| Extend the VR character or interactions | [VR developer guide](docs/2.0/guides/vr.md) |
| Build a custom simulation controller | [Platform architecture](docs/2.0/overview/architecture/platform_overview.md) · [SDK reference](docs/2.0/api/index.md) · [Social simulation APIs](docs/2.0/api/survival.md) |

To build and preview both documentation versions, run `uv run --group docs python scripts/build_docs.py --serve` and open `http://127.0.0.1:8000`.

## Contributing and License

See [CONTRIBUTING.md](CONTRIBUTING.md) and the [Apache 2.0 license](LICENSE). When reporting an issue, include your OS, Unreal and Python versions, the repository revision, and the steps to reproduce it.

## Citation

If you use TongSIM in your research, cite the TongSIM platform and the Symmetrical Reality framework as applicable.

```bibtex
@article{sun2025tongsim,
  title   = {{TongSIM}: A General Platform for Simulating Intelligent Machines},
  author  = {Sun, Zhe and Wu, Kunlun and Fu, Chuanjian and Song, Zeming and Shi, Langyong and Xue, Zihe and Jing, Bohan and Yang, Ying and Gao, Xiaomeng and Li, Aijia and others},
  journal = {arXiv preprint arXiv:2512.20206},
  year    = {2025},
  url     = {https://arxiv.org/abs/2512.20206}
}

@inproceedings{zhang2024emergence,
  title     = {On the Emergence of Symmetrical Reality},
  author    = {Zhang, Zhenliang and Zhang, Zeyu and Jiao, Ziyuan and Su, Yao and Liu, Hangxin and Wang, Wei and Zhu, Song-Chun},
  booktitle = {2024 IEEE Conference on Virtual Reality and 3D User Interfaces (VR)},
  pages     = {639--649},
  year      = {2024},
  doi       = {10.1109/VR58804.2024.00084}
}
```

## Asset Release Status

**Coming soon.** TongSIM 2.0 maps and related assets are being optimized and will be released on Hugging Face. Download instructions will be added here when the assets are available. To run the `resident_agent_survival` example, download these assets once available and place them in `unreal/Content/`.
