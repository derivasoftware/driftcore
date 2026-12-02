#!/usr/bin/env python3
"""The memory module's coverage gate (design/ds/memory.ds, the coverage constraint; the Owner's D9): 100% of lines and
100% of branches of src/drift/core/memory and include/drift/core/memory, measured on the checked build.

    python3 tools/memory_coverage.py BUILD_DIR [--llvm-suffix -18]

BUILD_DIR is a clang build with -fprofile-instr-generate -fcoverage-mapping, DRIFTCORE_MEMORY_TESTING and
DRIFTCORE_MEMORY_COVERAGE on. Each memory test runs with its own profile per process (LLVM_PROFILE_FILE=...%p) and
threadsafe death tests, so a death test's child, which re-executes the binary and dies in abort(), writes its own
counts (w2:p23). Each binary's profiles are merged and reported on their own, and the reports are combined per source
line and branch (a template's instantiations too): one llvm-profdata merge of every binary's profiles at once lost the
death children's counts at random (250/250 one run, 251/252 the next, on the same build; DS-741). Exits 1 naming every
uncovered line and every branch taken only one way.
"""

import argparse
import json
import os
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCES = [*sorted((ROOT / "src/drift/core/memory").glob("*.cpp")), *sorted((ROOT / "include/drift/core/memory").glob("*.hpp"))]


def tests(build: Path) -> list[Path]:
    out = subprocess.run(["ctest", "--test-dir", str(build), "-N", "-L", "memory", "-LE", "benchmark"], capture_output=True,
                         text=True, check=True).stdout
    return [build / m.group(1) for m in re.finditer(r"Test\s+#\d+: (\S+)", out)]


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("build", type=Path)
    ap.add_argument("--llvm-suffix", default="-18")
    a = ap.parse_args()
    build = a.build.resolve()
    prof = build / "memory-profiles"
    prof.mkdir(exist_ok=True)
    for old in prof.glob("*.profraw"):
        old.unlink()
    binaries = tests(build)
    failed = []
    for b in binaries:
        env = {**os.environ, "LLVM_PROFILE_FILE": str(prof / f"{b.name}-%p.profraw")}
        r = subprocess.run([str(b), "--gtest_death_test_style=threadsafe"], env=env, capture_output=True, text=True)
        if r.returncode != 0:
            failed.append(b.name)
    if failed:
        print("memory tests failed: " + ", ".join(failed))
        return 1
    counts = defaultdict(float)
    branches = defaultdict(lambda: [0.0, 0.0])
    text = {}
    current = None

    def number(c: str) -> float:
        return float(c.rstrip("kKMG")) * {"k": 1e3, "K": 1e3, "M": 1e6, "G": 1e9}.get(c[-1], 1)

    # every function of the sources: (file, first line, last line) -> runs over all binaries. A binary that does not
    # use a header's inline function still maps it, every line 0 (a discarded if constexpr branch and a preprocessed
    # #else included): its lines count only from binaries that ran the function, and a function no binary ran is a gap
    runs = defaultdict(float)
    for b in binaries:  # one binary, its own profiles: the merge every report rests on stays small and exact
        data = prof / f"{b.name}.profdata"
        subprocess.run([f"llvm-profdata{a.llvm_suffix}", "merge", "-o", str(data),
                        *map(str, prof.glob(f"{b.name}-*.profraw"))], check=True)
        exported = json.loads(subprocess.run([f"llvm-cov{a.llvm_suffix}", "export", str(b), f"-instr-profile={data}",
                                              "-skip-expansions", *map(str, SOURCES)],
                                             capture_output=True, text=True, check=True).stdout)
        unrun = defaultdict(list)  # file -> line ranges of the functions this binary never ran
        for f in exported["data"][0]["functions"]:
            spans = [(r[0], r[2]) for r in f["regions"] if r[5] == 0 and r[7] == 0]  # this file's code regions
            if not spans or Path(f["filenames"][0]).resolve() not in SOURCES:  # the module's own functions only
                continue
            where = (os.path.relpath(f["filenames"][0], ROOT), min(s for s, _ in spans), max(e for _, e in spans))
            runs[where] += f["count"]
            if f["count"] == 0:
                unrun[where[0]].append(where[1:])
        shown = subprocess.run([f"llvm-cov{a.llvm_suffix}", "show", str(b), f"-instr-profile={data}",
                                "-show-branches=count", *map(str, SOURCES)], capture_output=True, text=True,
                               check=True).stdout
        for line in shown.splitlines():
            if line.startswith("/") and line.endswith(":"):
                current = os.path.relpath(line[:-1], ROOT)
                continue
            m = re.match(r"\s*(\d+)\|\s*([\d.kKMG]+)?\|(.*)", line)
            if m and current:
                key = (current, int(m.group(1)))
                text[key] = m.group(3).strip()
                dead = any(s <= key[1] <= e for s, e in unrun[current])
                if m.group(2) and not (dead and number(m.group(2)) == 0):
                    counts[key] = max(counts[key], number(m.group(2)))
                elif key not in counts:
                    counts.setdefault(key, -1)
            br = re.search(r"Branch \((\d+):(\d+)\): \[True: ([\d.kKMG]+), False: ([\d.kKMG]+)\]", line)
            if br and current:
                k = (current, int(br.group(1)), int(br.group(2)))
                branches[k][0] += number(br.group(3))
                branches[k][1] += number(br.group(4))
    never = sorted(k for k, n in runs.items() if n == 0)
    lines = [k for k, v in counts.items() if v == 0]
    oneway = [k for k, (t, f) in branches.items() if t == 0 or f == 0]
    executable = sum(1 for v in counts.values() if v >= 0)
    print(f"memory coverage: {executable - len(lines)}/{executable} lines, "
          f"{2 * len(branches) - sum((t == 0) + (f == 0) for t, f in branches.values())}/{2 * len(branches)} branch sides")
    for k in sorted(lines):
        print(f"  uncovered line {k[0]}:{k[1]}  {text.get(k, '')[:100]}")
    for k in sorted(oneway):
        t, f = branches[k]
        print(f"  one-way branch {k[0]}:{k[1]}:{k[2]} true {int(t)} false {int(f)}  {text.get((k[0], k[1]), '')[:90]}")
    for f, s, e in never:
        print(f"  function no test ran {f}:{s}-{e}  {text.get((f, s), '')[:90]}")
    return 1 if lines or oneway or never else 0


if __name__ == "__main__":
    sys.exit(main())
