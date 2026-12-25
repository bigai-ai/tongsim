# Embodied Social Simulation

Python coordinates autonomous social entities through the TongSIM SDK. Unreal Engine owns and advances the shared world, including entity state, functional places, the economy, and the simulation clock.

![Runtime architecture showing action commands, world feedback, VR participation, and the two state restoration paths](../../assets/runtime-architecture.svg)

## Components and ownership

| Component | Responsibility |
| --- | --- |
| Python runtime | Combines profiles, map observations, and recent history to request decisions from the language model. Validates actions, monitors completion, and coordinates dialogue. |
| TongSIM SDK and gRPC | Exposes world observations and commands through `HRIAPI`. The `TongSimProtoHRI` module forwards requests to Unreal world logic. |
| Unreal simulation | Executes movement and venue actions, settles transactions, advances simulation time, and presents the world to desktop and VR participants. Environment agents maintain functional-place state. |

## Decision and interaction flow

1. **Observe and decide.** The runtime reads the entity and area state and builds a prompt from profile data and recent actions and dialogue. A language model selects an action.
2. **Validate and dispatch.** Python validates the action and arguments, then sends the request through the SDK. Unreal checks the current scene, service conditions, and eligibility.
3. **Observe the outcome.** Python polls movement and timed actions to determine completion. The resulting state and outcomes feed subsequent decisions.

Model requests run in worker threads. The entities share one TongSIM connection, with gRPC calls scheduled on the SDK's dedicated event loop.

The Python message bus delivers dialogue between entities within one process; it does not connect separate Python processes. NPC messages can be processed while moving or working without interrupting physical actions.

VR events travel from Unreal to Python over the simulation interface. A VR dialogue request stops the current physical action and pauses new survival decisions and NPC sends until the request is rejected or the session ends. Loan intent is evaluated for the accepted session that just ended, with available cash checked again before dispatch. Unreal settles repayments; Python records the resulting event without repeating the transfer.

When all residents finish their autonomous action loops, the runner cancels background tasks, unregisters message inboxes, stops physical activity, closes logs, and releases its SDK connection.

## State ownership and persistence

| State | Owner and scope |
| --- | --- |
| Live entity, venue, and clock state | Unreal Engine maintains positions, action status, opening hours, inventory, prices, and wages. |
| Recent actions and dialogue | Python keeps bounded histories for the current run. |
| Local run snapshot | The Python runtime restores supported entity values and the clock. Unfinished work and rest can be reissued for their remaining simulation time. |
| Town checkpoint | An explicit SDK operation samples entity and venue state and restores supported world bindings in a compatible scene. |

[Scene and runtime configuration](../../examples/resident_agent_survival/configuration.md) · [Simulation state API](../../api/survival_time.md) · [Platform data flow](data_flow.md)
