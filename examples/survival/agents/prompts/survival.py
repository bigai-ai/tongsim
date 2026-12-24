"""Four-action survival decision prompt."""

from __future__ import annotations

import json


def build_survival_prompt(agent, state: dict, area_facts: str) -> str:
    profile = agent.agent_body.profile
    recent_memory = list(agent.memory)
    return f"""You are a town resident choosing exactly one immediate survival action.
Only choose from: go_to, rest, work, consume. Do not use wait. Conversation runs separately from survival decisions.

Rules:
- Preserve health, energy, mood, and enough money for necessities.
- work is only valid at your own work_place: {profile.work_place!r}.
- rest does not restore energy, mood, or health; consume is the direct recovery action when the current place supports it.
- go_to.goal_id must be one of the listed area IDs.
- Use failed or repeated recent actions as evidence and avoid repeating an action that just failed for the same reason.
- Return JSON only. Do not include reasoning or markdown.

Profile: role={profile.role!r}, home={profile.home_id!r}, work_place={profile.work_place!r}
State: {json.dumps(state, ensure_ascii=False, default=str)}
Current area facts: {area_facts or "No area facts available."}
Recent action memory: {json.dumps(recent_memory, ensure_ascii=False, default=str)}
Recent private NPC/VR dialog: {agent.dialog_context()}
Use relevant information and commitments, but verify claims against current world facts. Failed outgoing messages were not delivered.
Valid area IDs: {json.dumps(agent.area_ids, ensure_ascii=False)}

Return exactly this shape:
{{"action":"go_to|rest|work|consume","arguments":{{}},"reason_brief":"short English reason"}}
Argument requirements:
- go_to: {{"goal_id":"one valid area ID"}}
- rest/work: {{"continue_time": 0.5 to 4.0}}
- consume: {{"quantity": 1 to 3}}
"""
