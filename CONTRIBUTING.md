# Contributing

Thanks for your interest in contributing to TongSIM.

## Development setup (Python SDK)

- Python: `>=3.12,<3.14`
- Recommended: [`uv`](https://docs.astral.sh/uv/)

```powershell
uv venv
uv sync --all-groups
```

## Lint / format

```powershell
uv run ruff check
uv run ruff format
```

## Protobuf (gRPC) code generation

After the first source checkout, generate the Python bindings before importing
the SDK or running examples. Repeat this step after changing `.proto` files or
when generated bindings are missing. Editable installation does not generate
these files automatically.

```powershell
uv run python scripts/generate_pb2.py
```

## Docs

The editable current documentation is in `docs/2.0/`. The archived 1.0
documentation is in `docs/1.0/`; its API pages are static snapshots and do not
read Python source. See [documentation maintenance](docs/README.md).

Build both versions and preview the version selector:

```powershell
uv run python scripts/build_docs.py --serve
```

Open `http://127.0.0.1:8000/`. This serves a complete static build; rerun the
command after changes. For live reload while editing only 2.0, use
`uv run mkdocs serve`; preview version switching with the complete build above.

## Pull requests

- Keep changes focused and include a clear description.
- If you add or change APIs, please update `docs/2.0/` accordingly.

By submitting a pull request, you agree that your contribution will be licensed under the terms in `LICENSE`.
