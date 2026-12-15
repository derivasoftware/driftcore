# Releasing driftcore, and what a consumer pins

driftcore publishes to GitLab's own package registry, this project's generic packages, and nowhere else: not
GitHub, not a public index (the Owner's rule, 2026-11-28). Merging a version publishes it and tags it, on GitLab.

GitHub holds a public mirror of the sources, github.com/derivasoftware/driftcore, for one job: its Actions workflow
(`.github/workflows/build.yml`) builds and tests driftcore on Linux, Windows and macOS, which the fleet's runners
cannot (CST-00852-1, VER-00852-1, DS-913). The mirror is pushed by hand, with a commit already green on GitLab; it
publishes no package, and GitLab's tag does not wait for its run.

## Versions

- `version.json` holds the version, `{"version": "x.y.z"}`, which CMake reads too.
- Every merge request bumps it exactly once (ci-templates' `version-bump`, branch mode). A **patch** bump is the
  default and needs no one's leave.
- A **minor** or **major** bump (`Bump: minor` / `Bump: major` in a merge request description) happens only with
  the Owner's approval: prepare the merge request that would carry it without the bump line, and ask.
- While driftcore is 0.x, a change that breaks a consumer's build or behaviour says so in its merge request's
  description and its commit message, starting `Breaking:`, and waits for that approval.

## What changed

There is no changelog (the Owner, 2026-12-05): what changed, and why, is in the commits, the merge requests, argos
and mando.

## A release

Every pipeline runs `release-build`, which makes what the version in `version.json` would publish:

| File | What |
|---|---|
| `driftcore-<v>.tar.gz` | the commit's sources (`git archive`, prefix `driftcore-<v>/`) |
| `driftcore-<v>.tar.gz.sha256` | its SHA-256 |

So every merge request proves its release. On main, `release-publish` uploads those files to the registry as
`driftcore/<v>`:

    ${CI_API_V4_URL}/projects/76/packages/generic/driftcore/<v>/<file>

It publishes a final `X.Y.Z` only, and never twice: a version already in the registry is left as it is, because
a published version is immutable. A re-run of a main pipeline publishes nothing new. The registry holds the versions
since 0.1.24.

Main's pipeline also tags the merge commit `v<v>` on GitLab, when the push changed `version.json`: ci-templates'
`version-tag` job, since 0.1.45. The tag's message is `driftcore <v>`. A tag that already exists is left alone, and
`VERSION_TAG: "0"` in `.gitlab-ci.yml` turns the job off.

## What a consumer pins

The fleet's one pin policy (DS-1187). `cmake/fleet.cmake`, the same file in every drift repository (driftspec's is
the copy the others take), carries cases 1 and 4; ci-templates' `fleet-pins` holds case 2.

1. **Building against a library of the fleet (C++):** `fleet_package(<name>)`, by name. A local copy
   (`FETCHCONTENT_SOURCE_DIR_<NAME>`, set by flota provision) wins; in the fleet's CI, the branch of the same change,
   else main. Latest must always work. A consumer may also declare `PUBLIC <git url> PIN <commit or tag>`: what a
   build outside the fleet's CI takes, and what CI's `cpp-pinned` job builds (DS-1018). The pin moves at the
   library's release, to that release's tag. Two consumers where one compiles the other's output pin the same
   release: driftdomain's generated checks are compiled in DriftSpec, so both pin one driftcore.
2. **Installing a Python package of the fleet as a dependency:** by name, never pinned (DDEV-1284). `fleet-pins`
   fails a merge request that writes a version next to a fleet name.
3. **The tools a gate or a test runs with** (the argos plugins, the reader they read with, the ds a test asks):
   pinned exactly, in one place per repository, so a pipeline gives the same findings whatever a runner's cache
   holds, and moved by a merge request of its own (DS-645). An exception to 2 on purpose: `fleet-pins` does not
   read those files.
4. **A consumer's release** (DriftSpec 0.3's sdist and wheels): a published driftcore version, by version and
   SHA-256, from this registry. That version is the one its build used, and the sdist carries that archive
   unchanged. Write the pin as `third_party(driftcore VERSION <v> ARCHIVE driftcore-<v>.tar.gz SHA256 <hash>
   ORIGIN <the registry URL above>)`.

**Open, for the first release:** `third_party()` looks in `FLEET_REGISTRY` (ci-templates' registry) before ORIGIN,
and driftcore's releases live in this project's. Either a release is mirrored there too, or a consumer's release
build leaves `FLEET_REGISTRY` unset for driftcore. To be decided with DriftSpec 0.3's release, not before.

## Going public

A tag on GitLab is not a public step. Making the repository public is a separate decision, the Owner's.
