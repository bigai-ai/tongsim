"""NPC messaging policy and concurrent conversation handling."""

from __future__ import annotations

import asyncio
import json
import math
import re
import time
import uuid
from collections import OrderedDict
from dataclasses import dataclass
from typing import Any

from ..environment.actions import call_action
from .prompts.npc_dialogue import build_npc_prompt

# Bound successful sends per resident and NPC conversation, including its opener.
NPC_THREAD_MESSAGE_LIMIT = 8


def reply_conversation_id(incoming: dict) -> str:
    return str(incoming.get("conversation_id") or incoming.get("message_id") or "")


def normalize_text(value: Any) -> str:
    return " ".join(str(value).strip().split())


def is_defer_ack_text(text: Any) -> bool:
    normalized = normalize_text(text).casefold()
    return bool(normalized) and _has_any(normalized, DEFER_ACK_PATTERNS)


@dataclass(frozen=True)
class DialogueMessageClassification:
    """Local routing decision for an incoming dialog message."""

    response_need: str
    importance: str
    message_kind: str
    reason: str

    def as_record_extra(self) -> dict[str, str]:
        return {
            "response_need": self.response_need,
            "importance": self.importance,
            "classification_reason": self.reason,
        }


DEFER_ACK_PATTERNS = (
    "i am busy",
    "i'm busy",
    "reply later",
    "reply to you later",
    "get back to you later",
    "talk later",
    "chat later",
    "when you are free",
    "when you're free",
    "take your time",
)

HARD_URGENT_PATTERNS = (
    "help me now",
    "save me",
    "danger",
    "dangerous",
    "emergency",
    "urgent",
    "first aid",
    "cannot hold on",
    "can't hold on",
)

URGENT_REQUEST_PATTERNS = (
    "help immediately",
    "help right now",
    "need help now",
    "need help urgently",
    "need you now",
    "very urgent",
    "urgent help",
    "hurry",
)

HELP_PATTERNS = (
    "help me",
    "can you help",
    "could you help",
    "need your help",
    "please help",
)

MONEY_PATTERNS = (
    "borrow money",
    "repay money",
    "lend me",
    "loan me",
    "pay you back",
    "pay me back",
    "have repaid",
)

QUESTION_PATTERNS = (
    "what do you think",
    "do you know",
    "can you",
    "could you",
    "can i",
    "could i",
    "should i",
    "should we",
    "is there",
    "are there",
    "any advice",
    "any suggestions",
    "what should",
    "how do",
    "how can",
    "what about you",
    "how about you",
)

DECLINE_PATTERNS = (
    "not enough information",
    "insufficient information",
    "cannot offer advice",
    "can't offer advice",
    "cannot give advice",
    "can't give advice",
    "no reliable experience",
    "no advice for now",
    "cannot judge",
    "can't judge",
)

CLOSING_PATTERNS = (
    "leave it there",
    "talk another time",
    "speak later",
    "talk to you later",
    "end the conversation",
    "goodbye",
    "bye for now",
)

GREETING_PATTERNS = (
    "hello",
    "good morning",
    "good afternoon",
    "good evening",
    "hi",
    "hey",
)


