"""Configuration contract checks that do not connect to UE or a model."""

from __future__ import annotations

import contextlib
import io
import json
import tempfile
import unittest
from pathlib import Path

from examples.survival.common.config import RunConfig, load_config
from examples.survival.runtime.cli import parse_args


class ConfigTests(unittest.TestCase):
    def setUp(self) -> None:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.directory = Path(temporary.name).resolve()
        self.config_path = self.directory / "run.json"
        self.write_config({})

    def write_config(self, values: dict) -> None:
        self.config_path.write_text(json.dumps(values), encoding="utf-8")

    def test_json_only_settings_and_output_location(self) -> None:
        self.write_config(
            {
                "output_dir": "experiment",
                "memory_limit": 20,
                "dialog_memory_limit": 60,
                "poll_interval": 0.5,
            }
        )
        config = parse_args(["--config", str(self.config_path)])
        self.assertEqual(config.memory_limit, 20)
        self.assertEqual(config.dialog_memory_limit, 60)
        self.assertEqual(config.poll_interval, 0.5)
        self.assertEqual(
            config.runtime_state_path,
            self.directory / "experiment" / "runtime_state.json",
        )

    def test_common_cli_options_override_json(self) -> None:
        self.write_config({"max_actions": 2, "peer_cooldown": 180})
        config = parse_args(
            [
                "--config",
                str(self.config_path),
                "--max-actions",
                "20",
                "--proactive-interval",
                "0",
                "--peer-cooldown",
                "0",
                "--resume",
                "--no-start-sim-time",
            ]
        )
        self.assertEqual(config.max_actions, 20)
        self.assertEqual(config.proactive_interval, 0)
        self.assertEqual(config.peer_cooldown, 0)
        self.assertTrue(config.resume)
        self.assertTrue(config.no_start_sim_time)

    def test_removed_json_fields_are_rejected(self) -> None:
        for field, value in (
            ("max_thread_messages", 8),
            ("log_dir", "logs"),
            ("state_path", "snapshot.json"),
        ):
            with self.subTest(field=field):
                self.write_config({field: value})
                with self.assertRaisesRegex(ValueError, "Unknown config fields"):
                    load_config(self.config_path)

    def test_removed_cli_options_are_rejected(self) -> None:
        for option in (
            "--max-thread-messages",
            "--log-dir",
            "--state-path",
            "--memory-limit",
            "--dialog-memory-limit",
            "--poll-interval",
        ):
            with self.subTest(option=option), contextlib.redirect_stderr(io.StringIO()):
                with self.assertRaises(SystemExit) as result:
                    parse_args(["--config", str(self.config_path), option, "1"])
                self.assertEqual(result.exception.code, 2)

    def test_history_and_polling_values_are_validated(self) -> None:
        for field, invalid in (
            ("memory_limit", 0),
            ("memory_limit", 1.5),
            ("dialog_memory_limit", -1),
            ("poll_interval", 0),
            ("poll_interval", float("inf")),
        ):
            with self.subTest(field=field, value=invalid):
                config = RunConfig(**{field: invalid})
                with self.assertRaises(ValueError):
                    config.validate()


if __name__ == "__main__":
    unittest.main()
