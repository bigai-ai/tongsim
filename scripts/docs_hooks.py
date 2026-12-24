"""Shared assets, archived API navigation, and links between documentation versions."""

import posixpath
import html
import json
from pathlib import Path
from urllib.parse import urlsplit

from mkdocs.structure.files import File
from mkdocs.structure.toc import AnchorLink, TableOfContents

ROOT = Path(__file__).resolve().parents[1]
VERSIONS = ("2.0", "1.0")


def on_post_build(config):
    """Keep moved documentation URLs working in both languages and local previews."""
    if config.extra["docs_version"] != "2.0":
        return
    for language in ("", "zh"):
        root = Path(config.site_dir) / language
        examples = root / "tutorial" / "resident_agents"
        for directory, name, target in (
            (examples, "agent_development", "../baseline/#edit-decision-prompt"),
            (examples, "experiment", "../baseline/"),
            (root / "guides", "vr_character", "../vr/"),
        ):
            destination = directory / name / "index.html"
            if not (destination.parent / urlsplit(target).path / "index.html").resolve().is_file():
                continue
            destination.parent.mkdir(parents=True, exist_ok=True)
            destination.write_text(
                '<!doctype html><html lang="' + (language or "en") + '"><head>'
                '<meta charset="utf-8"><title>TongSIM</title>'
                '<link rel="canonical" href="' + html.escape(target, quote=True) + '">'
                '<meta http-equiv="refresh" content="0; url=' + html.escape(target, quote=True) + '">'
                '<script>location.replace(' + json.dumps(target) + ')</script>'
                '</head><body><a href="' + html.escape(target, quote=True) + '">TongSIM</a></body></html>',
                encoding="utf-8",
            )


def on_files(files, config):
    shared = ROOT / "docs" / "shared"
    for source in sorted(shared.rglob("*")):
        if source.is_file():
            uri = source.relative_to(shared).as_posix()
            if files.get_file_from_path(uri) is None:
                files.append(
                    File(uri, str(shared), config.site_dir, config.use_directory_urls)
                )
    return files


def on_page_content(html, page, config, files):
    """Restore the original API outline without loading any Python API handler."""
    if "archive_toc" in page.meta:

        def restore(data):
            item = AnchorLink(data["title"], data["id"], data["level"])
            item.children = [restore(child) for child in data["children"]]
            return item

        page.toc = TableOfContents([restore(item) for item in page.meta["archive_toc"]])
    return html


def on_page_context(context, page, config, nav):
    version = config.extra["docs_version"]
    current_path = urlsplit(page.canonical_url).path
    prefix, separator, relative = current_path.partition(f"/{version}/")
    if not separator:
        raise ValueError(f"Documentation URL must contain /{version}/: {current_path}")
    language = "zh" if relative.startswith("zh/") else "en"
    language_prefix = "zh/" if language == "zh" else ""
    page_url = relative.removeprefix(language_prefix)
    links = []
    for target_version in VERSIONS:
        directory = ROOT / "docs" / target_version
        # A missing Chinese translation is served by the i18n English fallback.
        candidates = (
            directory / (page_url.rstrip("/") + ".md"),
            directory / page_url / "index.md",
        )
        same_page = any(path.is_file() for path in candidates)
        target_path = f"{prefix}/{target_version}/{language_prefix}"
        if same_page:
            target_path += page_url
        href = posixpath.relpath(target_path, start=current_path)
        if target_path.endswith("/") and not href.endswith("/"):
            href += "/"
        links.append(
            {
                "version": target_version,
                "href": href,
                "current": version == target_version,
                "same_page": same_page,
            }
        )
    context["docs_version_links"] = links
    context["docs_language"] = language
    # i18n uses absolute home-page language URLs. Keep those portable when the
    # complete site is previewed locally without GitHub Pages' /tongsim prefix.
    version_root = f"{prefix}/{version}/"
    alternates = getattr(config.extra, "alternate", config.extra.get("alternate", []))
    for alternate in alternates:
        alternate["link"] = alternate["link"].removeprefix(version_root)
    return context
