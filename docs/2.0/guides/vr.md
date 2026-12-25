# :material-virtual-reality: VR Avatar Development

`BP_VRCharacter` is the VR Pawn for embodied social simulation. It combines tracked motion and Enhanced Input with the resident interfaces inherited from `ATongSimVRCharacterAgent`. For headset setup, launch commands and an interactive walkthrough, see [VR Integration](../examples/resident_agent_survival/vr.md).

---

## :material-puzzle-outline: Runtime architecture

![BP_VRCharacter routes tracking and Enhanced Input into animation, movement and gripping, speech recognition and venue actions.](../assets/vr/interactions-en.svg)

| Component | Responsibility | Related settings and code |
| --- | --- | --- |
| `BP_CoreHriGM` | Selects the Pawn class and spawns the user's VR avatar | The game mode's `Default Pawn Class` and `TongSimHRIPlayers.cpp` |
| `ATongSimVRPlayerController` | Registers and restores local input contexts | `DefaultMappingContexts` and `IMC_VRInputContext` |
| `BP_VRCharacter` | Samples poses, handles Input Actions and controls world-space widgets | Tracking functions, hand traces and action events |
| `ABP_VRCharacter` | Converts tracking targets into the skeletal pose | `CR_VRCharacter`, `CR_ElbowsTwist` and `BS_Move` |
| `ATongSimVRCharacterAgent` | Replicates the resident profile and exposes venue requests | C++ request methods and Blueprint delegates |
| `UVoskComponent` | Streams microphone audio to Vosk and receives transcripts | `VoskComponent.cpp` and Blueprint delegates |

In standalone mode, the local game mode spawns the avatar using `Default Pawn Class`. In multiplayer, the server spawns the avatar when the VR user joins. The default VR login code loads `BP_VRCharacter` directly. To use a custom avatar in multiplayer, update the class path in `TongSimHRIPlayers.cpp` and include the Blueprint in the server build.

---

## :material-gamepad-variant: Enhanced Input mappings {#input-and-tracking}

`ATongSimVRPlayerController` registers `/Game/VR_Control/Input/IMC_VRInputContext` at priority **0**. The context maps device keys to Input Actions. `BP_VRCharacter` handles the action events independently of the controller profile.

| Input Actions | Blueprint integration |
| --- | --- |
| `IA_LeftThumbAxis`, `IA_RightThumbAxis` | Route axis values to locomotion or list scrolling according to venue panel visibility. |
| `IA_Run`, `IA_Jump` | Update movement speed or invoke the character jump logic. |
| `IA_LeftGrab`, `IA_RightGrab` | Resolve the hand target and dispatch `GripObjectServer` or `DropObjectServer`. |
| `IA_LeftTrigger`, `IA_RightTrigger` | Route pointer events to widgets and dialogue events to the selected NPC or speech component. |
| `IA_X`, `IA_Y`, `IA_A` | Only the Oculus Touch profile binds these actions by default. Add equivalent bindings for other profiles. |

### Add a controller binding

1. In the Content Browser, open **VR_Control → Input → IMC_VRInputContext**. Expand **Mappings** and locate `IA_X`.
2. Add a key to that action. Select an unused button on the new profile with a **Click** binding. Keep `OculusTouch_Left_X_Click` for existing devices.
3. Save the context and set a breakpoint on the `IA_X` event in `BP_VRCharacter`. Verify that both device profiles reach the same handler.

For a new action, create an **Input Action** with type **Digital (bool)** for a button or **Axis2D** for a stick. Map it in the context and handle its event in `BP_VRCharacter`.

!!! note ":material-refresh: Keeping additional contexts active"
    `ReapplyVRInputMappings_Robust` clears and rebuilds mappings at play start, client restart and seamless travel. Put persistent contexts in the controller’s `DefaultMappingContexts` so they survive each rebuild.

---

## :material-human: Tracking, animation and gripping {#animation-and-gripping}

### Pose replication and upper-body IK

1. `GatherRelativeTrackingData` sends the relative transforms of the camera, left motion controller and right motion controller to the server each frame.
2. Remote Pawns receive updates through `OnRep_RelativeVRTransforms`. Both local and remote Pawns use `SolvePoseFromRelativeTransforms` to align the avatar.
3. `ABP_VRCharacter` passes the targets to `CR_VRCharacter` for upper-body IK and blends into `BS_Move` during locomotion. When replacing the mesh, check bone axes and `MidCameraSocket`.

### Grippable objects

Derive props from `BP_VRMesh`, set the mesh to **Movable** and enable query collision and gripping. `GetNearestGripObject` checks a 10 cm radius around the hand. The first hit component or its owner must implement `VRGripInterface`.

---

## :material-message-text-outline: NPC Dialogue {#npc-dialogue}

`BP_VRCharacter` uses `UVoskComponent` to stream microphone audio to a local Vosk server over WebSocket.

![NPC dialogue sequence showing how Vosk returns the transcript to BP_VRCharacter.](../assets/vr/dialogue-en.svg)

1. **Connect.** Call `Initialize` and wait for `OnConnectedToServer` before starting capture.
2. **Transcribe.** `BeginCapture` starts recording at 16 kHz. After `FinishCapture`, call `RequestFinalResult` to request the final transcript.
3. **Read the result.** `OnFinalResultReceived` delivers the transcript to the Blueprint. If the text is empty, the Blueprint uses `DefaultSendText`. To display interim text, bind `OnPartialResultReceived`.

`Uninitialize` closes the connection when the session ends.

---

## :material-briefcase-outline: Venue UI

| Stage | Entry point | Processing |
| --- | --- | --- |
| Open the panel | `RequestVenueSnapshot` | When `OnVenueSnapshotReceived` fires, read `LastReceivedVenueSnapshot` for the selected venue. |
| Route UI events | `WBP_Root` and `WBP_AreaInteractionMenu` | Dispatch to `WBP_SubMenu_Work`, `WBP_SubMenu_Consume` or `WBP_SubMenu_Rest`. |
| Submit | `RequestVenueWork`, `RequestVenueConsume`, `RequestVenueRest` | In standalone mode, the character calls `ExecuteVenueInteractionAction` locally. In multiplayer, the client sends the request through `ServerRequestVenueInteraction` and the server calls `ExecuteVenueInteractionAction`. |
| Display the result | `OnVenueInteractionResultReceived` | Match the venue and action, then read `bSuccess` and `Message` from `LastReceivedVenueInteractionResult`. |

Bind the result delegate before submitting the request. Standalone play can return the result synchronously. Use the corresponding end event, such as `OnWorkEnd`, to detect completion.

### Change the default occupation {#occupation}

`Job` defaults to `FruitSeller`. Change it in **BP_VRCharacter → Class Defaults → Agent Properties → Profile**. Set **Education Level** and **Ability Profile** to match the venue’s `roles` entry in `examples/survival/configs/area_label.json`. See [venue rules](../examples/resident_agent_survival/configuration.md#venue-actions-and-settlement) for eligibility and settlement.
