"""Ordinary action callables; dispatch success is separate from action completion."""

from __future__ import annotations

import inspect
import math
from collections.abc import Callable
from typing import Any

import tongsim as ts
from tongsim.math import Vector3

from ..common.types import ActionResult, response_success, response_value
from .body import AgentBody
from .persistence import persist_stay_action

CORE_ACTIONS = ("go_to", "rest", "work", "consume")


def _result(response, description: str) -> ActionResult:
    success = response_success(response)
    prefix = "command_dispatch_success" if success else "command_dispatch_failed"
    return ActionResult(
        success,
        f"{prefix}: {description}; {response_value(response, 'message', '')}",
        str(response_value(response, "sim_time", "unknown_time") or "unknown_time"),
    )


class BodyActions:
    """Bind validated action functions to one resident's world connection."""

    def __init__(self, body: AgentBody) -> None:
        self.body = body

    def go_to(self, goal_id: str, reason_brief: str) -> ActionResult:
        if goal_id not in self.body.area_by_id:
            return ActionResult(
                False, f"command_dispatch_failed: unknown goal_id-{goal_id}"
            )
        goal = self.body.scene_map.sample_pos(goal_id)
        response = self.body.sync_rpc(
            ts.HRIAPI.update_agent_goal(
                self.body.ue.context.conn,
                self.body.profile.agent_id,
                position=Vector3(*(coordinate * 100.0 for coordinate in goal)),
                reason_brief=reason_brief,
            )
        )
        result = _result(response, f"go_to started, goal_id-{goal_id}, goal_p-{goal}")
        self.body.nav_watch = None
        if result.success:
            state = self.body.get_state() or {}
            location = state.get("current_location")
            distance = (
                math.dist(
                    tuple(float(location[index]) / 100.0 for index in range(3)), goal
                )
                if location is not None
                else 60.0
            )
            self.body.nav_watch = {
                "goal_id": goal_id,
                "goal_p": goal,
                "nav_begin_time": result.sim_time,
                "arrive_tolerance": 1.0,
                "stuck_tolerance": 0.01,
                "stuck_limit": 5,
                "stuck_check_interval": 60.0,
                "max_travel_hours": max(0.75, min(4.0, distance / 45.0 + 0.5)),
                "stuck_count": 0,
                "still_since": None,
                "last_pos": None,
            }
        return result

    def stay(
        self, action: str, continue_time: float, reason_brief: str, quantity: int = 0
    ) -> ActionResult:
        if not math.isfinite(continue_time) or continue_time <= 0:
            return ActionResult(
                False, "command_dispatch_failed: duration must be positive and finite"
            )
        self.body.stay_watch = None
        state = self.body.get_state() or {}
        response = self.body.sync_rpc(
            ts.HRIAPI.stay_and_do_something(
                self.body.ue.context.conn,
                agent_id=self.body.profile.agent_id,
                action=action,
                continue_time=continue_time,
                quantity=quantity,
                reason_brief=reason_brief,
                job=self.body.profile.role,
                timeout=5.0,
            )
        )
        result = _result(response, f"{action} for {continue_time:.2f} hours")
        if result.success:
            self.body.stay_watch = {
                "stay_begin_time": result.sim_time,
                "stay_action": action,
                "continue_time": continue_time,
                "area_id": state.get("current_area_id"),
            }
            if action == "consume":
                self.body.stay_watch["quantity"] = quantity
            persist_stay_action(self.body, self.body.stay_watch)
        return result

    def rest(self, continue_time: float, reason_brief: str) -> ActionResult:
        return self.stay("rest", continue_time, reason_brief)

    def work(self, continue_time: float, reason_brief: str) -> ActionResult:
        return self.stay("work", continue_time, reason_brief)

    def consume(self, quantity: int, reason_brief: str) -> ActionResult:
        if isinstance(quantity, bool) or not isinstance(quantity, int) or quantity <= 0:
            return ActionResult(
                False, "command_dispatch_failed: quantity must be a positive integer"
            )
        return self.stay("consume", 1.0 / 6.0, reason_brief, quantity)

    def reply_to_vr(
        self, rpc: Callable, receiver_id: str, content: str, reason_brief: str
    ) -> ActionResult:
        if "vr" not in receiver_id.lower():
            return ActionResult(
                False, "command_dispatch_failed: this action requires a VR receiver"
            )
        response = self.body.sync_rpc(
            rpc(
                self.body.ue.context.conn,
                agent_id=self.body.profile.agent_id,
                text=content,
                reason_brief=reason_brief,
                timeout=5.0,
            )
        )
        return _result(response, f"VR reply to {receiver_id}")

    def dlg_accept(
        self, receiver_id: str, content: str, reason_brief: str
    ) -> ActionResult:
        return self.reply_to_vr(
            ts.HRIAPI.llm_accept, receiver_id, content, reason_brief
        )

    def dlg_reject(
        self, receiver_id: str, content: str, reason_brief: str
    ) -> ActionResult:
        return self.reply_to_vr(
            ts.HRIAPI.llm_reject, receiver_id, content, reason_brief
        )

    def dlg_message(
        self, receiver_id: str, content: str, reason_brief: str
    ) -> ActionResult:
        return self.reply_to_vr(ts.HRIAPI.llm_speak, receiver_id, content, reason_brief)

    def npc_message(
        self,
        receiver_id: str,
        content: str,
        reason_brief: str,
        message_id: str = "",
        conversation_id: str = "",
        reply_to_message_id: str = "",
        message_kind: str = "",
        reply_expectation: str = "",
        sim_time: str = "unknown_time",
    ) -> ActionResult:
        if not content.strip() or "vr" in receiver_id.lower():
            return ActionResult(
                False,
                "command_dispatch_failed: NPC receiver and nonempty content required",
                sim_time,
            )
        result = self.body.message_bus.dispatch_npc_message(
            sender_id=self.body.profile.agent_id,
            receiver_id=receiver_id,
            content=content,
            reason_brief=reason_brief,
            message_id=message_id or None,
            conversation_id=conversation_id or None,
            reply_to_message_id=reply_to_message_id or None,
            message_kind=message_kind,
            reply_expectation=reply_expectation,
            sim_time=sim_time,
        )
        return ActionResult(result.success, result.message, sim_time)

    def lend_money_to_someone(
        self, receiver_id: str, amount: float, reason_brief: str
    ) -> ActionResult:
        if not math.isfinite(amount) or amount <= 0 or "vr" not in receiver_id.lower():
            return ActionResult(
                False, "command_dispatch_failed: invalid loan amount or VR receiver"
            )
        try:
            receiver = int(receiver_id.split("_")[0])
        except ValueError:
            return ActionResult(
                False,
                "command_dispatch_failed: VR receiver must include its numeric entity ID",
            )
        response = self.body.sync_rpc(
            ts.HRIAPI.lend_money_to_vr_character(
                self.body.ue.context.conn,
                crowd_agent_id=self.body.profile.agent_id,
                vr_character_agent_id=receiver,
                amount=amount,
                timeout=5.0,
            )
        )
        return _result(response, f"lend {amount} to {receiver_id}")

    def not_lend_money_to_someone(
        self, receiver_id: str, reason_brief: str
    ) -> ActionResult:
        state = self.body.get_state() or {}
        return ActionResult(
            True,
            f"decision_logged: do not lend to {receiver_id}; {reason_brief}",
            state.get("current_time", "unknown_time"),
        )


