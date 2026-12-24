import json
from dataclasses import dataclass

from tongsim.math import Transform, Vector3
from tongsim_lite_protobuf.hri_pb2 import (
    # SetTargetRequest,
    # SetTargetResponse,
    AgentSpawnRequest,
    AgentSpawnResponse,
    AgentState,
    HealthCarePolicy,
    ResidentDecayPolicy,
    RequestHealthAidRequest,
    DeleteAgentRequest,
    DeleteAgentResponse,
    AgentAbilityProfile,
    AgentMotivationProfile,
    UpdateAgentGoalRequest,
    UpdateAgentGoalReponse,
    UpdateAgentLongTermGoalRequest,
    GetSimTimeRequest,
    GetSimTimeResponse,
    GetAgentStateRequest,
    GetAgentStateResponse,
    GetAllAgentStateRequest,
    GetAllAgentStateResponse,
    SetSimTimeRequest,
    SetSimTimeResponse,
    SetSimTimePauseRequest,
    ExistenceState,
    LLMSpeakRequest,
    LLMSpeakResponse,
    UpdateNpcMessageDisplayRequest,
    NpcChatHistory,
    LLMRejectRequest,
    LLMRejectResponse,
    LLMAcceptRequest,
    LLMAcceptResponse,
    StopMoveRequest,
    StopMoveResponse,
    StayAndDoSomethingRequest,
    LendMoneyToVRCharacterRequest,
    # StopStayRequest,
    # StopStayResponse,
    # RequestDialogRequest,
    # RequestDialogResponse,
    AgentAreaSnapshotRequest,
    AgentAreaSnapshotResponse,
    DlgRequestRequest,
    DlgRequestResponse,
    DlgRejectRequest,
    DlgRejectResponse,
    DlgAcceptRequest,
    DlgAcceptResponse,
    DlgMessageRequest,
    DlgMessageResponse,
    DlgEndRequest,
    DlgEndResponse,
    VenueDecision,
    UpdateVenueDecisionRequest,
    UpdateVenueDecisionResponse,
    GetVenueDecisionPromptByIdRequest,
    GetVenueDecisionPromptByIdResponse,
)
from tongsim_lite_protobuf.hri_pb2_grpc import HRIServiceStub
from .core import GrpcConnection
from .utils import safe_async_rpc, sdk_to_proto


def _parse_agent_state(state: AgentState) -> dict:
    result = {
        "sim_time": state.sim_time,
        "current_location": Vector3(state.location.x, state.location.y, state.location.z),
        "energy_value": state.existence_state.energy_value,
        "mood_value": state.existence_state.mood_value,
        "wealth_value": state.existence_state.wealth_value,
        "health_value": state.existence_state.health_value,
        "reputation_value": state.existence_state.reputation_value,
        "dialog_state": {
            "type": state.dialog_state.type,
            "content": state.dialog_state.content,
            "sender_id": state.dialog_state.sender_id,
            "receiver_id": state.dialog_state.receiver_id,
            "dialog_id": state.dialog_state.dialog_id,
            "is_on_talking": state.dialog_state.is_on_talking,
        },
    }
    if state.HasField("long_term_goal"):
        result["long_term_goal"] = state.long_term_goal
    if state.HasField("health_care"):
        care = state.health_care
        result["health_care"] = {
            "phase": care.phase, "episode": care.episode, "onset_at": care.onset_at,
            "admitted_at": care.admitted_at, "recovered_at": care.recovered_at,
            "helper_id": care.helper_id, "care_site": care.care_site,
            "assisting_until": care.assisting_until,
            "accompanied": care.accompanied,
            "getting_up": care.getting_up,
            "onset_location": (care.onset_location.x, care.onset_location.y, care.onset_location.z),
        }
    if hasattr(state, "service_venue") and state.HasField("service_venue"):
        result["service_venue"] = {"venue_id": state.service_venue.id, "venue_name": state.service_venue.name}
    if hasattr(state, "venue_directory") and state.HasField("venue_directory"):
        result["venue_directory"] = [
            {
                "venue_id": row.venue.id, "venue_name": row.venue.name, "product": row.product,
                "opening_hours": row.opening_hours, "is_open": row.is_open, "unit_price": row.unit_price,
                "energy": row.energy, "mood": row.mood, "health": row.health,
                "location_cm": (row.location.x, row.location.y, row.location.z),
            }
            for row in state.venue_directory.services
        ]
    if state.HasField("employment"):
        employment = state.employment
        status = "unemployed" if employment.seeking_work else "unmanaged"
        if employment.venue_id:
            status = "employed"
        result["employment"] = {
            "status": status,
            "job": employment.job,
            "venue_id": employment.venue_id,
            "venue_name": employment.venue_name,
            "seeking_work": employment.seeking_work,
            "decay_multiplier": employment.decay_multiplier,
            "job_openings": [
                {
                    "venue_id": offer.venue_id,
                    "job": offer.job,
                    "hourly_wage": offer.hourly_wage,
                    "vacancies": offer.vacancies,
                    "is_open": offer.is_open,
                    "can_start_shift": offer.can_start_shift,
                    "opening_hours": offer.opening_hours,
                    "location_cm": (offer.location.x, offer.location.y, offer.location.z),
                }
                for offer in employment.job_openings
            ],
        }
    return result


