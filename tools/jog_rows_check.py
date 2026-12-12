#!/usr/bin/env python3
"""What a drawing's jogs look like, read from `ds render <ws> <diagram> -f layout` (DS-352, REQ-01500-1).

For each diagram: its height, the rows its jogs use in the gaps no box covers, the jogs that share a row with no
blank column between them (there must be none: two edges that end at one box and jogs between containers,
which keep their routes, are counted apart), and the crossings, a horizontal segment of one route through a
vertical segment of another. Exit 1 when two jogs on one row overlap. A file with no boxes and routes (a sequence,
a table, an error) is reported as skipped.

    python3 tools/jog_rows_check.py <layout.json>...
"""
from __future__ import annotations

import json
import sys
from collections import defaultdict


def _container_of(layout: dict) -> dict:
    """The innermost container drawn round each box, by where they lie, or None."""
    containers = [n for n in layout["nodes"] if n.get("kind") == "container"]
    out = {}
    for n in layout["nodes"]:
        best = None
        for c in containers:
            inside = c["x"] <= n["x"] and c["y"] <= n["y"] and n["x"] + n["w"] <= c["x"] + c["w"]
            if c is not n and inside and n["y"] + n["h"] <= c["y"] + c["h"]:
                if best is None or c["w"] * c["h"] < best["w"] * best["h"]:
                    best = c
        out[n["id"]] = best["id"] if best else None
    return out


def measure(layout: dict) -> dict:
    boxes = [n for n in layout["nodes"] if n.get("kind") != "container"]
    height = max((n["y"] + n["h"] for n in layout["nodes"]), default=0)
    covered = set()
    for n in boxes:
        covered.update(range(n["y"], n["y"] + n["h"]))
    routes = layout["routes"]
    flat, upright = [], []  # (route, y, x0, x1) and (route, x, y0, y1)
    for r, route in enumerate(routes):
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
    container = _container_of(layout)

    def crosses(r: int) -> bool:  # a jog between containers keeps its route (DS-352): not this check's
        return container.get(routes[r].get("from")) != container.get(routes[r].get("to"))

    def meet(r: int, q: int) -> bool:  # two edges into (or out of) one box join at it
        a, b = routes[r], routes[q]
        return a.get("to") == b.get("to") or a.get("from") == b.get("from")

    overlaps = shared_end = cross_container = 0
    for row in jogs.values():
        row.sort()
        for (a0, b0, r0), (a1, b1, r1) in zip(row, row[1:]):
            if r0 != r1 and a1 <= b0 + 1:  # no blank column between them
                if crosses(r0) or crosses(r1):
                    cross_container += 1
                elif meet(r0, r1):
                    shared_end += 1
                else:
                    overlaps += 1
    crossings = sum(1 for r, y, a, b in flat for q, x, c, d in upright if r != q and a < x < b and c < y < d)
    return {
        "height": height,
        "jog_rows": len(jogs),
        "overlaps": overlaps,
        "shared_end": shared_end,
        "cross_container": cross_container,
        "crossings": crossings,
    }


def main(paths: list[str]) -> int:
    bad = 0
    for path in paths:
        with open(path) as f:
            layout = json.load(f)
        if not isinstance(layout, dict) or "nodes" not in layout or "routes" not in layout:
            print(json.dumps({"layout": path, "skipped": "no boxes and routes: a sequence, a table or an error"}))
            continue
        m = measure(layout)
        bad += m["overlaps"]
        print(json.dumps({"layout": path, **m}))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
