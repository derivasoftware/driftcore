# Changelog

driftcore's versions, newest first. Every merge request bumps `version.json` once (ci-templates' `version-bump`)
and adds its line here under that version (the `changelog` job checks it). A line says what changed for a
consumer of driftcore, then the card and the merge request.

A version heading carries no marker: since 0.1.24 every merged version is published to this project's package
registry (release-publish), so a heading's version is a published one. Since 0.1.45 main's pipeline also tags it
`v<version>` (version-tag). Inside the fleet a consumer takes driftcore by name from main (RELEASING.md).

## 0.2.30

- An edge's label is never set across a container's border: it sits wholly in a module or wholly out of it, in the SVG and in the terminal (DS-897).

## 0.2.29

- Every requirement, constraint and verification of driftcore's design is approved: 22 requirements, 5 constraints and
  26 verifications were drafts. The Owner gave the permission on 2026-12-05 (DS-900).

## 0.2.28

- The old diff mark is gone. The drawings no longer read a `change` in a node's or an edge's refs, so nothing is drawn with a +, -, > or ~ or in a change's colour. `TextPen` loses `ChangeMark` and `changeMarkOf`, `Role` loses `added`, `removed`, `renamed` and `changed`, and the palette and stylesheets lose their colours and style lines. A theme now needs six tokens, not ten: a palette may leave out added, removed, renamed and changed. A consumer that still calls any of these no longer compiles (DS-880, ARCH-04 of driftspec's 0.3 analysis).

## 0.2.27

- After an earlier syntax error, a later one names the box the text left it in and no longer adds a list of what another box takes: `more {` was "in a box; it takes box, group, @kind value" (DS-854).

## 0.2.26

- The label of a straight-line edge is set where its text covers no box and no other label: beside its line, the longest segment first, at a few spots on either side. The SVG, its canvas and the terminal use one search (`LabelSpot`), so they agree. A drawing with nothing in the way does not change; a loop's label stays beyond it (DS-868, DIA-19 of driftspec's 0.3 analysis).

## 0.2.25

- In an SVG drawing, a container's name and an edge's label are drawn over the lines, each on a patch of the colour under it. An edge into a container passes under its name instead of through it, and no line crosses a label, not even between its words. The patch uses the palette's existing colours, so no palette needs a new style (DS-891, DIA-19 of driftspec's 0.3 analysis; a spike for the Owner).

## 0.2.24