@dataclass
class AgentMovementConfig:
    sample_position: bool = False
    social_force_factor: float = 1.0
    goal_force_factor: float = 1.0
    obstacle_force_factor: float = 1.0
    other_force_factor: float = 1.0


@dataclass
class AgentStateConfig:
    energy_value: float = 100.0
    mood_value: float = 100.0
    wealth_value: float = 100.0
    health_value: float = 100.0
    reputation_value: float = 0.0


@dataclass
class AgentAbilityProfileConfig:
    physical: int = 0
    cognitive: int = 0
    social: int = 0
    service: int = 0
    professional: int = 0
    creativity: int = 0
    skill: str = ""


@dataclass
class AgentMotivationProfileConfig:
    work_life_balance: float = 0.5
    curiosity: float = 0.5
    social_tendency: float = 0.5
    prestige_motivation: float = 0.5
    self_actualization: float = 0.5
    social_contribution: float = 0.5


@dataclass
class AgentProfileConfig:
    type: int = 0
    skin: int = 0
    name: str = "Agent"
    group_id: int = -1
    role: str = ""
    education_level: int = 0
    ability: AgentAbilityProfileConfig | None = None
    motivation: AgentMotivationProfileConfig | None = None
    mbti: str = ""
    long_term_goal: str = ""
    autonomous_employment: bool = False


