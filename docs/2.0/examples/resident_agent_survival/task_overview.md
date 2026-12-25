# Task Overview

The Resident Agent Survival example is implemented in `examples/survival/`. Its documentation is organized under `resident_agent_survival/`.

This example explores everyday survival in a 3D town, starting three language-model-driven residents by default. Each resident has a home, occupation, abilities, and initial state. Residents choose movement, work, consumption, and rest based on energy, mood, health, wealth, and available services, and exchange messages with others. The goal is to sustain daily life in an evolving environment while balancing income and personal needs. State changes caused by each action influence later choices.

The task scene is shown below:

![TongSIM embodied social survival example](../../assets/2_0_task.png)

*Figure 1. Embodied social survival task scene*

## Main challenges

- **Survival and resource balance**: Residents must consider both physical state and purchasing power when choosing work, recovery purchases, and rest, balancing immediate needs against later activities.
- **Venue selection and action constraints**: Services differ across venues. Opening hours, job qualifications, funds, and stock constrain available actions. Residents must choose suitable destinations and adjust plans based on execution results.
- **Ongoing decisions and social interaction**: The scene evolves with simulation time. Residents use recent actions and conversations to update decisions, coordinate successive activities, and avoid repeating actions that failed for the same reason.

## Implementation

- The example runs on TongSIM. UE handles resident movement, venue services, state changes, and economic settlement.
- The Python application reads resident and venue state, requests an action from the language model, and uses the SDK to execute it and read the result. Models, resident profiles, and venue parameters are configurable.
- Follow activities in the desktop viewport and inspect conversations, action dispatch and completion results in the logs. Optionally edit the decision prompt to observe changes in behavior.

Start with the [quickstart](quick_start.md), then [run the baseline policy](baseline.md). For model, profile, and venue settings, see [scene and runtime configuration](configuration.md).
