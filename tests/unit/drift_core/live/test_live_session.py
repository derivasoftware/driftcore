"""drift_core.live.live_session, unit by unit: what both sides keep, the pages that follow, the files watched and the
session over them."""

from __future__ import annotations

import os
import queue
import tempfile
import unittest
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from notes_tool import Folder  # noqa: E402

from drift_core.live.live_session import Annotations, Events, Live, Watcher  # noqa: E402

__covers__ = (Annotations, Events, Watcher, Live)


class TestAnnotations(unittest.TestCase):
    def test_notes_highlights_and_comments_are_kept_and_read_back(self):
        with tempfile.TemporaryDirectory() as d:
            store = os.path.join(d, "kept", "live.json")
            a = Annotations(store)
            self.assertEqual(a.note("x", "look", "info"), 1)
            self.assertEqual(a.highlight(["x", "y"], "ok", False), 2)
            self.assertEqual(a.seen(["x"], True), 1)
            self.assertEqual(a.comment("y", "why?"), 1)
            a.save()
            again = Annotations(store)
            self.assertEqual((again.notes[0]["text"], len(again.highlights), again.unread()[0]["text"]), ("look", 2, "why?"))
            again.mark_read()
            self.assertEqual(again.unread(), [])
            again.clear("all")
            self.assertEqual((again.notes, again.highlights), ([], []))
            self.assertEqual(again.told(["x"])["frame"], ["x"])


class TestEvents(unittest.TestCase):
    def test_every_page_gets_each_event_as_it_was_sent(self):
        events = Events()
        page = events.listen()
        data = {"n": [1]}
        events.broadcast("model", data)
        data["n"].append(2)
        self.assertEqual(page.get_nowait(), ("model", {"n": [1]}))
        events.leave(page)
        self.assertEqual(events.count(), 0)
        self.assertRaises(queue.Empty, page.get_nowait)


class TestWatcher(unittest.TestCase):
    def test_the_first_look_and_a_save_are_changes(self):
        folder = Folder()
        try:
            watcher = Watcher(folder.path)
            self.assertTrue(watcher.changed())
            self.assertFalse(watcher.changed())
            folder.write("b.txt", "two")
            self.assertTrue(watcher.changed())
            ticks = []
            watcher.follow(lambda: ticks.append(1), 0, lambda: len(ticks) >= 2)
            self.assertEqual(len(ticks), 2)
        finally:
            folder.close()


class TestLive(unittest.TestCase):
    def setUp(self):
        self.folder = Folder()
        self.live = Live(self.folder.path)

    def tearDown(self):
        self.folder.close()

    def test_a_version_gives_its_page_findings_and_state(self):
        self.assertTrue(self.live.reload())
        self.assertEqual(self.live.page, "<html>notes: ['a.txt']</html>")
        self.assertEqual(self.live.findings[0]["file"], "a.txt")  # relative to the workspace
        self.assertEqual(self.live.state()["version"], 1)

    def test_a_failing_engine_is_an_error_not_an_end(self):
        from drift_core.live import engine

        kept = engine.tool.Workspace
        engine.tool.Workspace = lambda files: (_ for _ in ()).throw(RuntimeError("half"))
        try:
            self.assertTrue(self.live.reload())
            self.assertEqual((self.live.error, self.live.version), ("half", 0))
        finally:
            engine.tool.Workspace = kept

    def test_what_both_sides_point_at_is_told_to_every_page(self):
        page = self.live.events.listen()
        self.live.note("a", "here")
        self.live.highlight(["a"])
        self.live.seen(["a"])
        self.live.comment("a", "ok?")
        self.assertEqual(self.live.focus("a"), 1)
        self.assertEqual(self.live.isolate(["a"]), ["a"])
        self.live.select("a", "A")
        self.assertEqual(len(self.live.unread()), 1)
        self.live.clear()
        kinds = []
        while not page.empty():
            kinds.append(page.get_nowait()[0])
        self.assertEqual(set(kinds), {"annotate", "focus", "isolate"})
        self.assertEqual(self.live.selection["id"], "a")

    def test_ticking_reloads_and_watching_stops(self):
        self.live.tick()
        self.assertEqual(self.live.version, 1)
        self.live.stopped = True
        self.live.watch(0)
        self.assertEqual(self.live.rules_of(self.live.loaded.model(), []), [])


class Rule:
    """A rule as a tool gives it: its fields, and its clauses when the tool writes them itself."""

    def __init__(self, identity: str, fields: dict, clauses: list | None = None):
        self.id, self.kind, self.name, self.scope, self.expected, self.fields = identity, "rule", identity, "", False, fields
        self.location = type("Location", (), {"file": "a.txt", "line": 1})()
        if clauses is not None:
            self.clauses = clauses


class TestRules(unittest.TestCase):
    def setUp(self):
        self.folder = Folder()
        self.live = Live(self.folder.path)

    def tearDown(self):
        self.folder.close()

    def lines(self, rule: Rule) -> list:
        model = type("Model", (), {"entities": {rule.id: rule}, "relations": [], "breaches": {}})()
        return self.live.rules_of(model, [])[0]["lines"]

    def test_a_diagnostic_says_whether_it_was_run_and_a_rule_is_told_as_it_was(self):
        rule, found, idle = Rule("a", {}), Rule("b", {}), Rule("c", {})
        found.kind = idle.kind = "diagnostic"
        idle.decided, idle.applies = False, ["shop::Cart"]
        model = type("Model", (), {"entities": {r.id: r for r in (rule, found, idle)}, "relations": [], "breaches": {}})()
        a, b, c = self.live.rules_of(model, [])
        self.assertFalse({"decided", "applies"} & a.keys())
        self.assertEqual((b["kind"], b["decided"], "applies" in b), ("diagnostic", True, False))
        self.assertEqual((c["decided"], c["applies"]), (False, ["shop::Cart"]))

    def test_a_rule_shows_the_clauses_its_tool_gives_word_and_text_as_written(self):
        given = [("check", "W-ONE : warning"), ("always", "count(a) == 1"), ("place at", "a"), ("message", '"one; or\n  two"')]
        self.assertEqual(self.lines(Rule("r", {"for": "not read"}, given)), [list(c) for c in given])
        self.assertEqual(self.lines(Rule("r", {"for": "not read"}, [])), [])

    def test_a_rule_whose_tool_gives_no_clauses_shows_its_fields_split_as_before(self):
        fields = {"never": "a uses b; b uses a", "for": "class a", "always": "not a field read", "title": "one"}
        self.assertEqual(self.lines(Rule("r", fields)), [["for", "class a"], ["never", "a uses b"], ["never", "b uses a"]])


if __name__ == "__main__":
    unittest.main()
