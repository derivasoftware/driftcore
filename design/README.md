The design of driftcore, written in DriftSpec (`argos.toml` reads it from here; CI checks it with DriftSpec's `ds`,
taken from the group's registry as a check-time tool only).

- `hld.ds`: the package, its system requirement SREQ-00021-1, its modules, and the `depends` definition every rule
  uses.
- `ds/<module>.ds`: each module's design, moved from DriftSpec's with the requirements it answers to (DS-502 for
  parse, text, emit and format). Its requirements keep their ids and DriftSpec retires them when it consumes
  driftcore; their verifications are driftcore's own, over the tests that moved with the code.
- `ds/render.ds`, `ds/layout.ds`, `ds/theme.ds` (DS-511): render, layout and theme, with the Notation (DS-499) and the
  Palette (DS-509) a language hands them. The projection of DriftSpec's model into the IR (its projectors, the export),
  the scene, and the writers of DriftSpec's pages stay DriftSpec's.
