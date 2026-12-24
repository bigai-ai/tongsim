# Dialogue and VR Interaction

These methods cover embodied human–agent interaction through the VR avatar and dialogue between autonomous social entities.

## VR dialogue and lending

`llm_accept`, `llm_reject`, and `llm_speak` each take `agent_id`, `text`, optional `reason_brief`, and a wall-clock `timeout`. They return their respective protobuf responses with `success`, `message`, and `sim_time`. They participate in the UE VR handshake; they do not independently run a model.

`lend_money_to_vr_character` takes `crowd_agent_id`, `vr_character_agent_id`, and `amount`. It returns a dictionary with `success`, `message`, and `sim_time`, or `None`. Use the intended accepted-session identities and check the result before changing local bookkeeping. In the survival application, VR interaction pauses new survival decisions; this coordination belongs to application logic.

## Resident dialogue protocol

`dlg_request`, `dlg_accept`, `dlg_reject`, `dlg_message`, and `dlg_end` implement the UE dialogue protocol. All take `speaker_id`, `receiver_id`, `content`, `reason_brief`, and optional `timeout`, returning the corresponding protobuf response with `success`, `message`, and `sim_time`.

These calls are separate from the survival application's in-process `MessageBus`. That bus delivers NPC messages between agents in one Python session. A bus message does not automatically invoke a `Dlg*` RPC, and this bus does not connect independent Python processes.

## NPC display snapshots

Display snapshots store NPC message and conversation data in Unreal. The survival application delivers NPC dialogue through its Python message bus and records conversations in resident logs.

`update_npc_message_display` updates stored display data; it does not create a panel, deliver dialogue, invoke VR, or start body actions. It takes `agent_id`, `send_text`, `receive_text`, optional `timeout`, and keyword-only `conversations` and `resident_reputation`. Result: `{"success": bool, "message": str}` or `None`.

| Structure | Fields |
| --- | --- |
| Conversation | `peer_id`, `peer_name`, `messages`, `total_message_count`, `is_friend`, optional `peer_skin`, `relationship`, `heard_reputation` |
| Message | `message_id`, `content`, `sim_time`, `sequence`, `outgoing` |
| Relationship | `trust`, `affinity`, `familiarity` |
| Reputation | Optional `score`, plus `kept`, `missed`, `sources` |

`total_message_count` includes messages pruned from the retained snapshot. `outgoing` is relative to the observed resident. A missing optional reputation score differs from a score of zero.

When `conversations=None`, the wrapper sends only `send_text` and `receive_text`. Passing a list (including `[]`) explicitly supplies a structured chat snapshot and also allows `resident_reputation` to be sent. Supplying `resident_reputation` alone without `conversations` does not send it.

## API references

::: tongsim.connection.grpc.hri_api.HRIAPI.llm_accept

::: tongsim.connection.grpc.hri_api.HRIAPI.llm_reject

::: tongsim.connection.grpc.hri_api.HRIAPI.llm_speak

::: tongsim.connection.grpc.hri_api.HRIAPI.lend_money_to_vr_character

::: tongsim.connection.grpc.hri_api.HRIAPI.dlg_request

::: tongsim.connection.grpc.hri_api.HRIAPI.dlg_accept

::: tongsim.connection.grpc.hri_api.HRIAPI.dlg_reject

::: tongsim.connection.grpc.hri_api.HRIAPI.dlg_message

::: tongsim.connection.grpc.hri_api.HRIAPI.dlg_end

::: tongsim.connection.grpc.hri_api.HRIAPI.update_npc_message_display