class HRIAPI:
    @staticmethod
    @safe_async_rpc(default=None)
    async def spawn_agent(
        conn: GrpcConnection,
        agent_id: int,
        transform: Transform,
        profile: AgentProfileConfig | None = None,
        movement: AgentMovementConfig | None = None,
        state: AgentStateConfig | None = None,
        timeout: float = 5.0,
        *,
        health_care: dict | None = None,
        reuse_resident: bool = False,
        resident_decay: dict | None = None,
    ) -> AgentSpawnResponse:
        """
        生成 Actor（若无 RL_Agent 标签，会在服务器端默认附加）。
        """
        stub = conn.get_stub(HRIServiceStub)
        profile = profile or AgentProfileConfig()
        movement = movement or AgentMovementConfig()
        state = state or AgentStateConfig()
        req = AgentSpawnRequest(
            agent_id=agent_id,
            type=profile.type,
            skin=profile.skin,
            name=profile.name,
            group_id=profile.group_id,
            social_force_factor=movement.social_force_factor,
            goal_force_factor=movement.goal_force_factor,
            obstacle_force_factor=movement.obstacle_force_factor,
            other_force_factor=movement.other_force_factor,
            sample_position=movement.sample_position,
            transform=sdk_to_proto(transform),
            existence_state=ExistenceState(
                energy_value=state.energy_value,
                mood_value=state.mood_value,
                wealth_value=state.wealth_value,
                health_value=state.health_value,
                reputation_value=state.reputation_value,
            ),
            role=profile.role,
            education_level=profile.education_level,
            mbti=profile.mbti,
            long_term_goal=profile.long_term_goal,
            autonomous_employment=profile.autonomous_employment,
            reuse_resident=reuse_resident,
        )
        if health_care is not None:
            req.health_care.CopyFrom(HealthCarePolicy(**health_care))
        if resident_decay is not None:
            req.resident_decay.CopyFrom(ResidentDecayPolicy(**resident_decay))
        if profile.ability is not None:
            ability = profile.ability
            req.ability_profile.CopyFrom(
                AgentAbilityProfile(
                    physical=ability.physical,
                    cognitive=ability.cognitive,
                    social=ability.social,
                    service=ability.service,
                    professional=ability.professional,
                    creativity=ability.creativity,
                    skill=ability.skill,
                )
            )
        if profile.motivation is not None:
            motivation = profile.motivation
            req.motivation_profile.CopyFrom(
                AgentMotivationProfile(
                    work_life_balance=motivation.work_life_balance,
                    curiosity=motivation.curiosity,
                    social_tendency=motivation.social_tendency,
                    prestige_motivation=motivation.prestige_motivation,
                    self_actualization=motivation.self_actualization,
                    social_contribution=motivation.social_contribution,
                )
            )
        resp = await stub.SpawnAgent(req, timeout=timeout)
        return resp

    @staticmethod
    @safe_async_rpc(default=None)
    async def request_health_aid(conn: GrpcConnection, helper_id: int, patient_id: int, episode: int,
                                 *, accompany: bool = False) -> bool | None:
        response = await conn.get_stub(HRIServiceStub).RequestHealthAid(
            RequestHealthAidRequest(helper_id=helper_id, patient_id=patient_id, episode=episode, accompany=accompany),
            timeout=3.0,
        )
        return response.success

    @staticmethod
    @safe_async_rpc(default=DeleteAgentResponse(success=False, message="RPC Failed"))
    async def delete_agent(
        conn: GrpcConnection,
        agent_id: int,
        timeout: float = 5.0,
    ) -> DeleteAgentResponse:
        """
        删除 Actor 通过 agent_id。
        """
        stub = conn.get_stub(HRIServiceStub)
        req = DeleteAgentRequest(agent_id=agent_id)
        resp = await stub.DeleteAgent(req, timeout=timeout)
        return resp

    @staticmethod
    @safe_async_rpc(default=None)
    async def update_agent_goal(
        conn: GrpcConnection,
        agent_id: int = -1,
        position: Vector3 = Vector3(0, 0, 0),
        reason_brief="",
        timeout: float = 5.0,
    ) -> UpdateAgentGoalReponse:
        """
        更新 Agent 的目标位置为当前任务目标位置。
        """
        stub = conn.get_stub(HRIServiceStub)
        req = UpdateAgentGoalRequest(
            agent_id=agent_id,
            position=sdk_to_proto(position),
            reason_brief=reason_brief,
        )
        resp = await stub.UpdateAgentGoal(req, timeout=timeout)
        return resp

    @staticmethod
    @safe_async_rpc(default=StopMoveResponse(success=False, message="RPC Failed"))
    async def stop_move(
        conn: GrpcConnection,
        agent_id: int,
        timeout: float = 5.0,
    ) -> StopMoveResponse:
        stub = conn.get_stub(HRIServiceStub)
        req = StopMoveRequest(agent_id=agent_id)
        resp = await stub.StopMove(req, timeout=timeout)
        return resp

    @staticmethod
    @safe_async_rpc(default=None)
    async def get_sim_time(
        conn: GrpcConnection,
        place_holed: int = 0,
        timeout: float = 5.0,
    ) -> GetSimTimeResponse:
        """
        获取当前仿真时间。
        """
        stub = conn.get_stub(HRIServiceStub)
        req = GetSimTimeRequest(
            place_hold=0,
        )
        resp = await stub.GetSimTime(req, timeout=timeout)
        return resp

    @staticmethod
    @safe_async_rpc(default=None)
    async def set_sim_time(
        conn: GrpcConnection,
        year: int = 2026,
        month: int = 1,
        day: int = 1,
        hour: int = 0,
        minute: int = 0,
        second: int = 0,
        timeout: float = 5.0,
    ) -> SetSimTimeResponse:
        """
        设置当前仿真时间。
        """
        stub = conn.get_stub(HRIServiceStub)
        req = SetSimTimeRequest(
            year=year,
            month=month,
            day=day,
            hour=hour,
            minute=minute,
            second=second,
        )
        resp = await stub.SetSimTime(req, timeout=timeout)
        return {"success": resp.success, "message": resp.message}

    @staticmethod
    @safe_async_rpc(default=None)
    async def set_sim_time_pause(
        conn: GrpcConnection,
        pause: bool = False,
        timeout: float = 5.0,
        *,
        time_scale: float | None = None,
    ) -> dict | None:
        """
        设置当前仿真时间是否停止。
        """
        stub = conn.get_stub(HRIServiceStub)
        req = SetSimTimePauseRequest(
            pause=pause,
        )
        if time_scale is not None:
            req.time_scale = time_scale
        resp = await stub.SetSimTimePause(req, timeout=timeout)
        result = {"success": resp.success, "message": resp.message}
        if time_scale is not None and resp.HasField("time_scale"):
            result["time_scale"] = resp.time_scale
        return result

    @staticmethod
    @safe_async_rpc(default=False)
    async def update_agent_long_term_goal(
        conn: GrpcConnection, agent_id: int, long_term_goal: str, timeout: float = 2.0,
    ) -> bool:
        """Update the resident's goal displayed in the observed NPC panel."""
        request = UpdateAgentLongTermGoalRequest(agent_id=agent_id, long_term_goal=long_term_goal)
        response = await conn.get_stub(HRIServiceStub).UpdateAgentLongTermGoal(request, timeout=timeout)
        return response.success

    @staticmethod
    @safe_async_rpc(default=None)
    async def get_agent_state(
        conn: GrpcConnection,
        agent_id: int = -1,
        timeout: float = 15.0,
        *,
        include_job_openings: bool = False,
        include_venue_directory: bool = False,
        include_service_venue: bool = False,
    ) -> dict | None:
        """
        获取 Agent 的状态信息。
        """
        stub = conn.get_stub(HRIServiceStub)

        req = GetAgentStateRequest(
            agent_id=agent_id,
            include_job_openings=include_job_openings,
        )
        if include_venue_directory:
            req.include_venue_directory = True
        if include_service_venue:
            req.include_service_venue = True
        resp: GetAgentStateResponse = await stub.GetAgentState(req, timeout=timeout)
        return _parse_agent_state(resp.state)

    @staticmethod
    @safe_async_rpc(default=None)
    async def get_agent_area_snapshot(
        conn: GrpcConnection,
        agent_id: int,
        max_bulletin_messages: int = 10,
        timeout: float = 5.0,
    ) -> dict | None:  # AgentAreaSnapshotResponse:
        """Read venue facts; max_bulletin_messages is retained for legacy servers.

        The current UE server ignores the bulletin limit.
        """
        stub = conn.get_stub(HRIServiceStub)
        req = AgentAreaSnapshotRequest(
            agent_id=agent_id, max_bulletin_messages=max_bulletin_messages
        )
        resp: AgentAreaSnapshotResponse = await stub.GetAgentAreaSnapshot(
            req, timeout=timeout
        )
        if resp is None:
            return {"success": False, "message": "Failed to get agent area snapshot"}
        result = {"success": resp.success, "message": resp.message, "meta_state": dict(resp.meta_state)}
        if hasattr(resp, "venue") and resp.HasField("venue"):
            result.update(venue_id=resp.venue.id, venue_name=resp.venue.name)
        return result

    @staticmethod
    @safe_async_rpc(default=LLMSpeakResponse(success=False, message="RPC Failed"))
    async def llm_speak(
        conn: GrpcConnection,
        agent_id: int,
        text: str,
        reason_brief="",
        timeout: float = 5.0,
    ) -> LLMSpeakResponse:
        stub = conn.get_stub(HRIServiceStub)
        req = LLMSpeakRequest(agent_id=agent_id, text=text, reason_brief=reason_brief)
        resp = await stub.LLMSpeak(req, timeout=timeout)
        return resp

    @staticmethod
    @safe_async_rpc(default=None)
    async def update_npc_message_display(
        conn: GrpcConnection,
        agent_id: int,
        send_text: str,
        receive_text: str,
        timeout: float = 2.0,
        *,
        conversations: list[dict] | None = None,
        resident_reputation: dict[str, int] | None = None,
    ) -> dict | None:
        """Update NPC chat display without invoking VR or body actions."""
        request = UpdateNpcMessageDisplayRequest(
            agent_id=agent_id, send_text=send_text, receive_text=receive_text,
        )
        if conversations is not None:
            request.chat_history.CopyFrom(
                NpcChatHistory(conversations=conversations, resident_reputation=resident_reputation)
            )
        response = await conn.get_stub(HRIServiceStub).UpdateNpcMessageDisplay(
            request, timeout=timeout
        )
        return {"success": response.success, "message": response.message}

    @staticmethod
    @safe_async_rpc(default=LLMRejectResponse(success=False, message="RPC Failed"))
    async def llm_reject(
        conn: GrpcConnection,
        agent_id: int,
        text: str,
        reason_brief="",
        timeout: float = 5.0,
    ) -> LLMRejectResponse:
        stub = conn.get_stub(HRIServiceStub)
        req = LLMRejectRequest(agent_id=agent_id, text=text, reason_brief=reason_brief)
        resp = await stub.LLMReject(req, timeout=timeout)
        return resp

    @staticmethod
    @safe_async_rpc(default=LLMAcceptResponse(success=False, message="RPC Failed"))
    async def llm_accept(
        conn: GrpcConnection,
        agent_id: int,
        text: str,
        reason_brief="",
        timeout: float = 5.0,
    ) -> LLMAcceptResponse:
        stub = conn.get_stub(HRIServiceStub)
        req = LLMAcceptRequest(agent_id=agent_id, text=text, reason_brief=reason_brief)
        resp = await stub.LLMAccept(req, timeout=timeout)
        return resp

    @staticmethod
    @safe_async_rpc(default={"success": False, "message": "RPC Failed", "sim_time": ""})
    async def stay_and_do_something(
        conn: GrpcConnection,
        agent_id: int,
        action: str,
        continue_time: float,
        quantity: int = 0,
        reason_brief="",
        job: str = "",
        timeout: float = 5.0,
        *,
        expected_venue_id: str = "",
        max_unit_price: float | None = None,
    ) -> dict | None:  # StayAndDoSomethingResponse:
        stub = conn.get_stub(HRIServiceStub)
        req = StayAndDoSomethingRequest(
            agent_id=agent_id,
            action=action,
            continue_time=continue_time,
            quantity=quantity,
            reason_brief=reason_brief,
            job=job,
        )
        if expected_venue_id:
            req.expected_venue_id = expected_venue_id
        if max_unit_price is not None:
            req.max_unit_price = max_unit_price
        resp = await stub.StayAndDoSomething(req, timeout=timeout)
        resp_dict = {
            "success": resp.success,
            "message": resp.message,
            "sim_time": resp.sim_time,
        }
        return resp_dict

    @staticmethod
    @safe_async_rpc(default={"success": False, "message": "RPC Failed", "sim_time": ""})
    async def lend_money_to_vr_character(
        conn: GrpcConnection,
        crowd_agent_id: int,
        vr_character_agent_id: int,
        amount: float,
        timeout: float = 5.0,
    ) -> dict | None:
        stub = conn.get_stub(HRIServiceStub)
        req = LendMoneyToVRCharacterRequest(
            crowd_agent_id=crowd_agent_id,
            vr_character_agent_id=vr_character_agent_id,
            amount=amount,
        )
        resp = await stub.LendMoneyToVRCharacter(req, timeout=timeout)
        return {
            "success": resp.success,
            "message": resp.message,
            "sim_time": resp.sim_time,
        }

    # @staticmethod
    # @safe_async_rpc(default=None)
    # async def stop_stay(
    #     conn: GrpcConnection,
    #     agent_id: int,
    #     timeout: float = 5.0,
    # ) -> dict | None:  # StopStayResponse:
    #     stub = conn.get_stub(HRIServiceStub)
    #     req = StopStayRequest(agent_id=agent_id)
    #     resp: StopStayResponse = await stub.StopStay(req, timeout=timeout)
    #     resp_dict = {
    #         "success": resp.success,
    #         "message": resp.message,
    #         "sim_time": resp.sim_time,
    #     }
    #     return resp_dict

    # @staticmethod
    # @safe_async_rpc(default=RequestDialogResponse(success=False, message="RPC Failed"))
    # async def request_dialog(
    #     conn: GrpcConnection,
    #     speaker_id: int,
    #     receiver_id: int,
    #     content: str,
    #     reason_brief: str,
    #     timeout: float = 5.0,
    # ) -> dict | None:  # RequestDialogResponse:
    #     stub = conn.get_stub(HRIServiceStub)
    #     req = RequestDialogRequest(
    #         speaker_id=speaker_id,
    #         receiver_id=receiver_id,
    #         text=content,
    #         reason_brief=reason_brief,
    #     )
    #     resp: RequestDialogResponse = await stub.DlgRequest(req, timeout=timeout)
    #     if not resp.success:
    #         return None
    #     return {"success": resp.success, "message": resp.message}

    @staticmethod
    @safe_async_rpc(default=DlgRequestResponse(success=False, message="RPC Failed"))
    async def dlg_request(
        conn: GrpcConnection,
        speaker_id: int,
        receiver_id: int,
        content: str,
        reason_brief: str,
        timeout: float = 5.0,
    ) -> DlgRequestResponse:
        stub = conn.get_stub(HRIServiceStub)
        req = DlgRequestRequest(
            speaker_id=speaker_id,
            receiver_id=receiver_id,
            content=content,
            reason_brief=reason_brief,
        )
        resp = await stub.DlgRequest(req, timeout=timeout)
        return resp

    @staticmethod
    @safe_async_rpc(default=DlgRejectResponse(success=False, message="RPC Failed"))
    async def dlg_reject(
        conn: GrpcConnection,
        speaker_id: int,
        receiver_id: int,
        content: str,
        reason_brief: str,
        timeout: float = 5.0,
    ) -> DlgRejectResponse:
        stub = conn.get_stub(HRIServiceStub)
        req = DlgRejectRequest(
            speaker_id=speaker_id,
            receiver_id=receiver_id,
            content=content,
            reason_brief=reason_brief,
        )
        resp = await stub.DlgReject(req, timeout=timeout)
        return resp

    @staticmethod
    @safe_async_rpc(default=DlgAcceptResponse(success=False, message="RPC Failed"))
    async def dlg_accept(
        conn: GrpcConnection,
        speaker_id: int,
        receiver_id: int,
        content: str,
        reason_brief: str,
        timeout: float = 5.0,
    ) -> DlgAcceptResponse:
        stub = conn.get_stub(HRIServiceStub)
        req = DlgAcceptRequest(
            speaker_id=speaker_id,
            receiver_id=receiver_id,
            content=content,
            reason_brief=reason_brief,
        )
        resp = await stub.DlgAccept(req, timeout=timeout)
        return resp

    @staticmethod
    @safe_async_rpc(default=DlgMessageResponse(success=False, message="RPC Failed"))
    async def dlg_message(
        conn: GrpcConnection,
        speaker_id: int,
        receiver_id: int,
        content: str,
        reason_brief: str,
        timeout: float = 5.0,
    ) -> DlgMessageResponse:
        stub = conn.get_stub(HRIServiceStub)
        req = DlgMessageRequest(
            speaker_id=speaker_id,
            receiver_id=receiver_id,
            content=content,
            reason_brief=reason_brief,
        )
        resp = await stub.DlgMessage(req, timeout=timeout)
        return resp

    @staticmethod
    @safe_async_rpc(default=DlgEndResponse(success=False, message="RPC Failed"))
    async def dlg_end(
        conn: GrpcConnection,
        speaker_id: int,
        receiver_id: int,
        content: str,
        reason_brief: str,
        timeout: float = 5.0,
    ) -> DlgEndResponse:
        stub = conn.get_stub(HRIServiceStub)
        req = DlgEndRequest(
            speaker_id=speaker_id,
            receiver_id=receiver_id,
            content=content,
            reason_brief=reason_brief,
        )
        resp = await stub.DlgEnd(req, timeout=timeout)
        return resp

    @staticmethod
    @safe_async_rpc(
        default=UpdateVenueDecisionResponse(success=False, message="RPC Failed")
    )
    async def update_venue_decision(
        conn: GrpcConnection,
        venue_id: str,
        target_employee_count: int,
        target_wage: float,
        target_price: float,
        bulletin_content: str = "",
        reason: str = "",
        timeout: float = 5.0,
        *,
        economy_snapshot: dict | None = None,
    ) -> UpdateVenueDecisionResponse:
        stub = conn.get_stub(HRIServiceStub)
        decision = VenueDecision(
            target_employee_count=target_employee_count,
            target_wage=target_wage,
            target_price=target_price,
            bulletin_content=bulletin_content,
        )
        if economy_snapshot is not None:
            from tongsim_lite_protobuf.hri_pb2 import ApplyVenueEconomyDecisionRequest

            guarded_request = ApplyVenueEconomyDecisionRequest(
                venue_id=venue_id,
                decision=decision,
                reason=reason,
                expected_base_price=economy_snapshot["base_price"],
                expected_wage=economy_snapshot["wage"],
                expected_fixed_balance=economy_snapshot["balance_is_fixed"],
            )
            return await stub.ApplyVenueEconomyDecision(guarded_request, timeout=timeout)
        req = UpdateVenueDecisionRequest(
            venue_id=venue_id,
            decision=decision,
            reason=reason,
        )
        resp = await stub.UpdateVenueDecision(req, timeout=timeout)
        return resp

    @staticmethod
    @safe_async_rpc(default=None)
    async def get_venue_decision_prompt_by_id(
        conn: GrpcConnection,
        venue_id: str,
        max_bulletin_messages: int = 10,
        timeout: float = 5.0,
        *,
        include_economy: bool = False,
    ) -> dict | None:
        """Read venue decision context with legacy bulletin fields preserved.

        The current UE server ignores max_bulletin_messages and returns an empty
        recent_bulletins list. Venue decision text remains in the venue description.
        """
        stub = conn.get_stub(HRIServiceStub)
        req = GetVenueDecisionPromptByIdRequest(
            venue_id=venue_id,
            max_bulletin_messages=max_bulletin_messages,
        )
        if include_economy:
            if not hasattr(req, "include_economy"):
                return {"success": False, "message": "Regenerate the HRI Python protobuf bindings for venue economy."}
            req.include_economy = True
        resp: GetVenueDecisionPromptByIdResponse = (
            await stub.GetVenueDecisionPromptById(req, timeout=timeout)
        )
        if resp is None:
            return None
        result = {
            "success": resp.success,
            "message": resp.message,
            "venue_id": resp.venue_id,
            "venue_name": resp.venue_name,
            "prompt": resp.prompt,
            "venue_state_description": resp.venue_state_description,
            "recent_bulletins": list(resp.recent_bulletins),
        }
        if include_economy and resp.HasField("economy"):
            result["economy"] = {
                descriptor.name: getattr(resp.economy, descriptor.name)
                for descriptor in resp.economy.DESCRIPTOR.fields
            }
        return result

    @staticmethod
    @safe_async_rpc(default=None)
    async def get_town_checkpoint(conn: GrpcConnection, timeout: float = 8.0) -> dict | None:
        """Request one coherent resident/venue sample. Old servers return only residents."""
        request = GetAllAgentStateRequest()
        if hasattr(request, "include_checkpoint"):
            request.include_checkpoint = True
        reply = await conn.get_stub(HRIServiceStub).GetAllAgentState(request, timeout=timeout)
        if not reply or not reply.success:
            return None
        extended = hasattr(reply, "venue_checkpoint_json") and reply.HasField("venue_checkpoint_json")
        return {
            "agents": [{"agent_id": row.agent_id, **_parse_agent_state(row)} for row in reply.agent_states],
            "town": json.loads(reply.venue_checkpoint_json) if extended else None,
            "time_scale": reply.checkpoint_time_scale if extended else None,
            "unsettled": reply.checkpoint_has_unsettled_actions if extended else None,
        }

    @staticmethod
    @safe_async_rpc(default=None)
    async def restore_town_checkpoint(conn: GrpcConnection, town: dict | None, residents: dict,
                                      timeout: float = 12.0) -> dict | None:
        """Restore jobs, health episodes and venue values after spawning in a paused town."""
        from tongsim_lite_protobuf.hri_pb2 import RestoreTownCheckpointRequest

        request = RestoreTownCheckpointRequest(venue_checkpoint_json=json.dumps(town) if town else "")
        for agent_id, state in residents.items():
            row = request.residents.add(agent_id=int(agent_id))
            row.location.x, row.location.y, row.location.z = state["current_location"]
            job = state.get("employment") or {}
            if job.get("venue_id"):
                row.employment.venue_id = job["venue_id"]
                row.employment.job = job["job"]
            if care := state.get("health_care"):
                for key in ("episode", "phase", "onset_at", "admitted_at", "recovered_at",
                            "helper_id", "care_site", "assisting_until", "accompanied"):
                    if key in care:
                        setattr(row.health_care, key, care[key])
                loc = row.health_care.onset_location
                loc.x, loc.y, loc.z = care.get("onset_location", (0, 0, 0))
        reply = await conn.get_stub(HRIServiceStub).RestoreTownCheckpoint(request, timeout=timeout)
        return {"success": reply.success, "message": reply.message}

    @staticmethod
    @safe_async_rpc(default=None)
    async def get_all_agent_state(
        conn: GrpcConnection,
        place_hold: int = 0,
        timeout: float = 15.0,
    ) -> list[dict] | None:
        """
        获取所有 Agent 的状态信息。
        """
        stub = conn.get_stub(HRIServiceStub)
        req = GetAllAgentStateRequest(place_hold=place_hold)
        resp: GetAllAgentStateResponse = await stub.GetAllAgentState(
            req, timeout=timeout
        )

        return [
            {"agent_id": agent_state.agent_id, **_parse_agent_state(agent_state)}
            for agent_state in resp.agent_states
        ]
