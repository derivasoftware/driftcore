#!/usr/bin/env python3
"""driftcore's own sources, compiled for syntax only with the toolchain of the build it lives in (DS-1069).

driftspec builds driftcore for the browser with Emscripten, whose standard library is libc++. A header that
libstdc++ pulls in by the way and libc++ does not (<iterator> for std::back_inserter) breaks that build and no
other; driftcore's CI builds with gcc and libstdc++ only, so it never saw it. This reads compile_commands.json from
a build configured with emcmake and compiles each of driftcore's own .cpp files with -fsyntax-only, in parallel:
no object is written, and the third-party sources under _deps are not compiled.

    python3 tools/wasm_syntax.py <build folder> [--jobs N]

Exit 0 when every file compiles; 1 otherwise, with the compiler's messages.
"""
from __future__ import annotations

import argparse
import json
import shlex
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path


def syntax_only(entry: dict) -> list[str] | None:
    """The entry's command compiling for syntax only, or None when the file is not one of driftcore's own sources."""
    file = entry["file"]
    if not file.endswith(".cpp") or "/_deps/" in file or "/src/" not in file:
        return None
    words = entry["arguments"] if "arguments" in entry else shlex.split(entry["command"])
    out, skip = [], False
    for word in words:
        if skip:
            skip = False
        elif word == "-o":
            skip = True  # and the object it names
        elif word != "-c":
            out.append(word)
    return out + ["-fsyntax-only"]


def compile_one(item: tuple[str, list[str]]) -> subprocess.CompletedProcess:
    """One (directory, command) compiled, its output kept."""
    return subprocess.run(item[1], cwd=item[0], capture_output=True, text=True, check=False)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("build", type=Path)
    parser.add_argument("--jobs", type=int, default=2)
    args = parser.parse_args(argv)
    entries = json.loads((args.build / "compile_commands.json").read_text())
    work = [(e["directory"], c) for e in entries if (c := syntax_only(e)) is not None]
    if not work:
        print(f"{args.build}: no source of driftcore's own in compile_commands.json", file=sys.stderr)
        return 1

    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        done = list(pool.map(compile_one, work))
    failed = [d for d in done if d.returncode != 0]
    for d in failed:
        sys.stderr.write(d.stdout + d.stderr)
    print(f"{len(work)} sources compiled for syntax only, {len(failed)} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
