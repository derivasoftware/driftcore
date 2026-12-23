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
| `finding` | a language's findings catalogue: one row per code of its `Code` enum, or per code it reads at run time (`CodeId`, its place) (the core's columns, or a row it derives from them), checked when made, over a severity table the language hands it; the one maker of a finding |
| `exec` | a phase of independent units run by an executor, each writing only its own slot, read back in index order whatever the order they finish in (DS-744) |
| `scene` | the scene a tool's viewer shows: the vocabulary every drift tool shares (requirements with their use cases and outcomes, verifications, behaviours and calls, rule and walk views, breaches, tours), filled by the tool from its own model; the one thing of a tool it needs, where a behaviour's identity splits into subject and scenario, the tool lends through `scene::IIdentities` (DS-1071); a tool that gives the scene its placement (`scene::PlacementProfile`) gives each node its measures instead of its boxes, and `scene::Placer` places it after the size rules (`scene::SizeRule`: hide-private, layout); the same source compiles to WebAssembly for the browser's placer (DS-1334, DS-1349), which can place the isolated boxes alone, together at the top; a tool declares the words it writes (`scene::SceneKind`, each with its `scene::Role`, category and notation, and `scene::SceneTag`), each node carries its role, its tags and a row its parts (`scene::Member`), and `scene::Vocabulary` composes a row's label from them, the text the tool measures and the scene writes (DS-1335); the presentation layer's rules, one language for every layer (core, tool, design, agent, reader), read by `scene::StyleSheet` and resolved by `scene::Cascade` into each node's and relation's look, which the placer sizes by and the scene carries with its sources (`SceneDocument.styles`, DS-1336); the core's layer (`viewer/core.style`) is the first source of every scene and names only roles, the core's node kinds and relation kinds, so a tool brings the look of its own words in its layer, held to the words it declares (DS-1337); it says by node kind the form the viewer's one painter draws each node in (`draw` frame, box or port), its corners and colours, and a relation's `badge` names its far end on its source's header (DS-1338); what an agent marks goes by two channels, its highlights as rules of the agent's layer above the design's (`highlight`, `note`) and its numbered notes as a list apart that changes no look, the live tools unchanged (DS-1339); a panel of artefacts paints each class it names with the look the core resolves for it, `looks.artefacts`, from rules of `artefact` or `kind` alone: its letter, chip and colour, the core giving none (DS-1355); the reader's page is the tool's to declare, `SceneDocument.view` (`scene::SceneView`): the name it says it is of, its perspectives and what each draws and opens, the panels of its bar and the list each shows (`scene::ViewList`, `scene::ListOf`), their filters, the tabs of a box's card, the counts of a closed module, the relations the reader may draw and the words it writes; a scene that declares none shows its boxes, their contents and relations, the levels and the search, since the core holds no word of any tool (REQ-01826-1) |
| `viewer` | the viewer's page written from a scene (`ViewerPage`, `SceneDescription`), its files compiled in, a delta drawn over it, and its palette: the viewer's colours live once, in `ViewerPalette` (DS-1071, DS-1095, DS-1186); a page whose scene carries a placement carries `placer.wasm` beside it, `PagePlacer` built for the browser with the packing engine alone, and the viewer places the scene again with it when a size rule changes: private members, isolating, a box folded or laid out otherwise (DS-1349). The build is kept in `viewer/placer.wasm`, written by `tools/placer_wasm.sh` and checked by CI's `wasm-placer`, so a tool's build needs no Emscripten. The viewer's code and its own styles are the same on every page, so they are compiled in packed (`viewer/viewer.pack`, `viewer/style.pack`) and a page with no mode of its own packs only its scene; after a change to `viewer/scene.html`, `DRIFTCORE_WRITE_FIXTURES=1 test_integration_viewer --gtest_filter='*TheCompiledInFilesAreTheViewersFiles*'` writes them anew, and that test fails while they lag (DS-1357). The lines of the viewer's code that are only a comment stay in the source and travel in no page |
| `memory` | where a run puts what it computes: a `Region` of plain data addressed by offsets (one contiguous block, grown by relocation, ready to be mapped as is) and an `Arena`, the `std::pmr::memory_resource` for containers that hold pointers; both rewound when a search backtracks and reset, not freed, between runs; a `Column` per field of a table |
| `workspace` | the workspaces a tool reads together (DS-1006): named roots in the order given, the first the reader's own, each a folder or the files a caller hands it with no folder (DS-1038), their files in path order and their bytes read through it; the versions a tool reads, from a source the caller hands them through (`VersionSource`), the core reading no git; the one splitter of a `root:` prefix every tool shares; the roots a run names and did not load, listed for its output, never an error; a relation as written, untyped, with where it is written. It parses nothing and resolves no scope: those stay the tool's |
| `facts` | one version of a model as facts (DS-1035): entities by text keys inside their parents, relations between keys, fields and findings, in the shape every drift tool fills and the delta reads. It names no kind, relation or field: the tool declares each word with what a reader must know of it (a kind's perspective and whether its children are kept in order, whether a relation kind is derived, a field's class) |
| `delta` | what changed between two versions of a model, from their facts (DS-1036): `FieldHash`, the one 64-bit hash of an entity's fields by class (kind included, key not), the same on every run and platform, with the mix the print and the ladder build on; `Print`, a version reduced to what tells what changed, and `ModelDelta`, the delta between two prints by identity key (entities added, removed, changed with their fields, moved; relations and findings counted), written through any sink; each finding that appears, goes or changes has its cause, the facts it binds, the engine, both or unexplained (`FindingCauses`, DS-1040), and a finding is its code, subject and bound keys, so one said otherwise is changed |

