# eApps: Error handling

- Status: Proposed
- Last verified against: master at 0cb927e
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Error model and codes

eApps has no shared error-code namespace. Each component reports failure in its own way:

| Component | Failure signal | Path |
| --- | --- | --- |
| Catalog validator | Collects every violation as a message, prints them and exits 1; exit 0 when valid. A registry that cannot be loaded is reported as a violation | [`scripts/validate_apps.py`](../../scripts/validate_apps.py) |
| App registry | `eapps_registry_register` returns `false` for a null argument or when `EAPPS_MAX_APPS` (64) entries exist; `find` and `get_lifecycle` return `NULL` when the ID is unknown | [`core/common/src/registry.c`](../../core/common/src/registry.c), [`core/common/include/eapps/types.h`](../../core/common/include/eapps/types.h) |
| App lifecycle | `init(parent)` returns `bool` | [`core/common/include/eapps/types.h`](../../core/common/include/eapps/types.h) |
| HTTP API | Every function returns `-1` (unimplemented, marked `TODO`) | [`core/network/src/http_posix.c`](../../core/network/src/http_posix.c), [`http_win32.c`](../../core/network/src/http_win32.c), [`http_web.c`](../../core/network/src/http_web.c) |
| Preferences | `eapps_prefs_save` returns `bool`; getters return the caller's default when a key is absent | [`core/storage/include/eapps/prefs.h`](../../core/storage/include/eapps/prefs.h) |
| Desktop main | Returns 1 if the eos SDL2 backend registration fails | [`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c) |
| Storefront | A failed or non-OK fetch of `data/apps.json` logs to the console and shows "Failed to load app catalog" | [`js/marketplace.js`](../../js/marketplace.js) `init()` |
| Per-app release | `parse-tag` stops with `::error::` when the tag version is not `x.y.z` (issue #81 cited in the workflow) | [`.github/workflows/release-app.yml`](../../.github/workflows/release-app.yml) |
| Suite release | A release whose tag already exists stops the job with `::error::` ("Do not overwrite previous releases") | [`.github/workflows/release.yml`](../../.github/workflows/release.yml) |

## Timeouts and retries

- eBot sets `timeout_ms = 30000` for its client state ([`apps/ebot/ebot.c`](../../apps/ebot/ebot.c)).
- The core HTTP interface ([`core/network/include/eapps/http.h`](../../core/network/include/eapps/http.h)) takes no timeout or retry argument.
- `ci.yml` `js-ts-lane` falls back through `pnpm install --frozen-lockfile || pnpm install || npm ci || npm install` for folders that have a build script ([`.github/workflows/ci.yml`](../../.github/workflows/ci.yml)).
- `ci.yml` uses `concurrency` with `cancel-in-progress: true`; a superseded run is cancelled, not failed.
- No other retry policy is defined in this repository.

## Pass, fail and not run

ADR-208 requires typed results where a timeout, a skip or a stub is never a pass. Current behaviour against that rule:

| Situation | What CI reports today | ADR-208 reading |
| --- | --- | --- |
| eos headers absent, port layer skipped | Status message `Skipping eapps_port` inside a green `build` job (run 49475229319) | Not run for the port layer and `eapps_suite`; reported as part of a pass |
| Web, extension or desktop folder without a build script | `::notice::... has no build script; skipping` inside a green `js-ts-lane` job | Not run; reported as part of a pass |
| `run_all_tests.py` functional suite | Three tests that assert `True` ([`tests/functional/test_functional_e2e.py`](../../tests/functional/test_functional_e2e.py)); the runner prints a fixed "100% COVERAGE ACHIEVED" line ([`run_all_tests.py`](../../run_all_tests.py)) | Stub; cannot fail on product behaviour; the coverage line is not a measurement (the README says so) |
| `run_all_tests.py` simulation suite | Tests that check local constants ([`tests/simulation/test_emulation_simulation.py`](../../tests/simulation/test_emulation_simulation.py)); no simulator is invoked | Stub; not simulation or HIL evidence |
| Per-app release, desktop apps | `build-desktop` job runs `echo "Building ..."` ([`release-app.yml`](../../.github/workflows/release-app.yml)) | Stub; not a build |
| Per-app release, release creation | `create-release` attaches no files (`files:` is commented out); `update-catalog` then records the version in `data/apps.json` | The catalog version is not bound to a built artifact or to typed evidence |
| Cross-repository notification | Each dispatch step has `continue-on-error: true` ([`cross-repo-dispatch.yml`](../../.github/workflows/cross-repo-dispatch.yml)) | Advisory step; failure is hidden |
| Suite release | [`release.yml`](../../.github/workflows/release.yml) has five steps whose command ends in `\|\| true` | EI18 requires required jobs without `\|\| true` |
| Structure and merge checks | [`README.md`](../../README.md) says `tests/test_web_apps.py`, `tests/test_browser_extensions.py`, `tests/test_native_apps.py` report failures and `tests/test_merge_validation.py` is out of date (34 of 94 checks fail or error); `ci.yml` does not run them | Known failing; correctly kept out of the green lane, but not reported as "fail" anywhere |

## Recovery and rollback

- **Catalog**: `data/apps.json` is version-controlled; a bad entry is reverted with a commit, and `deploy-marketplace.yml` redeploys Pages on the next push touching `data/`.
- **Releases**: `release.yml` refuses to overwrite an existing release tag. There is no documented rollback for per-app releases or for catalog versions written by `release-app.yml`.
- **Native apps**: lifecycle `deinit` releases app state on exit (per [`docs/architecture.md`](../architecture.md) "App Exit"; the launcher that calls it is not present, see [COMPONENT-DESIGN.md](COMPONENT-DESIGN.md)).

## Logging

- Native mains log progress with `printf` and errors with `fprintf(stderr, ...)` ([`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c)).
- The storefront logs with `console.error` ([`js/marketplace.js`](../../js/marketplace.js)).
- Workflows use GitHub annotations (`::error::`, `::notice::`).
- No structured log format and no EC17 status or error codes are used.

