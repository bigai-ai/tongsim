# Autonomous Social Entities

Use these methods to manage autonomous social entities and query or control their state in Unreal.

## Creation and configuration

`spawn_agent` takes a numeric `agent_id`, a centimeter-space `Transform`, and optional profile, movement, and initial-state configurations. Keep IDs consistent with the active scene. `delete_agent` deletes by ID.

| Configuration | Fields and meaning |
| --- | --- |
| `AgentProfileConfig` | `type`, `skin`, `name`, `group_id`, `role`, `education_level`, `ability`, `motivation`, `mbti`, `long_term_goal`, `autonomous_employment` |
| `AgentMovementConfig` | `sample_position` and `social_force_factor`, `goal_force_factor`, `obstacle_force_factor`, `other_force_factor` control movement sampling and force weights |
| `AgentStateConfig` | Initial `energy_value`, `mood_value`, `wealth_value`, `health_value`, `reputation_value` |
| `AgentAbilityProfileConfig` | `physical`, `cognitive`, `social`, `service`, `professional`, `creativity`, `skill` |
| `AgentMotivationProfileConfig` | `work_life_balance`, `curiosity`, `social_tendency`, `prestige_motivation`, `self_actualization`, `social_contribution` |

Additional keyword-only spawn arguments are `reuse_resident`, `health_care`, and `resident_decay`. The latter two are dictionaries converted into protocol messages. Spawn responses include `success`, `message`, `health_care_enabled`, and `resident_environment_supported`.

### Health and decay policy dictionaries

| Message | Fields |
| --- | --- |
| `HealthCarePolicy` | `patrol_delay_sim_seconds`, `treatment_sim_seconds`, `discharge_health`, `witness_radius_cm`, `aid_duration_sim_seconds`, `resident_aid_enabled` |
| `ResidentDecayPolicy` | `enabled`, `energy_per_hour`, `mood_per_hour`, `wealth_per_hour`, `moving_energy_per_hour`, `moving_mood_per_hour`, `depleted_health_per_hour`, `unemployed_multiplier`, `interval_sim_seconds` |

Time suffixes refer to simulation time; radii use centimeters. Decay rates are per simulation hour. Omitting a policy leaves it unset in the request; supplying a dictionary uses protobuf defaults for omitted fields, so provide the intended policy values explicitly.

## State queries and returned dictionaries

The parsed state wrappers omit the protocol's `success` field. They return `None` on handled RPC exceptions, but a non-`None` value is not itself an explicit server-success flag. If your integration needs that distinction, call the generated `HRIServiceStub.GetAgentState` / `GetAllAgentState` and check the response before using its state fields.

`get_agent_state` returns a parsed dictionary or `None`. `get_all_agent_state` returns a list of those dictionaries with an additional `agent_id` in each row, or `None`. The parser flattens internal state values; it does not return a nested `existence_state` object.

| Key | Meaning |
| --- | --- |
| `sim_time`, `current_location` | Simulation-time string and SDK `Vector3` position in centimeters |
| `energy_value`, `mood_value`, `wealth_value`, `health_value`, `reputation_value` | Current internal state values |
| `dialog_state` | `type`, `content`, `sender_id`, `receiver_id`, `dialog_id`, `is_on_talking` |
| `long_term_goal` | Present when the server supplies the optional field |
| `employment` | Employment dictionary when supplied; see [venues](survival_venues.md) |
| `venue_directory`, `service_venue` | Optional public service directory and current service-zone identity |
| `health_care` | Optional health episode state described below |

`health_care` contains `phase` (`active`, `awaiting_aid`, or `in_care`), `episode`, `onset_at`, `admitted_at`, `recovered_at`, `helper_id`, `care_site`, `assisting_until`, `accompanied`, `getting_up`, and `onset_location` (a centimeter tuple). The protocol uses `helper_id=-1` for institutional care.

`request_health_aid` takes `helper_id`, `patient_id`, the patient's current `episode`, and optional `accompany`; it returns a boolean or `None`. Use the current episode from the patient's state rather than a stale episode identifier.

## Movement, actions, and observations

| Method | Behavior and result |
| --- | --- |
| `update_agent_goal` | Dispatch a centimeter-space movement target; protobuf response with `success`, `message`, `sim_time` |
| `update_agent_long_term_goal` | Update the goal shown in the observed NPC panel; returns a boolean |
| `stop_move` | Stop the resident's movement; protobuf response with `success`, `message`, `sim_time` |
| `stay_and_do_something` | Dispatch a timed action; dictionary with `success`, `message`, `sim_time`, or `None` |
| `get_agent_area_snapshot` | Dictionary with `success`, `message`, `meta_state` (string-to-bool map), and optional `venue_id`, `venue_name` |

The runtime selects among `go_to`, `rest`, `work`, and `consume`: `go_to` is an application action implemented through `update_agent_goal`; the stationary actions use `stay_and_do_something`. Its `continue_time` is in simulation hours, `quantity` is consumption quantity, `job` applies to work, and `reason_brief` records the decision explanation. See [venue purchase guards](survival_venues.md#employment-and-consumption). This is dispatch, not a wait for action completion.

`get_agent_area_snapshot` returns venue facts in `message`, action availability in `meta_state`, and venue identity. UE ignores its `max_bulletin_messages` argument. Query `get_venue_decision_prompt_by_id` for the operating prompt; its `recent_bulletins` list is empty.

## Configuration references

::: tongsim.connection.grpc.hri_api.AgentProfileConfig

::: tongsim.connection.grpc.hri_api.AgentMovementConfig

::: tongsim.connection.grpc.hri_api.AgentStateConfig

::: tongsim.connection.grpc.hri_api.AgentAbilityProfileConfig

::: tongsim.connection.grpc.hri_api.AgentMotivationProfileConfig

## Method references

::: tongsim.connection.grpc.hri_api.HRIAPI.spawn_agent

::: tongsim.connection.grpc.hri_api.HRIAPI.delete_agent

::: tongsim.connection.grpc.hri_api.HRIAPI.get_agent_state

::: tongsim.connection.grpc.hri_api.HRIAPI.get_all_agent_state

::: tongsim.connection.grpc.hri_api.HRIAPI.update_agent_goal

::: tongsim.connection.grpc.hri_api.HRIAPI.update_agent_long_term_goal

::: tongsim.connection.grpc.hri_api.HRIAPI.stop_move

::: tongsim.connection.grpc.hri_api.HRIAPI.stay_and_do_something

::: tongsim.connection.grpc.hri_api.HRIAPI.get_agent_area_snapshot

::: tongsim.connection.grpc.hri_api.HRIAPI.request_health_aid