def make_actions(body: AgentBody) -> dict[str, Callable]:
    actions = BodyActions(body)
    return {
        name: getattr(actions, name)
        for name in (
            *CORE_ACTIONS,
            "npc_message",
            "dlg_accept",
            "dlg_reject",
            "dlg_message",
            "lend_money_to_someone",
            "not_lend_money_to_someone",
        )
    }


def call_action(
    action: Callable,
    action_name: str,
    arguments: Any,
    fallback_time: str = "unknown_time",
) -> ActionResult:
    if not isinstance(arguments, dict):
        return ActionResult(
            False,
            f"command_dispatch_failed: invalid kwargs for {action_name}",
            fallback_time,
        )
    try:
        signature = inspect.signature(action)
        accepts_extra = any(
            parameter.kind == inspect.Parameter.VAR_KEYWORD
            for parameter in signature.parameters.values()
        )
        kwargs = (
            arguments
            if accepts_extra
            else {
                key: value
                for key, value in arguments.items()
                if key in signature.parameters
            }
        )
        result = action(**kwargs)
    except Exception as exc:
        return ActionResult(
            False,
            f"command_dispatch_failed: {action_name}: {type(exc).__name__}: {exc}",
            fallback_time,
        )
    if not isinstance(result, tuple) or len(result) != 3:
        return ActionResult(
            False,
            f"command_dispatch_failed: malformed output from {action_name}",
            fallback_time,
        )
    success, message, sim_time = result
    sim_time = str(sim_time or fallback_time)
    if sim_time.lower() in {"unknown_time", "unknown", "none", "unknow_time"}:
        sim_time = fallback_time
    return ActionResult(bool(success), str(message), sim_time)
