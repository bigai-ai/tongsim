"""One JSON record per line in the console and each agent's log file."""

from __future__ import annotations

import json
import logging
import sys
from pathlib import Path
from typing import Any


def create_logger(path: Path) -> logging.Logger:
    path.parent.mkdir(parents=True, exist_ok=True)
    logger = logging.Logger(f"survival.{path.stem}", logging.INFO)
    for handler in (
        logging.StreamHandler(sys.stdout),
        logging.FileHandler(path, encoding="utf-8"),
    ):
        handler.setFormatter(logging.Formatter("%(message)s"))
        logger.addHandler(handler)
    return logger


def _round_durations(value: Any, key: str = "") -> Any:
    """Round displayed durations without changing runtime or snapshot values."""
    if isinstance(value, dict):
        return {name: _round_durations(item, name) for name, item in value.items()}
    if isinstance(value, list | tuple):
        return [_round_durations(item, key) for item in value]
    if isinstance(value, float) and (
        key == "continue_time" or key.endswith(("_hours", "_seconds"))
    ):
        return round(value, 2)
    return value


def log_record(logger: logging.Logger, record: dict[str, Any]) -> None:
    logger.info(json.dumps(_round_durations(record), ensure_ascii=False, default=str))


def close_logger(logger: logging.Logger) -> None:
    for handler in tuple(logger.handlers):
        handler.close()
        logger.removeHandler(handler)
