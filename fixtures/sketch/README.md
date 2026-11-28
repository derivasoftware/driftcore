# sketch: the language of driftcore's own tests

driftcore names no language: each tool hands it its grammar, its words, its look and its severities. The tests
need one language to hand them, and sketch is it (DS-646). It is small on purpose and belongs to no tool:

- `grammar/grammar.js`: groups that nest, boxes with bases holding `key: text` entries and `@kind value` tags,
  `//` comments. `src/` is what `tree-sitter generate` (CLI 0.26.12) writes from it; regenerate it with the grammar.
- `include/sketch/Language.hpp`, `src/Language.cpp`: the grammar, `.sk`, the six field names in the order of
  `sketch::Field`, and where a syntax error sits in sketch's words.
- `include/sketch/Notation.hpp`: the drawing's contract with plantuml-render for node and edge kinds (box,
  container, note, lifeline, state; inheritance to attachment), and sketch's own classifiers and badges (widget W,
  gauge G, dial d; a plain box B, an abstract one X), member sections (fields, actions) and curved diagram (flow).
- `include/sketch/Palette.hpp`, `src/Palette.cpp`: the plain drawing's token names in colours of sketch's own, one
  rule by kind, one page (`panel`), and each kind's badge in a terminal.
- `include/sketch/Severities.hpp`: error, warning, note.
- `tests/corpus`: files that parse; `tests/theme`: what the theme wrote from sketch's palette when it was made, which
  the writer tests pin.

A tool's own look and words are not copied here: each tool proves its drawing in its own build.
