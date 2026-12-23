"""The Delta tab's line in a live session, with a tool of the tests' own (DS-1153): a tool that reads a line gets a
page that carries the tab, and the session serves the line's index, read once in the background, and each step.
Run: python3 -m unittest discover -s tests/integration/drift_core/live."""

from __future__ import annotations

import json
import os
import sys
import unittest
import urllib.error
import urllib.request

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from notes_tool import Folder, Loaded, Notes  # noqa: E402

from drift_core.live import engine  # noqa: E402
from drift_core.live.live_http import serve  # noqa: E402

__verifies__ = ("VER-01613-1",)


class LinedVersion(Loaded):
    """One version, its page saying whether the session asked it to carry the tab."""

    def page(self, title: str, focus: list, line: bool = False) -> str:
        return f"<html>{title} line={line}</html>"


class Lined(Notes):
    """The notes tool with the hook: a line of one step."""

    Workspace = LinedVersion

    @staticmethod
    def line(workspace: str) -> list[str]:
        return ['{"entries":[{"revision":"b","step":0}],"lives":{}}', '{"title":"one"}']


class TestLiveDeltaTab(unittest.TestCase):
    def setUp(self):
        self.folder = Folder()

    def tearDown(self):
        self.folder.close()

    def get(self, live, path: str):
        return urllib.request.urlopen(live.url + path)

    def test_a_tool_that_reads_a_line_gets_the_tab_and_the_line_is_served_once_read(self):
        engine.tool = Lined
        live = serve(self.folder.path, port=0, block=False)
        try:
            page = self.get(live, "page").read().decode()
            index = json.load(self.get(live, "delta/index"))
            for _ in range(200):  # read in the background: computing until it is ready
                if "state" not in index:
                    break
                index = json.load(self.get(live, "delta/index"))
            step = json.load(self.get(live, "delta/step/0"))
            with self.assertRaises(urllib.error.HTTPError) as missing:
                self.get(live, "delta/step/1")
        finally:
            live.stop()
        self.assertEqual(page, "<html>notes line=True</html>")
        self.assertEqual(index, {"entries": [{"revision": "b", "step": 0}], "lives": {}})
        self.assertEqual(step, {"title": "one"})
        self.assertEqual(missing.exception.code, 404)

    def test_a_tool_that_reads_none_gets_no_tab_and_no_line(self):
        live = serve(self.folder.path, port=0, block=False)
        try:
            page = self.get(live, "page").read().decode()
            index = json.load(self.get(live, "delta/index"))
        finally:
            live.stop()
        self.assertEqual(page, "<html>notes: ['a.txt']</html>")
        self.assertEqual(index, {"offered": False})


if __name__ == "__main__":
    unittest.main()
