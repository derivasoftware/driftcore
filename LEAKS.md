# driftcore: what leaked (proof of concept, step 3)

DriftSpec's language-free core, copied from driftspec origin/main `15030bd` (commit `1f8ba9d`, verbatim) and
built standalone (`0a2b1db`): 8,049 lines in `src/` and `include/`, 81 tests. **It compiled and passed
every test without a single source change.** The include boundary held. What follows is what still
names DriftSpec inside the core, which is the interface a second language would need opened, and what the
core lacks because it sits on DriftSpec's model.

## 1. Inside the core: DriftSpec still named

| # | Where | What | The interface it needs |
|---|---|---|---|
| L1 | `parse/Parser.cpp:17,22` | `tree_sitter_driftspec()` hard-wired; the library links DriftSpec's grammar (here a fixture) | `Parser(const TSLanguage*, extension)`: the language hands the core its grammar (drifttask's seam A) |
| L2 | `parse/Parser.cpp:104` | `.ds` hard-wired when reading a folder | the extension, with the grammar |
| L3 | `parse/Field.hpp` | the 57 fields of DriftSpec's grammar, as an enum TreeReader reads by id | the language supplies its field table (template or table by name; drifttask's seam B was an include-path shadow) |
| L4 | `render/Ir.cpp:128` `badgeOf` | badge letters for DriftSpec's kinds (class C, interface I, ... requirement R) | a table of badges the language gives the renderer |
| L5 | `render/Layout.cpp:24,29,34,81` | `inheritance`/`realization` invert the layer direction; `initial`, `final`, `note`, `container` have their own sizes | shape and edge semantics as data on the IR (a node shape, an edge's direction) instead of DriftSpec's kind names |
| L6 | `render/Svg.cpp`, `render/Text.cpp` (22 lines) | drawing by kind and classifier (`actor`, `lifeline`, sections `attributes`/`methods`) | the same: shape and section kinds as IR vocabulary the core defines |
| L7 | `layout/RouterFactory.cpp:14` | a diagram of kind `state` gets curved routes | the route style as an IR field |
| L8 | `theme/Theme.cpp`, `theme/Writers.cpp` | a colour per DriftSpec kind; writers for DriftSpec's pages (viewer, night viewer, live page, playground, design page) | the palette's kinds and the pages as the language's table; the core keeps the SVG and terminal stylesheets |
| L9 | `render/Ir.hpp:26` | a comment about DriftSpec's `refs` keyword | none (cosmetic) |

L1 to L3 stop a second language from compiling against the core at all. L4 to L8 let it compile but draw
with DriftSpec's look: they are the open-core work of DS-392 and DS-394 (geometry and format), and the
same closed tables drifttask-mini and Pablo's spike found.

## 2. Left outside: core by nature, tied to DriftSpec's model

These were not copied, because their includes reach `model`. Each is what the composition root (DS-149)
and the open core (DS-167) have to turn into an interface.

| Piece | Lines | What ties it | The interface it needs |
|---|---:|---|---|
| format's IR, layout and cells descriptions | ~250 | declared in `Descriptions.hpp` beside scene, report and answers | split the header: a pure file move, no logic |
| the findings catalogue | ~400 | `model::Code`, one closed enum; severities and rows inside `Metamodel` | `Catalogue<Code>` per language, the severity table as data (drifttask's seam C) |
| the rule engine (Facts, Solver, Evaluator, RuleValidator, Strata, Variables) | ~1,000 | typed on `model::Model`, `Formula`, `Literal` | a graph of entities and relations the engine reads, and the rule language's AST in the core |
| query's Pattern and Walk | ~300 | `model` entities and scopes | the same graph |
| service: IUseCase, Outcome | 46 clean | the use cases and `api::Workspace` on model, check, scene | the composition root: a language registers its use cases and its workspace |
| render's projectors | 1,429 | model to IR | per language by nature: the core only needs `IProjector` over the language's model, not `model::Entity` |
| scene and the viewer page | ~1,300 | DriftSpec's perspectives and layers | the viewer-page protocol declared in the contract (drifttask's gap 1) |

## 3. What this says

- The drawing chain (text, emit, layout, theme, render's drawing half) is already a library: 8,000 lines
  that build and test alone, as is.
- The one thing that keeps it from serving another language at compile time is parse (L1 to L3), about
  20 lines of change.
- Everything else of the "core" the drift family wants (findings, rules, query, use cases, viewer) is
  written against one model with DriftSpec's closed Kind enum. Opening the core means a model the core
  owns (entities, relations, fields, locations) with the language's kinds as data, and DriftSpec's
  `model` becoming its first client.

## How to build

```bash
cd ~/code/driftcore
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release   # add -DFETCHCONTENT_SOURCE_DIR_<NAME>=... to build offline
cmake --build build -j4 && (cd build && ctest -j4)
```

---

# Steps 1 to 4: base kinds, the generic model, the rule engine, DriftSpec as a child

Done (2026-11-25): the parser seam (`parse::Language`), the kind table with the base kinds (`ds::kind`), the
generic graph (`ds::graph`), the rule engine (`ds::rules`, ported from DriftSpec's check) and query's
`Pattern`. 87 tests pass.

## The proof: DriftSpec's rules through the core, identical

`tools/driftspec-rules/compare` loads each workspace with DriftSpec's own engine, translates its model into
the core's graph (DriftSpec's kinds as children of the bases), runs the core's rule engine, and compares.
The comparison covers every rule finding (code, file, line, message), every breach (bindings and witness),
and every table, row and cell. It ran on all 110 folders of `.ds` in DriftSpec's repository, plus its design
with the tour lesson (both rule tables) and its design with every rule flipped (holds/never, 82 claims).
**112 of 112 are identical: 516 formulas, 490 rule findings, 38,426 breaches, 2 tables.** Result:
`tools/driftspec-rules/RESULT.txt`.

## What the rule engine needed opened (the interface a domain gives it)

| # | Seam | Why |
|---|---|---|
| R1 | `INames::resolve(name, scope)` | how a name written in a formula resolves is the domain's scoping (DriftSpec's Resolver: innermost scope outward, then the one class of that name in the package) |
| R2 | `Formula::role` (rule, definition, table) | the engine told them apart by DriftSpec's kinds `Rule`, `Definition`, `Diagram` |
| R3 | `Domain::argsTo` | `arg` literals read a call's arguments against the parameters of what it calls; `graph::Entity` has no params or args (DriftSpec's own) |
| R4 | `Domain::joins` | which kinds a relation may join (the vacuity warning), DriftSpec's `RelationSpec` |
| R5 | `Domain::boxOf` | an artefact that hangs from nothing by contains is in the box it was written in, read from its scope by stripping DriftSpec's `@` or `:` |
| R6 | the breaches and tables kept by the evaluator | it wrote them into DriftSpec's model |

## Found by the proof

- **Three of DriftSpec's kinds are named like the approved bases: `operation` (an interface's operation),
  `step` (a walkthrough step) and `view`.** BASE-KINDS.md forbids a domain to reuse a base's name. No rule
  in DriftSpec's workspaces ranges over the three, so the tool took each as the base itself and nothing
  differed, but in general `for o: operation` would now take methods too. To decide: rename the three
  bases, rename DriftSpec's three kinds, or let a domain's kind *be* the base of its name.
- **query's `Walker` stays DriftSpec's.** It walks sequences, frames, alternative branches and scenarios.
  That is DriftSpec's behaviour semantics, not a generic mechanism: it would need the base `behaviour` and
  `step` to carry an order and branches. `Pattern` came across. Its separator (`::`) and template arity (`<`)
  are DriftSpec's identity syntax, the separator given by the domain.
- **`graph::Entity` is deliberately smaller than DriftSpec's**: no params, args, transitions or state rules.
  They are DriftSpec's own fields (or R3). The rule engine never needed them.
