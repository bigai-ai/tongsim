"""Command-line parsing stays independent of UE and model connections."""

from __future__ import annotations

import argparse
import asyncio
import sys
from pathlib import Path

from ..common.config import RunConfig, load_config


def parse_args(argv: list[str] | None = None) -> RunConfig:
    parser = argparse.ArgumentParser(
        prog="python -m examples.survival",
        description="Run independent town survival agents.",
        epilog=(
            "Explicit CLI options override the selected JSON config. "
            "memory_limit, dialog_memory_limit, and poll_interval are JSON-only "
            "advanced settings. All intervals use real elapsed seconds."
        ),
    )
    parser.add_argument(
        "--config",
        type=Path,
        help="JSON config file; defaults to bundled configuration.",
    )
    parser.add_argument(
        "--agent-ids",
        nargs="+",
        help="One or more profile IDs; defaults to the first three.",
    )
    resume = parser.add_mutually_exclusive_group()
    resume.add_argument(
        "--resume",
        dest="resume",
        action="store_true",
        default=None,
        help=(
            "Restore residents from <output-dir>/runtime_state.json; "
            "also restore time and unfinished work/rest when managing the clock."
        ),
    )
    resume.add_argument(
        "--no-resume",
        dest="resume",
        action="store_false",
        help="Start from profile defaults and save a new runtime state.",
    )
    parser.add_argument(
        "--grpc-endpoint", help="UE gRPC address; default 127.0.0.1:5726."
    )
    parser.add_argument("--profiles", type=Path, help="Resident profile JSON file.")
    parser.add_argument("--maps-dir", type=Path, help="Scene map resource directory.")
    parser.add_argument(
        "--output-dir",
        type=Path,
        help="Parent of timestamped logs and runtime_state.json; default ./runs/survival.",
    )
    parser.add_argument(
        "--max-actions",
        type=int,
        help=(
            "Dispatch attempts per resident, including failed dispatches; "
            "default 0 means unlimited. Does not count chat messages."
        ),
    )
    parser.add_argument(
        "--proactive-interval",
        type=float,
        help=(
            "Seconds to wait after each proactive NPC contact check; default 30. "
            "0 disables initiating contacts, while incoming replies remain enabled."
        ),
    )
    parser.add_argument(
        "--peer-cooldown",
        type=float,
        help=(
            "Seconds after successfully initiating contact before this resident "
            "may initiate again to that peer; default 180. Replies are unaffected; "
            "0 removes this cooldown."
        ),
    )
    advanced = parser.add_argument_group("advanced clock control")
    advanced.add_argument(
        "--no-start-sim-time",
        action="store_true",
        default=None,
        help=(
            "Let an external controller manage time: skip startup clock pause, "
            "time restoration, unfinished-action restoration and unpause; "
            "also skip shutdown clock pause. Resident snapshots are still saved."
        ),
    )
    options = vars(parser.parse_args(argv))
    try:
        config = load_config(options.pop("config"))
        for key, value in options.items():
            if value is not None:
                setattr(
                    config,
                    key,
                    value.expanduser().resolve() if isinstance(value, Path) else value,
                )
        config.validate()
    except (ValueError, TypeError, KeyError, OSError) as exc:
        parser.error(str(exc))
    return config


def main(argv: list[str] | None = None) -> int:
    config = parse_args(argv)
    try:
        config.llm.validate()
        from .runner import run

        asyncio.run(run(config))
    except KeyboardInterrupt:
        return 130
    except (ValueError, RuntimeError, OSError) as exc:
        sys.stderr.write(f"survival: {exc}\n")
        return 1
    return 0
