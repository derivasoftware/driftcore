# driftcore step 2: base kinds that child domains inherit (shape, for review)

> **Superseded for the bases (DS-1201, 2026-12-15).** The Owner chose METADOMAIN-2's bases ("the base that makes most
> sense now, re-evaluate later"): static, dynamic and logic beside view and finding, each a root; artefact is the
> lifecycle trait; the relation bases are of, constrains, traces, shows, about and raised-by. They are written once in
> `src/drift/core/kind/CoreBases.cpp`. The DS-427 tree below (entity, structure, classifier, feature…) is the
> recovered review, kept for its analysis of what DriftSpec's mechanisms group by hand: those groups become kinds of
> DriftSpec's own domain under the new bases (DS-1203), not core bases.
> Section 2's C++ types as a face of the data are dropped too (code-f3, 2026-12-15): the bases live once, as data, and
> a domain's kinds come from its `.dd`.

Owner: "tipos base que hereden dominios hijos para que estos mecanismos funcionen de manera genérica".

## What the boundary shows the generic mechanisms ask

DriftSpec's query and check already test **groups of kinds** by hand. Each group is a base kind waiting to be
named:

| Written today (DriftSpec origin/main) | The base it means |
|---|---|
| `Requirement \|\| Constraint \|\| Verification` (FilterFactory:168) | artefact |
| `Method \|\| Attribute \|\| Operator \|\| Operation` (FilterFactory:202) | feature (a member of a classifier) |
| `Method \|\| Operation \|\| Function` (FilterFactory:122) | operation (has a signature, has a behaviour) |
| class-diagram boxes: class, interface, enum (+ dataclass flag) | classifier |
| package, module (drawn as `container`) | container |
| `ofKinds({"refines","verifies","satisfies","constrained-by"})` | the relation `traces` |
| `never depends(c, x)`, a definition every design rewrites | the relation `depends` |
| `Category { Structure, Artefact, Behaviour, Logic, View }` (DS-427) | the five top branches, already the Owner's |

## 1. The base kinds the core declares

One tree, single inheritance, rooted at `entity`. The top five are DS-427's categories:

```
entity                         id, name, scope, location, fields, flags (what every entity has)
├── structure
│   ├── container              holds structure (package, module)
│   ├── classifier             a box with features (class, interface, enum)
│   └── feature                declared in a classifier
│       ├── property           (attribute)
│       └── operation          has a signature and may have a behaviour (method, operator, interface operation, function)
├── artefact                   status, revision, text: what the design answers to (requirement, constraint, verification)
├── behaviour                  steps in an order (sequence, state machine, use case)
│   └── step                   one step of a behaviour (message, frame, transition, walkthrough step)
├── logic                      (rule, definition)
└── view                       include, exclude, depth: a question asked of the model (diagram)
```

Relations get the same treatment, as a second tree:

```
relation
├── contains                   (derived from where each kind may be declared)
├── depends                    uses, owns, refs, shares, inherits, realises, calls
└── traces                     refines, verifies, satisfies, constrained-by
```

A function is an operation that no classifier holds: "member" is containment (the parent is a
classifier), not a kind.

## 2. How a kind declares its parent: data first, C++ types as a face

- **The truth is data.** The core keeps a `KindTable`. The base kinds are registered first, with fixed ids
  (`core::Base::Classifier`, a small enum). A language adds its kinds, each with **one parent**
  (`{"class", base: "classifier", fields..., flags...}`), as DriftSpec's `KindSpec` does today plus a `base`.
  A kind's fields are its own and its ancestors': `artefact`'s status reaches every requirement. A language
  may not reuse a base's name.
- **The engine reads ids, never names.** `KindId` is a small integer. Each kind keeps its ancestors as a bit
  set computed once, so `isA(kind, base)` is one AND. DriftSpec's `model::Kind` enum stays the
  language's own C++ handle, mapped onto `KindId`s at start-up. Nothing in the engine switches on it any
  more.
- **C++ types for domains written in C++ (driftdomain compatible).** The core ships thin structs for the
  bases: `struct Entity {id, name, scope, location}`, `struct Classifier : Entity`, `struct Artefact : Entity
  {status, revision}`, and so on. A driftdomain domain declares `struct Class : driftcore::Classifier`.
  driftdomain's reader already reads `: Base` from headers, so it can **generate the language's kind table
  from those headers**: one domain declares its kinds as children of the core's, in C++, and the table
  follows. DriftSpec, whose model is data, writes its table by hand as now. Both end in the same
  `KindTable`.

So the answer to "data, generated C++ types, or both" is both: data is what the engine reads, and C++
types are the typed face for domains written in C++, with the table generated from them.

## 3. How query and the rule engine match on a base kind

- **Rules.** `for c: classifier` ranges over every entity whose kind is-a classifier: `Facts` indexes each
  entity under its kind and every ancestor, once, when the facts are read. `x : operation`, the kind
  literal that exists today, holds by is-a instead of equality. `kind(x)` still answers the exact kind
  (`class`). A relation literal on a base, `depends(c, x)`, holds for any child relation: no more
  hand-written `depends` definition per design. The validator resolves every kind or relation word in the
  table, so a base and a language kind are written the same way.
- **Query.** A diagram's patterns and walks (`include: shop@*`, neighbours, the filters) take kinds by is-a.
  The hand-written groups above become `isA(e.kind, Base::Artefact)` and so on. A diagram written in any
  language that asks for classifiers gets that language's classifiers.
- **Render.** The leaks L4 to L7 close the same way. The IR carries the base for a node (`classifier`,
  `container`, `step`) and the language's kind for its badge and colour, from the language's table.

## 4. What it costs and what stays the same

- DriftSpec's output is unchanged, proven by identical outputs. Its kinds get a `base`, its hand-written
  groups become is-a tests, and its `depends` definition becomes the base relation.
- The bit set costs one word per kind. Indexing under ancestors adds a vector push per ancestor per
  entity, about 4 on average, once per check.
- Open: **single inheritance** is enough for every group the boundary shows. A second axis (a method is a
  feature *and* has a behaviour) is already covered, because operation sits under feature. If a domain
  needs a real second parent, it is a trait (data), not a second base.

## 5. Order of work, once the shape is approved

1. `KindTable`, the base kinds and relations, and is-a, in the core, with their own tests.
2. Move into the core the model they need: entity, relation, location, index (generic, keyed by `KindId`).
3. Port the rule engine (Facts, Solver, Evaluator, RuleValidator) onto it, then query's Pattern and Walk.
4. DriftSpec's half as a fixture: its kinds as children, and its own tests of rules and query run unchanged
   against the core.
