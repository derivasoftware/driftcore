# driftcore: what leaked, and how each leak was closed

A closed record. driftcore was copied verbatim from DriftSpec (driftspec origin/main `15030bd`, driftcore `1f8ba9d`,
2026-11-25), and it compiled and passed every test alone. What still named DriftSpec inside the copy is listed here
as L1 to L9, with the card that closed it. The code and the design cite these names ("LEAKS L8"), so they stay.

Since DS-652 (0.1.30) no file of `src/` or `include/` names DriftSpec or holds a word of its language, and driftcore's
own tests read a language of their own, sketch (`fixtures/sketch`, DS-646), not DriftSpec. A tool hands the core what
is its own through `parse::Language`, `render::Notation`, `theme::Palette` and `finding::SeverityTable`; README.md
says what is public and who uses it.

## 1. Inside the core: what named DriftSpec, and how it was closed

| # | What it was | How it was closed |
|---|---|---|
| L1 | `parse/Parser.cpp` called `tree_sitter_driftspec()`; the library linked DriftSpec's grammar | a language hands its grammar in `parse::Language` (`eab5e3a`, 2026-11-25) |
| L2 | `.ds` hard-wired when reading a folder | the extension, in `parse::Language` (`eab5e3a`) |
| L3 | `parse/Field.hpp`, the 57 fields of DriftSpec's grammar as the reader's enum | the language hands its field names, in the order of its own enum, and `TreeReader` reads any enum (`eab5e3a`) |
| L4 | `render/Ir.cpp` `badgeOf`: the badge letters of DriftSpec's kinds | the badges are the language's `render::Notation` (DS-499, 0.1.4) |
| L5 | `render/Layout.cpp`: inheritance and realization inverting layers; initial, final, note and container sized by name | shapes and edge styles in the Notation (DS-499); its rest, dashed frames and the shared canvas (DS-524); edges that order no layer (DS-525); a node's least width (DS-546) |
| L6 | `render/Svg.cpp`, `render/Text.cpp`: drawing by DriftSpec's kinds and sections (actor, lifeline, attributes, methods) | actors, lanes and member sections in the Notation (DS-499); the CSS classes a node gets (DS-562) |
| L7 | `layout/RouterFactory.cpp`: a diagram of kind `state` got curved routes | the diagram kinds drawn in curves are the Notation's (DS-499) |
| L8 | `theme/Theme.cpp`, `theme/Writers.cpp`: a colour per DriftSpec kind; DriftSpec's five pages written in the core | each kind's colour is the language's `theme::Palette` (DS-509, 0.1.5); each page's stylesheet too, filled by one `PageVariables` writer (DS-592, 0.1.20); a theme with no sequence palette draws (DS-560) |
| L9 | `render/Ir.hpp`: a comment about DriftSpec's `refs` keyword | reworded (DS-499) |

After the nine, five more places still held DriftSpec, found later and closed the same way:

| What it was | How it was closed |
|---|---|
| where a syntax error sits, said in DriftSpec's words (in a class, in a module...) | the language's table of places, `parse::Language::places` (DS-523; verified by DS-567) |
| a completion's and a syntax error's "@annotation" and "key: value" | the language's words for its symbols, `parse::Language::symbolWords` (DS-652, 0.1.29 to 0.1.30) |
| `finding::SeverityTable::standard()`, DriftSpec's table, and comments naming DriftSpec's types | the table is the tool's data; the comments say what the core's types are (DS-600, 0.1.21) |
| the tests' copy of DriftSpec (its grammar, notation, palette, severities and theme outputs) | a language of the tests' own, sketch; DriftSpec proves its drawing in its own build (DS-646, 0.1.27) |
| the parser's requirements still saying ".ds" and "the DriftSpec grammar" | REQ-00008-4 and REQ-00080-4 (DS-652, draft until the Owner approves them) |

## 2. Left outside: each tool's, by design

These were not copied, because they are written against a tool's model. They stay each tool's own; the core gives
what they need around them.

| Piece | Where it is | What the core gives it |
|---|---|---|
| the findings catalogue | **in the core** since DS-522 (0.1.8): `finding::Catalogue<Code, Row>` over a tool's Code enum, its severities a `SeverityTable`; DriftSpec's catalogue moved onto it (C3) | the catalogue and the one maker of a finding |
| format's documents (IR, layout, cells, report, answers) | each tool's; DriftSpec keeps its own | `format::IFormat`, `Description` and the sinks of `emit` |
| the rule engine (Facts, Solver, Evaluator, RuleValidator, Strata, Variables) | DriftSpec's, typed on its model | none yet: the generic model it would need is parked (below) |
| query's Pattern and Walk | DriftSpec's | none yet, as the rule engine |
| service: use cases and the workspace | each tool's composition root | none |
| render's projectors (model to IR) | each tool's, by nature | `render::IrDocument`, the IR every drawing reads |
| scene and the viewer page | **in the core** since DS-1071 (0.2.69, the Owner's decision of 2026-12-11): the scene is the vocabulary every drift tool shares (requirements, verifications, behaviours, rule and walk views, tours), no tool's grammar; the one thing of a tool it needs, where an identity splits, the tool lends (`scene::IIdentities`). The viewer's palette has one writer, `viewer::ViewerPalette` (DS-1186); a tool that wants the viewer to wear its own look checks those values, it does not write them | the scene's document, the viewer's page, its files and its palette |

The generic model, the rule engine and the proof that DriftSpec's rules evaluate identically through it are parked on
the local branch `spike/generic-model`, until the Owner decides on the base kinds and the metadomain.