def classify_incoming_dialog_message(
    text: Any,
    *,
    sender_message_kind: str = "",
    sender_reply_expectation: str = "",
) -> DialogueMessageClassification:
    """Classify an incoming message without an LLM call.

    The sender's tag is treated as a hint, not a source of truth. Explicit
    questions or urgent help requests still require a reply even if the sender
    accidentally marked the message as no-reply.
    """

    normalized = normalize_text(text).casefold()
    kind_hint = _clean_label(sender_message_kind)
    expectation_hint = _clean_label(sender_reply_expectation)
    if not normalized:
        return DialogueMessageClassification(
            response_need="none",
            importance="low",
            message_kind=kind_hint or "empty",
            reason="empty_text",
        )

    if is_defer_ack_text(normalized) or kind_hint == "busy_ack":
        return DialogueMessageClassification(
            response_need="none",
            importance="low",
            message_kind="busy_ack",
            reason="busy_ack",
        )

    if _looks_urgent(normalized):
        return DialogueMessageClassification(
            response_need="required",
            importance="urgent",
            message_kind="urgent",
            reason="urgent_keyword",
        )

    if _has_any(normalized, HELP_PATTERNS):
        return DialogueMessageClassification(
            response_need="required",
            importance="urgent",
            message_kind="help",
            reason="help_request",
        )

    if _has_any(normalized, MONEY_PATTERNS):
        return DialogueMessageClassification(
            response_need="required",
            importance="normal",
            message_kind="borrow",
            reason="money_request",
        )

    if _looks_like_question(normalized):
        if expectation_hint == "optional_reply":
            return DialogueMessageClassification(
                response_need="optional",
                importance="normal",
                message_kind="question",
                reason="explicit_question_optional_hint",
            )
        return DialogueMessageClassification(
            response_need="required",
            importance="normal",
            message_kind="question",
            reason="explicit_question",
        )

    return classify_message_hints(normalized, kind_hint, expectation_hint)


def classify_message_hints(
    normalized: str, kind_hint: str, expectation_hint: str
) -> DialogueMessageClassification:
    """Apply closing signals before considering the sender's optional tags."""
    if _has_any(normalized, DECLINE_PATTERNS):
        return DialogueMessageClassification(
            response_need="none",
            importance="low",
            message_kind="decline",
            reason="decline_without_question",
        )

    if _has_any(normalized, CLOSING_PATTERNS):
        return DialogueMessageClassification(
            response_need="none",
            importance="low",
            message_kind="closing",
            reason="closing_without_question",
        )

    if _looks_like_thanks_only(normalized):
        return DialogueMessageClassification(
            response_need="none",
            importance="low",
            message_kind="thanks",
            reason="thanks_only",
        )

    if expectation_hint == "no_reply":
        return DialogueMessageClassification(
            response_need="none",
            importance="low",
            message_kind=kind_hint or "other",
            reason="sender_no_reply_hint",
        )

    if expectation_hint == "expect_reply":
        return DialogueMessageClassification(
            response_need="optional",
            importance="normal",
            message_kind=kind_hint or "info_share",
            reason="sender_expect_reply_hint_optional_without_question",
        )

    if kind_hint in {"question", "help", "borrow", "repay"}:
        if expectation_hint == "optional_reply":
            return DialogueMessageClassification(
                response_need="optional",
                importance="normal",
                message_kind=kind_hint,
                reason="sender_kind_optional_reply_hint",
            )
        return DialogueMessageClassification(
            response_need="required",
            importance="normal",
            message_kind=kind_hint,
            reason="sender_kind_requires_reply",
        )

    if _has_any(normalized, GREETING_PATTERNS):
        return DialogueMessageClassification(
            response_need="optional",
            importance="low",
            message_kind="greeting",
            reason="greeting_optional",
        )

    return DialogueMessageClassification(
        response_need="optional",
        importance="normal",
        message_kind=kind_hint or "info_share",
        reason="default_optional",
    )


def _clean_label(value: Any) -> str:
    return str(value or "").strip().lower()


def _has_any(text: str, patterns: tuple[str, ...]) -> bool:
    # Word boundaries keep short greetings such as "hi" out of "this".
    return any(
        re.search(r"(?<!\w)" + re.escape(pattern) + r"(?!\w)", text)
        for pattern in patterns
    )


def _looks_like_question(text: str) -> bool:
    if "?" in text or _has_any(text, QUESTION_PATTERNS):
        return True
    return bool(
        re.match(
            r"(?:who|what|when|where|why|how|can|could|would|will|should|do|does|did|is|are)\b",
            text,
        )
    )


