"""A design's line for the viewer's Delta tab (DS-1153): what each version changed, read once from the tool.

The tool reads it (engine.tool.line, optional): the line's index as one JSON record, then one record per step. The
session asks for it the first time a page opens the tab, reads it in the background and keeps it in memory for as long
as it runs; it is never written to disk, the tool's history being its one source.
"""

from __future__ import annotations

import json
import threading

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

    def answer_index(self) -> str:
        """What GET /delta/index answers: the index once read; until then the state, and why when it failed."""
        if not self.offered():
            return json.dumps({"offered": False})
        self.start()
        with self.lock:
            if self.state == "ready":
                return self.index
            return json.dumps({"state": self.state, "why": self.why})

    def answer_step(self, k: str) -> str | None:
        """What GET /delta/step/<k> answers: the k-th step's record, or None when there is no such step yet."""
        with self.lock:
            if self.state != "ready" or not k.isdecimal() or int(k) >= len(self.steps):
                return None
            return self.steps[int(k)]
