"""What is not yet committed in a live session's workspace, one step after its line (DS-1162): Line with a tool of the
tests' own and a real git repository."""

from __future__ import annotations

import json
import os
import subprocess
import sys
import time
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from notes_tool import Folder, Notes  # noqa: E402

from drift_core.live import engine  # noqa: E402
from drift_core.live.live_line import Line  # noqa: E402

__verifies__ = ("VER-01703-1",)

INDEX = json.dumps({"entries": [{"revision": "b", "step": 0}], "lives": {"boxes": [], "steps": ["a", "b"]}})


def ready(line: Line) -> str:
    """The index once the line is read, asking as a page does."""
    for _ in range(200):
        answer = line.answer_index()
        if line.state not in ("idle", "computing"):
            return answer
        time.sleep(0.01)
    raise AssertionError("the line was never read")


class Diffing(Notes):
    """The notes tool with a line that compares the last two commits of the folder it is given, as ds does: one step
    when their files differ, none when they match."""

    @staticmethod
    def line(workspace: str) -> list[str]:
        root = subprocess.run(["git", "-C", workspace, "rev-parse", "--show-toplevel"], capture_output=True, text=True).stdout.strip()
        count = subprocess.run(["git", "-C", workspace, "rev-list", "--count", "HEAD"], capture_output=True, text=True).stdout.strip()
        if not root or count == "1":  # the workspace's own line: one step, as Lined's
            return [INDEX, json.dumps({"title": "b", "items": []}), ""]
        diff = subprocess.run(["git", "-C", workspace, "diff", "--relative", "--name-only", "HEAD~1", "HEAD"], capture_output=True, text=True).stdout.split()
        entries = [{"revision": "x", "step": 0, "counts": {"changed": len(diff)}}] if diff else []
        return [json.dumps({"entries": entries, "lives": {}}), json.dumps({"title": "x", "files": diff}), ""]


def committed(path: str) -> None:
    git = lambda *a: subprocess.run(["git", "-C", path, *a], capture_output=True, check=True)
    git("init", "-q")
    git("add", "-A")
    git("-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", "one")


def settled(line: Line) -> None:
    for _ in range(500):
        if not line.busy:
            return
        time.sleep(0.01)
    raise AssertionError("the uncommitted step was never read")


class TestLiveUncommitted(unittest.TestCase):
    """What is not yet committed, one step at the end of the line (DS-1162)."""

    def setUp(self):
        self.folder = Folder()
        engine.tool = Diffing
        committed(self.folder.path)

    def tearDown(self):
        self.folder.close()

    def files(self) -> dict:
        return {os.path.join(self.folder.path, n): open(os.path.join(self.folder.path, n), "rb").read()
                for n in os.listdir(self.folder.path) if n.endswith(".txt")}

    def test_work_not_committed_is_one_step_after_the_line_over_the_last_commit(self):
        line = Line(self.folder.path)
        ready(line)
        self.folder.write("a.txt", "two")
        line.session(self.files(), 2)
        settled(line)
        entries = json.loads(line.answer_index())["entries"]
        self.assertEqual(len(entries), 2)
        last = entries[-1]
        self.assertTrue(last["session"])
        self.assertEqual((last["step"], last["title"], last["counts"]), (1, "uncommitted", {"changed": 1}))
        self.assertEqual(json.loads(line.answer_step("1"))["files"], ["a.txt"])

    def test_each_reload_replaces_the_step_and_none_is_left_when_nothing_is_uncommitted(self):
        line = Line(self.folder.path)
        ready(line)
        self.folder.write("a.txt", "two")
        self.folder.write("b.txt", "new")
        line.session(self.files(), 2)
        settled(line)
        self.folder.write("a.txt", "three")
        line.session(self.files(), 3)
        settled(line)
        entries = json.loads(line.answer_index())["entries"]
        self.assertEqual([e.get("session", False) for e in entries], [False, True])
        self.assertIn("v3", entries[-1]["about"])
        os.remove(os.path.join(self.folder.path, "b.txt"))
        self.folder.write("a.txt", "one")
        line.session(self.files(), 4)
        settled(line)
        self.assertEqual(len(json.loads(line.answer_index())["entries"]), 1)
        self.assertIsNone(line.answer_step("1"))

    def test_a_committed_file_deleted_since_is_shown_removed(self):
        self.folder.write("b.txt", "kept")
        git = lambda *a: subprocess.run(["git", "-C", self.folder.path, *a], capture_output=True, check=True)
        git("add", "-A")
        git("-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", "two")
        line = Line(self.folder.path)
        ready(line)
        os.remove(os.path.join(self.folder.path, "b.txt"))
        line.session(self.files(), 2)
        settled(line)
        self.assertEqual(len(json.loads(line.answer_index())["entries"]), 2)
        self.assertEqual(json.loads(line.answer_step("1"))["files"], ["b.txt"])

    def test_the_readers_signing_and_hooks_leave_the_step_as_it_is(self):
        config = os.path.join(self.folder.dir.name, "gitconfig")
        hooks = os.path.join(self.folder.dir.name, "hooks")
        os.makedirs(hooks)
        with open(os.path.join(hooks, "pre-commit"), "w") as f:
            f.write("#!/bin/sh\nexit 1\n")
        os.chmod(os.path.join(hooks, "pre-commit"), 0o755)
        shown = hooks.replace(os.sep, "/")  # git reads a backslash in its settings as an escape
        with open(config, "w") as f:
            f.write(f"[commit]\n\tgpgsign = true\n[user]\n\tsigningkey = nobody\n[core]\n\thooksPath = {shown}\n")
        before = os.environ.get("GIT_CONFIG_GLOBAL")
        os.environ["GIT_CONFIG_GLOBAL"] = config
        try:
            line = Line(self.folder.path)
            ready(line)
            self.folder.write("a.txt", "two")
            line.session(self.files(), 2)
            settled(line)
            self.assertEqual(len(json.loads(line.answer_index())["entries"]), 2)
        finally:
            if before is None:
                os.environ.pop("GIT_CONFIG_GLOBAL")
            else:
                os.environ["GIT_CONFIG_GLOBAL"] = before

    def test_a_file_the_tool_names_outside_the_workspace_is_left_out(self):
        line = Line(self.folder.path)
        ready(line)
        self.folder.write("a.txt", "two")
        files = self.files() | {"/nowhere/else/a.txt": b"not here"}
        line.session(files, 2)
        settled(line)
        self.assertEqual(json.loads(line.answer_step("1"))["files"], ["a.txt"])

    def test_a_workspace_outside_git_has_no_uncommitted_step(self):
        outside = Folder()
        engine.tool = Diffing
        try:
            line = Line(outside.path)
            ready(line)
            line.session({os.path.join(outside.path, "a.txt"): b"two"}, 2)
            settled(line)
            self.assertEqual(len(json.loads(line.answer_index())["entries"]), 1)
        finally:
            outside.close()


if __name__ == "__main__":
    unittest.main()
