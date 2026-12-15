The design of driftcore, written in DriftSpec (`argos.toml` reads it from here; CI checks it with DriftSpec's `ds`,
taken from the group's registry as a check-time tool only).

- `hld.ds`: the package, its system requirement SREQ-00021-1, its modules, and the `depends` definition every rule
  uses.
- `ds/<module>.ds`: each module's design, moved from DriftSpec's with the requirements it answers to (DS-502 for
  parse, text, emit and format). Its requirements keep their ids and DriftSpec retires them when it consumes
  driftcore; their verifications are driftcore's own, over the tests that moved with the code.
- `ds/render.ds`, `ds/layout.ds`, `ds/theme.ds` (DS-511): render, layout and theme, with the Notation (DS-499) and the
  Palette (DS-509) a language hands them. The projection of DriftSpec's model into the IR (its projectors, the export)
  and the writers of DriftSpec's own pages (the playground, the design page) stay DriftSpec's.
- `ds/viewer.ds`, `ds/live.ds` (DS-1071): the scene, the viewer's page with its palette, and the live session, moved
  into the core by the Owner's decision of 2026-12-11; the scene is the vocabulary every drift tool shares
  (doc/LEAKS.md), and the viewer's colours are written here only (DS-1186).
- `ds/finding.ds` (DS-522): the findings catalogue a language hands its codes, its rows and its severity table, new in
  driftcore with its requirement REQ-00304-1 and its verification VER-00327-1. DriftSpec's own catalogue stays in its
  Metamodel until DriftSpec takes this one.
