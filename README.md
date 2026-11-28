# driftcore

The language-independent core of the drift tools: what every tool of the family shares, whatever language
it reads. It was cut out of DriftSpec, unchanged, and DriftSpec is its first consumer.

| Module | What it does |
|---|---|
| `parse` | reads files of a language into tree-sitter trees; the language hands the parser its grammar, its file extension and its field names (`parse::Language`) |
| `text` | the text helpers every module shares: lines, UTF-8, escaping |
| `emit` | the sinks a document is written into: JSON (streaming) and text |
| `format` | a document's description paired with a sink; packing |
| `layout` | geometry: engines that place nested boxes, sequences and tables, and route the edges |
| `render` | a diagram's IR composed for a technology and drawn as SVG or as terminal text |
| `theme` | the one theme every drawing and page takes its colours and measures from |
| `finding` | a language's findings catalogue: one row per code of its `Code` enum (the core's columns, or a row it derives from them), checked when made, over a severity table the language hands it; the one maker of a finding |

The namespace is `drift::core::` (each module a namespace under it, `drift::core::render`), its headers under
`include/drift/core/`: the drift family has one root namespace, `drift::`, one child per tool (`drift::core`,
`drift::dc` for driftcause, `drift::ds` for DriftSpec once it builds on driftcore). Owner, 2026-11-26 (DS-529).

## Use it from a tool

driftcore builds on its own and as a subproject. A tool takes it with CMake's `FetchContent`:

```cmake
include(FetchContent)
FetchContent_Declare(driftcore GIT_REPOSITORY git@gitlab.semantiqa.dev:deriva/drift/driftcore.git GIT_TAG main)
FetchContent_MakeAvailable(driftcore)
target_link_libraries(mytool PRIVATE driftcore::driftcore)
```

`FETCHCONTENT_SOURCE_DIR_DRIFTCORE` builds from a local checkout instead. As a subproject driftcore builds
no tests and sets nothing global; it pins its third-party libraries (tree-sitter, nlohmann_json, miniz;
googletest for its tests), and a tool that declares one of them first uses its own. A tool links its grammar
against `driftcore::tree_sitter`.

| Option | Default | |
|---|---|---|
| `DRIFTCORE_BUILD_TESTS` | on when top level | build and register the tests |
| `DRIFTCORE_WARNINGS` | on when top level | `-Wall -Wextra -Wpedantic` on driftcore's own sources |

## Build and test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
(cd build && ctest -j4)
```

The tests read a language of their own, sketch (`fixtures/sketch`): a small grammar, its notation, its palette
and its severities, the language's half of every seam, never part of the library. No tool's look or words are copied
here; each tool proves its own drawing in its own build (DS-646).

## Licence

Apache License 2.0: see `LICENSE`. The version is in `version.json`, the manifest CI's version jobs read
(`VERSION_MANIFEST`); CMake reads it too. Each merge request bumps it once.
