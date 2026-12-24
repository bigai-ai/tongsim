# API Overview

## Platform SDK

- [Runtime](runtime.md), [Math Types](math.md), and [gRPC Connection](grpc.md) cover session management, spatial types, and transport.
- [Core Control](demorl.md) and [Arena](arena.md) cover actor control, navigation, queries, and level streaming.
- [Capture](capture.md) and [Voxel](voxel.md) cover RGB and depth capture and volumetric perception.

## Embodied Social Simulation

- [Interface overview](survival.md) maps the active RPCs to SDK methods and generated stubs.
- [Autonomous Social Entities](survival_residents.md) covers lifecycle, observations, navigation, timed actions, and health aid.
- [Functional Places and Economy](survival_venues.md) covers venue observations, operating decisions, employment, purchases, and settlement.
- [Dialogue and VR Interaction](survival_dialogue.md) covers session coordination, lending, resident dialogue, and display-state updates.
- [Simulation State](survival_time.md) covers the clock and the sampling and restoration of supported town state.
