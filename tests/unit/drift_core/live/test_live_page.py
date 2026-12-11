"""drift_core.live.live_page, unit by unit: the shell around the viewer."""

from __future__ import annotations

import unittest
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from notes_tool import Folder  # noqa: E402

from drift_core.live.live_page import shell  # noqa: E402

__covers__ = (shell,)


class TestShell(unittest.TestCase):
    def test_it_is_titled_named_after_its_workspace_and_coloured_by_the_tools_severities(self):
        Folder()
        page = shell("a <b>", "/w&s")
        self.assertIn("a &lt;b&gt;", page)
        self.assertIn("/w&amp;s", page)
        self.assertIn('{"warning": "warn"}', page)
        self.assertNotIn("__TITLE__", page)


if __name__ == "__main__":
    unittest.main()
