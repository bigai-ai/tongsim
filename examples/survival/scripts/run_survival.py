#!/usr/bin/env python3
"""Launch survival agents directly from an IDE or as a Python module."""

import sys
from pathlib import Path


def main(argv: list[str] | None = None) -> int:
    """Use the shared CLI, including when launched outside the repository root."""
    if not __package__:
        # Direct file execution adds this directory, not the package root, to sys.path.
        sys.path.insert(0, str(Path(__file__).resolve().parents[3]))

    from examples.survival.runtime.cli import main as cli_main

    return cli_main(argv)


if __name__ == "__main__":
    raise SystemExit(main())
