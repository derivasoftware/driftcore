The design of driftcore, written in DriftSpec (`argos.toml` reads it from here; CI checks it with DriftSpec's `ds`,
taken from the group's registry as a check-time tool only).

- `hld.ds`: the package, its system requirement SREQ-00021-1, its modules, and the `depends` definition every rule
  uses.
- `ds/<module>.ds`: each module's design, moved from DriftSpec's with the requirements it answers to (DS-502 for
  parse, text, emit and format). Its requirements keep their ids and DriftSpec retires them when it consumes
  driftcore; their verifications are driftcore's own, over the tests that moved with the code.
- render, layout and theme follow from their owner (tab 7).
