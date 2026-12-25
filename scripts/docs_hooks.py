"""Shared assets, archived API navigation, and links between documentation versions."""

import html
import json
import posixpath
from pathlib import Path
from urllib.parse import urlsplit

from mkdocs.structure.files import File
from mkdocs.structure.toc import AnchorLink, TableOfContents

ROOT = Path(__file__).resolve().parents[1]
VERSIONS = ("2.0", "1.0")

# Canonical moves also let the version selector find equivalent archived pages.
MOVED_PAGES = {
    "architecture/platform_overview.md": "overview/architecture/platform_overview.md",
    "architecture/server.md": "overview/architecture/server.md",
    "architecture/client.md": "overview/architecture/client.md",
    "architecture/data_flow.md": "overview/architecture/data_flow.md",
    "architecture/human_interaction.md": "overview/architecture/human_interaction.md",
    "quickstart/client_server.md": "overview/client_server.md",
    "release_notes.md": "overview/release_notes.md",
    "quickstart/residents.md": "examples/resident_agent_survival/quick_start.md",
    "guides/human_interaction.md": "examples/resident_agent_survival/configuration.md",
    **{
        f"tutorial/{example}/{page}.md": f"examples/{example}/{page}.md"
        for example, pages in (
            ("single_agent_nav", ("task_overview", "quick_start", "training")),
            ("multi_agent_coop", ("task_overview", "quick_start", "training")),
            ("resident_agent_survival", ("task_overview", "baseline", "vr")),
        )
        for page in pages
    },
}


def markdown_url(source):
    """Convert a Markdown source path to its directory-style published URL."""
    return source.removesuffix(".md") + "/"


def legacy_redirects():
    """Map published 2.0 aliases directly to their current pages."""
    redirects = {
        markdown_url(old): markdown_url(new) for old, new in MOVED_PAGES.items()
    }
    for prefix in (
        "tutorial/resident_agents",
        "tutorial/resident_agent_survival",
        "examples/resident_agent_survival",
    ):
        for page in ("task_overview", "baseline", "vr"):
            source = f"{prefix}/{page}/"
            target = f"examples/resident_agent_survival/{page}/"
            if source != target:
                redirects[source] = target
        redirects[f"{prefix}/agent_development/"] = (
            "examples/resident_agent_survival/baseline/#edit-decision-prompt"
        )
        redirects[f"{prefix}/experiment/"] = (
            "examples/resident_agent_survival/baseline/"
        )
    redirects["guides/vr_character/"] = "guides/vr/"
    return redirects


def on_post_build(config):
    """Keep moved documentation URLs working in both languages and local previews."""
    if config.extra["docs_version"] != "2.0":
        return
    for language in ("", "zh"):
        root = Path(config.site_dir) / language
        for source, target in legacy_redirects().items():
            parts = urlsplit(target)
            if not (root / parts.path / "index.html").is_file():
                continue
            destination = root / source / "index.html"
            if (
                destination.exists()
                and '<meta http-equiv="refresh"'
                not in destination.read_text(encoding="utf-8")
            ):
                raise ValueError(f"Redirect would overwrite a page: {destination}")
            relative = posixpath.relpath(parts.path, start=source) + "/"
            target = relative + ("#" + parts.fragment if parts.fragment else "")
            destination.parent.mkdir(parents=True, exist_ok=True)
            destination.write_text(
                '<!doctype html><html lang="' + (language or "en") + '"><head>'
                '<meta charset="utf-8"><title>TongSIM</title>'
                '<link rel="canonical" href="' + html.escape(target, quote=True) + '">'
                '<meta http-equiv="refresh" content="0; url='
                + html.escape(target, quote=True)
                + '">'
                "<script>const target = new URL("
                + json.dumps(target)
                + ", location.href); target.search = location.search; "
                "if (location.hash) target.hash = location.hash; "
                "location.replace(target.href);</script>"
                '</head><body><a href="'
                + html.escape(target, quote=True)
                + '">TongSIM</a></body></html>',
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
        mapping = (
            MOVED_PAGES
            if target_version == "2.0"
            else {new: old for old, new in MOVED_PAGES.items()}
        )
        urls = {markdown_url(old): markdown_url(new) for old, new in mapping.items()}
        target_page_url = urls.get(page_url, page_url)
        # A missing Chinese translation is served by the i18n English fallback.
        candidates = (
            directory / (target_page_url.rstrip("/") + ".md"),
            directory / target_page_url / "index.md",
        )
        same_page = any(path.is_file() for path in candidates)
        target_path = f"{prefix}/{target_version}/{language_prefix}"
        if same_page:
            target_path += target_page_url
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
