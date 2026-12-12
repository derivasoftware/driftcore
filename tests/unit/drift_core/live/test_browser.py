"""drift_core.live.browser, unit by unit: the browser a session's page opens in, the system stood in for."""

from __future__ import annotations

import shutil
import subprocess
import unittest
import webbrowser
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from notes_tool import Folder  # noqa: E402,F401

from drift_core.live.browser import open_in_browser  # noqa: E402

__covers__ = (open_in_browser,)


class TestOpenInBrowser(unittest.TestCase):
    def setUp(self):
        self.kept = (subprocess.Popen, webbrowser.open, shutil.which)
        self.opened = []
        subprocess.Popen = lambda argv, **_: self.opened.append(argv)
        webbrowser.open = lambda url: self.opened.append(["webbrowser", url])

    def tearDown(self):
        subprocess.Popen, webbrowser.open, shutil.which = self.kept

    def test_with_no_windows_browser_the_default_one_opens(self):
        shutil.which = lambda name: None
        open_in_browser("http://localhost:1/")
        self.assertEqual(self.opened, [["webbrowser", "http://localhost:1/"]])

    def test_under_wsl_the_windows_browser_opens(self):
        shutil.which = lambda name: "/bin/explorer.exe"
        open_in_browser("http://localhost:1/")
        self.assertEqual(len(self.opened), 1)
        self.assertIn("http://localhost:1/", " ".join(self.opened[0]))


if __name__ == "__main__":
    unittest.main()
