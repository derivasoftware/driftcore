"""A design's line for the viewer's Delta tab (DS-1153): what each version changed, read once from the tool.

The tool reads it (engine.tool.line, optional): the line's index as one JSON record, then one record per step. The
session asks for it the first time a page opens the tab, reads it in the background and keeps it in memory for as long
as it runs; it is never written to disk, the tool's history being its one source.
"""

from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys
import tempfile
import threading
import time

from drift_core.live import engine


class Line:
    """The line of one workspace: idle until asked, then computing, then ready or failed (with why)."""

    def __init__(self, workspace: str):
        self.workspace: str = workspace
        self.state: str = "idle"
        self.why: str = ""
        self.index: str = ""          # the index as the tool wrote it, served as it is
        self.steps: list[str] = []    # each step's record as the tool wrote it
        self.lock = threading.Lock()
        # what is not yet committed, as one step after git's, like the merge request it will be (DS-1162)
        self.session_entries: list[dict] = []
        self.session_steps: list[str] = []
        self.session_lock = threading.Lock()
        self.wanted = 0
        self.busy = False
        self.pending: tuple | None = None

    @staticmethod
    def offered() -> bool:
        """Whether the tool reads a line at all: a tool without the hook offers no Delta tab."""
        return callable(getattr(engine.tool, "line", None))

    def start(self) -> None:
        """Read the line in the background, once: a second call while it is read, or after, does nothing."""
        with self.lock:
            if self.state != "idle":
                return
            self.state = "computing"
        threading.Thread(target=self.read, daemon=True).start()

    def read(self) -> None:
        try:
            lines = [text for text in engine.tool.line(self.workspace) if text.strip()]
            if not lines:
                raise ValueError("the tool read no version of the line")
            json.loads(lines[0])  # the index must read, or the page would be handed half a line
            with self.lock:
                self.index, self.steps, self.state = lines[0], lines[1:], "ready"
        except Exception as exc:  # a workspace outside git, a tool that fails: said, never raised into the server
            with self.lock:
                self.why, self.state = str(exc), "failed"

    def session(self, files: dict, version: int) -> None:
        """What is not yet committed, as one step at the end of the line: the last commit against the files the
        session read now, like the change an MR would carry. Each reload replaces it; none when they match."""
        if not files or not self.offered():
            return
        with self.session_lock:
            self.wanted = version
            if self.busy:
                self.pending = (dict(files), version)
                return
            self.busy = True
        threading.Thread(target=self.read_session, args=(dict(files), version), daemon=True).start()

    def within(self, name: str) -> str | None:
        """A file the tool read, relative to the workspace: the tool may name it absolute, from the current folder or
        from the workspace; None when it lies under none of them."""
        for path in (name, os.path.join(os.getcwd(), name), os.path.join(self.workspace, name)):
            real = os.path.realpath(path)
            if os.path.isabs(path) and real.startswith(self.workspace + os.sep) and os.path.exists(real):
                return os.path.relpath(real, self.workspace)
        return None

    def read_session(self, files: dict, version: int) -> None:
        while True:
            self.read_one(files, version)
            with self.session_lock:
                if not self.pending:
                    self.busy = False
                    return
                (files, version), self.pending = self.pending, None

    def read_one(self, after: dict, version: int) -> None:
        """The uncommitted step for one version: the tool's files at the last commit and now, as two commits of a
        scratch repository, the tool's line over them, kept unless a later version was asked meanwhile."""
        root = tempfile.mkdtemp(prefix="ds-session-")
        try:
            placed = {}
            for name, text in after.items():
                rel = self.within(name)
                if rel is None:  # a file the tool names outside the workspace has no place in the step
                    print(f"live: the uncommitted step leaves out {name}: not under the workspace", file=sys.stderr)
                    continue
                placed[rel] = text if isinstance(text, bytes) else str(text).encode()
            head = self.last_commit(os.path.join(root, "ws"), sorted(placed))
            if head is None:  # a workspace outside git has no last commit: nothing is uncommitted
                return
            self.commit(root, "HEAD")
            shutil.rmtree(os.path.join(root, "ws"), ignore_errors=True)
            for rel, data in placed.items():
                self.put(os.path.join(root, "ws", rel), data)
            self.commit(root, "working tree")
            self.keep([t for t in engine.tool.line(os.path.join(root, "ws")) if t.strip()], head, version)
        except Exception as exc:  # a session step that does not read is left out, never raised into the server; said on stderr
            print(f"live: the uncommitted step does not read: {exc!r} {getattr(exc, 'stderr', b'')[-400:]!r}", file=sys.stderr)
        finally:
            shutil.rmtree(root, ignore_errors=True)

    def last_commit(self, ws: str, rels: list[str]) -> str | None:
        """The tool's files as the last commit holds them, written under ws, read in one git process; its revision,
        or None outside git. A file the commit does not hold is left out (it is new); a committed file of the same
        kind the tool no longer reads is written too, so the step shows it removed."""
        inside = subprocess.run(["git", "-C", self.workspace, "rev-parse", "--show-prefix", "HEAD"], capture_output=True)
        if inside.returncode:
            return None
        prefix, head = (inside.stdout.decode().split("\n") + ["", ""])[:2]
        os.makedirs(ws, exist_ok=True)
        # the files the tool reads now, and those of their kinds the commit holds: one deleted since is shown removed
        kinds = {os.path.splitext(rel)[1] for rel in rels}
        listed = subprocess.run(["git", "-C", self.workspace, "ls-tree", "-r", "-z", "--name-only", "HEAD", "--", "."],
                                capture_output=True, check=True).stdout.decode().split("\0")
        rels = sorted(set(rels) | {rel for rel in listed if rel and os.path.splitext(rel)[1] in kinds})
        asked = "".join(f"HEAD:{prefix}{rel}\n" for rel in rels).encode()
        out = subprocess.run(["git", "-C", self.workspace, "cat-file", "--batch"], input=asked, capture_output=True, check=True).stdout
        at = 0
        for rel in rels:
            end = out.index(b"\n", at)
            header = out[at:end].split()
            at = end + 1
            if header[-1] == b"missing":
                continue
            size = int(header[2])
            self.put(os.path.join(ws, rel), out[at:at + size])
            at += size + 1
        return head.strip()

    @staticmethod
    def put(path: str, data: bytes) -> None:
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "wb") as fh:
            fh.write(data)

    @staticmethod
    def commit(root: str, message: str) -> None:
        """What lies under root/ws, committed in root's scratch repository (made the first time)."""
        # the reader's own git settings stay out of the scratch repository: no signing, no hooks
        git = lambda *a: subprocess.run(["git", "-C", root, "-c", "commit.gpgsign=false", "-c", "core.hooksPath=/dev/null", *a],
                                        capture_output=True, check=True)
        if not os.path.isdir(os.path.join(root, ".git")):
            git("init", "-q")
        git("add", "-A")
        git("-c", "user.name=session", "-c", "user.email=session@local", "commit", "-q", "--no-verify", "--allow-empty", "-m", message)

    def keep(self, lines: list[str], head: str, version: int) -> None:
        """The tool's line over the two commits, kept as the uncommitted step; the same files as the last commit
        leave the line without that step, and so none is kept."""
        entries = json.loads(lines[0])["entries"] if lines else []
        entry = entries[-1] if entries and len(lines) > 1 else {}
        changed = sum(v for v in (entry.get("counts") or {}).values() if isinstance(v, int))
        with self.session_lock:
            if version != self.wanted:
                return
            if not changed:
                self.session_entries, self.session_steps = [], []
                return
            record = json.loads(lines[-1])
            info = {"revision": "working-tree", "title": "uncommitted", "about": f"not yet committed, over {head[:9]} · v{version}",
                    "author": "", "date": time.strftime("%Y-%m-%d %H:%M"), "mr": 0}
            entry.update(info, session=True, step=0)
            record.update(info)
            self.session_entries, self.session_steps = [entry], [json.dumps(record)]

    def answer_index(self) -> str:
        """What GET /delta/index answers: the index once read; until then the state, and why when it failed."""
        if not self.offered():
            return json.dumps({"offered": False})
        self.start()
        with self.lock:
            if self.state == "ready":
                with self.session_lock:
                    if not self.session_entries:
                        return self.index
                    idx = json.loads(self.index)
                    base = len(self.steps)
                    idx["entries"] = idx["entries"] + [{**e, "step": base + e["step"]} for e in self.session_entries]
                    return json.dumps(idx)
            return json.dumps({"state": self.state, "why": self.why})

    def answer_step(self, k: str) -> str | None:
        """What GET /delta/step/<k> answers: the k-th step's record, or None when there is no such step yet."""
        with self.lock:
            if self.state != "ready" or not k.isdecimal():
                return None
            i = int(k)
            if i < len(self.steps):
                return self.steps[i]
            with self.session_lock:
                j = i - len(self.steps)
                return self.session_steps[j] if j < len(self.session_steps) else None
