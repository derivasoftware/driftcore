"""drift_core.live.live_mcp, unit by unit: the client side over HTTP, and the same contract as MCP tools on stdio."""

from __future__ import annotations

import io
import json
import socket
import types
import unittest
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from notes_tool import Folder  # noqa: E402

from drift_core.live import engine, live_mcp  # noqa: E402
from drift_core.live.live_http import serve  # noqa: E402
from drift_core.live.live_mcp import (  # noqa: E402
    LIVE_STATE,
    answer,
    answering,
    asked,
    call,
    called,
    initialize,
    mcp,
    open_workspace,
    reply,
    state,
    tool,
    tools,
)

__covers__ = (call, open_workspace, state, asked, answering, tool, tools, initialize, called, reply, answer, mcp)


def free_port() -> int:
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


class TestTools(unittest.TestCase):
    def told(self, **said) -> dict[str, str]:
        self.addCleanup(setattr, engine, "tool", engine.tool)
        engine.tool = types.SimpleNamespace(session=lambda: said)
        return {t["name"]: t["description"] for t in tools()}

    def test_a_description_names_the_tool_and_what_of_its_model_has_an_identity(self):
        said = self.told(tool="Shelf", things=["shelf", "book", "loan"])
        self.assertTrue(said["live_open"].startswith("Open a Shelf workspace in the live viewer"))
        self.assertIn("an identity (a shelf, book or loan) in the live viewer", said["live_focus"])
        self.assertIn("(an atlas)", self.told(things=["atlas"])["live_focus"])

    def test_a_tool_that_says_neither_is_described_in_plain_words(self):
        said = self.told()
        self.assertTrue(said["live_open"].startswith("Open a workspace in the live viewer"))
        self.assertIn("(a box, a member or whatever else its model names)", said["live_focus"])
        self.assertNotIn("{", "".join(said.values()))


class TestClient(unittest.TestCase):
    def setUp(self):
        self.folder = Folder()
        self.live = serve(self.folder.path, port=0, block=False)
        self.port = self.live.port

    def tearDown(self):
        self.live.stop()
        self.folder.close()

    def test_a_call_asks_a_route_and_the_state_is_asked_through_the_contract(self):
        self.assertEqual(call(self.port, "/state")["version"], 1)
        self.assertEqual(state(self.port)["title"], "notes")
        self.assertEqual(asked(self.port, LIVE_STATE)["version"], 1)
        self.assertEqual(answering(LIVE_STATE)(self.port, {}, {})["version"], 1)
        self.assertEqual(tool(self.port, "live_state", {}, {})["version"], 1)
        self.assertRaises(KeyError, tool, self.port, "live_nothing", {}, {})

    def test_nothing_listening_is_said_as_such(self):
        self.assertRaises(ConnectionError, call, free_port(), "/state")

    def test_open_takes_the_browser_to_the_session_or_says_whose_it_is(self):
        kept, opened = live_mcp.browser_open, []
        live_mcp.browser_open = opened.append
        try:
            self.assertIn("live viewer at", open_workspace(self.port, {"workspace": self.folder.path}, {}))
            self.assertEqual(opened, [f"http://localhost:{self.port}/"])
            self.assertTrue(open_workspace(self.port, {"workspace": "/elsewhere"}, {}).startswith("error: port"))
        finally:
            live_mcp.browser_open = kept

    def test_a_tool_call_answers_as_text_and_a_missing_argument_is_invalid(self):
        answered = called(self.port, {"params": {"name": "live_state", "arguments": {}}}, {})
        self.assertEqual(json.loads(answered["content"][0]["text"])["version"], 1)
        self.assertRaises(KeyError, called, self.port, {"params": {"name": "live_open", "arguments": {}}}, {})


class TestStdio(unittest.TestCase):
    def test_initialize_names_the_server_and_the_protocol_asked(self):
        out = initialize(0, {"params": {"protocolVersion": "x"}}, {})
        self.assertEqual((out["protocolVersion"], out["serverInfo"]["name"]), ("x", "live"))

    def test_a_reply_is_a_result_or_an_error(self):
        out = io.StringIO()
        reply(out, 1, {"a": 1})
        reply(out, 2, error=(-1, "no"))
        lines = [json.loads(line) for line in out.getvalue().splitlines()]
        self.assertEqual((lines[0]["result"], lines[1]["error"]["message"]), ({"a": 1}, "no"))

    def test_each_message_is_answered_and_an_unknown_notification_is_not(self):
        out = io.StringIO()
        answer(0, {"id": 1, "method": "ping"}, {}, out)
        answer(0, {"id": 2, "method": "nothing"}, {}, out)
        answer(0, {"method": "nothing"}, {}, out)
        lines = [json.loads(line) for line in out.getvalue().splitlines()]
        self.assertEqual(len(lines), 2)
        self.assertEqual(lines[1]["error"]["code"], live_mcp.METHOD_NOT_FOUND)

    def test_stdio_answers_line_by_line_and_skips_what_is_not_json(self):
        out = io.StringIO()
        mcp(0, io.StringIO('not json\n{"id": 1, "method": "tools/list"}\n'), out)
        self.assertIn("live_state", out.getvalue())


if __name__ == "__main__":
    unittest.main()
