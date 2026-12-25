# Scene and Runtime Configuration

After [running the autonomous social entities](quick_start.md), use this guide to configure runtime options, resident profiles, venues, and maps, and troubleshoot common problems. For SDK signatures and protocol fields, see [Embodied Social Simulation](../../api/survival.md).

## Run script and options

### Choose a configuration file

The run script is `examples/survival/scripts/run_survival.py`. Its configuration selects residents, model connections, runtime behavior, and where to save results.

| How you launch | File the runner reads |
| --- | --- |
| Omit `--config` | `examples/survival/configs/default.json` in the repository |
| Pass `--config examples/survival/configs/default.json` | The same bundled `examples/survival/configs/default.json`, when launching from the repository root |

Commands on this page and in the quickstart explicitly select the bundled `examples/survival/configs/default.json`. Edit run settings directly in that file. Missing fields use program defaults, with the main defaults listed below. To use your own configuration file, replace the path after `--config` with its actual path.

**Which value is used when the same setting appears in several places?**

| Setting | Value the runner uses |
| --- | --- |
| Resident selection, action budget, output directory, and other run options | Use the explicit CLI value if present, otherwise the selected JSON value, otherwise the program default |
| Model name, URL, and key | Use the corresponding `SURVIVAL_*` environment variable if set in the current terminal, otherwise the JSON `llm` field |
| UE endpoint | Look for `--grpc-endpoint`, `SURVIVAL_GRPC_ENDPOINT`, then JSON `grpc_endpoint`, using the first supplied value; default to `127.0.0.1:5726` if none is supplied |

For example, JSON `"max_actions": 10` combined with CLI `--max-actions 20` gives each resident 20 attempts. If `SURVIVAL_MODEL` is set, editing JSON `llm.model` alone will not switch models: change that environment variable, or remove it from the current terminal before launching again.

Relative paths inside JSON start from **that JSON file's directory**. Relative CLI paths start from **the directory where you run the command**. For example, `"profiles": "profiles.json"` inside `default.json` selects its neighboring `examples/survival/configs/profiles.json`. From the repository root, CLI `--profiles examples/survival/configs/profiles.json` selects that same file. Set the output directory directly with `--output-dir runs/survival`.

Configuration is read at startup; restart Python after editing it. `.env` files are not automatically loaded. Set environment variables in the same terminal that runs the script.

Inspect CLI options without connecting to UE or a model:

```powershell
uv run --group survival python examples/survival/scripts/run_survival.py --help
```

### Launch from an IDE

Open `examples/survival/scripts/run_survival.py`, select the project's Python
environment, and set the working directory to the repository root. Complete
environment setup and Python Protobuf generation first, configure the model
through JSON or the IDE's environment variables, and keep UE in Play.
No script arguments are required: the launcher reads the bundled `default.json`
and selects the first three profiles, or all profiles if fewer than three exist.
Optional CLI arguments use the same configuration rules described above. The
script also works from another working directory; default resources resolve
from its source location, while the default output directory follows the
working directory.

### Connect to UE and a model

The UE endpoint connects to the running simulation scene. The model URL connects to the service used for resident decisions and dialogue. These are separate services with separate addresses.

| JSON setting | Alternative location | What to enter |
| --- | --- | --- |
| `grpc_endpoint` | `--grpc-endpoint` or `SURVIVAL_GRPC_ENDPOINT` | UE `host:port`, default `127.0.0.1:5726`, without `http://` |
| `llm.model` | `SURVIVAL_MODEL` | The actual model name offered by your service |
| `llm.base_url` | `SURVIVAL_BASE_URL` | Model HTTP(S) base URL, such as `http://127.0.0.1:8001/v1`; the client appends `/chat/completions` |
| `llm.api_key` | `SURVIVAL_API_KEY` | Service authentication key, or an empty string if authentication is unnecessary; use an environment variable for shareable configurations |
| `llm.temperature` | JSON only | Sampling temperature controlling output randomness; normally keep a setting appropriate for your model service |
| `llm.max_tokens` | JSON only | Maximum tokens generated per model request, a positive integer; this does not limit total simulation usage |
| `llm.timeout` | JSON only | Timeout for one model request in real seconds, a positive number; for example, `60.0` means 60 seconds |

