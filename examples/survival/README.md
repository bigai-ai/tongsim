# Resident Agent Survival

Language-model-driven residents live in the TongSIM town, choosing movement,
work, consumption, and rest while exchanging messages. Observe them from the
desktop or join the same simulation in VR. The implementation is in
`examples/survival/`; its documentation is under `resident_agent_survival/`.

## Prerequisites

- Python `>=3.12,<3.14`, uv, and the TongSIM source checkout.
- Complete [environment setup](../../docs/2.0/quickstart/environment.md), including
  the Unreal build and local Python Protobuf generation.
- Prepare the matching assets and start the town in Play mode as described in
  the [Resident Agent Survival quickstart](../../docs/2.0/examples/resident_agent_survival/quick_start.md).
- Have an OpenAI-compatible model service ready with its model name, base URL,
  and authentication key if required.

> **Assets — Coming soon.** TongSIM 2.0 maps and related assets are being optimized and will be released on Hugging Face. Download instructions will be added here when the assets are available. To run the `resident_agent_survival` example, download these assets once available and place them in `unreal/Content/`. See [asset release status](../../docs/2.0/quickstart/install.md).

## Run on Windows

From the repository root, install the example dependencies and generate the
Python bindings required on first checkout. Repeat generation after `.proto`
changes or if generated files are missing:

```powershell
uv sync --group survival
uv run --group survival python scripts/generate_pb2.py
```

Keep UE in Play. In the same PowerShell terminal, configure your model service
and launch the three bundled residents:

```powershell
$env:SURVIVAL_MODEL = 'your-served-model-name'
$env:SURVIVAL_BASE_URL = 'http://127.0.0.1:8001/v1'
$env:SURVIVAL_API_KEY = ''  # Fill in a key if the service requires authentication.
uv run --group survival python examples/survival/scripts/run_survival.py --config examples/survival/configs/default.json --agent-ids 1 2 3 --max-actions 0 --output-dir runs/survival
```

The console should show `started`, then `action_dispatch` and
`action_completion`. Logs and the local snapshot are saved under `runs/survival/`.
Press **Ctrl+C** to stop Python, then stop UE Play.

The client appends `/chat/completions` to the base URL. Environment variables
override the corresponding JSON model settings; `.env` files are not loaded
automatically. See the configuration guide below for details.

## Code layout

| Directory | Responsibility |
| --- | --- |
| `common/` | Configuration, shared values/events, and JSONL logging |
| `environment/` | SDK access, actions, observations, navigation, snapshots, and maps |
| `llm/` | Model transport and decision parsing |
| `agents/` | Resident state, survival/NPC/VR behavior, and prompts |
| `communication/` | In-process NPC message delivery |
| `runtime/` | CLI, session construction, and cleanup |
| `scripts/` | Launch scripts, including `run_survival.py` |
| `configs/`, `assets/` | Bundled configuration and map resources |

## Documentation

- [Task overview](../../docs/2.0/examples/resident_agent_survival/task_overview.md)
- [Quick start and troubleshooting](../../docs/2.0/examples/resident_agent_survival/quick_start.md)
- [Runtime configuration, IDE setup, profiles, venues, and saved state](../../docs/2.0/examples/resident_agent_survival/configuration.md)
- [Baseline policy and prompt editing](../../docs/2.0/examples/resident_agent_survival/baseline.md)
- [VR integration](../../docs/2.0/examples/resident_agent_survival/vr.md)
- [Runtime architecture](../../docs/2.0/overview/architecture/human_interaction.md)
- [Simulation APIs](../../docs/2.0/api/survival.md)