```mermaid
flowchart TD
  job["CI or release job"] --> q{"Step outcome"}
  q -->|"command succeeded"| pass["Counted as pass"]
  q -->|"command failed"| fail["Job fails"]
  q -->|"skipped by CMake or notice"| pass
  q -->|"stub step (echo, assertTrue)"| pass
  q -->|"masked (continue-on-error, or true)"| pass
  pass -.->|"target (ADR-208): skip, stub and masked map to not run or fail"| typed["Typed result per target, operation and artifact"]
```

## Current state

Components fail explicitly where they are implemented (validator, registry, storefront, tag parsing). The HTTP API returns an explicit error rather than a fake success. In CI and release, several not-run and stub outcomes appear inside passing jobs, as listed in the table above.

## Target state (v10.2.1)

- Test and release outcomes are typed per exact target, operation and artifact; skip, timeout, unavailable and stub results are never a pass (ADR-208; EC06 negative tests: "Skip, timeout, unavailable, incomplete").
- Required jobs carry no `continue-on-error` or `|| true` (EI18).
- A catalog version is recorded only for an artifact that passed its build and release (EI21; ADR-205).
- Runtime components that exchange status across repositories use namespaced EC17 status and error codes; for eApps this applies once apps call eSec, eDB or eAI services.

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| Not-run outcomes reported inside passing CI jobs | Run 49475229319 (`Skipping eapps_port`); `js-ts-lane` notices in [`ci.yml`](../../.github/workflows/ci.yml) | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| Placeholder test suites and a fixed coverage line | [`tests/functional/test_functional_e2e.py`](../../tests/functional/test_functional_e2e.py), [`tests/simulation/test_emulation_simulation.py`](../../tests/simulation/test_emulation_simulation.py), [`run_all_tests.py`](../../run_all_tests.py) | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| Per-app release: desktop build is an echo stub, and the release and catalog version are not bound to a built artifact or evidence | [`release-app.yml`](../../.github/workflows/release-app.yml) jobs `build-desktop`, `create-release`, `update-catalog` | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| Masked steps in workflows | [`release.yml`](../../.github/workflows/release.yml) (`\|\| true`); [`cross-repo-dispatch.yml`](../../.github/workflows/cross-repo-dispatch.yml), [`nightly.yml`](../../.github/workflows/nightly.yml), [`weekly.yml`](../../.github/workflows/weekly.yml) (`continue-on-error`) | EI18 |
| No shared status or error codes | Per-component conventions listed above; EC17 | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
