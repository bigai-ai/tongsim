"""Build both documentation versions and redirects, optionally serving a preview."""

import argparse
import html
import json
import posixpath
import shutil
import subprocess
import sys
import tempfile
from contextlib import suppress
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SITE_URL = "https://bigai-ai.github.io/tongsim/"


def redirect_document(target):
    escaped = html.escape(target, quote=True)
    encoded = json.dumps(target)
    return f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>TongSIM Documentation</title>
<link rel="canonical" href="{escaped}">
<meta http-equiv="refresh" content="0; url={escaped}">
<script>location.replace({encoded} + location.search + location.hash);</script>
</head><body><a href="{escaped}">TongSIM 2.0 Documentation</a></body></html>
"""


def build():
    cache = ROOT / ".cache"
    cache.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="docs-build-", dir=cache) as temporary:
        output = Path(temporary) / "public"
        for version, config in (("2.0", "mkdocs.yml"), ("1.0", "mkdocs-1.0.yml")):
            subprocess.run(
                [
                    sys.executable,
                    "-m",
                    "mkdocs",
                    "build",
                    "--strict",
                    "-f",
                    str(ROOT / config),
                    "--site-dir",
                    str(output / version),
                ],
                cwd=ROOT,
                check=True,
            )
        for page in (output / "2.0").rglob("*.html"):
            relative = page.relative_to(output / "2.0")
            if relative.as_posix() == "404.html":
                continue
            destination = output / relative
            destination.parent.mkdir(parents=True, exist_ok=True)
            target = (Path("2.0") / relative).as_posix()
            if target.endswith("index.html"):
                target = target.removesuffix("index.html")
            target = posixpath.relpath(target, relative.parent.as_posix())
            if page.name == "index.html" and not target.endswith("/"):
                target += "/"
            destination.write_text(redirect_document(target), encoding="utf-8")
        # A root error page must not depend on assets inside either version.
        (output / "404.html").write_text(
            '<!doctype html><html lang="en"><head><meta charset="utf-8">'
            '<meta name="viewport" content="width=device-width,initial-scale=1">'
            "<title>Page not found · TongSIM</title></head><body>"
            "<h1>Page not found / 页面不存在</h1>"
            '<p><a data-version="2.0" href="/tongsim/2.0/">TongSIM 2.0</a> · '
            '<a data-version="1.0" href="/tongsim/1.0/">TongSIM 1.0</a></p>'
            '<script>if (["localhost", "127.0.0.1"].includes(location.hostname)) {'
            'document.querySelectorAll("[data-version]").forEach(a => '
            'a.href = "/" + a.dataset.version + "/");}</script></body></html>',
            encoding="utf-8",
        )
        (output / "sitemap.xml").write_text(
            '<?xml version="1.0" encoding="UTF-8"?>\n'
            '<sitemapindex xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n'
            + "".join(
                f"<sitemap><loc>{SITE_URL}{version}/sitemap.xml</loc></sitemap>\n"
                for version in ("2.0", "1.0")
            )
            + "</sitemapindex>\n",
            encoding="utf-8",
        )
        site = ROOT / "public"
        # Only replace the fixed, generated output directory within this workspace.
        if site.resolve() != ROOT.resolve() / "public":
            raise ValueError(
                f"Refusing to replace an output directory outside the workspace: {site}"
            )
        if site.exists():
            shutil.rmtree(site)
        shutil.move(str(output), str(site))
    print(f"Documentation built: {ROOT / 'public'}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--serve", action="store_true", help="Serve both built versions on localhost"
    )
    parser.add_argument("--port", type=int, default=8000)
    args = parser.parse_args()
    build()
    if args.serve:
        handler = partial(SimpleHTTPRequestHandler, directory=str(ROOT / "public"))
        with ThreadingHTTPServer(("127.0.0.1", args.port), handler) as server:
            print(
                f"Preview: http://127.0.0.1:{args.port}/ (Ctrl+C to stop)", flush=True
            )
            with suppress(KeyboardInterrupt):
                server.serve_forever()


if __name__ == "__main__":
    main()
