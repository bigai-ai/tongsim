"""VR handshake, interruption, session-scoped lending, and repayment."""

from __future__ import annotations

import asyncio
import json
import math

from ..common.events import ActionFailEvent
from ..environment.actions import call_action
from .prompts.vr_dialogue import (
    build_borrow_detection_prompt,
    build_loan_prompt,
    build_vr_prompt,
)


class VrDialogueBehavior:
    """VR task methods used by SurvivalAgent."""

    def route_vr(self, state: dict) -> None:
        dialog = state.get("dialog_state") or {}
        dialog_id = str(dialog.get("dialog_id") or "")
        if not dialog_id or dialog_id == self.last_dialog_id:
            return
        self.last_dialog_id = dialog_id
        kind = str(dialog.get("type") or "").lower()
        peer = str(dialog.get("sender_id") or "")
        if kind not in {"user_interrupt", "user_message", "dialog_end", "repay_money"}:
            return
        if "vr" not in peer.lower():
            self.log(
                "ignored_world_dialog", reason="NPCs use Python bus", sender_id=peer
            )
            return
        if kind == "user_interrupt":
            self.vr_epoch += 1
            self.vr_pending_peer = peer
            self.vr_idle.clear()
            self.vr_session = []
        elif kind == "repay_money":
            # UE has already transferred the money; interrupt and replan from the updated state.
            self.vr_epoch += 1
            self.vr_idle.clear()
            self.vr_peer = self.vr_pending_peer = ""
        elif kind == "dialog_end":
            if peer not in {self.vr_peer, self.vr_pending_peer}:
                return
            self.vr_epoch += 1
        event = {
            "kind": kind,
            "speaker_id": peer,
            "content": str(dialog.get("content") or ""),
            "time": state.get("current_time"),
            "dialog_id": dialog_id,
            "epoch": self.vr_epoch,
        }
        if kind in {"user_interrupt", "user_message"} and peer in {
            self.vr_peer,
            self.vr_pending_peer,
        }:
            self.vr_session.append(dict(event))
        if kind == "dialog_end":
            event["session"] = list(self.vr_session)
            event["accepted"] = peer == self.vr_peer
            # Close intake immediately, including while a loan RPC is pending.
            # A second end event must not transfer the same loan again.
            self.vr_peer = self.vr_pending_peer = ""
        self.vr_inbox.put_nowait(event)

    async def vr_loop(self) -> None:
        while True:
            event = await self.vr_inbox.get()
            try:
                if self.dead:
                    continue
                kind, peer, epoch = event["kind"], event["speaker_id"], event["epoch"]
                self.record_dialog("in", "vr", **event)
                is_request = kind == "user_interrupt"
                if is_request:
                    await self.interrupt_body_for_vr(epoch)
                if epoch != self.vr_epoch:
                    continue
                handlers = {
                    "dialog_end": self.finish_vr_dialog,
                    "repay_money": self.handle_vr_repayment,
                }
                if kind in handlers:
                    await handlers[kind](event)
                    continue
                if kind == "user_message" and peer != self.vr_peer:
                    self.log(
                        "vr_message_ignored",
                        reason="no accepted session",
                        sender_id=peer,
                    )
                    continue
                await self.reply_to_vr(event)
            finally:
                self.vr_inbox.task_done()

    async def reply_to_vr(self, event: dict) -> None:
        kind, peer, epoch = event["kind"], event["speaker_id"], event["epoch"]
        is_request = kind == "user_interrupt"
        prompt = build_vr_prompt(self, event)
        plan = await self.complete(self.vr_llm, prompt)
        if epoch != self.vr_epoch or self.dead:
            return
        accepting = is_request and plan.get("decision") == "accept"
        tool_name = (
            ("dlg_accept" if accepting else "dlg_reject")
            if is_request
            else "dlg_message"
        )
        kwargs = {
            "receiver_id": peer,
            "content": str(
                plan.get("content")
                or (
                    "Hello, go ahead."
                    if accepting
                    else "Sorry, I cannot talk right now."
                )
            )[:600],
            "reason_brief": str(plan.get("reason_brief") or "Respond to the VR user.")[
                :200
            ],
        }
        result = await self.world_io(
            call_action,
            self.actions[tool_name],
            tool_name,
            kwargs,
            str(self.state.get("current_time") or "unknown_time"),
            guard=lambda epoch=epoch: not self.dead and epoch == self.vr_epoch,
        )
        if result is None:
            return
        success, output, sim_time = result
        if success and epoch == self.vr_epoch:
            self.vr_session.append(
                {
                    "kind": tool_name,
                    "content": kwargs["content"],
                    "sender_id": self.agent_id,
                }
            )
        self.record_dialog(
            "out",
            "vr",
            sender_id=self.agent_id,
            **kwargs,
            kind=tool_name,
            time=sim_time,
            success=success,
            tool_output=output,
        )
        if is_request and epoch == self.vr_epoch:
            self._finish_vr_request(peer, accepting and success)

    async def finish_vr_dialog(self, event: dict) -> None:
        epoch = event["epoch"]
        try:
            if event["accepted"]:
                await self.decide_vr_loan(event)
        except Exception as exc:
            self.log("vr_loan_error", error=f"{type(exc).__name__}: {exc}")
        finally:
            self._close_vr_session(epoch)
        self.log("vr_session_ended", sender_id=event["speaker_id"])

    async def decide_vr_loan(self, event: dict) -> None:
        history = json.dumps(
            [*event["session"], {"kind": "dialog_end", "content": event["content"]}],
            ensure_ascii=False,
            default=str,
        )
        # Only this session may trigger a loan; older requests must not be replayed.
        detection = await asyncio.to_thread(
            self.vr_llm.complete, build_borrow_detection_prompt(history)
        )
        epoch = event["epoch"]
        if (
            str(detection).strip().upper() != "YES"
            or epoch != self.vr_epoch
            or self.dead
        ):
            return
        state = await self.world_io(self.agent_body.get_state)
        prompt = build_loan_prompt(self, event, history, state)
        plan = await self.complete(self.vr_llm, prompt)
        result = await self.world_io(
            self._dispatch_vr_loan,
            plan,
            event["speaker_id"],
            guard=lambda: not self.dead and epoch == self.vr_epoch,
        )
        if result is not None:
            tool_name, kwargs, (success, output, sim_time) = result
            self.record_dialog(
                "out",
                "vr_money",
                kind=tool_name,
                sender_id=self.agent_id,
                **kwargs,
                success=success,
                tool_output=output,
                time=sim_time,
            )

    def _dispatch_vr_loan(self, plan: dict, peer: str) -> tuple:
        # Refresh cash inside the same world lock as dispatch; the LLM may have
        # been running while simulation time and the resident's balance changed.
        state = self.agent_body.get_state() or {}
        self.state = state
        try:
            amount = float(plan.get("amount", 0))
            cash = float((state.get("existence_state") or {}).get("wealth_value", 0))
        except (TypeError, ValueError):
            amount, cash = 0.0, 0.0
        reason = str(plan.get("reason_brief") or "No valid lending decision.")[:200]
        tool_name = "not_lend_money_to_someone"
        kwargs = {"receiver_id": peer, "reason_brief": reason}
        if plan.get("action") == "lend_money_to_someone":
            if not math.isfinite(amount) or amount <= 0 or not math.isfinite(cash):
                kwargs["reason_brief"] = "Invalid loan amount or cash balance."
            elif amount > cash:
                kwargs["reason_brief"] = (
                    "Insufficient available cash for the requested loan."
                )
            else:
                tool_name = "lend_money_to_someone"
                kwargs["amount"] = amount
        result = call_action(
            self.actions[tool_name],
            tool_name,
            kwargs,
            str(state.get("current_time") or "unknown_time"),
        )
        return tool_name, kwargs, result

    async def handle_vr_repayment(self, event: dict) -> None:
        epoch = event["epoch"]
        try:
            await self.interrupt_body_for_vr(epoch, "interrupted by VR repayment")
            state = await self.world_io(self.agent_body.get_state)
            if state:
                self.state = state
            self.remember(
                {
                    "action": "repay_money",
                    "sender_id": event["speaker_id"],
                    "observation": event["content"],
                    "time": event["time"],
                    "success": True,
                }
            )
            self.log(
                "vr_repayment_received",
                sender_id=event["speaker_id"],
                content=event["content"],
            )
        finally:
            # The UE event reports a completed transfer; never transfer again.
            self._close_vr_session(epoch)

    def _close_vr_session(self, epoch: int) -> None:
        if epoch == self.vr_epoch:
            self.vr_peer = self.vr_pending_peer = ""
            self.vr_session = []
            self.vr_idle.set()

    def _finish_vr_request(self, peer: str, accepted: bool) -> None:
        self.vr_pending_peer = ""
        self.vr_peer = peer if accepted else ""
        if not accepted:
            self.vr_idle.set()

    async def interrupt_body_for_vr(
        self, epoch: int, reason: str = "interrupted by VR dialog request"
    ) -> None:
        stopped = await self.world_io(
            self.reset_motion_and_stay_state,
            guard=lambda: not self.dead and epoch == self.vr_epoch,
        )
        if not stopped:
            return
        # Stopped watchers will never produce an arrival/stay completion. Wake
        # the survival loop explicitly, and discard old physical completions so
        # they cannot finish a later action with the same name.
        while not self.completions.empty():
            event = self.completions.get_nowait()
            if event.tool_name == "agent_death":
                self.completions.put_nowait(event)
                return
        if self.active_action is not None:
            self.completions.put_nowait(
                ActionFailEvent(
                    time=self.state.get("current_time", "unknown_time"),
                    tool_name=self.active_action,
                    tool_kwargs={},
                    tool_output={"reason": reason},
                )
            )
        self.log("vr_body_interrupted", action=self.active_action)