- In a sequence drawing, a frame always lies inside the frame that holds it. When an inner frame grows to fit a long label, each frame round it grows too; before, the inner frame stuck out on the right (DS-887, DIA-19 of driftspec's 0.3 analysis).

## 0.2.23

- The text module's class diagram is named CL_TextNamespace, like the other modules' namespace diagrams. Named CL_Text,
  it left the render module's class Text without a diagram in argos's gate (W-CODE-NO-DESIGN, DS-896).

## 0.2.22

- A box, a lane, a message and a frame are as wide as their text's characters, not its bytes: an accented label
  made its box too wide. Drawings with only plain letters do not change (DS-866).

## 0.2.21

- The design has a class diagram for the memory module, CL_Memory, and one for the text module, CL_Text. They were the
  only two modules without one, so the viewer showed them empty (DS-896).

## 0.2.20

- A theme is refused when its palette lacks any of the ten tokens the terminal's roles name, or writes one in another
  form than #rrggbb. Before, added, removed, renamed and changed went unchecked, and a palette without one failed later,
  while drawing, with an error that did not say what was wrong (REQ-00844-1, DS-886).
- Integration tests now verify REQ-00840-1, REQ-00842-1, REQ-00843-1, REQ-00844-1 and REQ-00845-1 the way a consumer
  calls driftcore, and the sweep's count of edges drawn through a box has a verification of its own (DS-886).

## 0.2.19

- A sequence drawing shows its "fold" marks only where it can fold: they stay hidden until the drawing's own script
  runs. A static picture of a sequence no longer offers a fold that does nothing (DS-865).

## 0.2.18

- What a drawing writes lies inside its picture: a label left beside an arrow's middle, frames nested round a sequence's first lane, and in text a long label between narrow boxes; a sequence opened on its own takes its dark frame colours (DS-863).

## 0.2.17

- The tests are built as one program per folder, not one per file (21 instead of 153), so the evidence job records
  them in less time. The sketch fixture builds its theme at first use (DS-876).

## 0.2.16

- A test lays out 200 generated graphs: no box overlaps another or leaves its container, every edge gets a route, and the edges drawn through a box are counted, today's 738 of 2,941 their ceiling, not a goal. Nothing a consumer calls changes (DS-867).

## 0.2.15

- What keeps a reference to a notation, a document or a parsed file refuses a temporary one where it is made: `Svg(theme, Notation())` and `TreeReader(parser.parseText(...))` no longer compile. They read freed memory before. A temporary used and dropped in one line is refused too: hold it in a variable (DS-864).

## 0.2.14

- The docs say what happens to a merged version: it is published to the registry (since 0.1.24) and tagged
  `v<version>` (since 0.1.45). They said that no version had a tag yet. No code changes (DS-793).

## 0.2.13

- A palette that lacks a token the theme needs, or writes its light colour in another form than `#rrggbb`, is refused with
  `std::invalid_argument`, which names the token. Before, the colour was read as another or the error named nothing (DS-838).
- JSON that is no render IR is refused with `std::invalid_argument`, which says where it is wrong, not the JSON library's
  own message (DS-839).
- The headers say what `Text`, `ComposerFactory`, `parseDirectory` and `JsonSink` throw (DS-840).
- As a subproject, driftcore writes nothing into its consumer's cache, and the memory checks follow the configuration
  being built, also with a generator of several configurations (DS-841).

## 0.2.12

- In the light theme, every box drawn in SVG shows its whole outline: the band at its head now sits half a pixel inside
  the outline, on every side it touches, where it covered the outline's top, sides and, in a box with no compartment,
  its bottom corners. Every SVG drawing with a box changes by those coordinates
  (DS-860).

## 0.2.11

- A message a sequence's last lifeline sends itself has room for its whole label, in SVG and text: `helper(a)` was cut to
  `helper(` (DIA-16, DS-849).

## 0.2.10

- A link from a box to itself has room of its own: its label is whole in text and SVG, the next box starts past it, and a second one goes round the first's label (DS-845).

## 0.2.9

- A document whose boxes hold each other is refused with `std::invalid_argument`, which names a box. Before, they were
  drawn as a few stray marks and nothing was said (DS-822).
- The JSON sink refuses a write that would make its document no JSON in every build. Before, a Release build wrote it
  (DS-823).

## 0.2.8

- In an SVG drawing, an else's label is drawn under its line and inside its frame, which is as wide as its longest label (DS-582).

## 0.2.7

- The nightly memory jobs (and their manual steps in a merge request) run every test under ASan, UBSan and
  ThreadSanitizer, where they ran the memory module's alone, and the fuzz job
  starts from the kept seeds and gains two targets: a file in the fixture language parsed, and a render-IR document
  drawn as SVG and as text. The seeds hold the input of DS-809. No code of the library changes (DS-805).

## 0.2.6

- A render-IR sequence whose message, frame or divider names a row it has no message at is refused with
  `std::invalid_argument`. Before, a message with no order wrote outside the layout's memory (DS-809).

## 0.2.5

- CI: the memory jobs (checked builds with gcc and clang, ThreadSanitizer, memcheck, coverage, fuzzing) run on main
  every night. In a merge request they are optional steps started by hand, which never block it, so its pipeline
  is short (DS-869).

## 0.2.4

- A syntax error under any number of nested blocks is found on any stack: the search for it called itself once per level, and a broken file 60,000 levels deep ended the Python process (DS-830).

## 0.2.3

- A member line of any length is drawn as SVG: one of 20,000 characters ended the program on a normal stack (DS-817).

## 0.2.2

- A large file with one or many syntax errors is read in time that grows with its size, not its square: 40,000 unclosed
  lines took 33 s, and 4,000 separate errors 28 s; both take under 0.1 s. The errors are the same (DS-813).

## 0.2.1

- A parser made with no grammar, or with one its tree-sitter does not read, is refused with std::invalid_argument: it crashed on its first text (DS-819).

## 0.2.0

The first minor version. The code is 0.1.61's: this section gathers what the 0.1.x versions brought, whose own
entries follow. The Owner approved the minor bump on 2026-12-03 (DS-782).

- The language-free core of DriftSpec as a library of its own, `drift::core`, headers under `include/drift/core/`:
  parsing, text, layout, render, theme, emit, format and findings. A language hands it its grammar, words, notation,
  palette, page styles and severities; since 0.1.30 the core names no DriftSpec word (doc/LEAKS.md is the record).
- memory: a new module. Region, Arena, WorkerArenas, Column, Bitset, Csr and Strings, over 64-byte aligned,
  zero-filled blocks; marks, rewinds and resets that keep the memory for the next run. A misuse stops a checked
  build (`DRIFTCORE_MEMORY_CHECKS`, on in Debug) and is unchecked in Release. A limit throws `LimitExceeded`,
  exhausted memory `std::bad_alloc` and a Csr's bad input `std::invalid_argument`, each leaving the object as it was.
- exec: a new module. `ExecutorFactory::of(N)` runs a phase of independent units, sequentially by default or on a
  pool of at most the machine's hardware threads, with the same results at any number of jobs.
- parse: `Parser::parseAll(texts, executor)` parses a workspace's files, each as it would be alone, the same bytes at
  any number of jobs. A parsed file lists every place it does not parse (`ParsedFile::errors`). A syntax error after
  an earlier one names the box it sits in, in the language's words. A text with CRLF line ends is read in runs.
- render and layout: lanes, gateways, start and end events; tips at both ends, capsule badges and dashed frames; a
  nested else in its own frame; cheaper text drawings. `IComposer::compose` refuses a temporary document where the
  call is written.
- For a tool that takes driftcore: the HLD declares each module's interface, `tools/check_core_surface.py` checks a
  consumer's declared surface against driftcore's design, the README names the public API, and every version
  since 0.1.24 is published to this project's package registry (RELEASING.md).
- Removed: `SeverityTable::standard()` (0.1.22; a language hands its own table) and the fallback to DriftSpec's
  symbol words (0.1.30; a language hands its own, or is completed and told only in its keywords).

## 0.1.61

- The drafts today's merged merge requests left in render.ds, parse.ds and exec.ds are approved, with the Owner's
  approval permission for the drift repositories: REQ-00305..00309-1 (exec), REQ-00361-1 and REQ-00376-1 (parse),
  REQ-00375-1 (render) and their verifications VER-00323-1, VER-00328..00331-1, VER-00425-1, VER-00435-1 and
  VER-00436-1. REQ-00376-1 is approved as w2:p2C trimmed it after w2:p23's review of !51 (1c9eb53, which never
  reached main): its title and text say the behaviour (a CR just before an LF dropped, every other byte kept, a lone
  CR included), its rationale the mechanism; its test gains the case of two carriage returns before a line feed. No
  other text, code or test changes (DS-574, DS-727, !60).