def _looks_urgent(text: str) -> bool:
    calm_markers = ("not urgent", "no rush", "no hurry", "take your time")
    hard_urgent_markers = HARD_URGENT_PATTERNS + URGENT_REQUEST_PATTERNS
    # Remove negated urgency phrases before looking for their individual words.
    urgency_text = text
    for marker in calm_markers:
        urgency_text = re.sub(
            r"(?<!\w)" + re.escape(marker) + r"(?!\w)", "", urgency_text
        )
    has_urgent_marker = _has_any(urgency_text, hard_urgent_markers)
    if _has_any(text, calm_markers) and not has_urgent_marker:
        return False
    if has_urgent_marker:
        return True
    return bool(
        re.search(
            r"\b(?:need|go|take|bring)\b.{0,30}\bhospital\b|\bhospital\b.{0,20}\b(?:help|urgent|danger)\b",
            text,
        )
    )


def _looks_like_thanks_only(text: str) -> bool:
    compact = re.sub(r"[^\w\s]", "", text)
    return " ".join(compact.split()) in {
        "thanks",
        "thank you",
        "thanks a lot",
        "many thanks",
        "okay thanks",
        "ok thanks",
        "understood",
        "got it",
        "okay",
        "ok",
        "sure",
        "yes",
    }


class NpcDialogueBehavior:
    """NPC task methods used by SurvivalAgent."""

    def social_prompt(self, incoming: dict | None = None) -> str:
        return build_npc_prompt(self, incoming)

    def should_plan_npc_reply(self, incoming: dict) -> bool:
        # Do not ask the model for a reply that cannot be sent.
        if self.npc_thread_limit_reached(reply_conversation_id(incoming)):
            return False
        classification = classify_incoming_dialog_message(
            incoming.get("content"),
            sender_message_kind=incoming.get("message_kind", ""),
            sender_reply_expectation=incoming.get("reply_expectation", ""),
        )
        return classification.response_need != "none"

    def npc_thread_limit_reached(self, conversation_id: str) -> bool:
        if self.thread_send_counts.get(conversation_id, 0) < NPC_THREAD_MESSAGE_LIMIT:
            return False
        self.log(
            "npc_send_skipped",
            reason="thread message limit",
            conversation_id=conversation_id,
        )
        return True

    async def send_npc(
        self,
        plan: dict,
        incoming: dict | None = None,
        *,
        epoch: int | None = None,
    ) -> bool | None:
        epoch = self.vr_epoch if epoch is None else epoch
        if plan.get("should_send") is not True:
            return False
        peer = (
            str(incoming["sender_id"])
            if incoming
            else str(plan.get("receiver_id") or "")
        )
        content = str(plan.get("content") or "").strip()[:600]
        if not content or peer == self.agent_id or "vr" in peer.lower():
            return False
        if incoming is None and peer not in self.agent_body.profile.friends:
            return False
        conversation_id = reply_conversation_id(incoming) if incoming else ""
        conversation_id = conversation_id or str(uuid.uuid4())
        if self.npc_thread_limit_reached(conversation_id):
            return False
        expectation = str(plan.get("reply_expectation") or "no_reply")
        if expectation not in {"expect_reply", "optional_reply", "no_reply"}:
            expectation = "no_reply"
        kwargs = {
            "receiver_id": peer,
            "content": content,
            "reason_brief": str(
                plan.get("reason_brief") or "Discuss the current situation."
            )[:200],
            "message_id": str(uuid.uuid4()),
            "conversation_id": conversation_id,
            "reply_to_message_id": (
                str(incoming.get("message_id") or "") if incoming else ""
            ),
            "message_kind": str(plan.get("message_kind") or "info_share"),
            "reply_expectation": expectation,
            "sim_time": str(self.state.get("current_time") or "unknown_time"),
        }

        # NPC delivery stays in Python and never waits on the UI/world I/O lock.
        result = await asyncio.to_thread(self._dispatch_npc_message, kwargs, epoch)
        if result is None:
            return None
        success, output, sim_time = result
        self.record_dialog(
            "out",
            "npc_message",
            sender_id=self.agent_id,
            **{key: value for key, value in kwargs.items() if key != "sim_time"},
            time=sim_time,
            success=success,
            tool_output=output,
        )
        if success:
            self.thread_send_counts[conversation_id] = (
                self.thread_send_counts.get(conversation_id, 0) + 1
            )
            self.thread_send_counts.move_to_end(conversation_id)
            while len(self.thread_send_counts) > 256:
                self.thread_send_counts.popitem(last=False)
        return success

    def _dispatch_npc_message(self, kwargs: dict, epoch: int):
        if self.dead or not self.vr_idle.is_set() or epoch != self.vr_epoch:
            return None
        return call_action(
            self.actions["npc_message"], "npc_message", kwargs, kwargs["sim_time"]
        )

    async def npc_loop(self) -> None:
        seen: OrderedDict[str, None] = OrderedDict()
        while True:
            incoming = await self.npc_inbox.get()
            try:
                if self.dead or str(incoming.get("receiver_id")) != self.agent_id:
                    continue
                message_id = str(incoming.get("message_id") or "")
                if message_id and message_id in seen:
                    continue
                if message_id:
                    seen[message_id] = None
                    if len(seen) > 512:
                        seen.popitem(last=False)
                self.record_dialog(
                    "in",
                    "npc_message",
                    **{
                        key: value
                        for key, value in incoming.items()
                        if key != "channel"
                    },
                    time=incoming.get("sim_time") or self.state.get("current_time"),
                )
                if not self.should_plan_npc_reply(incoming):
                    continue
                self.npc_reply_busy = True
                while not self.dead:
                    await self.vr_idle.wait()
                    epoch = self.vr_epoch
                    async with self.npc_llm_lock:
                        plan = await self.complete(
                            self.npc_llm, self.social_prompt(incoming)
                        )
                    if epoch != self.vr_epoch or not self.vr_idle.is_set():
                        continue  # Regenerate with fresh context after the VR session.
                    if await self.send_npc(plan, incoming, epoch=epoch) is None:
                        continue
                    break
            finally:
                self.npc_reply_busy = False
                self.npc_inbox.task_done()

    async def proactive_loop(self) -> None:
        if self.args.proactive_interval == 0:
            await asyncio.Future()
        # Stagger residents so the initial prompts do not all describe an empty inbox.
        resident_ids = sorted([self.agent_id, *self.agent_body.profile.friends])
        await asyncio.sleep(2.0 + resident_ids.index(self.agent_id) * 1.5)
        while True:
            await self.maybe_send_first_message()
            await asyncio.sleep(self.args.proactive_interval)

    async def maybe_send_first_message(self) -> None:
        if (
            self.dead
            or not self.state
            or not self.vr_idle.is_set()
            or not self.npc_inbox.empty()
            or self.npc_reply_busy
        ):
            return
        now = time.monotonic()
        eligible = [
            peer
            for peer in self.agent_body.profile.friends
            if now - self.last_proactive_at.get(peer, -math.inf)
            >= self.args.peer_cooldown
        ]
        if not eligible:
            return
        epoch = self.vr_epoch
        async with self.npc_llm_lock:
            if (
                self.npc_reply_busy
                or not self.vr_idle.is_set()
                or epoch != self.vr_epoch
            ):
                return
            prompt = (
                self.social_prompt()
                + f"\nFriends available for proactive messages (others are on cooldown): {json.dumps(eligible)}"
            )
            plan = await self.complete(self.npc_llm, prompt)
        peer = str(plan.get("receiver_id") or "")
        if (
            peer in eligible
            and epoch == self.vr_epoch
            and await self.send_npc(plan, epoch=epoch)
        ):
            self.last_proactive_at[peer] = time.monotonic()
