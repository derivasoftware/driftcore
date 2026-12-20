"""drift_core.live.live_contract, unit by unit: the one table the three doors read."""

from __future__ import annotations

import unittest
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from notes_tool import Folder  # noqa: E402

from drift_core.live.live_contract import LIVE, STATE, VERSION, Contract, Operation, Tool  # noqa: E402

__covers__ = (Contract,)


class TestContract(unittest.TestCase):
    def test_it_describes_its_routes_state_and_version(self):
        described = LIVE.describe()
        self.assertEqual((described["version"], described["state"]), (VERSION, STATE))
        self.assertIn("GET /state", described["routes"])

    def test_each_door_reads_its_own_operations(self):
        get = Operation("GET", "/a", "a", answer=lambda live: 1, tool=Tool("t_a", "", {}, (), 2))
        post = Operation("POST", "/b", "b", answer=lambda live, body: 2, tool=Tool("t_b", "", {}, (), 1))
        page = Operation("GET", "/", "the shell")
        contract = Contract((get, post, page))
        self.assertEqual(list(contract.gets()), ["/a"])
        self.assertEqual(list(contract.posts()), ["/b"])
        self.assertEqual([op.tool.name for op in contract.tools()], ["t_b", "t_a"])  # by rank
        self.assertEqual(contract.words(), [])


class TestLiveContract(unittest.TestCase):
    """The agent's channel became two (DS-1339, REQ-01757-1): the agents call the viewer as before."""

    def test_the_agents_tools_keep_their_names_and_parameters(self):
        S, LIST, B = {"type": "string"}, {"type": "array", "items": {"type": "string"}}, {"type": "boolean"}
        kept = {
            "live_focus": ({"id": S, "also": LIST}, ["id"]),
            "live_note": ({"id": S, "text": S, "tone": S}, ["id", "text"]),
            "live_highlight": ({"ids": LIST, "tone": S, "add": B}, ["ids"]),
            "live_clear": ({"what": S}, None),
            "live_comments": ({"peek": B}, None),
            "live_isolate": ({"ids": LIST}, ["ids"]),
            "live_selection": ({}, None),
            "live_state": ({}, None),
        }
        tools = {op.tool.name: op for op in LIVE.tools()}
        self.assertEqual(sorted(tools), sorted(kept))
        for name, (properties, required) in kept.items():
            schema = tools[name].tool.schema()["inputSchema"]
            self.assertEqual((schema.get("properties", {}), schema.get("required")), (properties, required), name)
        # and what each sends on: a highlight its identities and tone, a note its identity, text and tone
        body = {name: tools[name].tool.body for name in ("live_highlight", "live_note", "live_focus")}
        self.assertEqual(body["live_highlight"]({"ids": ["a"]}), {"ids": ["a"], "tone": "accent", "add": False})
        self.assertEqual(body["live_note"]({"id": "a", "text": "t"}), {"id": "a", "text": "t", "tone": "accent"})
        self.assertEqual(body["live_focus"]({"id": "a"}), {"id": "a", "also": []})


if __name__ == "__main__":
    unittest.main()
