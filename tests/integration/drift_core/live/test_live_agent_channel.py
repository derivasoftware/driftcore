"""The agent's channel to the viewer, from the MCP an agent calls (DS-1339, REQ-01757-1): the viewer took the agent's
highlights as rules of its own layer and its notes as a list apart, and the agents call it as before. Run:
python3 -m unittest discover -s tests/integration/drift_core/live."""

from __future__ import annotations

import io
import json
import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from notes_tool import Folder  # noqa: E402

from drift_core.live.live_http import serve  # noqa: E402
from drift_core.live.live_mcp import mcp  # noqa: E402

__verifies__ = ("VER-01757-1",)

S, LIST, B = {"type": "string"}, {"type": "array", "items": {"type": "string"}}, {"type": "boolean"}

# every tool an agent calls, with its parameters and those it requires, as they were before the channel became two
KEPT = {
    "live_focus": ({"id": S, "also": LIST}, ["id"]),
    "live_note": ({"id": S, "text": S, "tone": S}, ["id", "text"]),
    "live_highlight": ({"ids": LIST, "tone": S, "add": B}, ["ids"]),
    "live_clear": ({"what": S}, None),
    "live_comments": ({"peek": B}, None),
    "live_isolate": ({"ids": LIST}, ["ids"]),
    "live_selection": ({}, None),
    "live_state": ({}, None),
    "live_open": ({"workspace": S}, ["workspace"]),
}


class TestLiveAgentChannel(unittest.TestCase):
    def setUp(self):
        self.folder = Folder()
        self.live = serve(self.folder.path, port=0, block=False)
        self.page = self.live.events.listen()

    def tearDown(self):
        self.live.stop()
        self.folder.close()

    def ask(self, *messages: dict) -> list[dict]:
        """The MCP server on stdio, as an agent's client runs it, answering these messages one by one."""
        out = io.StringIO()
        mcp(self.live.port, io.StringIO("".join(json.dumps({"jsonrpc": "2.0", "id": i, **m}) + "\n" for i, m in enumerate(messages))), out)
        return [json.loads(line)["result"] for line in out.getvalue().splitlines()]

    def told(self) -> list[tuple[str, dict]]:
        out = []
        while not self.page.empty():
            out.append(self.page.get_nowait())
        return out

    def test_the_agents_tools_keep_their_names_and_parameters(self):
        listed = {t["name"]: t["inputSchema"] for t in self.ask({"method": "tools/list"})[0]["tools"]}
        self.assertEqual(sorted(listed), sorted(KEPT))
        for name, (properties, required) in KEPT.items():
            self.assertEqual((listed[name]["properties"], listed[name].get("required")), (properties, required), name)
        call = lambda name, args: {"method": "tools/call", "params": {"name": name, "arguments": args}}  # noqa: E731
        answers = self.ask(call("live_highlight", {"ids": ["a", "b"], "tone": "bad"}), call("live_highlight", {"ids": ["c"], "add": True}),
                           call("live_note", {"id": "a", "text": "look here", "tone": "info"}), call("live_focus", {"id": "b"}))
        self.assertTrue(all(not a.get("isError") for a in answers), answers)
        # what the session keeps and tells every page is what it was: the highlights with their tones, the notes as a list
        state = json.loads(self.ask(call("live_state", {}))[0]["content"][0]["text"])
        self.assertEqual(state["highlights"], [{"id": "a", "tone": "bad"}, {"id": "b", "tone": "bad"}, {"id": "c", "tone": "accent"}])
        self.assertEqual([(n["id"], n["text"], n["tone"], n["seen"]) for n in state["notes"]], [("a", "look here", "info", False)])
        told = self.told()
        self.assertEqual([e for e, _ in told], ["annotate", "annotate", "annotate", "focus"])
        self.assertEqual(told[2][1]["highlights"], state["highlights"])
        self.assertEqual(told[3][1], {"id": "b", "also": []})
        self.assertFalse(self.ask(call("live_clear", {"what": "highlights"}))[0].get("isError"))
        self.assertEqual(self.told()[-1][1]["highlights"], [])


if __name__ == "__main__":
    unittest.main()
