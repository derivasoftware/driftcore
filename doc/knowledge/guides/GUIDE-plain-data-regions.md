---
id: BOK-00007-1
type: guide
title: What a run computes lives in regions of plain data, addressed by offsets
tags:
  - memory
  - performance
  - layout
---

# What a run computes lives in regions of plain data, addressed by offsets

The Owner set this principle on 2026-11-30, for the drift tools' core: the data a run
computes (entities, names, relations, the sets a check works over) is laid out so that it
could be handed to a GPU and processed in parallel, above all on hardware where the CPU and
the GPU share one memory and nothing is copied. It is not a GPU port. The `std::pmr`
interfaces stay on top for code that wants containers; this guide is about what lives inside.

## The rules

- **Contiguous.** A region is one block, or a list of fixed-size chunks, that can be mapped
  or copied as it is.
- **Plain data.** Only trivially copyable values: no `std::string`, no `std::vector`, no
  virtual function, no owning pointer inside a region. Its bytes are its values.
- **Integer ids instead of strings.** A name is interned once; everything else holds its
  `uint32_t` id.
- **Offsets instead of pointers.** A value names another by its offset or index in the same
  region, so the block means the same at any address and on any device.
- **Columns for hot tables.** One array per field (structure of arrays), so a scan touches
  only the field it reads.
- **Relations as flat tables.** `(from, to)` pairs, with compressed adjacency (CSR) in both
  directions.
- **Bitsets for dense sets.** A kind and its descendants, an affected set, a delta.

## Why it pays before any GPU

At today's sizes a GPU would not pay: moving the data and launching the work cost more
than the work. The layout earns its keep on the CPU anyway. Column scans stay in cache,
set algebra on bitsets is a few instructions per 64 entities, a region is reset in one
step instead of freed value by value, and a region can be compared or dumped byte for
byte, which suits an identity gate.

## What it costs

- Variable-size values (text) need a blob and offsets into it.
- Debugging reads ids, not names: tools print through the name table.
- Code is written against columns and indices rather than objects.

## Consequences for a memory module

- A region accepts only plain data, and says so at compile time.
- A 32-bit offset bounds a region at 4 GiB; past that it refuses rather than wraps.
- Memory goes back by whole runs (a rewind to a mark, a reset, a trim), never one value
  at a time: freeing values one by one is what the layout exists to avoid.