## 0.1.60

- The memory coverage gate gives the same answer on every run: it merges and reports each test binary's profiles on
  its own and combines the reports per source line and branch. One merge of every binary's profiles lost the death
  tests' counts at random and mixed counters across binaries, so memory-coverage failed some MRs (!60) and passed
  others on the same code. A header function a binary does not use no longer counts as unrun there, and a function
  no test runs is reported. Arena's fit drops a test that could never hold (a chunk's use past its size).  BlockSource's seam gains placeAt(offset): in testing builds every block is taken on a 4 KiB boundary and handed
  out that many bytes past it, so the test of an alignment whose padding passes the chunk's end takes that branch on
  every run instead of in 60 of 64 heap placements (w2:p23). DS-741.

## 0.1.59

- `ExecutorFactory::of(N)` gives at most `ExecutorFactory::most()` jobs, the machine's hardware threads (at least one),
  so `-j4000` no longer makes four thousand threads; the result is the same. A `PoolExecutor` that cannot make every
  thread it is asked for runs with the ones it made, or in the calling thread with none, the same result; `jobs()`
  says how many. From w2:p23's review of driftspec !515 (DS-750).

## 0.1.58

- The memory module, drift::core::memory: BlockSource (64-byte aligned, zero-filled blocks), Region (an offset
  space that grows by doubling), Arena (a pmr resource with marks, rewinds and geometric chunks), WorkerArenas
  (one arena per worker), Column, Bitset, Csr and Strings, with the scoped rewinds. A misuse stops a checked build
  (DRIFTCORE_MEMORY_CHECKS, on in Debug) and is unchecked in Release; a limit throws LimitExceeded, an exhausted
  memory std::bad_alloc and a Csr's bad input std::invalid_argument, all with the strong guarantee; what takes no
  memory is noexcept. Given-back bytes are poisoned under ASan (GCC and Clang). Designed in design/ds/memory.ds
  (86 requirements, 19 constraints, 105 verifications); tests labelled `memory`, gated at 100% lines and branches
  by tools/memory_coverage.py, with checked (GCC and Clang), TSan, valgrind, coverage and fuzz jobs on every MR.
  DS-741.

