"""A diagram drawn by name and the workspace's source, served to a live page (DS-1162): the session over HTTP with a tool
of the tests' own."""

from __future__ import annotations

import json
import os
import sys
import unittest
import urllib.error
import urllib.request

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from notes_tool import Folder, Notes  # noqa: E402

from drift_core.live import engine  # noqa: E402
from drift_core.live.live_http import serve  # noqa: E402

__verifies__ = ("VER-01704-1",)


class Drawing(Notes):
    """The notes tool that draws one diagram, overview."""

    @staticmethod
    def render(workspace: str, name: str, form: str) -> str:
        if name == "broken":
            raise RuntimeError("the renderer failed")
        return "<svg>overview</svg>" if name == "overview" else ""


class TestLiveSources(unittest.TestCase):
    def setUp(self):
        self.folder = Folder()
        self.live = serve(self.folder.path, port=0, block=False)

    def tearDown(self):
        self.live.stop()
        self.folder.close()

    def get(self, path: str):
        return urllib.request.urlopen(urllib.request.Request(self.live.url + path))

    def test_a_diagram_is_drawn_by_name_and_one_the_tool_does_not_draw_is_not_found(self):
        engine.tool = Drawing
        self.assertEqual(self.get("drawing?name=overview").read().decode(), "<svg>overview</svg>")
        for name in ("", "nothing"):
            with self.assertRaises(urllib.error.HTTPError) as missing:
                self.get("drawing?name=" + name)
            self.assertEqual(missing.exception.code, 404)

    def test_the_tool_failing_to_draw_is_a_server_error_that_says_why(self):
        engine.tool = Drawing
        with self.assertRaises(urllib.error.HTTPError) as failed:
            self.get("drawing?name=broken")
        self.assertEqual(failed.exception.code, 500)
        self.assertIn("the renderer failed", failed.exception.read().decode())

    def test_the_files_a_file_and_where_an_entity_is_written_are_read(self):
        self.assertEqual(json.load(self.get("source/files")), {"files": ["a.txt"]})
        source = json.load(self.get("source?file=a.txt"))
        self.assertEqual((source["file"], source["text"]), ("a.txt", "one"))
        self.assertEqual(json.load(self.get("place?id=a")), {"file": "a.txt", "line": 3, "end": 3})
        for path in ("source?file=../secret.txt", "source?file=nowhere.txt", "place?id=nobody"):
            with self.assertRaises(urllib.error.HTTPError) as missing:
                self.get(path)
            self.assertEqual(missing.exception.code, 404, path)


if __name__ == "__main__":
    unittest.main()
