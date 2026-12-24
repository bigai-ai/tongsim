"""Physical-action completion, arrival, and navigation failure detection."""

from __future__ import annotations

import math
from datetime import datetime
from typing import Any

from ..common.events import ActionFailEvent, ActionSuccessEvent
from .persistence import clear_persisted_stay_action


def _normalize_area_id(area_id: Any) -> str:
    return "".join(ch.lower() for ch in str(area_id or "") if ch.isalnum())


def parse_sim_time(value: Any) -> datetime | None:
    try:
        return datetime.strptime(str(value), "%Y-%m-%d (%A) %H:%M:%S")
    except (TypeError, ValueError):
        return None


def current_area_matches_goal(
    agent_state: dict,
    current_pos: tuple[float, float, float],
    goal_id: str,
) -> tuple[bool, str]:
    current_area_id = agent_state.get("current_area_id", "Path")
    return _normalize_area_id(current_area_id) == _normalize_area_id(goal_id), str(
        current_area_id
    )


def poll_stay_success(
    agent_body,
    agent_state: dict,
) -> ActionSuccessEvent | None:
    stay_watch = agent_body.stay_watch
    stay_begin_time = parse_sim_time(stay_watch.get("stay_begin_time"))
    now = parse_sim_time(agent_state.get("current_time"))
    if stay_begin_time is None or now is None:
        return None

    continue_time_hours = float(stay_watch.get("continue_time", 0))
    elapsed_seconds = (now - stay_begin_time).total_seconds() - 120.0
    if elapsed_seconds < continue_time_hours * 3600:
        return None

    agent_body.stay_watch = None
    clear_persisted_stay_action(agent_body)
    return ActionSuccessEvent(
        time=agent_state.get("current_time", "unknown_time"),
        tool_name=stay_watch.get("stay_action"),
        tool_kwargs={
            "action": stay_watch.get("stay_action"),
            "continue_time": round(continue_time_hours, 2),
        },
        tool_output={
            "type": "stay_success",
            "elapsed_hours": round(elapsed_seconds / 3600.0, 2),
        },
    )


def poll_navigation(body, state: dict[str, Any]):
    """Same arrival, time-limit, and stuck checks as the single ReAct runner."""
    watch = body.nav_watch
    location = state.get("current_location")
    if not watch or not location:
        return None
    # HRI returns a glm.vec3: integer indexing works, slicing does not.
    current_pos = tuple(float(location[index]) / 100.0 for index in range(3))
    distance = math.dist(current_pos, watch["goal_p"])
    success = distance <= watch["arrive_tolerance"]
    reason = "distance is within tolerance" if success else ""
    now = parse_sim_time(state.get("current_time"))
    if not reason and now is not None:
        begin = parse_sim_time(watch.get("nav_begin_time"))
        limit = watch.get("max_travel_hours")
        if (
            begin is not None
            and isinstance(limit, int | float)
            and (now - begin).total_seconds() >= float(limit) * 3600
        ):
            reason = "max travel time exceeded"
        since = watch.get("still_since")
        if not reason and since is None:
            watch.update(still_since=now, last_pos=current_pos)
        elif (
            not reason
            and (now - since).total_seconds() >= watch["stuck_check_interval"]
        ):
            moved = math.dist(current_pos, watch["last_pos"])
            watch["stuck_count"] = (
                watch["stuck_count"] + 1 if moved <= watch["stuck_tolerance"] else 0
            )
            watch.update(still_since=now, last_pos=current_pos)
            if watch["stuck_count"] >= watch["stuck_limit"]:
                success, _ = current_area_matches_goal(
                    state, current_pos, watch["goal_id"]
                )
                reason = "stuck limit reached; checked current area"
    if not reason:
        return None
    body.stop_move()
    event_type = ActionSuccessEvent if success else ActionFailEvent
    return event_type(
        time=state.get("current_time"),
        tool_name="go_to",
        tool_kwargs={"goal_id": watch["goal_id"]},
        tool_output={"distance": distance, "reason": reason},
    )
