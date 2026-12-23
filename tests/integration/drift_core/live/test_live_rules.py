"""A tool's rules in the live session (DS-1374): a session served over a tool of the tests' own, whose model holds a rule
with clauses the tool gives and one with ds's fields, its state read as the rules tab reads it."""

from __future__ import annotations

import json
import os
import sys
import unittest
import urllib.request

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from citations import verifies  # noqa: E402
import notes_tool  # noqa: E402

from drift_core.live.live_http import serve  # noqa: E402
from drift_core.live.live_page import shell  # noqa: E402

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
        given.state = "told at the counter"
        self.was = notes_tool.Model.entities
        notes_tool.Model.entities = {r.id: r for r in (given, empty, fields)}
        self.folder = notes_tool.Folder()
        self.live = serve(self.folder.path, 0, block=False)
        with urllib.request.urlopen(self.live.url.rstrip("/") + "/state", timeout=30) as answer:
            self.rules = {r["name"]: r for r in json.loads(answer.read())["rules"]}
        self.lines = {name: r["lines"] for name, r in self.rules.items()}

    def tearDown(self):
        self.live.stop()
        self.folder.close()
        notes_tool.Model.entities = self.was

    @verifies("VER-01775-1")
    def test_a_rule_shows_the_clauses_its_tool_gives_whole_and_in_order(self):
        self.assertEqual(self.lines["given"], [list(c) for c in CLAUSES])
        self.assertEqual(self.lines["none"], [])

    @verifies("VER-01775-1")
    def test_a_rule_whose_tool_gives_no_clauses_shows_its_fields_as_before(self):
        self.assertEqual(self.lines["fields"], [["for", "class a"], ["never", "a uses b"], ["never", "b uses a"]])

    @verifies("VER-01826-1")
    def test_a_rule_says_its_state_and_a_finding_the_rule_it_is_of(self):
        self.assertEqual(self.rules["given"]["state"], "told at the counter")
        self.assertNotIn("state", self.rules["fields"])
        found = notes_tool.Finding(self.folder.path)
        self.assertNotIn("rule", self.live.shown(found))
        found.rule = "given"
        self.assertEqual(self.live.shown(found)["rule"], "given")
        self.assertIn("(r.classList.contains('f')?openRule:activate)", shell("notes", self.folder.path))  # pressed, it opens

    def test_a_tab_counts_the_rules_it_lists_and_a_breach_says_its_tools_text(self):
        page = shell("notes", self.folder.path)
        self.assertIn("RULES.filter(r=>inPanel(p,r)&&!away(p,r)).length", page)  # the folded say their number in their line
        self.assertIn("toldBy(b).map(p=>p[0]?p[0]+' = '+short(p[1]):p[1])", page)


if __name__ == "__main__":
    unittest.main()
