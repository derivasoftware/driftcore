---
id: BOK-00008-1
type: guide
title: A syntax error is said once, where the author wrote it; an echo of it is never said
tags:
  - parse
  - syntax
  - errors
---

# A syntax error is said once, where the author wrote it; an echo of it is never said

A file with one mistake should give one message, at that mistake, naming what the author was writing. A parser that
recovers from errors makes that hard: after the first error, what it reports next depends on how it recovered, not on
what the author wrote. This guide is the reasoning behind three requirements:

- driftcore's REQ-00080-4: every place a file does not parse is listed, one per error no other error holds;
- driftcore's REQ-00361-1: after an earlier error, the box an error sits in is read from the text;
- driftspec's REQ-00167-1: what only echoes an error is not said (DS-654).

## Recovery invents errors, and moves the ones that are real

tree-sitter recovers by skipping or inserting tokens until the text parses again. That keeps the rest of the file
readable, and it has two side effects on what comes after the first error.

**Echoes.** The recovery leaves tokens over, or uses up tokens the author wrote for something else.

- A closing brace with nothing left to close is "unexpected `}`".
- A block closed early is "missing `}`", far from the mistake.
- One wrong line can give two errors on the same line.

None of these is a second mistake: each is the first one, seen again.

**A wrong place.** The recovery can take a box's opening brace into the error, so that box's closing brace closes the
box around it. Every later error is then placed one box too far out.

- `package p { module m { clas A { } clas B { } } }` said the second `clas` was "unexpected ... in a package", although
  the author wrote it inside module m (DS-659).
- The message pointed the author at the wrong box, and listed what a package takes instead of what a module takes.

## What each side does

**driftcore lists, and places from the text** (REQ-00080-4, REQ-00361-1).

- It lists every place a file does not parse, one per error that no other error holds.
- Before the first error, the tree is right, and an error sits in the box the tree says.
- After one, it counts the opening and closing tokens each box of the language writes, from the start of the file to
  the error, and names the box that count leaves open. The text's own delimiters are the one record of where the author
  is that recovery cannot rewrite.

**The tool decides what to say** (driftspec's REQ-00167-1).

- It says each error where it is, and drops what only echoes an earlier one: a brace an earlier error left over or used
  up, or a second error on a line already said.
- While a file does not parse, the findings that come from what the cut left out of the model are not said either:
  names declared nowhere, rules the missing part would keep.
- driftcore does not choose for it. A tool that wants only the first error takes the first; driftspec takes all but the
  echoes.

## The rule, for any parser and any tool

1. **Say what the author wrote, never what recovery made of it.** Where the two disagree, read the text.
2. **An echo is never said.** An error that exists only because an earlier one was recovered from is that earlier
   error. Saying it twice makes the author fix something that is not broken.
3. **Before the first error, trust the tree; after it, trust the text.** Switching sides only after an error keeps
   every error-free file exactly as it was. The identity gate of each tool holds that.
4. **The core lists; the tool decides.** A core that dropped errors on its own would decide for every tool built on
   it, and the tools differ on what to say.

## Measured

When DS-659 made the change, placing from the text after an error changed no output of a file that parses, on
driftspec's design and on driftcause's corpus: both identity gates gave 0 differences. The integration test of
REQ-00361-1 holds the wrong-box case and the error-free case side by side.
