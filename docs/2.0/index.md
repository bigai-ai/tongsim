# Overview

![Autonomous social entities and functional venues in the TongSIM 2.0 town](assets/2_0.png)

!!! info "🔗 Related links"
    - 🏠 [Project homepage](https://tongsim-platform.github.io/tongsim)
    - 🤗 [Asset library](https://huggingface.co/datasets/bigai/TongSIM-Asset)
    - [GitHub](https://github.com/bigai-ai/tongsim)

Traditional social simulations largely operate on 2D grids or through text-only interactions, abstracting actions into symbols without realistic physical spaces, environmental feedback, or a sense of presence. Traditional embodied robotics simulators, meanwhile, often focus on short navigation episodes or individual manipulation tasks in isolated scenes, lacking persistent social relationships, economic rules, and direct human participation. Both approaches struggle to represent complex settings in which humans and agents coexist. Addressing these limitations, TongSIM 2.0 builds on version 1.0 by placing autonomous agents in an interactive, open 3D social environment, retaining physical interaction and multimodal perception while introducing mechanisms for long-horizon system evolution. The platform includes an open town and a rich collection of interactive 3D assets. Developers can use the Python SDK to control scenes, execute embodied social actions, and collect observations such as images, depth, and voxels. Supported by a layered architecture, autonomous social entities with different homes, occupations, and initial states live in the same town. Shops, workplaces, and service points maintain their own opening hours, inventory, prices, and wages. Entities make autonomous decisions based on their own states, nearby venues, and social relationships, allowing diverse patterns of social life to emerge. The same scene also supports desktop observation and VR participation: researchers can follow entities and inspect their states and conversations in the desktop viewport, or enter the 3D town through tracked avatars to interact with them face to face. These capabilities allow researchers to compare policies directly and examine whether behavioral choices can be executed under realistic venue constraints, providing a realistic, reproducible virtual experimental environment for simulation research in human–computer interaction, cognitive psychology, and related fields.

## Highlights

- High-fidelity indoor + outdoor worlds: 100+ multi-room indoor scenes and an open-ended outdoor town
- Large-scale interactive assets: thousands of objects spanning 500+ categories
- Benchmarks and evaluation: perception, cognition, decision-making, learning, execution, and social collaboration
- Multimodal perception: built-in vision and audio; extensible to other modalities
- Physics-consistent simulation with causal world dynamics and rich annotations
- Parallel simulation for scalable training
- Easy integration: Python SDK over gRPC with practical examples
- Extensible, plugin-oriented architecture
- Persistent Embodied Social Environment: Interactive town with economic rules, time control, and continuous state management.
- Autonomous Virtual Humans & Human Coexistence: Virtual residents with distinct personas, observations, and behavior generation coexisting with human VR avatars in a shared space for locomotion, action interaction, dialogue, and transactions.

## Asset Release Status

!!! info "Assets — Coming soon"
    TongSIM 2.0 maps and related assets are being optimized and will be released on Hugging Face. Download instructions will be added here when the assets are available. To run the `resident_agent_survival` example, download these assets once available and place them in `unreal/Content/`. See [Installation](quickstart/install.md) for asset release status.