## 0.1.57

- REQ-00519-1 says what the composer interface enforces: a temporary document is refused where compose is called;
  the caller keeps the document alive, unmoved and unchanged while a sequence or table figure lives, and the box
  composers keep their own copy. The lifetime test's static_asserts cover the two box composers too, and VER-00519-1
  names what CI runs. No behaviour change (DS-749, w2:p23's note on !55).

## 0.1.56

- `Parser::parseAll(texts, executor)`: a workspace's files parsed through driftcore's exec, one unit per file, each
  worker with a parser of its own, each file in its own slot; at any number of jobs the files are byte for byte those
  of one thread, and one thread stays the default (REQ-00520-1). A file's parse depends on its text and language alone
  (CST-00521-1), explained in BOK-00009-1. `parseAll(texts)` is the same call with the sequential executor (DS-747).

## 0.1.55

- `IComposer::compose` refuses a temporary document where the call is written: a figure points into the document it
  was composed from, which must outlive it. The sequence composer's test composed a temporary one and read it after
  it ended; every drawing draws the same bytes (DS-725; REQ-00519-1)

## 0.1.54

- exec: a new module runs a phase of independent units, sequentially by default (`ExecutorFactory::of()`) or on a
  fixed pool of threads for more jobs, with each unit's result in its own slot and the lowest index's error
  rethrown, the same at any number of jobs (DS-744; REQ-00306-1..REQ-00309-1)

## 0.1.53

- `Parser::parseAll(texts)`: a workspace's files read in one call, one after another in the caller's thread, each what
  parseText gives alone, in the order given (REQ-00400-1, draft). The seam a tool reads its files through; nothing a
  consumer gets changes (DS-743).

## 0.1.52

- memory: Column's push and append take a row of the same column safely: they read their argument before
  the block can move, where they read it after and touched freed memory when it relocated (DS-739; VER-00441-2)

## 0.1.51

- A text with no carriage return is read as it is, and one with CRLF line ends in runs between them, instead of a
  byte at a time; the text is moved into the parsed file, not copied again. What a consumer gets is the same: CRLF read
  as LF, every line and column where it was, now a requirement of its own (REQ-00376-1, draft). On DriftSpec's design
  parsing runs 7% fewer instructions (DS-727).

## 0.1.50

- memory: a Region copies as bytes into a block of its own (a snapshot: the same values at the same offsets),
  and Column<T> holds one field of a table, its plain rows one after another in one block, a row named by
  its index, reset in place for the next reload (DS-728; REQ-00380-1, REQ-00381-1, REQ-00382-1)

## 0.1.49

- The text drawing of an edge whose route starts with a zero-length segment no longer reads a point before the route
  (REQ-00305-1); every other edge draws the same (DS-716)

## 0.1.48

- A member line drawn as text is a requirement (REQ-00375-1): its mark first, the member after it, the blanks before
  the mark left out; integration tests hold it (DS-711)

## 0.1.47

- Design and knowledge only, nothing a consumer calls changes: why a syntax error after an earlier one is placed from
  the text is a requirement of its own (REQ-00361-1, draft), and BOK-00008-1 says why an echo of an error is never
  said and what the core and the tool each do (DS-710).

## 0.1.46

- The memory module's requirements, one capability each (the Owner's rule, DS-709): REQ-00347-2 and
  REQ-00348-2 narrowed, REQ-00349-1..REQ-00360-1 new; CST-00015-1 (plain data only), CST-00016-1 (4 GiB
  reach) and CST-00017-1 (memory back by whole runs) grounded in BOK-00007-1, the Owner's plain-data layout
  guide; one integration test per capability; `Region::holds<T>()` says what a region may hold

