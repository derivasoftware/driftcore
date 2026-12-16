"""The live page's tabs (DS-1162): the shell written with a tool of the tests' own."""

from __future__ import annotations

import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from notes_tool import Folder  # noqa: E402

from drift_core.live.live_page import shell  # noqa: E402


class TestLiveTabs(unittest.TestCase):
    def test_the_lists_are_tabs_of_their_own_and_the_palette_opens_from_the_shell(self):
        Folder()
        page = shell("notes", "/w")
        for pane in ("reqs:uc", "reqs:req", "reqs:ver", "reqs:cst", "reqs:dia", "tours", "conv", "rules", "find", "cov"):
            self.assertIn(f'data-pane="{pane}"', page, pane)
        self.assertNotIn('data-pane="hist"', page)  # what changed is delta's, each reload its uncommitted step
        self.assertIn('id="psel"', page)  # the tabs as one list where they do not fit
        self.assertIn("{ds:'palette'}", page)  # Ctrl+K in the shell opens the viewer's palette


if __name__ == "__main__":
    unittest.main()
