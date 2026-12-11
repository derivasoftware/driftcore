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


if __name__ == "__main__":
    unittest.main()
