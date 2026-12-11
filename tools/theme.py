#!/usr/bin/env python3
"""The viewer's pages' theme regions, written from the core's viewer palette (DS-393, DS-1095).

Each of the viewer's pages keeps its colours between two markers, `/* theme: <page>, written from the theme ... */`
and `/* end theme: <page> */`; what lies between is what viewer_theme <page> writes. The values live once, in
src/drift/core/viewer/ViewerPalette.cpp. The integration test TestViewerPalette checks them; this rewrites them.

    python3 tools/theme.py --viewer-theme build/viewer_theme --write    # rewrite every page's region
"""
from __future__ import annotations

import argparse
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PAGES = {
    "viewer": "viewer/scene.html",
    "viewer-night": "viewer/themes/night.css",
    "live": "python/drift_core/live/live_page.py",
}


def region(text: str, page: str) -> tuple[int, int]:
    """Where a page's region starts and ends in its text: the line after its opening marker, and its closing marker."""
    begin = re.search(r"/\* theme: " + re.escape(page) + r", [^\n]*\*/\n", text)
    end = text.find("/* end theme: " + page + " */")
    if not begin or end < begin.end():
        raise SystemExit(f"{page}: no theme markers in its page")
    return begin.end(), end


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--viewer-theme", required=True, help="the viewer_theme the build made")
    parser.add_argument("--write", action="store_true", required=True)
    args = parser.parse_args()
    for page, path in PAGES.items():
        file = ROOT / path
        text = file.read_text()
        start, end = region(text, page)
        written = subprocess.run([args.viewer_theme, page], check=True, capture_output=True, text=True).stdout
        if text[start:end] != written:
            file.write_text(text[:start] + written + text[end:])
            print(f"rewrote {path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