`llm.model` means the `model` field inside the JSON `llm` object, such as `"llm": {"model": "your-served-model-name"}`. A complete example appears below.

### Select residents and map files

Choose a profile file, then select which resident IDs to run from that file. With the bundled residents and town, only `agent_ids` needs changing; profile and map paths can keep their defaults.

| JSON setting | CLI syntax | Purpose and default behavior |
| --- | --- | --- |
| `agent_ids` | `--agent-ids 1 3` | Select records whose `agent_id` is 1 or 3. Write `"agent_ids": ["1", "3"]` in JSON. Omitted means the first three records in profile-file order, or all records if fewer than three exist |
| `profiles` | `--profiles PATH` | Resident JSON **file**, default `examples/survival/configs/profiles.json`. Each record defines one resident's ID, name, home, job, initial state, and other attributes |
| `maps_dir` | `--maps-dir PATH` | Python map-resource **directory**, default `examples/survival/assets/maps`. Contains region descriptions in `areas.json` and navigation sampling image `sampling.png`; `1F.png` is used as the sampling image when present |

`agent_ids` must be nonempty, distinct, and present in the selected profile file. Selection does not create new profile records. Selected residents become each other's contacts for this run. A single resident has no NPC peers to chat with but can still interact with a VR user.

`maps_dir` points to files read by Python, rather than an Unreal `.umap` level. It does not switch UE scenes. Open the corresponding level in UE first, and ensure region IDs, homes, and navigation positions agree with the scene. Custom paths follow the relative-path rules above.

For example, use the quickstart configuration but run just residents 1 and 3:

```powershell
uv run --group survival python examples/survival/scripts/run_survival.py --config examples/survival/configs/default.json --agent-ids 1 3
```

