# Quick Start

## 1. Prepare scene assets and the model service

Open Windows PowerShell at the repository root. Verify the town assets in [Installation](../../quickstart/install.md). Follow [Environment Setup](../../quickstart/environment.md) to install gRPC dependencies, build Unreal, and configure the Python SDK. Have an OpenAI-compatible model service ready with its model name, base URL, and credentials if required.

!!! info "Assets — Coming soon"
    TongSIM 2.0 maps and related assets are being optimized and will be released on Hugging Face. Download instructions will be added here when the assets are available. To run the `resident_agent_survival` example, download these assets once available and place them in `unreal/Content/`. See [Installation](../../quickstart/install.md) for asset release status before starting the scene.

Run `uv sync --group survival` from the repository root and confirm that **TongSimHRI**, **TongSimGrpc**, **TongSimCore**, and **Model View ViewModel** are enabled in Unreal Editor.

## 2. Start the simulation scene {#2-start-the-town}

1. In Unreal Editor's **Content Browser**, open `/All/Game/Maps/TongSIM_HRI`. The Unreal asset path is `/Game/Maps/TongSIM_HRI`.
2. In **World Settings → GameMode Override**, select `BP_CoreHriGM` from `/Game/VR_Control`.
3. In the game mode Blueprint's **Class Defaults**, set **Default Pawn Class** to **None** for desktop observation. Compile and save.
4. Choose **Selected Viewport** in the toolbar's **Play** menu. Click the green **Play** button or press **Alt+P** to start Play In Editor (PIE) in the active level editor viewport. Keep the PIE session running while you launch the Python example. Allow Unreal Editor through the firewall if Windows asks.

For VR Preview or multiplayer, follow the [VR startup instructions](vr.md). For venue and model settings, see [Scene and Runtime Configuration](configuration.md).

The local gRPC endpoint is `127.0.0.1:5726`.

For a short demonstration, set the simulation to **60× speed**, so a half-hour action takes about 30 real seconds:

```powershell
uv run --group survival python -c "from tongsim import TongSim, HRIAPI; sim = TongSim(); print(sim.context.sync_run(HRIAPI.set_sim_time_pause(sim.context.conn, pause=False, time_scale=60))); sim.close()"
```

Check the response for both `'success': True` and `'time_scale': 60.0`, then leave UE in Play.

## 3. Configure the model and launch the autonomous social entities

Use the bundled `examples/survival/configs/default.json` for runtime settings. In the same PowerShell terminal, enter your service’s model name and base URL. If the service requires authentication, put your key between the quotes on the last line.

```powershell
$env:SURVIVAL_MODEL = 'your-served-model-name'
$env:SURVIVAL_BASE_URL = 'http://127.0.0.1:8001/v1'
$env:SURVIVAL_API_KEY = ''
```

The client appends `/chat/completions` to the base URL. These environment variables override the corresponding model connection fields in `default.json`; edit that file directly to change other run settings.

Start the residents:

```powershell
uv run --group survival python examples/survival/scripts/run_survival.py --config examples/survival/configs/default.json --agent-ids 1 2 3 --max-actions 0 --output-dir runs/survival
```

`--agent-ids 1 2 3` selects the three bundled residents. `--max-actions 0` leaves physical actions running without a count limit; use **Ctrl+C** to stop. `uv run --group survival` automatically prepares the survival dependencies.

## 4. Observe autonomous social entities and inspect dialogue

The console should show `started`, followed by `action_dispatch` and `action_completion`. Residents choose movement, work, rest, or consumption based on state and venue conditions.

Click the game viewport for keyboard focus, then use these **non-VR observation** controls:

| Key | Action |
| --- | --- |
| `[` | Follow the previous NPC |
| `]` | Follow the next NPC |
| `\` | Stop following and restore the original view |

While following an NPC, inspect its status. NPC conversations are recorded as `dialog` events in the resident logs. Proactive message checks occur every 30 real seconds by default; allow time for model replies.

Logs are saved under `runs/survival/`, which the runner creates automatically. Press **Ctrl+C** in the terminal, then stop UE Play. For a fresh run, restart Play and use a new output directory such as `runs/survival_2`.

## Choose a fresh run or resume

Append `--resume` to the launch command to resume, or `--no-resume` to use initial resident state. You can also set `resume` in `examples/survival/configs/default.json` or the JSON selected by `--config`. The default is false, with CLI taking precedence.

Enable `--resume` and reuse the same `--output-dir` to continue. With resume disabled, the first save replaces the old state. Use a new output directory to retain an earlier experiment and restart UE Play for a fresh world.

## If a step fails

| Problem | What to do |
| --- | --- |
| Map or widget check returns `False` | Install the complete matching HRI Content; compiling cannot create these assets |
| Visual Studio generation command is missing | Associate the project with UE 5.6 using **Switch Unreal Engine version**, then generate again |
| Build reports missing gRPC tools or libraries | Install the gRPC dependencies in [Environment Setup](../../quickstart/environment.md) before rebuilding |
| No connection or timeout | Keep UE in Play; verify the endpoint and firewall |
| `llm_error` or HTTP 401/404 | Correct the key, model name, and service base URL |
| Timed action does not complete quickly | Check the successful 60× clock response and that UE is still running |
| Shortcuts do nothing | Click the game viewport and use a non-VR Play session |

To see how the decision prompt affects resident behavior, [run the baseline policy](baseline.md).
