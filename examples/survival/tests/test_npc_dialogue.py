"""Exercise reply limits through the inbox loop without UE or model requests."""

from __future__ import annotations

import asyncio
import unittest
from collections import OrderedDict
from types import SimpleNamespace
from unittest.mock import AsyncMock, Mock

from examples.survival.agents.npc_dialogue import NpcDialogueBehavior


class DialogueHarness(NpcDialogueBehavior):
    def __init__(self) -> None:
        self.agent_id = "1"
        self.agent_body = SimpleNamespace(profile=SimpleNamespace(friends=["2"]))
        self.state = {"current_time": "2026-01-01 12:00:00"}
        self.dead = False
        self.vr_epoch = 0
        self.vr_idle = asyncio.Event()
        self.vr_idle.set()
        self.npc_inbox = asyncio.Queue()
        self.npc_reply_busy = False
        self.npc_llm_lock = asyncio.Lock()
        self.npc_llm = object()
        self.thread_send_counts = OrderedDict()
        self.complete = AsyncMock(
            return_value={"should_send": True, "content": "I am at the store."}
        )
        self.dispatch = Mock(return_value=(True, "sent", "2026-01-01 12:00:00"))
        self.log = Mock()
        self.record_dialog = Mock()

    def social_prompt(self, incoming: dict | None = None) -> str:
        return "Reply to the incoming message."

    def _dispatch_npc_message(self, kwargs: dict, epoch: int):
        return self.dispatch(kwargs, epoch)


class NpcDialogueTests(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self) -> None:
        self.agent = DialogueHarness()
        self.loop_task = asyncio.create_task(self.agent.npc_loop())

    async def asyncTearDown(self) -> None:
        self.loop_task.cancel()
        await asyncio.gather(self.loop_task, return_exceptions=True)

    async def deliver(self, conversation_id: str, message_id: str = "message") -> None:
        self.agent.npc_inbox.put_nowait(
            {
                "sender_id": "2",
                "receiver_id": "1",
                "conversation_id": conversation_id,
                "message_id": message_id,
                "content": "Where are you?",
            }
        )
        await asyncio.wait_for(self.agent.npc_inbox.join(), timeout=2)

    async def test_exhausted_conversation_skips_model_and_send(self) -> None:
        self.agent.thread_send_counts["thread"] = 8
        await self.deliver("thread")
        self.agent.complete.assert_not_awaited()
        self.agent.dispatch.assert_not_called()
        self.agent.record_dialog.assert_called_once()
        self.assertFalse(self.agent.npc_reply_busy)

    async def test_eighth_success_is_sent_and_next_reply_is_skipped(self) -> None:
        self.agent.thread_send_counts["thread"] = 7
        await self.deliver("thread", "first")
        await self.deliver("thread", "second")
        self.agent.complete.assert_awaited_once()
        self.agent.dispatch.assert_called_once()
        self.assertEqual(self.agent.thread_send_counts["thread"], 8)

    async def test_failed_send_does_not_consume_budget(self) -> None:
        self.agent.thread_send_counts["thread"] = 7
        self.agent.dispatch.return_value = (False, "failed", "2026-01-01 12:00:00")
        await self.deliver("thread", "first")
        self.agent.dispatch.return_value = (True, "sent", "2026-01-01 12:00:00")
        await self.deliver("thread", "second")
        self.assertEqual(self.agent.complete.await_count, 2)
        self.assertEqual(self.agent.thread_send_counts["thread"], 8)

    async def test_new_conversation_has_its_own_budget(self) -> None:
        self.agent.thread_send_counts["old"] = 8
        await self.deliver("new")
        self.agent.dispatch.assert_called_once()
        self.assertEqual(self.agent.thread_send_counts["new"], 1)

    async def test_missing_conversation_id_uses_message_id_for_limit(self) -> None:
        self.agent.thread_send_counts["message"] = 8
        await self.deliver("")
        self.agent.complete.assert_not_awaited()


if __name__ == "__main__":
    unittest.main()