## 0.1.45

- A memory module, drift::core::memory: a Region of plain data addressed by 32-bit offsets (one contiguous block grown by
  relocation, mark/rewind, reset keeping the block, its high water as the next run's estimate) and an Arena, a
  std::pmr::memory_resource growing by chunks, rewound or reset instead of freed, with RegionRewind and
  ArenaRewind for backtracking (DS-708)

## 0.1.44

- The design's drafts approved (DS-574): REQ-00008-4, REQ-00080-4 and four verifications, with the Owner's permission.

## 0.1.43

- A sequence's else is drawn in its own frame when its branch starts with a nested frame: at a row where a divider
  and a deeper frame's header meet, the divider comes first; and a frame over the same rows as one listed before it
  is nested in that one, inset, as an alt whose else is all one alt is (DS-692)

## 0.1.42

- Text drawings are cheaper: a member line is split without a regex and a cell is written without an append call per
  cell, the same bytes as before; the 3,200-class drawing of driftspec's identity workspace costs 18% fewer
  instructions (DS-687)

## 0.1.41

- A version heading carries no '(unreleased)' marker: every merged version is published to the package
  registry, and a tag is a fact of its own (DS-679)

## 0.1.40

- driftcore takes tree-sitter, nlohmann_json, miniz and googletest through cmake/fleet.cmake's third_party(), each
  pinned by version and SHA-256, from the group's registry in CI: its own build never clones GitHub (DS-679)

## 0.1.39

- The README says how a tool takes driftcore as RELEASING.md does: by name through fleet.cmake inside the
  fleet, a published version by hash for a tool's release (DS-679)

## 0.1.38

- The repository no longer tracks Python bytecode: tools/__pycache__ removed and ignored (DS-679)

## 0.1.37

- The requirements and verifications of lanes, gateways, start and end events are approved: REQ-00342-1..REQ-00346-1
  and VER-00403-1..VER-00407-1 (DS-664, !37)

## 0.1.36

- A drawing draws lanes, gateways, start and end events (DS-664, !36). A notation can map a node kind to four new
  shapes. `band` is a lane: the kids of all a frame's lanes are laid out as one graph, top to bottom, each lane a
  column as tall as the others, side by side in the order written and at least as wide as its name, so a flow
  between two roles crosses from one column to the next and passes through no box. `diamond` is a square on its
  corner with its label at the centre (`<label>` in text). `ring` and `boldRing` are empty circles with a thin or a
  thick border and no label (○ and ◎ in text). A drawing with no lane is drawn as before. The words (pool, gateway,
  event) are the language's notation.

## 0.1.35

- After an earlier error, a syntax error names the box the text before it left it in, not an outer one the earlier
  error closed early: `package p { module m { clas A { }  clas B { } } }` says line 4 is "in a module", where it
  said "in a package". The depth is the text's: the opening tokens before the error less the closing ones, each box's
  own pair. The first error of a file is said as before (DS-659, !35)

## 0.1.34

- driftcore's HLD declares the interface each module offers a tool, named after the module (`kind: library`,
  `driftcore@drift@core::parse::parse` and the seven others): the boundary a consumer's `@consumes` names, declared
  by driftcore rather than invented by each consumer. Design only (DS-658, !34)

