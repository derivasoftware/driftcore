"""drift_core.live.live_line, unit by unit: a design's line for the Delta tab, read once from the tool (DS-1153)."""

from __future__ import annotations

import json
import os
import sys
import time
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from notes_tool import Folder, Notes  # noqa: E402

from drift_core.live import engine  # noqa: E402
from drift_core.live.live_line import Line  # noqa: E402

__covers__ = (Line,)

INDEX = json.dumps({"entries": [{"revision": "b", "step": 0}], "lives": {"boxes": [], "steps": ["a", "b"]}})


class Lined(Notes):
    """The notes tool with the hook: its line, one step, counted each time it is read."""

    reads = 0

    @staticmethod
    def line(workspace: str) -> list[str]:
        Lined.reads += 1
        return [INDEX, json.dumps({"title": "b", "items": []}), ""]


class Failing(Notes):
    @staticmethod
    def line(workspace: str) -> list[str]:
        raise RuntimeError("no-history")


def ready(line: Line) -> str:
    """The index once the line is read, asking as a page does."""
    for _ in range(200):
        answer = line.answer_index()
        if line.state not in ("idle", "computing"):
            return answer
        time.sleep(0.01)
    raise AssertionError("the line was never read")


class TestLine(unittest.TestCase):
    def setUp(self):
        self.folder = Folder()

    def tearDown(self):
        self.folder.close()

    def test_a_tool_without_the_hook_offers_no_line(self):
        line = Line(self.folder.path)
        self.assertFalse(line.offered())
        self.assertEqual(json.loads(line.answer_index()), {"offered": False})
        self.assertEqual(line.state, "idle")  # nothing is read for it

    def test_the_line_is_read_once_in_the_background_and_served_as_the_tool_wrote_it(self):
        engine.tool = Lined
        Lined.reads = 0
        line = Line(self.folder.path)
        self.assertTrue(line.offered())
        self.assertEqual(ready(line), INDEX)
        self.assertEqual(json.loads(line.answer_step("0"))["title"], "b")
        line.answer_index()
        line.start()
        self.assertEqual(Lined.reads, 1)

    def test_a_step_not_there_is_none(self):
        engine.tool = Lined
        line = Line(self.folder.path)
        self.assertIsNone(line.answer_step("0"))  # not read yet
        ready(line)
        self.assertIsNone(line.answer_step("1"))
        self.assertIsNone(line.answer_step("-1"))
        self.assertIsNone(line.answer_step("x"))
        self.assertIsNone(line.answer_step("\u00b2"))  # a digit int() cannot read: decimals only

    def test_a_line_the_tool_cannot_read_says_why(self):
        engine.tool = Failing
        line = Line(self.folder.path)
        self.assertEqual(json.loads(ready(line)), {"state": "failed", "why": "no-history"})


if __name__ == "__main__":
    unittest.main()
