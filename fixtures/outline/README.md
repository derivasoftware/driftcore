# outline: the second language of driftcore's tests

A slice of driftspec's grammar (packages, modules holding classes, attributes and `key: text` fields, classes holding
methods and attributes), kept for one thing sketch cannot show (DS-986): driftspec's error recovery wraps two
misspelt openers of closed blocks (`clas A { ... }` then `clas B { ... }`) in one error, and the second has to be said
as an error of its own. sketch's recovery splits such blocks into two errors, so the case needs a grammar that
recovers as driftspec's does.

- `grammar/grammar.js`; `src/` is what `tree-sitter generate` (CLI 0.26.12) writes from it; regenerate it with the
  grammar.
- `include/outline/Language.hpp`, `src/Language.cpp`: the grammar, `.ol`, its field names and where a syntax error
  sits in outline's words.