The namespace is `drift::core::` (each module a namespace under it, `drift::core::render`), its headers under
`include/drift/core/`: the drift family has one root namespace, `drift::`, one child per tool (`drift::core`,
`drift::dc` for driftcause, `drift::ds` for DriftSpec) (DS-529).

Beside the library, `python/drift_core/live` is the live session (DS-1071): a workspace followed version by version,
served to a browser over HTTP and to an agent over MCP by one contract; the tool sets its engine
(`design/ds/live.ds`).

## Public API

What a tool may use of driftcore is every class, struct, enum and function its headers declare under
`include/drift/core/`, as `design/ds/` designs them, but these, which the core uses inside itself and no consumer
names: `parse::Lookahead`, `parse::SyntaxError`, `render::Cell`, `render::EdgeMarkup`, `render::Grid` and
`render::SeqLine`. What the consumers use today (DS-651, measured when DriftSpec's seven modules had switched):

| Consumer | What it uses | Where it says so |
|---|---|---|
| DriftSpec | 129 of driftcore's 135 types and functions, of every module (774 entities with their members) | its design names them as `driftcore@drift@core::…`, read with driftcore's design beside it (DS-949) |
| driftdomain | 36 types (measured at its main 7b056c9, DS-1186): `delta` (Correspondence, IMatchHints, Ladder, ModelDelta, Print), `emit` (SinkFactory), `exec` (SequentialExecutor), `facts` (Containment, FactBase, FieldClass, Frame, Perspective), `finding` (Catalogue, CodeId, CodeRow, Finding, Location, SeverityId, SeverityRow, SeverityTable), `format` (FormatOptions), `layout` (Frame), `parse` (Language, ParsedFile, Parser), `scene` (BreachView, IIdentities, Link, Node, RuleView, SceneDocument), `text` (characters, splitTrimmed), `viewer` (SceneDescription, ViewerPage), `workspace` (QualifiedNames) | its code |
| driftproc | 14 types (measured at its main 9cd5a78, DS-1186): `finding` (Catalogue, CodeRow, Finding, SeverityId, SeverityTable), `render` (IrDocument, IrEdge, IrNode, Notation, Text), `text` (escapeXml), `theme` (Palette, Theme, Token) | its code |
| driftcause | 24 types: `finding` (Catalogue, CodeRow, Finding, Location, SeverityId, SeverityTable), `parse` (Language, ParsedFile, Parser), `render` (BoxesSvgComposer, Figure, IrDocument, IrEdge, IrNode, Metrics, Notation, Rect, Svg, Text), `theme` (IThemeWriter, Palette, Sink, Theme, Token) | its code; its design's `package driftcore` names the four modules |

Each module offers a tool one interface, named after it, `kind: library`, in driftcore's HLD
(`driftcore@drift@core::parse::parse`, ...): a tool's design names it in `@consumes` where one of its modules takes
that module (DS-658). A consumer names what it uses of driftcore in its own design as `driftcore@drift@core::…` and
checks its design with driftcore's read beside it, from the driftcore source its build took (DS-947, DS-949):

```bash
ds check design --with <driftcore source>/design   # driftcore's own entities, no copy of them
```

Every public type and function carries a doc comment, and so does every operation of an interface and every
operation whose behaviour its name does not say (what it throws, what it falls back to); an override is
documented where its interface declares it. Every public type is exercised by driftcore's own tests, on sketch,
the tests' own language (`fixtures/sketch`), not on a consumer's. A change to what a consumer uses is a change
of driftcore's API: it is designed in `design/ds/` first, and one that breaks a consumer's build or behaviour is
`Breaking:` in its merge request and its commit (RELEASING.md). How the core came to name no language, leak by leak, is the closed record in doc/LEAKS.md.

## Use it from a tool

driftcore builds on its own and as a subproject. A tool of the fleet takes it by name through `cmake/fleet.cmake`
(the same file in every drift repository), and may pin a release for builds outside the fleet's CI:

```cmake
include(cmake/fleet.cmake)
fleet_package(driftcore)  # a local copy, else the branch of the same change, else main
target_link_libraries(mytool PRIVATE driftcore::driftcore)
```

What a consumer pins, and when, is written once in RELEASING.md ("What a consumer pins"): by name in the fleet,
`PIN` for builds outside its CI, by version and SHA-256 in a release; it also says how a version is published.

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
