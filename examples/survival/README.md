# Resident-Agent Simulation Example

The simulation runtime runs entity observation, decision, and action loops in the TongSIM town. It uses the TongSIM Python SDK for world I/O and coordinates resident dialogue and embodied human–agent interaction through VR. See [embodied social simulation configuration](../../docs/2.0/guides/human_interaction.md) and [runtime architecture](../../docs/2.0/architecture/human_interaction.md).

## Run on Windows

### Prepare scene assets and dependencies

Install Python 3.12+, build the UE project with its `TongSimProtoHRI` module,
and start a compatible town scene in Play mode.

> **Assets — Coming soon.** TongSIM 2.0 maps and related assets are being optimized and will be uploaded to Hugging Face. Running this example requires the matching town Content bundle; see [asset release status](../../docs/2.0/quickstart/install.md).

### Launch residents

From the repository root:

```powershell
uv sync --group survival
$env:SURVIVAL_MODEL = 'your-served-model-name'
$env:SURVIVAL_BASE_URL = 'http://127.0.0.1:8001/v1'
$env:SURVIVAL_API_KEY = ''  # Fill in a key if the service requires authentication.
uv run --group survival python examples/survival/scripts/run_survival.py --config examples/survival/configs/default.json --agent-ids 1 2 3 --max-actions 0 --output-dir runs/survival
```

The active town scene must provide the crowd, venue and simulation-time managers
and navigable venue zones. Configure the scene's GameMode and Blueprints to
initialize these managers.

UE reads venue initialization data from
`examples/survival/configs/area_label.json`, resolved relative to the UE
project directory (`unreal/../examples/survival/configs/area_label.json`). Keep
the checkout at that relative location when running UE. This file controls venue
capacity, wages and opening hours; Python uses `assets/maps/areas.json` and
`sampling.png` for its area descriptions and navigation samples. Keep their area
IDs and geometry consistent with the active scene.

The command above reads the bundled `examples/survival/configs/default.json`
and uses model environment variables set in that same terminal. Edit this JSON
to change run settings. Logs go to timestamped subdirectories of `runs/survival/`,
and the resident snapshot is saved as `runs/survival/runtime_state.json`.

## Runtime setup

### NPC observation panel assets

The observation code loads `/Game/UI/WBP_NPC`. Its project-content dependencies
are `UI/WBP_RadarChart`, `UI/NPCStatBlock`, `UI/radar`, and
`Prefab/plant/Texture/3d66model2019-A026-195-365133_2_2_Tex_Norm`.
The project enables UE's `ModelViewViewModel` plugin for this widget.
The `Content` directory is distributed separately from Git; keep these assets
with the UE project when distributing the survival environment.

Restart UE after installing the UI assets or enabling the plugin.

Prepare the source checkout's Python dependencies from the repository root.

```bash
uv sync --group survival
```

Start the compatible UE town in Play mode before running residents. The default
gRPC endpoint is `127.0.0.1:5726`.

## Configure the model

The client sends non-streaming requests to an OpenAI-compatible
`/chat/completions` endpoint using Python's standard library.

```bash
export SURVIVAL_MODEL='your-served-model-name'
export SURVIVAL_BASE_URL='http://127.0.0.1:8001/v1'
# Set this only when the model service requires authentication:
export SURVIVAL_API_KEY='your-key'
```

Use the model name and URL supplied by your service. The client appends
`/chat/completions` to `SURVIVAL_BASE_URL`. Environment variables set in the
current terminal override the corresponding JSON `llm` fields.

`.env.example` lists supported environment variables. It is a template and is
not loaded automatically. Use `SURVIVAL_API_KEY` to configure model authentication.
Config representations and provider-error logs redact credentials.

## Run

For an IDE's **Run Current File** action, open `scripts/run_survival.py`
and select the project's Python environment. Start UE in Play mode first. No
script arguments are required: the launcher reads `configs/default.json` and
selects the first three records in profile-file order, or all records if fewer
than three exist. To name the configuration explicitly, add
`--config examples/survival/configs/default.json` to the IDE's script arguments
when running from the repository root.
Set the IDE working directory to the
repository root to keep output under the repository's `runs/survival/` directory.
The script can also run from another working directory; default resources still
resolve from the source directory, while output is relative to the working directory.

```bash
uv run --group survival python examples/survival/scripts/run_survival.py --config examples/survival/configs/default.json

# Alternative module entry point from the repository root.
uv run --group survival python -m examples.survival.scripts.run_survival --config examples/survival/configs/default.json
```

