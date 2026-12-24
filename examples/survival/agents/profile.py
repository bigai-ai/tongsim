"""Serializable resident profiles, independent of the simulation connection."""

from __future__ import annotations

import json
import math
from dataclasses import asdict, dataclass, field, fields
from pathlib import Path
from typing import Any


@dataclass(slots=True)
class MotivationProfile:
    work_life_balance: float = 0.5
    curiosity: float = 0.5
    social_tendency: float = 0.5
    prestige_motivation: float = 0.5
    self_actualization: float = 0.5
    social_contribution: float = 0.5


@dataclass(slots=True)
class AgentProfile:
    agent_id: int
    name: str = "Agent"
    agent_type: int = 0
    skin: int = 0
    home_id: str = "Apartment"
    room_id: str | None = None
    role: str = ""
    work_place: str = ""
    skill: str = ""
    education_level: int = 0
    physical: int = 0
    cognitive: int = 0
    social: int = 0
    empathy: int = 0
    professional: int = 0
    creativity: int = 0
    mbti: str = "INTJ"
    long_term_goal: str = ""
    personality_description: str = ""
    hobbies: list[str] = field(default_factory=list)
    friends: list[str] = field(default_factory=list)
    init_energy_value: float = 100.0
    init_mood_value: float = 100.0
    init_health_value: float = 100.0
    init_wealth_value: float = 100.0
    group_id: int = -1
    goal_force_factor: float = 1.0
    other_force_factor: float = 1.0
    motivation_profile: MotivationProfile = field(default_factory=MotivationProfile)

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> AgentProfile:
        aliases = {
            "Edu": "education_level",
            "edu": "education_level",
            "Physical": "physical",
            "Cognitive": "cognitive",
            "Social": "social",
            "Empathy": "empathy",
            "Service": "empathy",
            "Professional": "professional",
            "Technical": "professional",
            "Creativity": "creativity",
            "type": "agent_type",
            "longtermgoal": "long_term_goal",
        }
        values = {aliases.get(key, key): value for key, value in data.items()}
        allowed = {item.name for item in fields(cls)}
        kwargs = {key: value for key, value in values.items() if key in allowed}
        identifier = values["agent_id"]
        if isinstance(identifier, bool) or not isinstance(identifier, int | str):
            raise ValueError("agent_id must be an integer or an integer string")
        kwargs["agent_id"] = int(identifier)
        if kwargs["agent_id"] < 0:
            raise ValueError("agent_id must be nonnegative")
        raw_friends = values.get("friends", [])
        if isinstance(raw_friends, str | int):
            raw_friends = [raw_friends]
        kwargs["friends"] = [str(key) for key in raw_friends]
        motivation = values.get("motivation_profile", values)
        if not isinstance(motivation, dict):
            raise ValueError("motivation_profile must be an object")
        kwargs["motivation_profile"] = MotivationProfile(
            **{
                item.name: float(motivation.get(item.name, 0.5))
                for item in fields(MotivationProfile)
            }
        )
        profile = cls(**kwargs)
        for item in fields(MotivationProfile):
            value = getattr(profile.motivation_profile, item.name)
            if not math.isfinite(value) or not 0 <= value <= 1:
                raise ValueError(f"Motivation {item.name} must be between 0 and 1")
        for name in ("energy", "mood", "health", "wealth"):
            value = float(getattr(profile, f"init_{name}_value"))
            if not math.isfinite(value) or value < 0:
                raise ValueError(f"Initial {name} must be finite and nonnegative")
        return profile

    def describe(self) -> str:
        return json.dumps(asdict(self), ensure_ascii=False)


def load_profiles(path: Path, agent_ids: list[str] | None = None) -> list[AgentProfile]:
    records = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(records, list) or not all(
        isinstance(row, dict) for row in records
    ):
        raise ValueError("Profiles must be a JSON array of objects")
    try:
        profiles = [AgentProfile.from_dict(row) for row in records]
    except (KeyError, TypeError) as exc:
        raise ValueError(
            "Each profile requires an integer agent_id and valid field types"
        ) from exc
    by_id = {str(profile.agent_id): profile for profile in profiles}
    if len(by_id) != len(profiles):
        raise ValueError("Profiles contain duplicate agent IDs")
    selected = agent_ids if agent_ids is not None else list(by_id)[:3]
    if not selected or len(set(selected)) != len(selected):
        raise ValueError("Select one or more distinct agent IDs")
    if missing := set(selected) - by_id.keys():
        raise ValueError(f"Unknown agent IDs: {sorted(missing)}")
    for key in selected:
        by_id[key].friends = [peer for peer in selected if peer != key]
    return [by_id[key] for key in selected]
