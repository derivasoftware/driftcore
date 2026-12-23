"""drift_core.live.engine, unit by unit: what the session takes from the tool it follows."""

from __future__ import annotations

import os
import sys
import types
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "..", "python"))

from drift_core.live import engine  # noqa: E402

__covers__ = (engine.session,)


class TestEngine(unittest.TestCase):
    def setUp(self):
        self.addCleanup(setattr, engine, "tool", engine.tool)

    def test_a_tool_that_says_nothing_of_itself_gets_plain_words(self):
        engine.tool = types.SimpleNamespace()
        self.assertEqual(engine.session(), {"name": "live", "command": "", "folder": ".live", "words": [], "ids": "",
                                            "tool": "", "things": []})

    def test_what_a_tool_says_stands_and_the_rest_stays_plain(self):
        engine.tool = types.SimpleNamespace(session=lambda: {"name": "shelf live", "words": [r"\bshelf\b"]})
        said = engine.session()
        self.assertEqual((said["name"], said["words"]), ("shelf live", [r"\bshelf\b"]))
        self.assertEqual((said["command"], said["folder"]), ("", ".live"))
        self.assertEqual(engine.PLAIN["name"], "live")  # the plain words are not written over


if __name__ == "__main__":
    unittest.main()
