# Documentation versions

| Version | Source | Configuration | Published path |
| --- | --- | --- | --- |
| 2.0 | `docs/2.0/` | `mkdocs.yml` | `/tongsim/2.0/` |
| 1.0 | `docs/1.0/` | `mkdocs-1.0.yml` | `/tongsim/1.0/` |

Both versions include English and Chinese. Chinese pages are published under
`<version>/zh/`. As before, pages without a Chinese translation use English.
The header selector preserves the language and opens the equivalent page when
available; otherwise it opens the selected version's home page.

## Build and preview

From the repository root:

```powershell
uv run python scripts/build_docs.py
uv run python scripts/build_docs.py --serve
```

The first command builds both versions with MkDocs strict validation and writes
the complete site to `public/`. The second also serves it at
`http://127.0.0.1:8000/`. It is a static preview: rerun after editing files.
Use `--port 8001` if needed. `uv run mkdocs serve` remains available for live
reload while editing 2.0 alone, but does not serve the other version.

In this local preview, the root URL redirects to 2.0. Previous unversioned page URLs redirect to their
2.0 equivalents, retaining query strings and anchors. Each version has its own
search index and sitemap.

## Publish 2.0 without changing main

The `Docs 2.0` workflow on branch `feat/human_agent_hybrid` publishes to the existing GitHub
Pages site without requiring changes or a merge to `main`. It first checks out
`main` into a separate directory and builds the original root site using main's
own dependencies and MkDocs configuration. It then adds this branch's documents
under `/tongsim/2.0/` and the archived documents under `/tongsim/1.0/`, preserving
the original root home page and URLs. The root does not redirect to 2.0 in this
deployment. The full combined `public/` directory is uploaded to GitHub Pages.

Push documentation changes to `feat/human_agent_hybrid` to trigger this workflow. Pull requests
only build; deployment requires the `feat/human_agent_hybrid` branch. GitHub Pages must use
GitHub Actions as its publishing source, and the `github-pages` environment must
allow deployments from `feat/human_agent_hybrid` if it restricts branches. Push the branch to the
GitHub repository hosting the existing Pages site.

Main's existing workflow remains unchanged. A later deployment from `main` can
replace the combined site and remove `/2.0/` and `/1.0/`; rerun `Docs 2.0` from
`feat/human_agent_hybrid` to restore them. Both workflows use the `pages` concurrency group, so
their deployments do not run simultaneously. The original root is rebuilt from
the current `main` revision on each 2.0 deployment, rather than copied from the
previous hosted output.

Shared header templates live in `docs/overrides/`, shared static assets in
`docs/shared/`, and build hooks in `scripts/docs_hooks.py`.

## Archived 1.0 APIs

1.0 was restored from commit
`7d1d98f058e1bfcbd18c3d38ce15f566831c1379`
(`Initialize by opensource TongSim project`). Its original MkDocs configuration
and Python source were used once to render the API references.

The 14 English/Chinese API pages that used `::: tongsim...` are now static
snapshots: rendered HTML inside Markdown files preserves signatures, docstrings,
parameter/return tables, cross-references, highlighted examples, and expandable
source excerpts. Front matter records `archive_revision` and `archive_toc` so
the original table of contents remains available. The API stylesheet is saved
as `docs/shared/extra/archive-api.css`.

There is no archived Python source package, build-time Git extraction, or
mkdocstrings handler in the 1.0 build. Updating current SDK code cannot change
these archived API pages. The embedded source excerpts are documentation only.
2.0 continues to generate its API reference from the current `src/` tree.

For standalone archive validation:

```powershell
uv run mkdocs build --strict -f mkdocs-1.0.yml
```

Keep 1.0 content frozen except for necessary link or presentation fixes.
