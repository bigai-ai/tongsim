# VR Integration

In VR, you join the simulation as a resident and share the same evolving environment with autonomous residents. You can talk to them, work, purchase goods and rest. Both local VR Preview and multiplayer sessions support these interactions.

Complete step 1 of [Quick Start](../../quickstart/residents.md) to prepare the scene, Python environment and model service. Use the VR launch instructions below in place of step 2.

## Connect the headset

This example uses a PICO 4 Ultra and a Windows PC. [PICO Connect](https://www.picoxr.com/global/software/pico-link?product=PICO+4+Ultra) streams the scene from the PC. SteamVR provides the OpenXR runtime for Unreal.

1. Open PICO Connect on both devices. Connect the headset with a USB data cable or put both devices on the same Wi-Fi network. Select the PC in the headset.
2. Once the desktop appears, start SteamVR. Check that it tracks the headset and both controllers.
3. Open **SteamVR → Settings → OpenXR**. If **Current OpenXR Runtime** shows a different runtime, select **Set SteamVR as OpenXR Runtime**.

[![PICO 4 Ultra with a USB cable connected and both controllers alongside the headset.](../../assets/vr/pico-4-ultra.jpg){ width="440" loading=lazy }](../../assets/vr/pico-4-ultra.jpg)

*Figure 1. PICO 4 Ultra with a USB cable connected and both controllers alongside the headset.*

### Speech configuration on Windows

For voice conversations, check that the following files are available on the VR PC under `unreal/Content/`. The project already enables microphone capture and speech recognition.

| Path | Purpose |
| --- | --- |
| `VoskModels/vosk-language-server/asr_server.exe` | Windows speech server. Keep its runtime libraries beside the executable. |
| `VoskModels/vosk-model-cn-0.22/` | Chinese recognition model selected by the Blueprint defaults. |

## Start the scene and residents

For a local session, start or restart Unreal Editor after SteamVR is ready. If you are joining a dedicated server, skip the local preview and follow [Run a server and a VR client](#run-a-server-and-a-vr-client).

1. Open `/Game/Maps/TongSIM_HRI`. In **World Settings → GameMode Override**, select `/Game/VR_Control/BP_CoreHriGM`.
2. In the game mode's **Class Defaults**, set **Default Pawn Class** to `BP_VRCharacter`. Compile and save.
3. Choose **Play → VR Preview**. Turn your head and raise both hands. The view and avatar should follow your movements.

Keep the scene running. Follow [step 3 of Quick Start](../../quickstart/residents.md#3-configure-the-model-and-launch-the-autonomous-social-entities) to configure the model and launch residents 1, 2 and 3. Wait for `started` in the Python terminal before approaching a resident.

## Controls

Move with the left stick and turn with the right. Press and hold the left stick to run or click the right stick to jump. To pick up a grippable object, bring a hand close and squeeze the grip. Release it to drop the object.

The buttons below follow the Oculus Touch layout. If a button does not respond, check the active SteamVR bindings and the [input mapping](../../guides/vr.md#input-and-tracking).

## Talk to a resident

The VR client starts Vosk and waits about 10 seconds before attempting to connect to `127.0.0.1:8080`. Initialization can take longer. Wait for **STT Ready** before speaking.

1. Point your right controller at an NPC. Check the highlighted resident's name and occupation, then press the **right trigger**.

    [![The right pointer highlights Alice in yellow. Her name and occupation appear above her.](../../assets/vr/resident-highlight.jpg){ width="720" loading=lazy }](../../assets/vr/resident-highlight.jpg)

    *Figure 2. The right pointer highlights Alice in yellow. Her name and occupation appear above her.*

2. Wait for the NPC to accept. If they decline, the conversation closes.
3. Hold the **left trigger**. When **Listening** appears, speak and then release the trigger to send.

    [![The Listening indicator shows that the microphone is recording.](../../assets/vr/dialogue-listening.jpg){ width="720" loading=lazy }](../../assets/vr/dialogue-listening.jpg)

    *Figure 3. The Listening indicator shows that the microphone is recording.*

4. Check your transcript in the speech bubble and wait for the resident’s reply. Hold the left trigger again to continue or press **Y** to end the conversation.

    [![A resident invites you for coffee. The reply appears above the character.](../../assets/vr/dialogue-reply.jpg){ width="720" loading=lazy }](../../assets/vr/dialogue-reply.jpg)

    *Figure 4. A resident invites you for coffee. The reply appears above the character.*

If a resident has lent you money, end the conversation and point at the lender. Press **A** on the right controller, use the trigger to enter the amount digit by digit and confirm. Check the transfer result and the balance on your HUD. Press **A** again before confirming to cancel.

## Venue interactions

1. Enter a venue's service zone. Press **X** on the left controller to see which actions are available.

    [![The Office panel shows the current wage, open positions and the Work button.](../../assets/vr/office-work.jpg){ width="720" loading=lazy }](../../assets/vr/office-work.jpg)

    *Figure 5. The Office panel shows the current wage, open positions and the Work button.*

2. Select **Work**, **Consume** or **Rest**. Use the stick to choose a duration or quantity, then confirm with a trigger.
3. Read the result on the panel. If the venue declines, the message explains why. If it accepts, movement and other interactions are disabled until the action ends. Press **X** to review the result. When the panel closes automatically, you can move and interact again.

See [Scene and Runtime Configuration](../../guides/human_interaction.md#venue-actions-and-settlement) for eligibility, action effects and settlement.

When you finish, stop the Python process and end VR Preview.

## Run a server and a VR client

Only the client needs a headset and SteamVR. On the server, open `/Game/Maps/TongSIM_HRI`, set **GameMode Override** to `BP_CoreHriGM` and **Default Pawn Class** to **None**. Compile and save.

Run the following commands from the repository root on each machine with `UnrealEditor.exe` on `PATH`. Start the server first.

```powershell
$project = (Resolve-Path .\unreal\TongSim_Lite.uproject).Path
UnrealEditor.exe $project /Game/Maps/TongSIM_HRI -server -port=7777 -log
```

**VR client** — Replace `192.0.2.10:7777` with the server address and game port. Keep both `-clientmode=vr` and the URL option `?clientmode=vr`. The server reads the mode from the URL.

```powershell
$project = (Resolve-Path .\unreal\TongSim_Lite.uproject).Path
UnrealEditor.exe $project "192.0.2.10:7777?clientmode=vr" -game -vr -clientmode=vr -log
```

Check that the server's `[TongSim][HRI] Login:` entry for this connection shows `::VR`. On the server, launch the residents as described in [step 3 of Quick Start](../../quickstart/residents.md#3-configure-the-model-and-launch-the-autonomous-social-entities). Continue with [Controls](#controls) on the headset PC.

## Troubleshooting

- **The headset shows the desktop.** Check the Unreal Output Log for `Initialized OpenXR on SteamVR/OpenXR`. If it is missing, [check the runtime](#connect-the-headset) and restart Unreal.
- **The client joins as an observer.** Verify that the connection URL includes `?clientmode=vr` and the server log shows `::VR`.
- **Speech recognition stays at `STT Not Ready`.** Check the [Vosk files](#speech-configuration-on-windows), microphone access and port 8080 on the VR PC.
- **The NPC does not reply.** Check the Python terminal for model connection errors and verify that the selected resident is running.

## Reference hardware and software

![Head and hand input from the PICO 4 Ultra reaches UE via PICO Connect and SteamVR/OpenXR. Rendered frames stream back to the headset.](../../assets/vr/pcvr-en.svg)

*Figure 6. Streaming and tracking between PICO 4 Ultra, SteamVR and Unreal.*

The following configuration was used for the wired streaming session.

| Component | Reference configuration |
| --- | --- |
| Headset and input | PICO 4 Ultra with its left and right controllers, PICO OS 5.15.8 |
| Headset hardware | Snapdragon XR2 Gen 2, 12 GB RAM, 256 GB storage, 2160 × 2160 display pixels per eye, 90 Hz. [PICO specifications](https://www.picoxr.com/global/products/pico4-ultra/specs) |
| Streaming | PICO Connect 10.6.6 on both PC and headset. The PC recorded a wired USB connection |
| Runtime and engine | SteamVR/OpenXR 2.19.6, Unreal Engine 5.6.1, UE OpenXR plugin, D3D12 |
| PC operating system and board | Windows 11 Pro 26H2 x64 (26300.9974), ASUS ROG STRIX Z790-A GAMING WIFI S |
| CPU and memory | Intel Core i9-14900K, 64 GB |
| Graphics | Unreal selected the NVIDIA GeForce RTX 4090 (24 GB), driver 621.47. Windows also enumerated Intel UHD Graphics 770 |
