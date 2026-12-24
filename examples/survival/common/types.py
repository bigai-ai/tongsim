"""Shared result and callback types; simulation durations are in hours."""

from __future__ import annotations

from collections.abc import Callable
from typing import Any, NamedTuple


class ActionResult(NamedTuple):
    success: bool
    message: str
    sim_time: str = "unknown_time"


type Action = Callable[..., ActionResult | tuple[bool, str, str]]
type Message = dict[str, Any]


def response_value(response: Any, key: str, default=None):
    if response is None:
        return default
    if isinstance(response, dict):
        return response.get(key, default)
    return getattr(response, key, default)


def response_success(response: Any) -> bool:
    return bool(response_value(response, "success", False))
