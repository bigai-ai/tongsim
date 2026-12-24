"""Configuration paths are resolved relative to the selected config file."""

from __future__ import annotations

import json
import math
import os
from dataclasses import dataclass, field, fields
from pathlib import Path
from urllib.parse import urlsplit

PACKAGE_ROOT = Path(__file__).resolve().parents[1]
DEFAULT_CONFIG = PACKAGE_ROOT / "configs/default.json"


@dataclass(slots=True)
class LLMConfig:
    model: str = ""
    base_url: str = "http://127.0.0.1:8000/v1"
    api_key: str = field(default="", repr=False)
    temperature: float = 0.7
    max_tokens: int = 1024
    timeout: float = 60.0

    def validate(self) -> None:
        self.validate_types()
        if not self.model.strip():
            raise ValueError("Set SURVIVAL_MODEL or llm.model in the config")
        url = urlsplit(self.base_url)
        if (
            url.scheme not in {"http", "https"}
            or not url.netloc
            or url.username
            or url.password
            or url.query
            or url.fragment
        ):
            raise ValueError(
                "llm.base_url must be an HTTP(S) base URL without credentials or query"
            )
        if not _finite_number(self.timeout) or self.timeout <= 0:
            raise ValueError("llm.timeout must be positive and finite")
        if not _finite_number(self.temperature) or self.temperature < 0:
            raise ValueError("llm.temperature must be finite and nonnegative")
        if (
            isinstance(self.max_tokens, bool)
            or not isinstance(self.max_tokens, int)
            or self.max_tokens <= 0
        ):
            raise ValueError("llm.max_tokens must be positive")

    def validate_types(self) -> None:
        for name in ("model", "base_url", "api_key"):
            if not isinstance(getattr(self, name), str):
                raise ValueError(f"llm.{name} must be a string")


@dataclass
class RunConfig:
    agent_ids: list[str] | None = None
    profiles: Path = PACKAGE_ROOT / "configs/profiles.json"
    maps_dir: Path = PACKAGE_ROOT / "assets/maps"
    output_dir: Path = field(default_factory=lambda: Path.cwd() / "runs/survival")
    grpc_endpoint: str = "127.0.0.1:5726"
    resume: bool = False
    max_actions: int = 0
    memory_limit: int = 12
    dialog_memory_limit: int = 40
    proactive_interval: float = 30.0
    peer_cooldown: float = 180.0
    poll_interval: float = 0.2
    no_start_sim_time: bool = False
    llm: LLMConfig = field(default_factory=LLMConfig)

    @property
    def runtime_state_path(self) -> Path:
        return self.output_dir / "runtime_state.json"

    def validate(self) -> None:
        for name in (
            "memory_limit",
            "dialog_memory_limit",
            "poll_interval",
        ):
            value = getattr(self, name)
            if not _finite_number(value) or value <= 0:
                raise ValueError(f"{name} must be positive and finite")
        for name in ("max_actions", "proactive_interval", "peer_cooldown"):
            value = getattr(self, name)
            if not _finite_number(value) or value < 0:
                raise ValueError(f"{name} must be finite and nonnegative")
        for name in (
            "max_actions",
            "memory_limit",
            "dialog_memory_limit",
        ):
            value = getattr(self, name)
            if isinstance(value, bool) or not isinstance(value, int):
                raise ValueError(f"{name} must be an integer")
        for name in ("resume", "no_start_sim_time"):
            if not isinstance(getattr(self, name), bool):
                raise ValueError(f"{name} must be a boolean")
        self.validate_selection()
        self.validate_paths()

    def validate_paths(self) -> None:
        for name in ("profiles", "maps_dir", "output_dir"):
            if not isinstance(getattr(self, name), Path):
                raise ValueError(f"{name} must be a filesystem path")
        if not isinstance(self.grpc_endpoint, str) or not self.grpc_endpoint.strip():
            raise ValueError("grpc_endpoint must be a nonempty string")

    def validate_selection(self) -> None:
        if self.agent_ids is not None:
            if not isinstance(self.agent_ids, list) or not self.agent_ids:
                raise ValueError("agent_ids must be a nonempty array")
            self.agent_ids = [str(key) for key in self.agent_ids]
            if len(set(self.agent_ids)) != len(self.agent_ids):
                raise ValueError("Select distinct agent IDs")


def _finite_number(value) -> bool:
    return (
        isinstance(value, int | float)
        and not isinstance(value, bool)
        and math.isfinite(value)
    )


def load_config(path: Path | None = None) -> RunConfig:
    config_path = (path or DEFAULT_CONFIG).expanduser().resolve()
    data = json.loads(config_path.read_text(encoding="utf-8"))
    if not isinstance(data, dict):
        raise ValueError("Config must be a JSON object")
    allowed = {item.name for item in fields(RunConfig)}
    if unknown := data.keys() - allowed:
        raise ValueError(f"Unknown config fields: {sorted(unknown)}")
    raw_llm = data.pop("llm", {})
    if not isinstance(raw_llm, dict):
        raise ValueError("llm must be an object")
    allowed_llm = {item.name for item in fields(LLMConfig)}
    if unknown := raw_llm.keys() - allowed_llm:
        raise ValueError(f"Unknown llm fields: {sorted(unknown)}")
    llm = LLMConfig(**raw_llm)
    for attr, variable in (
        ("model", "SURVIVAL_MODEL"),
        ("base_url", "SURVIVAL_BASE_URL"),
        ("api_key", "SURVIVAL_API_KEY"),
    ):
        if variable in os.environ:
            setattr(llm, attr, os.environ[variable])
    for name in ("profiles", "maps_dir", "output_dir"):
        if data.get(name) is not None:
            candidate = Path(data[name]).expanduser()
            data[name] = (
                candidate if candidate.is_absolute() else config_path.parent / candidate
            ).resolve()
    config = RunConfig(**data, llm=llm)
    config.grpc_endpoint = os.getenv("SURVIVAL_GRPC_ENDPOINT", config.grpc_endpoint)
    config.validate()
    return config