## 0.1.33

- driftcore ships the check that a consumer's declared surface is driftcore's design, `tools/check_core_surface.py`
  (moved from driftspec, which keeps no copy): `--design` is the consumer's, `--core` defaults to the driftcore it is
  run from. Its comparison is a ctest (`test_check_core_surface`). The README says how a consumer uses it (DS-656, !33)

## 0.1.32

- doc/LEAKS.md is the closed record of what named DriftSpec in the core and the card that closed each leak (L1 to L9,
  and five found later), with what stays each tool's by design; the README points at it. Docs only (DS-655, !32)

## 0.1.31

- A parsed file lists every place it does not parse (`ParsedFile::errors`, `parse::FileError`): one per error no
  other error holds, in the order of the text, or its byte that is not UTF-8; the first is the one `errorLine`,
  `errorColumn` and `errorDetail` say, as before. Which of them a tool reports is the tool's. Additive (DS-653, !31)

## 0.1.30

- The core no longer knows DriftSpec's words: a language that hands no `parse::Language::symbolWords`, unset or
  empty, is completed and told only in its keywords; the transitional fallback to "@annotation" and "key: value" is
  gone (DriftSpec hands them since driftspec !451). driftcause's output is unchanged (DS-652, step 3, !30)

## 0.1.29

- A language hands the words a place that takes one of its symbols is completed with and named in a syntax error
  (`parse::Language::symbolWords`, after the keywords and in its order); a language that hands none still gets
  DriftSpec's two ("@annotation", "key: value"), a transitional fallback that goes once DriftSpec hands its own.
  REQ-00008-4 and REQ-00080-4 (draft, the Owner's to approve) say the parser reads the language it is handed, not
  .ds and DriftSpec. No consumer's output changes (DS-652, !29)

## 0.1.28

- What is public is said and held: the README's Public API names it (every designed type and function but six
  internal ones) and who uses what (DriftSpec 129 of 135 types, driftcause 24); every interface operation and every
  operation whose behaviour its name does not say gets its doc comment; the six operations a consumer uses with no
  direct test get one (Parser::parseFile, Notation::classifierClassOf, SequenceProjection::takeLaneOf,
  Theme::filled, Theme::terminal, FormatOptions' defaults). No API change (DS-651, !28)

## 0.1.27

- The tests read a neutral language of their own, sketch (`fixtures/sketch`: a dozen-rule grammar, its notation,
  palette and severities); DriftSpec's fixture leaves driftcore, so driftspec's look and words have one source,
  driftspec, proven by its own identity gate. Tests and fixtures only: the library is unchanged (DS-646, !27)

## 0.1.26

- CI's argos gate runs argos-design-driftspec and the driftspec reader at exact versions from
  ci/argos-plugins.txt, the one place to bump them, instead of whatever a runner held (DS-645)

## 0.1.25

- CI runs the pre-commit hooks (ci-templates' pre-commit job) on every merge request, and the argos gate waits
  for them (DS-607, !25)

## 0.1.24

- A release on every pipeline: release-build makes the source archive, its SHA-256, the release notes and the
  changelog, and on main release-publish uploads them to this project's package registry, once per version;
  RELEASING.md says the version and changelog rules and what a consumer pins (DS-611, !24)

## 0.1.23

- driftcore runs DriftSpec's pre-commit hooks (the argos init --language cpp scaffold) without its clang-format
  and cmake-format; the fixture's generated parser and its theme references are left as they are (DS-606, !23)

## 0.1.22

- driftcore names no DriftSpec in its code: `SeverityTable::standard()` (DriftSpec's error, warning, coverage)
  leaves the core for the DriftSpec fixture as `driftspec::severities()`; a language hands its own table. The
  public headers that lacked a doc comment get one (DS-600, !22)

## 0.1.21

- A changelog, backfilled with every version so far from its merge request, and a CI job that fails a version
  without its entry (DS-605, !21)

## 0.1.20 (2026-11-28)

- A language hands its pages' stylesheets, and the DriftSpec fixture takes driftspec main's look (C1) (DS-592, !20)

## 0.1.19 (2026-11-26)

- VER-00349 verifies the language's syntax-error words with an integration test (DS-567, !19)

## 0.1.18 (2026-11-26)

- The layout module gets its class diagram (DS-566, !18)

## 0.1.17 (2026-11-26)

- Approve every draft requirement and verification of driftcore's design (DS-565, !17)

## 0.1.16 (2026-11-26)

- A language's Notation names the CSS classes its nodes get (after !15) (DS-562, !16)

## 0.1.15 (2026-11-26)

- A theme with no sequence palette draws its graphs (DS-560, !15)

## 0.1.14 (2026-11-26)

- Svg::draw frames a box drawing by its figure's canvas when one is given (DS-549, !14)

## 0.1.13 (2026-11-26)

- The least width of a node without stereotype is the language's Notation setting (default 16, as now) (DS-546, !13)

## 0.1.12 (2026-11-26)

- Driftcore's namespace is drift::core, its headers under include/drift/core/ (DS-529, !12)

## 0.1.11 (2026-11-26)

- An edge that orders no layer is placed and routed anyway (DS-525, !11)

## 0.1.10 (2026-11-26)

- The notation's rest (tips at both ends, capsule badges, no badge, dashed frames) and a shared canvas (DS-524, !10)

## 0.1.9 (2026-11-26)

- A findings catalogue per language, with its codes, row type and severities as data (DS-522, !9)

## 0.1.8 (2026-11-26)

- Where a syntax error sits is said in its language's words (DS-523, !8)

## 0.1.7 (2026-11-26)

- Unit tests for IrDocument, Metrics, Svg, Text and TextPen (DS-512, !7)

## 0.1.6 (2026-11-26)

- The design of render, layout and theme, with Notation and Palette (DS-511, !6)

## 0.1.5 (2026-11-26)

- Each kind's colour is the language's palette, handed to the theme (LEAKS L8) (DS-509, !5)

## 0.1.4 (2026-11-26)

- Drawing reads a language's words through a Notation it is handed (LEAKS L4 to L7) (DS-499, !4)

## 0.1.3 (2026-11-26)

- The design of parse, text, emit and format moves from DriftSpec, with its requirements (DS-502, !3)

## 0.1.2 (2026-11-26)

- Driftcore's CI: cpp-test, cpp-evidence and the argos gate over ci-templates (DS-500, !2)

## 0.1.1 (2026-11-26)

- Driftcore versions through version.json, the manifest ci-templates reads (DS-498, !1)

## 0.1.0 (2026-11-26)

- DriftSpec's language-free core copied verbatim from driftspec 15030bd and built as a standalone library with
  its own CMake; what still named DriftSpec reported as leaks (LEAKS.md), and the parser seam opened: a
  language hands the core its grammar, extension and fields
