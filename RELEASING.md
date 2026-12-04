# Releasing driftcore, and what a consumer pins

driftcore publishes to GitLab's own package registry, this project's generic packages, and nowhere else: not
GitHub, not a public index (the Owner's rule, 2026-11-28). Merging a version publishes it and tags it.

## Versions

- `version.json` holds the version, `{"version": "x.y.z"}`, which CMake reads too.
- Every merge request bumps it exactly once (ci-templates' `version-bump`, branch mode). A **patch** bump is the
  default and needs no one's leave.
- A **minor** or **major** bump (`Bump: minor` / `Bump: major` in a merge request description) happens only with
  the Owner's approval: prepare the merge request that would carry it without the bump line, and ask.
- While driftcore is 0.x, a change that breaks a consumer's build or behaviour says so in its changelog line,
  starting `Breaking:`, and waits for that approval.

## The changelog

Every merge request adds its line to `CHANGELOG.md` under `## <its version>`, with no marker (a merged version is a
published one): what changed for a consumer, then the card and the merge request. The `changelog` job fails a
version without its line.

## A release

Every pipeline runs `release-build`, which makes what the version in `version.json` would publish:

| File | What |
|---|---|
| `driftcore-<v>.tar.gz` | the commit's sources (`git archive`, prefix `driftcore-<v>/`) |
| `driftcore-<v>.tar.gz.sha256` | its SHA-256 |
| `RELEASE-NOTES-<v>.md` | that version's `CHANGELOG.md` section |
| `CHANGELOG.md` | the whole changelog |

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

- **Inside the fleet** (driftcause, DriftSpec's main, a worker's machine): `fleet_package(driftcore)` from
  `cmake/fleet.cmake`, by name, never pinned. A local copy (`FETCHCONTENT_SOURCE_DIR_DRIFTCORE`, set by flota
  provision) wins; otherwise the branch of the same change, else main. Latest must always work.
- **A consumer's release** (DriftSpec 0.3's sdist and wheels): a published driftcore version, by version and
  SHA-256, from this registry. That version is the one its build used, and the sdist carries that archive
  unchanged. Write the pin as `third_party(driftcore VERSION <v> ARCHIVE driftcore-<v>.tar.gz SHA256 <hash>
  ORIGIN <the registry URL above>)`.
- **Open, for the first release:** `third_party()` looks in `FLEET_REGISTRY` (ci-templates' registry) before
  ORIGIN, and driftcore's releases live in this project's. Either a release is mirrored there too, or a
  consumer's release build leaves `FLEET_REGISTRY` unset for driftcore. To be decided with DriftSpec 0.3's
  release, not before.

## Going public

A tag on GitLab is not a public step. Making the repository public is a separate decision, the Owner's.
