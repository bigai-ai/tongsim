"""Atomic runtime snapshots shared by residents in one simulation session."""

from __future__ import annotations

import json
import math
import os
import tempfile
import threading
from pathlib import Path
from typing import Any

from ..common.types import response_success


class RuntimeStore:
    def __init__(self, path: Path, *, resume: bool = False) -> None:
        self.path = path
        self._fresh = not resume
        self.lock = threading.RLock()

    def load(self) -> dict[str, Any]:
        with self.lock:
            if self._fresh:
                return {}
            try:
                data = json.loads(self.path.read_text(encoding="utf-8"))
            except FileNotFoundError:
                return {}
            except (ValueError, UnicodeError) as exc:
                raise ValueError(f"Invalid runtime snapshot: {self.path}") from exc
            if not isinstance(data, dict):
                raise ValueError(f"Runtime snapshot must be an object: {self.path}")
            if any(
                not isinstance(value, dict)
                for key, value in data.items()
                if key != "current_time"
            ):
                raise ValueError("Runtime snapshot agent entries must be objects")
            return data

    def update(
        self, agent_id: int, values: dict[str, Any], sim_time: str | None = None
    ) -> None:
        with self.lock:
            snapshot = self.load()
            state = snapshot.setdefault(str(agent_id), {})
            state.update(values)
            if sim_time and sim_time != "unknown_time":
                snapshot["current_time"] = sim_time
            self.path.parent.mkdir(parents=True, exist_ok=True)
            temporary = None
            try:
                with tempfile.NamedTemporaryFile(
                    mode="w", encoding="utf-8", dir=self.path.parent, delete=False
                ) as stream:
                    temporary = Path(stream.name)
                    json.dump(snapshot, stream, ensure_ascii=False, indent=2)
                    stream.flush()
                    os.fsync(stream.fileno())
                os.replace(temporary, self.path)
                self._fresh = False
            finally:
                if temporary is not None:
                    temporary.unlink(missing_ok=True)


def persist_stay_action(body, watch: dict) -> None:
    body.store.update(
        body.profile.agent_id, {"active_stay_action": dict(watch) or None}
    )


def clear_persisted_stay_action(body) -> None:
    persist_stay_action(body, {})


def restore_sim_time(body) -> None:
    import tongsim as ts

    from .navigation import parse_sim_time

    value = body.store.load().get("current_time")
    if not value:
        return
    moment = parse_sim_time(value)
    if moment is None:
        raise ValueError("Snapshot current_time is not a valid simulation timestamp")
    response = body.sync_rpc(
        ts.HRIAPI.set_sim_time(
            body.ue.context.conn,
            year=moment.year,
            month=moment.month,
            day=moment.day,
            hour=moment.hour,
            minute=moment.minute,
            second=moment.second,
            timeout=5.0,
        )
    )
    if not response_success(response):
        raise RuntimeError("UE rejected the saved simulation time")


def start_sim_time(body) -> None:
    import tongsim as ts

    response = body.sync_rpc(
        ts.HRIAPI.set_sim_time_pause(body.ue.context.conn, pause=False)
    )
    if not response_success(response):
        raise RuntimeError("UE could not start simulation time")


def pause_sim_time(body) -> None:
    import tongsim as ts

    response = body.sync_rpc(
        ts.HRIAPI.set_sim_time_pause(body.ue.context.conn, pause=True)
    )
    if not response_success(response):
        raise RuntimeError("UE could not pause simulation time")


def restore_stay_action(body, saved: dict, saved_time: str | None) -> dict:
    """Reissue unfinished work/rest after the world clock and resident are restored."""
    from .actions import BodyActions
    from .navigation import parse_sim_time

    watch = saved.get("active_stay_action") or {}
    if not isinstance(watch, dict):
        clear_persisted_stay_action(body)
        return {"status": "invalid"}
    action = watch.get("stay_action")
    clear_persisted_stay_action(body)
    if action not in {"work", "rest"}:
        return {"status": "replan", "action": action}
    begin = parse_sim_time(watch.get("stay_begin_time"))
    moment = parse_sim_time(saved_time)
    duration = watch.get("continue_time")
    if (
        begin is None
        or moment is None
        or moment < begin
        or isinstance(duration, bool)
        or not isinstance(duration, int | float)
        or not math.isfinite(duration)
        or duration <= 0
    ):
        return {"status": "invalid", "action": action}
    remaining = duration - (moment - begin).total_seconds() / 3600.0
    if remaining <= 0:
        return {"status": "expired", "action": action}
    area_id = watch.get("area_id") or saved.get("current_area_id")
    if area_id not in body.scene_map.areas:
        return {"status": "invalid_area", "action": action}
    state = body.get_state() or {}
    if state.get("current_area_id") != area_id:
        return {"status": "area_mismatch", "action": action}
    result = BodyActions(body).stay(action, remaining, "Resume saved action")
    return {
        "status": "resumed" if result.success else "rejected",
        "action": action,
        "remaining_hours": round(remaining, 2),
        "message": result.message,
    }
