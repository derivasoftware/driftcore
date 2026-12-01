---
id: BOK-00009-1
type: guide
title: A file is a unit of work because its parse depends on its text alone; parallelism is an option, measured apart
tags:
  - parse
  - exec
  - performance
---

# A file is a unit of work because its parse depends on its text alone; parallelism is an option, measured apart

A tool built on driftcore reads a workspace of files. Each file's tree, text as read and syntax errors follow from its
text and its language alone (CST-00521-1). That is what lets the files be parsed through driftcore's executor, one unit
per file, at any number of jobs with byte-identical results (REQ-00520-1, exec's CST-00018-1).

## Why a file can be a unit

- **No parser state outlives a file.** A tree-sitter parser is reset by each parse, so a parser that has read every
  other file gives the same tree as a fresh one.
- **The language is read only.** Its tables and its external scanner hold nothing between calls. DriftSpec's scanner
  creates no state at all.
- **No file reads another while it is parsed.** What crosses files (names, references) comes later, in the tool's
  binding, over the parsed files in the order given.

A language whose external scanner kept state between files would break this. Its files would have to be parsed in one
thread.

## How the units run

- **One parser per worker, made before the phase.** Worker 0 is the caller's own parser. A tree-sitter parser belongs to
  one thread.
- **Each file's result goes into its own slot,** read back in the order the files were given, never in the order they
  finished (exec's CST-00019-1).
- **No arena.** tree-sitter allocates by itself, so parse needs nothing from the memory module's per-worker arenas.

## -j1 is the product; -jN is reported apart

The Owner's rule (2026-12-01): driftcore is oriented to parallelism and enables it like make. It runs at -j1 by
default, -jN only when asked, with byte-identical results.

- **Every gain is measured and claimed at -j1:** callgrind, and single-thread wall time.
- **-jN is a separate column.** On DriftSpec's design, `ds check` went from 238 ms at -j1 to 215 ms at -j8 (STORE phase 2).
- **The rest of parsing is tree-sitter's runtime:** about 300 M instructions on that design, already built `-O3`.
  Lowering it means changing the grammar, which changes trees.

## When adding another kind of unit

Diagrams to lay out and draw, or strata of rules, become units the same way:

- prove the unit depends only on what is read-only for the phase;
- give each worker what it may not share;
- write each result into its own slot;
- test -jN against -j1 byte for byte, many times.
