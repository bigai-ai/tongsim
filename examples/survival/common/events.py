"""Framework-independent physical-action completion events."""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any


@dataclass(slots=True, kw_only=True)
class ActionEvent:
    tool_name: str
    time: str | None = None
    tool_kwargs: dict[str, Any] = field(default_factory=dict)
    tool_output: Any = None


@dataclass(slots=True, kw_only=True)
class ActionSuccessEvent(ActionEvent):
    """A physical action completed successfully."""


@dataclass(slots=True, kw_only=True)
class ActionFailEvent(ActionEvent):
    """An action that failed, was interrupted, or detected death."""
