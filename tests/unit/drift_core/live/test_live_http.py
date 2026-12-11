"""drift_core.live.live_http, unit by unit: the session's routes over HTTP, its page and the shell around it."""

from __future__ import annotations

import json
import unittest
import urllib.error
import urllib.request
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from notes_tool import Folder  # noqa: E402

from drift_core.live.live_http import Handler, handler_for, serve  # noqa: E402

__covers__ = (Handler, handler_for, serve)


class TestServe(unittest.TestCase):
    def setUp(self):
        self.folder = Folder()
        self.live = serve(self.folder.path, port=0, block=False)

    def tearDown(self):
        self.live.stop()
        self.folder.close()

    def get(self, path: str, headers: dict | None = None):
        return urllib.request.urlopen(urllib.request.Request(self.live.url + path, headers=headers or {}))

    def post(self, path: str, body: dict, headers: dict | None = None) -> dict:
        req = urllib.request.Request(self.live.url + path, data=json.dumps(body).encode(), method="POST",
                                     headers={"Content-Type": "application/json"} | (headers or {}))
        return json.load(urllib.request.urlopen(req))

    def test_the_contracts_gets_answer_and_the_page_and_shell_are_served(self):
        self.assertEqual(json.load(self.get("state"))["version"], 1)
        self.assertEqual(self.get("page").read().decode(), "<html>notes: ['a.txt']</html>")
        self.assertIn("notes", self.get("").read().decode())

    def test_a_post_changes_the_session(self):
        self.post("note", {"id": "a", "text": "here"})
        self.assertEqual(self.live.annotations.notes[0]["text"], "here")

    def test_an_unknown_route_is_not_found_and_another_origin_is_refused(self):
        with self.assertRaises(urllib.error.HTTPError) as missing:
            self.get("nowhere")
        self.assertEqual(missing.exception.code, 404)
        with self.assertRaises(urllib.error.HTTPError) as foreign:
            self.post("note", {"id": "a", "text": "x"}, {"Origin": "http://evil.example"})
        self.assertEqual(foreign.exception.code, 403)

    def test_a_handler_serves_one_session(self):
        handler = handler_for(self.live)
        self.assertTrue(issubclass(handler, Handler))
        self.assertIs(handler.live, self.live)


if __name__ == "__main__":
    unittest.main()
