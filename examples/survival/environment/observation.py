"""Read fresh resident state and bounded venue facts."""

from __future__ import annotations

from typing import Any


def observe(body) -> tuple[dict[str, Any], str]:
    state = body.get_state() or {}
    current_area = str(state.get("current_area_id") or "")
    snapshot = body.get_agent_area_snapshot()
    body.update_area_action_effect(
        current_area,
        snapshot if isinstance(snapshot, dict) else None,
        str(state.get("current_time") or "unknown_time"),
    )
    if isinstance(snapshot, dict):
        area_facts = str(snapshot.get("message") or "")
    else:
        area_facts = str(snapshot or "")
    return (state, area_facts[:1800])