The launcher uses the same CLI and configuration as the application module entry point:

```bash
# First three profiles, made mutual friends in memory.
uv run --group survival python -m examples.survival --config examples/survival/configs/default.json

# A single resident; no NPC peers are required.
uv run --group survival python -m examples.survival --config examples/survival/configs/default.json --agent-ids 1

# Selected residents and an action budget per resident.
uv run --group survival python -m examples.survival --config examples/survival/configs/default.json --agent-ids 1 2 3 --max-actions 20

# A different UE server and output location.
uv run --group survival python -m examples.survival --config examples/survival/configs/default.json --grpc-endpoint 127.0.0.1:5727 --output-dir ./runs/experiment

uv run --group survival python -m examples.survival --help
```

Run the module commands above from the repository root. `--help` displays
options without opening a model or UE connection. Press Ctrl+C for cleanup and
saving the local runtime state.

## Configuration and paths

Edit `examples/survival/configs/default.json` for runtime settings and
`examples/survival/configs/profiles.json` for resident attributes. Both files are
included in the repository. The runtime file shows common settings; advanced
JSON settings use code defaults when omitted.

The runner reads one runtime JSON file per launch:

| Launch option | File to edit |
| --- | --- |
| Omit `--config` | `examples/survival/configs/default.json` |
| `--config examples/survival/configs/default.json` | The same bundled `examples/survival/configs/default.json` |

Fields missing from that file use program defaults. To determine which value
is used when a setting appears in several places:

| Setting | Value used |
| --- | --- |
| Run settings | Explicit CLI value, otherwise the selected JSON value, otherwise the program default |
| Model name, URL, and key | Corresponding `SURVIVAL_*` environment variable if set, otherwise the JSON `llm` field |
| UE address | `--grpc-endpoint`, otherwise `SURVIVAL_GRPC_ENDPOINT`, otherwise JSON `grpc_endpoint`, otherwise `127.0.0.1:5726` |

For example, JSON `"max_actions": 10` combined with `--max-actions 20` gives each
resident 20 attempts. If `SURVIVAL_MODEL` is set, change or unset it to use a
different model from JSON. Restart Python after changing configuration.

Paths inside a custom JSON configuration are relative to that file. Paths
provided on the CLI are relative to the current working directory. When no
output path is configured, writable output defaults to `./runs/survival`.
For example, `"profiles": "profiles.json"` in the bundled `default.json` selects
`examples/survival/configs/profiles.json`; from the repository root, CLI
`--profiles examples/survival/configs/profiles.json` selects that same file.

| Option | Meaning |
| --- | --- |
| `agent_ids` | IDs to run from the profile file, such as `["1", "3"]` or CLI `--agent-ids 1 3`; IDs must exist and be distinct; omitted selects up to three records in file order |
| `profiles` | Resident JSON file, default `examples/survival/configs/profiles.json`; edit its records to change names, homes, personalities, jobs, and initial scores |
| `maps_dir` | Python map directory, default `examples/survival/assets/maps`; contains `areas.json` and `sampling.png` (or `1F.png` when supplied); does not switch the UE level |
| `output_dir` | Logs in timestamped subdirectories; snapshot at `runtime_state.json`; default `./runs/survival` |
| `resume` | Restore residents from the snapshot in `output_dir`; default `false` |
| `max_actions` | Dispatch attempts per resident in this run, including failed dispatches; nonnegative integer, default `0` means unlimited; chat messages do not count |
| `proactive_interval` | Wait after each check for initiating NPC contact, in real seconds; default `30`, `0` disables initiating contact while replies stay enabled |
| `peer_cooldown` | Minimum real seconds since this resident's last successful initiated contact with the same peer; default `180`, `0` removes the cooldown; replies are unaffected |
| `llm` | `model`, `base_url`, `temperature`, `max_tokens`, `timeout`; optional `api_key` |

Selected residents become each other's contacts. A single selected resident has
no NPC peers but can still interact with a VR user. Keep the map's area IDs and
navigation samples consistent with the UE scene opened before launch.

For example, `--agent-ids 1 2 3 --max-actions 20` gives each resident 20 attempts.
Invalid model decisions and actions cancelled before dispatch do not count.
A successfully dispatched final action is monitored until completion. The resident
then stops choosing autonomous actions but stays online for the others; the runner
exits when all autonomous action loops finish. This does not cap model calls.

