#!/usr/bin/env python3
"""What a drawing's jogs look like, read from `ds render <ws> <diagram> -f layout` (DS-352, REQ-01500-1).

For each diagram: its height, the rows its jogs use in the gaps no box covers, the jogs that share a row with no
blank column between them (there must be none), and the crossings, a horizontal segment of one route through a
vertical segment of another. Exit 1 when two jogs on one row overlap.

    python3 tools/jog_rows_check.py <layout.json>...
"""
from __future__ import annotations

import json
import sys
from collections import defaultdict


def measure(layout: dict) -> dict:
    boxes = [n for n in layout["nodes"] if n.get("kind") != "container"]
    height = max((n["y"] + n["h"] for n in layout["nodes"]), default=0)
    covered = set()
    for n in boxes:
        covered.update(range(n["y"], n["y"] + n["h"]))
    flat, upright = [], []  # (route, y, x0, x1) and (route, x, y0, y1)
    for r, route in enumerate(layout["routes"]):
        p = route["points"]
        for (x0, y0), (x1, y1) in zip(p, p[1:]):
            if y0 == y1 and x0 != x1:
                flat.append((r, y0, min(x0, x1), max(x0, x1)))
            elif x0 == x1 and y0 != y1:
                upright.append((r, x0, min(y0, y1), max(y0, y1)))
    jogs = defaultdict(list)  # a row of a gap -> its jogs
    for r, y, a, b in flat:
        if y not in covered:
            jogs[y].append((a, b, r))
    overlaps = 0
    for row in jogs.values():
        row.sort()
        for (a0, b0, r0), (a1, b1, r1) in zip(row, row[1:]):
            if r0 != r1 and a1 <= b0 + 1:  # no blank column between them
                overlaps += 1
    crossings = sum(1 for r, y, a, b in flat for q, x, c, d in upright if r != q and a < x < b and c < y < d)
    return {"height": height, "jog_rows": len(jogs), "overlaps": overlaps, "crossings": crossings}


def main(paths: list[str]) -> int:
    bad = 0
    for path in paths:
        m = measure(json.load(open(path)))
        bad += m["overlaps"]
        print(json.dumps({"layout": path, **m}))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
