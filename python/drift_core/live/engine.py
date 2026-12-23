"""The tool a live session follows (DS-1071): the one thing of the tool the session asks, set once by the tool before a
session starts. The shape asked:

    files(workspace) -> list of paths    the files the tool reads, watched for a save
    read(workspace) -> {path: text}       those files' texts
    Workspace(files)                      one version loaded: .model(), .page(title, focus), .report(), and
                                          .find(identity) -> entity or None: where an entity is written (DS-1162)
                                          .model().in_file(path) -> entities written in a file (DS-1162)
                                          an entity has .id, .kind, .name and .location with .file, .line, .end_line
                                          a rule may have .clauses, [(word, text), ...] in the order they are written,
                                          and its card shows those (DS-1374); without them, its fields for, where,
                                          holds, never and if; it may have .state, what is said of it while nothing
                                          breaks it, in the tool's words (REQ-01826-1)
                                          a finding of .report() may have .rule, the identity of the rule it is of:
                                          pressed, it opens that rule (REQ-01826-1)
    severities() -> dict                  the severity table a page colours findings by
    line(workspace) -> list of str        optional (DS-1153): the workspace's line for the Delta tab, as JSON lines, the
                                          index first and then one record per step; with it, Workspace(files).page
                                          takes line=True and the page carries the tab
    session() -> dict                     optional (REQ-01826-1): what the session says of the tool, each key optional:
                                          name, what the page and the agent's server are called; command, what starts a
                                          session; folder, where a workspace keeps its notes; words, those its source is
                                          coloured by, each a pattern of whole words; ids, the pattern of its identities there;
                                          tool, its own name, and things, what of its model has an identity, both said to
                                          an agent (DS-1397)
    render(workspace, diagram, "svg") -> str  one diagram drawn in svg (DS-1162); "" for a name or kind the tool does
                                          not draw (GET /drawing answers not found), any other failure raised
"""

from __future__ import annotations

PLAIN = {"name": "live", "command": "", "folder": ".live", "words": [], "ids": "", "tool": "", "things": []}


def session() -> dict:
    """What the tool says of itself to the session, each key it leaves out as of a tool that says nothing."""
    said = getattr(tool, "session", None)
    return {**PLAIN, **(said() if said else {})}


tool = None  # the tool's engine, as above; None until the tool sets it
