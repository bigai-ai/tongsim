"""Thread-safe, in-process NPC delivery scoped to one runner."""

from __future__ import annotations

import asyncio
import threading
import uuid
from dataclasses import dataclass
from datetime import UTC, datetime
from typing import Any


@dataclass(frozen=True, slots=True)
class NpcMessageInbox:
    """Registered Python-side inbox for one running NPC agent."""

    loop: asyncio.AbstractEventLoop
    queue: asyncio.Queue


@dataclass(frozen=True, slots=True)
class NpcMessageDispatchResult:
    """Result returned by the synchronous npc message dispatcher."""

    success: bool
    message: str
    payload: dict[str, Any] | None = None


class MessageBus:
    def __init__(self) -> None:
        self.inboxes: dict[str, NpcMessageInbox] = {}
        self.lock = threading.RLock()

    def register_npc_message_inbox(
        self,
        agent_id: str | int,
        loop: asyncio.AbstractEventLoop,
        queue: asyncio.Queue,
    ) -> None:
        """Expose an agent inbox to npc_message_tool.

        Tools may run from worker threads, so dispatch uses loop.call_soon_threadsafe
        instead of touching the asyncio.Queue directly.
        """

        with self.lock:
            self.inboxes[str(agent_id)] = NpcMessageInbox(loop=loop, queue=queue)

    def unregister_npc_message_inbox(
        self,
        agent_id: str | int,
        queue: asyncio.Queue | None = None,
    ) -> None:
        """Remove a registered inbox when an agent runner exits."""

        with self.lock:
            current = self.inboxes.get(str(agent_id))
            if current is None:
                return
            if queue is not None and current.queue is not queue:
                return
            self.inboxes.pop(str(agent_id), None)

    def dispatch_npc_message(
        self,
        *,
        sender_id: str | int,
        receiver_id: str | int,
        content: str,
        reason_brief: str,
        sim_time: str = "unknown_time",
        message_id: str | None = None,
        conversation_id: str | None = None,
        reply_to_message_id: str | None = None,
        message_kind: str = "",
        reply_expectation: str = "",
        channel: str = "npc_message",
    ) -> NpcMessageDispatchResult:
        """Send an agent-to-agent message through the in-process Python bus."""

        receiver_key = str(receiver_id)
        with self.lock:
            inbox = self.inboxes.get(receiver_key)

        if inbox is None:
            return NpcMessageDispatchResult(
                success=False,
                message=f"receiver {receiver_key} is not registered in npc message bus",
            )

        message_key = str(message_id or str(uuid.uuid4()))
        conversation_key = str(conversation_id or message_key)
        payload = {
            "message_id": message_key,
            "conversation_id": conversation_key,
            "reply_to_message_id": str(reply_to_message_id or ""),
            "sender_id": str(sender_id),
            "receiver_id": receiver_key,
            "content": content,
            "reason_brief": reason_brief,
            "sim_time": sim_time or "unknown_time",
            "message_kind": str(message_kind or ""),
            "reply_expectation": str(reply_expectation or ""),
            "channel": channel,
            "created_at_wall_time": datetime.now(UTC).isoformat(),
        }

        def _put() -> None:
            inbox.queue.put_nowait(payload)

        try:
            inbox.loop.call_soon_threadsafe(_put)
        except RuntimeError as exc:
            return NpcMessageDispatchResult(
                success=False,
                message=(
                    f"receiver {receiver_key} inbox loop is unavailable: "
                    f"{type(exc).__name__}: {exc}"
                ),
                payload=payload,
            )

        return NpcMessageDispatchResult(
            success=True,
            message=f"npc message {message_key} dispatched to {receiver_key}",
            payload=payload,
        )