A proactive check may call the model when a friend is eligible, but does not
guarantee a message. Initial checks are staggered; later intervals also include
processing time. Peer cooldown starts at a successful initiated send, rather than
the end of a conversation. A fixed internal conversation limit bounds repeated
replies; it does not cap messages across conversations or apply to VR dialogue.

Advanced settings normally keep their defaults:

| Setting | Where to configure | Meaning |
| --- | --- | --- |
| `memory_limit` | JSON only | Positive integer, default `12`: recent action records in model context; dispatch and completion each occupy one entry |
| `dialog_memory_limit` | JSON only | Positive integer, default `40`: recent incoming/outgoing NPC and VR records in shared model context; counts records, not conversations |
| `poll_interval` | JSON only | Finite positive real seconds to wait after each UE state check, default `0.2`; shorter waits detect changes sooner but increase queries |
| `no_start_sim_time` | JSON or `--no-start-sim-time` | Default `false`; external clock control, skipping startup pause, time/action restoration, unpause, and shutdown pause; resident snapshots still load/save |

History limits trim model context while leaving complete JSONL logs intact. The
current VR session also keeps separate records for session-end processing.
Polling checks navigation, timed actions, death, and VR events without calling
the model. Query time and shared-world-lock waits add to the polling interval.

See the [configuration guide](../../docs/2.0/guides/human_interaction.md) for
examples, valid values, and clock behavior.

Use a separate output directory for each simultaneous simulation session.
Snapshots periodically save simulation time, resident location, physical state,
and local social state, with a final save during cleanup. Resume is disabled by
default; use `--resume` to restore those values. Conversation history is local
to each invocation. With resume enabled, corrupt snapshots produce an error
instead of being silently overwritten.

## Behavior

- The runtime selects among `go_to`, `rest`, `work`, or `consume`. A successful
  dispatch starts an action; navigation or timed-action monitoring reports its
  completion separately. SDK positions use centimeters; map coordinates use
  meters; action durations use simulation hours.
- Each resident has independent survival, NPC-reply, proactive-message, VR, and
  world-polling tasks. LLM calls run off the event loop.
- NPC messages use a runner-scoped, in-process Python bus. They can be processed
  while moving or working and do not interrupt physical actions. This transport
  does not connect separate Python processes.
- Private recent NPC and VR dialogue is included in the next survival decision.
- Prompts, generated messages, fallback replies, example profiles, and bundled
  area descriptions use English. Local NPC routing recognizes English questions,
  requests, acknowledgments, and greetings without an additional model call.
  UE responses can contain localized text. The snapshot adapter normalizes
  English field names and localized labels returned by UE.
  Reference images retain the original scene appearance.
- VR uses the existing UE gRPC handshake. A request stops the current physical
  action before the model replies. New survival decisions and NPC sends pause
  until the request is rejected or the conversation ends. UE Blueprint controls
  facing the VR user.
- Loan intent is evaluated only for the accepted session that just ended. Cash
  is checked again before dispatch. Repayment events report a transfer already
  completed by UE; Python records the event and replans without transferring again.
- Observing a resident shows the NPC status panel. NPC conversations are delivered
  by the Python message bus and recorded in the resident dialog logs.
- An agent reaching its action budget remains online until the other survival
  tasks finish. The runner cancels background tasks, unregisters inboxes, stops
  physical activity, closes logs, and releases its SDK connection on exit.

## Layout

| Package | Responsibility |
| --- | --- |
| `common` | Configuration, shared values/events, JSONL logging |
| `environment` | SDK boundary, actions, observations, navigation, snapshots, maps |
| `llm` | Model transport and decision parsing |
| `agents` | Resident state, survival/NPC/VR behavior, and prompts |
| `communication` | In-process NPC message delivery |
| `runtime` | CLI, session construction, and cleanup |
| `scripts` | Launch scripts, including `run_survival.py` for IDEs and command-line use |
| `configs`, `assets` | Bundled example configuration and required map resources |

Python modules and functions use `snake_case`, classes use `PascalCase`, and
constants use `UPPER_SNAKE_CASE`. Existing UE area IDs, profile aliases, RPC names,
and serialized field names retain their server-defined spelling.

## Saved State

See [resume configuration](../../docs/2.0/guides/human_interaction.md#resume-a-resident-run) for state paths, resume options, and action restoration.
