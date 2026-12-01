#!/usr/bin/env python3
"""The memory module's coverage gate (design/ds/memory.ds, the coverage constraint; the Owner's D9): 100% of lines and
100% of branches of src/drift/core/memory and include/drift/core/memory, measured on the checked build.

    python3 tools/memory_coverage.py BUILD_DIR [--llvm-suffix -18]

BUILD_DIR is a clang build with -fprofile-instr-generate -fcoverage-mapping, DRIFTCORE_MEMORY_TESTING and
DRIFTCORE_MEMORY_COVERAGE on. Each memory test runs with its own profile per process (LLVM_PROFILE_FILE=...%p) and
threadsafe death tests, so a death test's child, which re-executes the binary and dies in abort(), writes its own
counts (w2:p23). The profiles are merged; a template's instantiations are combined per source line and branch. Exits 1
naming every uncovered line and every branch taken only one way.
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
    data = build / "memory.profdata"
    subprocess.run([f"llvm-profdata{a.llvm_suffix}", "merge", "-o", str(data), *map(str, prof.glob("*.profraw"))], check=True)
    objects = [str(binaries[0])] + [x for b in binaries[1:] for x in ("-object", str(b))]
    shown = subprocess.run([f"llvm-cov{a.llvm_suffix}", "show", *objects, f"-instr-profile={data}", "-show-branches=count",
                            *map(str, SOURCES)], capture_output=True, text=True, check=True).stdout
    counts = defaultdict(float)
    branches = defaultdict(lambda: [0.0, 0.0])
    text = {}
    current = None

    def number(c: str) -> float:
        return float(c.rstrip("kKMG")) * {"k": 1e3, "K": 1e3, "M": 1e6, "G": 1e9}.get(c[-1], 1)

    for line in shown.splitlines():
        if line.startswith("/") and line.endswith(":"):
            current = os.path.relpath(line[:-1], ROOT)
            continue
        m = re.match(r"\s*(\d+)\|\s*([\d.kKMG]+)?\|(.*)", line)
        if m and current:
            key = (current, int(m.group(1)))
            text[key] = m.group(3).strip()
            if m.group(2):
                counts[key] = max(counts[key], number(m.group(2)))
            elif key not in counts:
                counts.setdefault(key, -1)
        b = re.search(r"Branch \((\d+):(\d+)\): \[True: ([\d.kKMG]+), False: ([\d.kKMG]+)\]", line)
        if b and current:
            k = (current, int(b.group(1)), int(b.group(2)))
            branches[k][0] += number(b.group(3))
            branches[k][1] += number(b.group(4))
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
    return 1 if lines or oneway else 0


if __name__ == "__main__":
    sys.exit(main())
