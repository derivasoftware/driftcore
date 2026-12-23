"""The live session with a tool of the tests' own, not ds (DS-1071): the session follows whatever engine the tool sets,
serves its page and state over HTTP, and needs nothing of ds. Run: python3 -m unittest discover -s tests/integration/drift_core/live."""

from __future__ import annotations

import json
import os
import sys
import unittest
import urllib.request

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from notes_tool import Folder  # noqa: E402

from drift_core.live import live_page, live_session  # noqa: E402
from drift_core.live.live_contract import STATE  # noqa: E402
from drift_core.live.live_http import serve  # noqa: E402

__verifies__ = ("VER-01316-1",)


class TestLiveAlone(unittest.TestCase):
    def setUp(self):
        self.folder = Folder()
        self.ws = self.folder.path

    def tearDown(self):
        self.folder.close()

    def test_a_session_follows_the_engine_the_tool_sets(self):
        live = live_session.Live(self.ws)
        self.assertTrue(live.reload())
        self.assertEqual(live.version, 1)
        self.assertEqual(live.page, "<html>notes: ['a.txt']</html>")
        self.assertEqual(list(live.state()), STATE)
        self.assertFalse(live.reload())  # nothing saved since
        with open(os.path.join(self.ws, "b.txt"), "w") as f:
            f.write("two")
        self.assertTrue(live.reload())
        self.assertEqual(live.page, "<html>notes: ['a.txt', 'b.txt']</html>")

    def test_the_shell_is_titled_and_coloured_by_the_tools_severities(self):
        page = live_page.shell("notes <1>", self.ws)
        self.assertIn("notes &lt;1&gt;", page)
        self.assertIn('{"warning": "warn"}', page)

    def test_the_session_is_served_over_http(self):
        live = serve(self.ws, port=0, block=False)
        try:
            state = json.load(urllib.request.urlopen(live.url + "state"))
            page = urllib.request.urlopen(live.url + "page").read().decode()
        finally:
            live.stop()
        self.assertEqual((state["title"], state["version"]), ("notes", 1))
        self.assertEqual(page, "<html>notes: ['a.txt']</html>")


if __name__ == "__main__":
    unittest.main()