To choose a different profile file, set `profiles` in the runtime configuration. To change names, personality, or initial scores, edit the corresponding records inside that profile file; see [Resident profiles](#resident-profiles).

### Control action counts and initiated chats

Set these fields at the top level of the runtime JSON, rather than in `profiles.json`. The same settings apply to all selected residents, but each resident counts attempts and tracks cooldowns independently. Seconds below are real elapsed seconds, unaffected by UE simulation-time acceleration.

| Configuration setting | CLI equivalent | Description and default |
| --- | --- | --- |
| `max_actions` | `--max-actions` | Maximum movement, work, consumption, or rest dispatch attempts per resident in this run; nonnegative integer, default `0` means unlimited |
| `proactive_interval` | `--proactive-interval` | Real seconds to wait after checking whether to initiate contact with a friend; default `30`, `0` disables initiating contact, negative values are invalid |
| `peer_cooldown` | `--peer-cooldown` | Minimum real seconds after successfully initiating contact before this resident may initiate contact with that peer again; default `180`, `0` removes the cooldown, negative values are invalid |

Use `max_actions` for short tests or experiments with a fixed action budget. For example, `--agent-ids 1 2 3 --max-actions 20` gives each resident 20 dispatch attempts. Failed dispatches count; invalid model decisions and actions cancelled by VR interaction before dispatch do not. Chat messages do not count, and this setting does not cap total model calls. A successfully dispatched final action is still monitored until completion. A resident reaching its budget stops its autonomous action loop but can keep chatting until the other residents' action loops also finish, at which point the runner exits. The counter starts over on each launch.

`proactive_interval` controls how often to consider initiating contact, without guaranteeing a message. A check may call the model when friends are eligible, no replies are pending, and VR interaction does not block contact. The model then decides whether to send anything. Initial checks are staggered between residents; subsequent intervals also include model-request and other processing time. Setting this field to `0` still allows incoming NPC replies and VR interactions.

`peer_cooldown` applies to this resident's initiated contacts, leaving replies and incoming contacts unaffected. If A successfully initiates contact with B at 12:00, the default makes B eligible for another initiated contact by A no earlier than 12:03. Timing starts at the successful send, rather than the end of the conversation. A must still wait for a proactive check and a model decision, so another message is not guaranteed exactly 180 seconds later.

The proactive interval and peer cooldown control how frequently new contacts are initiated. A separate, fixed internal per-conversation reply limit bounds repeated back-and-forth questions. It does not cap total messages across conversations or affect VR dialogue. Normal endings still depend on deciding whether a reply is needed.

### Adjust history and state checks

Set these optional fields at the top level of the runtime JSON. They have no CLI equivalents and are omitted from the default template; normally the defaults are sufficient.

| Setting | Default and valid values | Effect and example |
| --- | --- | --- |
| `memory_limit` | `12`, positive integer | Recent action records available to each resident's model. Dispatch and completion each consume one entry, so one completed action usually takes two entries; 12 entries do not mean 12 actions |
| `dialog_memory_limit` | `40`, positive integer | Recent incoming and outgoing dialogue records available to each resident's model. NPC and VR dialogue share this history; 40 entries do not mean 40 conversations |
| `poll_interval` | `0.2` real seconds, finite positive number | Wait after each UE state check. Checks arrival, stuck or timed-out movement, action completion, death, and VR interaction. `1.0` reduces polling but detects changes later |

Oldest history records are dropped when these limits are exceeded to bound model context and request overhead; the complete JSONL logs remain intact. These histories belong to the current Python invocation and are not restored by `--resume`. The current VR session also keeps separate records for session-end processing, so `dialog_memory_limit` does not cap the length of a complete VR conversation.

Each resident polls independently, sharing a lock for UE access. Actual time between checks also includes query duration and lock contention; `0.2` does not guarantee exactly five checks per second. Polling itself does not call the model, plan new autonomous actions, or change UE simulation speed. Shorter waits improve detection latency while increasing query overhead.

For example, this fragment retains 20 action records and 60 dialogue records for model context, and waits 0.5 seconds after each state check:

```json
{
  "memory_limit": 20,
  "dialog_memory_limit": 60,
  "poll_interval": 0.5
}
```

### Dialogue language

The bundled prompts, model instructions, fallback replies, resident profiles,
and area descriptions use English. Local NPC routing recognizes English
questions, requests, acknowledgments, and greetings without an extra model
request. UE responses may contain localized text; the snapshot adapter
normalizes English field names and localized labels. Recent NPC and VR dialogue
is included in subsequent survival decisions.

### Example configuration and launch command

Open the bundled `examples/survival/configs/default.json` and set the actual model name and URL under `llm`. The fragment below shows just the model connection fields to fill in; keep the file's other runtime settings. Supply credentials through `SURVIVAL_API_KEY`.

```json
{
  "llm": {
    "model": "your-served-model-name",
    "base_url": "http://127.0.0.1:8001/v1"
  }
}
```

```powershell
uv run --group survival python examples/survival/scripts/run_survival.py --config examples/survival/configs/default.json --agent-ids 1 --output-dir runs/survival
```

This example uses the profiles and map directory selected by `default.json`, runs only resident 1, and writes to the automatically created `runs/survival/` directory. Action budgets and proactive intervals follow that configuration. Model environment variables already set in the current terminal override the file's model name and URL.

### Save logs and resume a run {#resume-a-resident-run}

| Configuration setting | CLI equivalent | Description |
| --- | --- | --- |
| `output_dir` | `--output-dir` | Shared location for logs and state; default `./runs/survival` |
| `resume` | `--resume` / `--no-resume` | Restore saved residents, time, and unfinished work/rest; default `false` |
| `no_start_sim_time` | `--no-start-sim-time` | Advanced clock control; default `false`. When `true`, leave clock management to an external controller, as described below |

`--resume` enables state recovery; `--no-resume` disables it. `--no-start-sim-time` sets `no_start_sim_time` to `true`. To disable that option, set it to `false` in JSON and omit the switch.

Logs go to `<output_dir>/<UTC timestamp>/agent_<id>.jsonl`; state goes to `<output_dir>/runtime_state.json`. Each launch creates a new log subdirectory. Reuse the same `output_dir` to resume saved state.

| Mode | Configuration and behavior |
| --- | --- |
| New run | Default `resume: false` or `--no-resume`. Uses profile scores and home sampling. Restart UE Play and use fresh output paths to retain previous records. |
| Resume | `resume: true` or `--resume`, reusing the original `output_dir`. Restores saved time, scores, and area; position is resampled within that area. |

```powershell
uv run --group survival python examples/survival/scripts/run_survival.py --config examples/survival/configs/default.json --agent-ids 1 --output-dir runs/survival --resume
```

By default, this runner manages the clock: pause at startup, restore saved time if available, restore residents and unfinished work/rest, and finally unpause. Work and rest are requested again for their remaining duration; consumption, interrupted movement, and dialogue return to planning. Normal shutdown pauses the clock and saves resident state.

Use `--no-start-sim-time` only when UE or another controller manages the clock. It skips startup clock pause, saved-time restoration, unfinished-action restoration, and unpause, and also skips shutdown clock pause. Resident snapshots are still loaded when resuming and saved during the run, while actions return to planning. The switch does not itself pause or start the clock.

The runtime state file does not include the full venue economy. See the [simulation state API](../../api/survival_time.md) for town state capture and restoration. Use a new `output_dir` for a fresh run to preserve the previous snapshot.

## Resident profiles {#resident-profiles}

`examples/survival/configs/profiles.json` contains a list of resident profiles. Select residents with `agent_ids` or `--agent-ids`.

| Fields | Meaning |
| --- | --- |
| `agent_id`, `name` | Unique nonnegative integer ID and display name; startup selects residents by ID. |
| `agent_type`, `skin` | Resident type and appearance index; type `0` is Worker. Use an appearance supported by the scene. |
| `home_id`, `room_id` | Home area ID and optional room key from `areas.json`. |
| `work_place`, `role` | Workplace area ID and role enum name from the venue's `roles`. |
| `init_energy_value`, `init_mood_value`, `init_health_value`, `init_wealth_value` | Initial energy, mood, health, and wealth for a new run; each defaults to `100`. |
| `education_level`, `skill` | Education and skill category matching the job's `Edu` and `Skill` requirements. |
| `physical`, `cognitive`, `social`, `empathy`, `professional`, `creativity` | Ability levels matching the six role requirements. |
| `motivation_profile` | Values from 0 to 1 for `work_life_balance`, `curiosity`, `social_tendency`, `prestige_motivation`, `self_actualization`, and `social_contribution`. |
| `goal_force_factor`, `other_force_factor` | Motion weights; both default to `1.0`. |

Copy an existing profile, keep its home and job qualifications, then adjust its name and initial values. This fragment shows editable values, rather than a complete profile:

```json
{
  "agent_id": 1,
  "name": "Alice",
  "home_id": "Hospital",
  "work_place": "Convenient Store",
  "role": "StoreCashier",
  "init_energy_value": 35.0,
  "init_wealth_value": 60.0
}
```

`--no-resume` uses profile initial scores; `--resume` uses saved scores when available. Restart Python after editing profiles.

## Venue and map configuration

### Configuration files and relationships

Python reads `assets/maps/areas.json` and `sampling.png` for area descriptions and navigation targets. Keep map area IDs and navigation samples consistent with the level and its service zones.

| Input | Responsibility |
| --- | --- |
| Profile `home_id`, `work_place`, `role` | Resident home, assigned workplace, occupation |
| Python map resources | Area descriptions and sampled destinations in meters |
| UE venue configuration | Capacity, wages, opening hours, and venue behavior |
| UE scene | Crowd/venue/time managers, service zones, navigation, visual assets |

SDK coordinates use centimeters; map coordinates use meters. The application converts map destinations before RPC calls. Action durations use simulation hours; polling, model timeouts, and message cooldowns use wall seconds.

### Venue initialization {#venue-initialization}

At BeginPlay, `ATongSimVenueManager` discovers and registers the level's venues when the manager and automatic discovery are enabled. It then reads `../examples/survival/configs/area_label.json` relative to the Unreal project directory. Keep `unreal/` and `examples/` in their original relative locations so Unreal can find the file.

The manager looks up each venue by `VenueId`, then by `VenueName`, and applies the matching entry to its `VenueAgent`. Common fields are `MaxEmployeeCount`, `opening_hour`, and `roles`. A supplied `roles` object replaces the Blueprint's role list. The JSON `Wage` applies to venues without a market profile.

For example, the `Activity Center` entry specifies `opening_hour` as `08:00-21:00` and `MaxEmployeeCount` as `4`. Restart Play after editing the file. If Unreal cannot read or parse it, check the Output Log for `[AreaLabel]`.

### Venue field reference

Match a venue's `VenueId`, then `VenueName`, against the JSON **top-level key**. Nested `id` and `name` do not rename UE venues.

| Fields | Meaning and runtime use |
| --- | --- |
| `MaxEmployeeCount` | Total employee capacity, clamped to 0–10; role quotas are separate. |
| `Wage` | Base wage per simulation hour, applied only without a market profile. |
| `opening_hour` | `HH:MM-HH:MM` simulation opening hours; `00:00-24:00` means always open. |
| `roles` | Replaces all Blueprint roles; `{}` clears them. Keys must be defined role enum names. |
| Role `Edu` | Minimum education level. |
| Role `Physical`, `Cognitive`, `Social`, `Empathy`, `Professional`, `Creativity` | Minimum ability levels. |
| Role `Skill` | Skill enum name such as `Service`, `Cook`, or `HealthCare`. |
| Role `MaxEmployeeCount` | Recruitment quota for this role. |

Work also requires available interaction points in `WorkInteractionObjects` with Actor Tags matching role IDs.

The following annotation fields are not applied by UE venue initialization. Python uses its own `assets/maps/areas.json`; update that file too when changing map data.

| Fields | Meaning and current use |
| --- | --- |
| `id`, `name`, `sign` | Area identity, name, and map legend letter. Navigation resolves the map's top-level area ID. |
| `scene_vertex` | One or more XY rectangles in meters, used for Python area lookup. |
| `pixel_vertex` | Annotated image bounds in pixels; sampling uses colors instead. |
| `color`, `gray` | RGB and grayscale labels; Python matches RGB against the sampling image. |
| `Floor` | Floor heights in meters; generic sampling uses the first height plus `0.44` meters. |
| `rooms` | Room keys mapped to `[pixel x, pixel y, z in meters]`; explicit room sampling uses these fixed positions. |
| `action` | Static list of supported activities; editing it does not enable UE services. |
| `action_effect` | Static `energy`, `mood`, `wealth`, and optional `health` changes; work/rest are described per simulation hour and consumption per unit. Positive values add and negative values subtract. |
| `action_effect_str` | Static action description; received runtime facts may update the in-memory description. |

Actual services, prices, benefits, and settlement depend on UE venue and economy settings. Changing annotations alone does not change runtime effects. Rest benefits and natural decay jointly determine score changes. Restart Play after venue edits and Python after map edits.

### Venue actions and settlement {#venue-actions-and-settlement}

Venues check the resident's state and current venue conditions when an action is requested. A successful request starts the action. The simulation clock drives its duration and the economy applies its effects.

![Venue action requests and settlement for work, consumption and rest.](../../assets/vr/venues-en.svg)

| Action | Conditions and effects |
| --- | --- |
| Work | An idle Worker needs a matching role and qualifications, an opening window covering the full shift, available capacity, a positive effective venue balance and a free work object tagged for the role. The venue reserves that object and counts the employee. Wages and accumulated energy and mood changes settle when work ends. |
| Consume | An eligible idle customer must be inside the open venue and satisfy its funds, inventory and quantity limits. The venue charges price × quantity and reserves stock on acceptance. Demand becomes eligible for economic settlement after 600 simulation seconds. The action can return to Idle before benefits are applied. |
| Rest | An idle resident needs an interval within opening hours, an available rest object and enough wealth for estimated fees and natural decay. Natural decay continues during rest. Accumulated venue effects and fees settle when rest ends, so energy and mood may still finish below their starting values. |
| Wait | The venue API sets a valid resident to Idle, including outside the service zone. Its duration argument is currently unused. |

Rest uses the same base decay rates as Idle. Its net effect depends on both resident decay and venue settings. For example, losing 2 energy during an hour and receiving a venue effect of 1 at settlement leaves the resident 1 energy below the starting value.

Work and Rest claim a configured interaction object, making it unavailable to other residents. Configure `WorkInteractionObjects` with Actor Tags matching role identifiers, and `RestInteractionObjects` with sitting or lying points. Enable the intended actions on the venue Actor and configure its service zone. For Consume, configure customer types, price and stock.

The HRI town starts at 07:00 with `TimeScale=1` and the clock running. A half-hour shift then takes about 30 minutes of real time. At `TimeScale=60`, it takes about 30 seconds. For a custom scene, place a `TongSimTimeManager` and check `bTimePaused`. The native clock defaults to paused and can be started with `ResumeTime`.

### Wages {#venue-wages}

Work energy and mood costs are configured per venue. Hourly pay also depends on the role and the resident's professional ability. For venues without a market profile, the default `ProfessionalWageBonusPerLevel` is 0.1.

```text
surplus = max(0, professional ability - required professional ability)
hourly pay = base wage × (1 + surplus × ProfessionalWageBonusPerLevel)
```

For a venue with a market profile, a configured role wage can adjust the base wage. The professional ability bonus is capped at 30%. For the SDK action interface, see [resident actions](../../api/survival_residents.md). For venue observations and operating decisions, see [functional places and economy](../../api/survival_venues.md).

## Observation panel assets

The observation code loads `/Game/UI/WBP_NPC`. Keep its project-content
dependencies with the scene: `UI/WBP_RadarChart`, `UI/NPCStatBlock`, `UI/radar`,
and `Prefab/plant/Texture/3d66model2019-A026-195-365133_2_2_Tex_Norm`.
The project enables UE's `ModelViewViewModel` plugin for this widget.
Restart UE after adding the UI assets or enabling the plugin.

## Troubleshooting

| Symptom | Action |
| --- | --- |
| Unknown resident/home/workplace | Check profile selection and map area IDs |
| Movement fails or never finishes | Check NavMesh, destinations, clock progression, and `poll_error` |
| Work or purchase rejected | Check current service zone, opening hours, job, funds, and available service |
| Repeated `invalid_survival_response` | Keep exact action names/JSON schema; inspect the model configuration |
| Model HTTP errors | Check the base URL including any required `/v1`, service model name, and authentication |
| Missing panels | Check matching Content resources, the `ModelViewViewModel` plugin, and protocol/UI builds; restart UE after adding resources or enabling the plugin |
| State does not reset as expected | Use a new `output_dir` and reset the UE world |
| Clock unexpectedly resumes | Startup normally unpauses the clock and restores saved time only with resume enabled; use `--no-start-sim-time` when managing it yourself |

See [architecture](../../overview/architecture/human_interaction.md) for runtime responsibilities, [the baseline policy](baseline.md#edit-decision-prompt) for optional prompt edits, and [venue APIs](../../api/survival_venues.md) for operating controls.
