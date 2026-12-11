"""The tool a live session follows (DS-1071): the one thing of the tool the session asks, set once by the tool before a
session starts. ds sets its own module (driftspec), whose API is the shape asked:

    files(workspace) -> list of paths    the files the tool reads, watched for a save
    read(workspace) -> {path: text}       those files' texts
    Workspace(files)                      one version loaded: .model(), .page(title, focus), .report()
    severities() -> dict                  the severity table a page colours findings by
"""

from __future__ import annotations

tool = None  # the tool's engine, as above; None until the tool sets it
