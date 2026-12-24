# Release Notes

## TongSIM 2.0

TongSIM 2.0 adds embodied social simulation interaction, a shared Unreal Engine town for autonomous social entities and VR participants. The indoor navigation and cooperative reinforcement learning tutorials remain available.

| Area | Changes |
| --- | --- |
| Autonomous social entities | Run residents that use language models to choose activities from observations and recent history. Follow their movements, inspect their status, and inspect their conversations in the logs. [Autonomous Social Entities Quick Start](quickstart/residents.md) |
| Functional places | Query venue state and submit operating decisions involving staffing, prices, wages, and promotions. Venue services support work, purchases, and economic settlement. [Functional Places and Economy](api/survival_venues.md) |
| VR participation | Enter the town through a tracked avatar, speak with residents, use venue services, and participate in lending and repayment. [VR tutorial](tutorial/resident_agents/vr.md) |
| Simulation state | Set the simulation clock and capture or restore supported town state. The resident runner also saves local snapshots for resuming runs. [Simulation State](api/survival_time.md) · [Runtime Configuration](guides/human_interaction.md#resume-a-resident-run) |

Use the [environment setup guide](quickstart/environment.md) to prepare the platform or the [simulation quickstart](quickstart/residents.md) to run TongSIM 2.0.

## Asset Release Status

!!! info "Assets — Coming soon"
    TongSIM 2.0 maps and related assets are being optimized and will be uploaded to Hugging Face. Download instructions will be updated after release. The town, resident, and VR examples require the matching Content bundle; see [Installation](quickstart/install.md).
