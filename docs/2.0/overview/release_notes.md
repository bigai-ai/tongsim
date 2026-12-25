# Release Notes

## TongSIM 2.0

TongSIM 2.0 adds embodied social simulation interaction, a shared Unreal Engine town for autonomous social entities and VR participants. The indoor navigation and cooperative reinforcement learning tutorials remain available.

| Area | Changes |
| --- | --- |
| Autonomous social entities | Run residents that use language models to choose activities from observations and recent history. Follow their movements, inspect their status, and inspect their conversations in the logs. [Resident Agent Survival Quick Start](../examples/resident_agent_survival/quick_start.md) |
| Functional places | Query venue state and submit operating decisions involving staffing, prices, wages, and promotions. Venue services support work, purchases, and economic settlement. [Functional Places and Economy](../api/survival_venues.md) |
| VR participation | Enter the town through a tracked avatar, speak with residents, use venue services, and participate in lending and repayment. [VR tutorial](../examples/resident_agent_survival/vr.md) |
| Simulation state | Set the simulation clock and capture or restore supported town state. The resident runner also saves local snapshots for resuming runs. [Simulation State](../api/survival_time.md) · [Runtime Configuration](../examples/resident_agent_survival/configuration.md#resume-a-resident-run) |

Use the [environment setup guide](../quickstart/environment.md) to prepare the platform or the [simulation quickstart](../examples/resident_agent_survival/quick_start.md) to run TongSIM 2.0.

## Asset Release Status

!!! info "Assets — Coming soon"
    TongSIM 2.0 maps and related assets are being optimized and will be released on Hugging Face. Download instructions will be added here when the assets are available. To run the `resident_agent_survival` example, download these assets once available and place them in `unreal/Content/`. See [Installation](../quickstart/install.md) for asset release status.
