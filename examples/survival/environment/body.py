"""Synchronous resident interface over an explicitly supplied TongSim connection."""

from __future__ import annotations

import copy
import json
import re
import threading
import time
import unicodedata
from typing import Any

import tongsim as ts

from ..agents.profile import AgentProfile
from ..common.types import response_success
from ..communication.bus import MessageBus
from .maps import SceneMap
from .persistence import RuntimeStore

# Legacy UE snapshot labels are wire values, not user-facing copy. Keep their
# Unicode escapes for compatibility until the server exposes structured fields.
_SNAPSHOT_FIELD_ALIASES = {
    "opening_hour": ("opening_hour", "Opening hours", "\u8425\u4e1a\u65f6\u95f4"),
    "open_status": (
        "open_status",
        "Currently open",
        "\u5f53\u524d\u662f\u5426\u5f00\u653e",
    ),
}


class AgentBody:
    def __init__(
        self,
        profile: AgentProfile,
        ue,
        scene_map: SceneMap,
        store: RuntimeStore,
        message_bus: MessageBus,
    ) -> None:
        self.profile = profile
        self.ue = ue
        self.scene_map = scene_map
        self.store = store
        self.message_bus = message_bus
        self.rpc_lock = threading.RLock()
        self.nav_watch = None
        self.stay_watch = None
        self.social_satisfaction_value = 60.0
        self.last_checkpoint = 0.0
        self.spawned = False
        self.area_by_id = copy.deepcopy(scene_map.areas)
        self.accessible_areas = list(self.area_by_id.values())
        self._last_area_action_effect_update = {}

    def sync_rpc(self, request):
        with self.rpc_lock:
            return self.ue.context.sync_run(request)

    def spawn(self, saved: dict | None = None) -> None:
        profile = self.profile
        if saved is None:
            saved = self.store.load().get(str(profile.agent_id), {})
        position = saved.get("current_location")
        area_id = saved.get("current_area_id")
        if area_id in self.scene_map.areas:
            position = [
                coordinate * 100.0 for coordinate in self.scene_map.sample_pos(area_id)
            ]
        elif not isinstance(position, list) or len(position) != 3:
            position = [
                coordinate * 100.0
                for coordinate in self.scene_map.sample_pos(profile.home_id)
            ]
        scores = saved.get("existence_state") or {}
        local = saved.get("local_state") or {}
        self.social_satisfaction_value = float(
            local.get("social_satisfaction_value", 60.0)
        )
        motivation = profile.motivation_profile
        response = self.sync_rpc(
            ts.HRIAPI.spawn_agent(
                self.ue.context.conn,
                agent_id=profile.agent_id,
                transform=ts.Transform(location=ts.Vector3(*position)),
                movement=ts.AgentMovementConfig(
                    goal_force_factor=profile.goal_force_factor,
                    other_force_factor=profile.other_force_factor,
                    sample_position=False,
                ),
                state=ts.AgentStateConfig(
                    **{
                        name: scores.get(name, getattr(profile, "init_" + name))
                        for name in (
                            "energy_value",
                            "mood_value",
                            "health_value",
                            "wealth_value",
                        )
                    }
                ),
                profile=ts.AgentProfileConfig(
                    type=profile.agent_type,
                    group_id=profile.group_id,
                    skin=profile.skin,
                    name=profile.name,
                    role=profile.role,
                    education_level=profile.education_level,
                    ability=ts.AgentAbilityProfileConfig(
                        physical=profile.physical,
                        cognitive=profile.cognitive,
                        social=profile.social,
                        service=profile.empathy,
                        professional=profile.professional,
                        creativity=profile.creativity,
                        skill=profile.skill,
                    ),
                    motivation=ts.AgentMotivationProfileConfig(
                        **{
                            name: getattr(motivation, name)
                            for name in (
                                "work_life_balance",
                                "curiosity",
                                "social_tendency",
                                "prestige_motivation",
                                "self_actualization",
                                "social_contribution",
                            )
                        }
                    ),
                    mbti=profile.mbti,
                    long_term_goal=profile.long_term_goal,
                ),
                timeout=20.0,
            )
        )
        if not response_success(response):
            raise RuntimeError(f"UE could not spawn agent {profile.agent_id}")
        self.spawned = True

    def get_local_state(self) -> dict[str, float]:
        return {"social_satisfaction_value": self.social_satisfaction_value}

    def adjust_social_satisfaction_value(self, delta: float) -> float:
        self.social_satisfaction_value = max(
            0.0, min(100.0, self.social_satisfaction_value + delta)
        )
        return self.social_satisfaction_value

    def save_state(self, state: dict[str, Any]) -> None:
        location = state.get("current_location")
        values = {
            key: state[key]
            for key in ("existence_state", "local_state", "current_area_id")
            if key in state
        }
        if location is not None:
            values["current_location"] = [float(location[index]) for index in range(3)]
        values["active_stay_action"] = (
            dict(self.stay_watch) if self.stay_watch else None
        )
        self.store.update(self.profile.agent_id, values, state.get("current_time"))

    def checkpoint(self, state: dict[str, Any]) -> None:
        now = time.monotonic()
        if now - self.last_checkpoint >= 5.0:
            self.save_state(state)
            self.last_checkpoint = now

    def get_state(self) -> dict[str, Any] | None:
        agent_state = self.sync_rpc(
            ts.HRIAPI.get_agent_state(self.ue.context.conn, self.profile.agent_id)
        )
        if not agent_state:
            return None
        current_location = agent_state.get("current_location") or [0.0, 0.0, 0.0]
        pos = (
            current_location[0] / 100.0,
            current_location[1] / 100.0,
            current_location[2] / 100.0,
        )
        current_area_id = self.scene_map.pos_to_area(pos)
        existence_state = {
            "energy_value": agent_state.get("energy_value", 0.0),
            "mood_value": agent_state.get("mood_value", 0.0),
            "wealth_value": agent_state.get("wealth_value", 0.0),
            "health_value": agent_state.get("health_value", 0.0),
            "social_satisfaction_value": self.social_satisfaction_value,
        }
        current_time = agent_state.get("sim_time") or "unknown_time"
        dialog_state = agent_state.get("dialog_state", {})
        return {
            "current_location": current_location,
            "current_area_id": current_area_id,
            "current_time": current_time,
            "existence_state": existence_state,
            "local_state": self.get_local_state(),
            "dialog_state": dialog_state,
        }

    def get_agent_area_snapshot(self) -> dict | None:
        return self.sync_rpc(
            ts.HRIAPI.get_agent_area_snapshot(
                self.ue.context.conn,
                int(self.profile.agent_id),
                timeout=5.0,
            )
        )

    @staticmethod
    def _stringify_area_snapshot_value(value: Any) -> str:
        if value is None or value == "":
            return ""
        if isinstance(value, str):
            return value.strip()
        try:
            return json.dumps(value, ensure_ascii=False)
        except Exception:
            return str(value)

    @staticmethod
    def _extract_interaction_actions(text: str) -> str:
        """Read the A/B/C action list independently of the server's locale."""
        match = re.search(
            r"(A\..*?;\s*B\..*?;\s*C\..*?;)",
            unicodedata.normalize("NFKC", text),
            flags=re.S,
        )
        if not match:
            return ""
        return " ".join(match.group(1).split())

    @classmethod
    def _extract_action_effect_str(cls, payload: Any) -> str:
        if isinstance(payload, dict):
            for key in ("action_effect_str", "action_effect", "action_info", "actions"):
                text = cls._stringify_area_snapshot_value(payload.get(key))
                if text:
                    return cls._extract_interaction_actions(text) or text
            for value in payload.values():
                text = cls._extract_action_effect_str(value)
                if text:
                    return text
        elif isinstance(payload, list):
            for item in payload:
                text = cls._extract_action_effect_str(item)
                if text:
                    return text
        elif isinstance(payload, str):
            return cls._extract_interaction_actions(payload)
        return ""

    @staticmethod
    def _extract_area_snapshot_field(text: str, field_name: str) -> str:
        aliases = _SNAPSHOT_FIELD_ALIASES.get(field_name, (field_name,))
        labels = "|".join(re.escape(label) for label in aliases)
        match = re.search(
            rf"(?:{labels})\s*:\s*([^;\n]+)",
            unicodedata.normalize("NFKC", str(text or "")),
            flags=re.I,
        )
        return match.group(1).strip() if match else ""

    def update_area_action_effect(
        self, current_area_id: str, area_snapshot: dict | None, current_time: str | None
    ) -> None:
        if (
            not current_area_id
            or not area_snapshot
            or (not area_snapshot.get("success", False))
        ):
            return
        area = self.area_by_id.get(current_area_id)
        if area is None:
            return
        snapshot_message = area_snapshot.get("message")
        snapshot_text = self._stringify_area_snapshot_value(snapshot_message)
        opening_hour = self._extract_area_snapshot_field(snapshot_text, "opening_hour")
        open_status = self._extract_area_snapshot_field(snapshot_text, "open_status")
        if opening_hour:
            area["opening_hour"] = opening_hour
        if open_status:
            area["open_status"] = (
                "open"
                if open_status.casefold() in {"yes", "true", "open", "1", "\u662f"}
                else "closed"
            )
        action_effect = self._extract_action_effect_str(snapshot_message)
        if not action_effect:
            return
        timestamp = current_time or "unknown_time"
        area["action_effect_source"] = "runtime_snapshot"
        area["action_effect_last_seen_time"] = timestamp
        if self._last_area_action_effect_update.get(current_area_id) == action_effect:
            return
        self._last_area_action_effect_update[current_area_id] = action_effect
        area["action_effect_str"] = f"[{timestamp}] {action_effect}"

    def stop_move(self):
        self.nav_watch = None
        self.sync_rpc(
            ts.HRIAPI.stop_move(
                self.ue.context.conn, agent_id=int(self.profile.agent_id), timeout=5.0
            )
        )
        return f"{self.profile.agent_id} movement stopped"
