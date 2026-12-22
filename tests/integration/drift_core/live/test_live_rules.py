"""A tool's rules in the live session (DS-1374): a session served over a tool of the tests' own, whose model holds a rule
with clauses the tool gives and one with ds's fields, its state read as the rules tab reads it."""

from __future__ import annotations

import json
import os
import sys
import unittest
import urllib.request

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

import notes_tool  # noqa: E402

from drift_core.live.live_http import serve  # noqa: E402

CLAUSES = [("check", "W-ONE : warning"), ("always", "count(a) == 1"), ("place at", "a"), ("message", '"one; or\n  two"')]
FIELDS = {"never": "a uses b; b uses a", "for": "class a", "always": "a field the session does not read"}


class Rule:
    def __init__(self, identity: str, fields: dict):
        self.id, self.kind, self.name, self.scope, self.expected, self.fields = identity, "rule", identity, "a", False, fields
        self.location = type("Location", (), {"file": "a.txt", "line": 3})()


class TestLiveRules(unittest.TestCase):
    def setUp(self):
        given, empty, fields = Rule("given", {"for": "not read"}), Rule("none", {"for": "not read"}), Rule("fields", FIELDS)
        given.clauses, empty.clauses = CLAUSES, []
        self.was = notes_tool.Model.entities
        notes_tool.Model.entities = {r.id: r for r in (given, empty, fields)}
        self.folder = notes_tool.Folder()
        self.live = serve(self.folder.path, 0, block=False)
        with urllib.request.urlopen(self.live.url.rstrip("/") + "/state", timeout=30) as answer:
            self.lines = {r["name"]: r["lines"] for r in json.loads(answer.read())["rules"]}

    def tearDown(self):
        self.live.stop()
        self.folder.close()
        notes_tool.Model.entities = self.was

    def test_a_rule_shows_the_clauses_its_tool_gives_whole_and_in_order(self):
        self.assertEqual(self.lines["given"], [list(c) for c in CLAUSES])
        self.assertEqual(self.lines["none"], [])

    def test_a_rule_whose_tool_gives_no_clauses_shows_its_fields_as_before(self):
        self.assertEqual(self.lines["fields"], [["for", "class a"], ["never", "a uses b"], ["never", "b uses a"]])


if __name__ == "__main__":
    unittest.main()
