"""The tool a live session follows (DS-1071): the one thing of the tool the session asks, set once by the tool before a
session starts. ds sets its own module (driftspec), whose API is the shape asked:

    files(workspace) -> list of paths    the files the tool reads, watched for a save
    read(workspace) -> {path: text}       those files' texts
    Workspace(files)                      one version loaded: .model(), .page(title, focus), .report()
    severities() -> dict                  the severity table a page colours findings by
    line(workspace) -> list of str        optional (DS-1153): the workspace's line for the Delta tab, as JSON lines, the
                                          index first and then one record per step; with it, Workspace(files).page
                                          takes line=True and the page carries the tab
"""

from __future__ import annotations

tool = None  # the tool's engine, as above; None until the tool sets it
