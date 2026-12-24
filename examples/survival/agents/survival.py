"""Survival decisions and physical-action completion handling."""

from __future__ import annotations

import asyncio
from typing import Any

from ..common.events import ActionFailEvent
from ..environment.actions import CORE_ACTIONS, call_action
from ..llm.parsing import bounded_number
from .prompts.survival import build_survival_prompt


class SurvivalBehavior:
    """Survival task methods used by SurvivalAgent."""

    def _prompt(self, state: dict, area_facts: str) -> str:
        return build_survival_prompt(self, state, area_facts)

    def parse_survival(self, decision: dict[str, Any]) -> tuple[str, dict] | None:
        action = str(decision.get("action") or "").strip().lower()
        arguments = decision.get("arguments")
        arguments = arguments if isinstance(arguments, dict) else {}
        if action not in CORE_ACTIONS:
            return None
        if action == "go_to":
            goal_id = str(arguments.get("goal_id") or "")
            if goal_id not in self.area_ids:
                return None
            kwargs = {"goal_id": goal_id}
        elif action in {"rest", "work"}:
            kwargs = {
                "continue_time": bounded_number(
                    arguments.get("continue_time"), 0.5, 0.25, 4.0
                )
            }
        else:
            kwargs = {
                "quantity": round(bounded_number(arguments.get("quantity"), 1, 1, 3))
            }
        kwargs["reason_brief"] = str(
            decision.get("reason_brief") or "Maintain survival needs."
        )[:200]
        return action, kwargs

    async def wait_for_restored_action(self) -> None:
        if self.agent_body.stay_watch:
            action = self.agent_body.stay_watch["stay_action"]
            self.active_action = action
            while True:
                event = await self.completions.get()
                if event.tool_name in {action, "agent_death"}:
                    break
            self.active_action = None
            self.log(
                "resumed_action_completion",
                action=action,
                success=not isinstance(event, ActionFailEvent),
                observation=event.tool_output,
            )

    async def survival_loop(self) -> None:
        turns = 0
        await self.wait_for_restored_action()
        while not self.dead and (
            self.args.max_actions == 0 or turns < self.args.max_actions
        ):
            await self.vr_idle.wait()
            epoch = self.vr_epoch
            state, facts = await self.world_io(self.observe)
            self.state, self.area_facts = state, facts
            if self.dead or not self.vr_idle.is_set() or epoch != self.vr_epoch:
                continue
            decision = await self.complete(self.llm, self._prompt(state, facts))
            if self.dead:
                break
            if not self.vr_idle.is_set() or epoch != self.vr_epoch:
                self.log(
                    "discarded_survival_plan",
                    reason="VR session changed during planning",
                )
                continue
            selected = self.parse_survival(decision)
            if selected is None:
                self.log("invalid_survival_response", decision=decision)
                await asyncio.sleep(1.0)
                continue
            action, kwargs = selected
            result = await self.world_io(
                call_action,
                self.actions[action],
                action,
                kwargs,
                str(state.get("current_time") or "unknown_time"),
                guard=lambda epoch=epoch: (
                    not self.dead and self.vr_idle.is_set() and epoch == self.vr_epoch
                ),
            )
            if result is None:
                continue
            turns += 1
            success, output, sim_time = result
            entry = {
                "turn": turns,
                "action": action,
                "arguments": kwargs,
                "success": success,
                "observation": output,
                "time": sim_time,
            }
            self.remember(entry)
            self.log("action_dispatch", **entry)
            if not success:
                await asyncio.sleep(0.5)
                continue
            self.active_action = action
            while True:
                event = await self.completions.get()
                if event.tool_name == "agent_death" or event.tool_name == action:
                    break
                self.log("unmatched_completion", tool_name=event.tool_name)
            self.active_action = None
            entry = {
                "turn": turns,
                "action": event.tool_name,
                "success": not isinstance(event, ActionFailEvent),
                "observation": event.tool_output,
                "time": event.time,
            }
            self.remember(entry)
            self.log("action_completion", **entry)
        self.log(
            "survival_stopped",
            turns=turns,
            reason="death" if self.dead else "action_limit",
        )
