"""A tool of the tests' own, not ds (DS-1071): its files are the .txt files of a folder, and a version's page names
them. The live session's tests set it as the engine; the core needs nothing of ds."""

from __future__ import annotations

import os
import sys
import tempfile

ROOT = os.path.join(os.path.dirname(__file__), "..", "..", "..")
sys.path.insert(0, os.path.join(ROOT, "python"))

from drift_core.live import engine  # noqa: E402


class Finding:
    def __init__(self, workspace: str):
        self.code, self.severity, self.message, self.subject = "W-NOTE", "warning", "a note", "a"
        self.location = type("Location", (), {"file": os.path.join(workspace, "a.txt"), "line": 3})()


class Report:
    def __init__(self, workspace: str):
        self.findings, self.coverage, self.counts = [Finding(workspace)], [], {"entities": 1}


class Entity:
    """The one entity a version holds, a, written at line 3 of a.txt."""

    def __init__(self, workspace: str):
        self.id, self.kind, self.name = "a", "note", "a"
        self.location = type("Location", (), {"file": os.path.join(workspace, "a.txt"), "line": 3, "end_line": 3})()


class Model:
    entities, relations, breaches = {}, [], {}

    def in_file(self, file: str) -> list:
        return [Entity(Loaded.workspace)] if os.path.basename(file) == "a.txt" else []


class Loaded:
    """One version as the tool loads it."""

    workspace = ""

    def __init__(self, files: dict):
        self.files = files

    def model(self):
        return Model()

    def page(self, title: str, focus: list) -> str:
        return f"<html>{title}: {sorted(self.files)}</html>"

    def report(self):
        return Report(Loaded.workspace)

    def find(self, identity: str):
        return Entity(Loaded.workspace) if identity == "a" else None


class Notes:
    """The engine: the shape engine.py documents."""

    @staticmethod
    def files(workspace: str) -> list[str]:
        return sorted(os.path.join(workspace, f) for f in os.listdir(workspace) if f.endswith(".txt"))

    @staticmethod
    def read(workspace: str) -> dict:
        Loaded.workspace = workspace
        return {os.path.basename(p): open(p).read() for p in Notes.files(workspace)}

    Workspace = Loaded

    @staticmethod
    def severities() -> dict:
        return {"warning": "warn"}


class Folder:
    """A workspace of notes in a temporary folder, with the tool set as the engine."""

    def __init__(self):
        engine.tool = Notes
        self.dir = tempfile.TemporaryDirectory()
        self.path = os.path.realpath(os.path.join(self.dir.name, "notes"))
        os.makedirs(self.path)
        self.write("a.txt", "one")

    def write(self, name: str, text: str) -> None:
        with open(os.path.join(self.path, name), "w") as f:
            f.write(text)

    def close(self) -> None:
        self.dir.cleanup()
