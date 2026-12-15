# eApps: Execution flow

- Status: Proposed
- Last verified against: master at 0cb927e
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Entry points

| Entry point | Path | What it does |
| --- | --- | --- |
| Catalog validator | [`scripts/validate_apps.py`](../../scripts/validate_apps.py) | `python3 scripts/validate_apps.py data/apps.json`; exit 0 valid, 1 invalid |
| Storefront | [`index.html`](../../index.html), [`js/marketplace.js`](../../js/marketplace.js) | Browser loads the page, `init()` fetches `data/apps.json` and renders the grid |
| Desktop native main | [`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c) | Registers the eos SDL2 backend, `lv_init()`, display and input ports, `eapps_suite_init()`, then the `lv_timer_handler()` loop |
| EoS native main | [`port/eos/main_eos.c`](../../port/eos/main_eos.c) | Calls `eapps_theme_init(false)` and `eapps_registry_init()`; HAL initialisation, LVGL initialisation and the loop body are comments in the source |
| Web, Android, iOS, TV mains | [`port/web/`](../../port/web), [`port/android/`](../../port/android), [`port/ios/`](../../port/ios), [`port/tv/`](../../port/tv) | Platform equivalents; not built in CI; not verified |
| App lifecycle | [`core/common/include/eapps/types.h`](../../core/common/include/eapps/types.h) | `init(parent)` returns `bool`; `deinit`, `on_show`, `on_hide` |
| Test runners | [`run_all_tests.py`](../../run_all_tests.py), `ctest` via [`tests/CMakeLists.txt`](../../tests/CMakeLists.txt) | Python suites and C unit tests |
| CLI tools | [`cli-tools/`](../../cli-tools) | Scaffolds per [`README.md`](../../README.md) (Python tools have a `status` command; Node tools have no entry script) |

## Main sequence diagrams

### Desktop start-up (current code path)

```mermaid
sequenceDiagram
  participant OS as "Host OS"
  participant M as "port/sdl2/main_sdl2.c"
  participant E as "eos SDL2 backend (eos repo)"
  participant L as "LVGL"
  participant S as "eapps_suite_init()"
  OS->>M: main()
  M->>E: eos_backend_sdl2_register()
  E-->>M: 0 or error (non-zero returns 1)
  M->>L: lv_init(), display and input port init
  M->>S: eapps_suite_init()
  Note over S: Declared extern, no definition in this repository at 0cb927e
  loop until SDL_QUIT
    M->>L: lv_timer_handler()
  end
```

### Per-app tag release (current workflow)

```mermaid
sequenceDiagram
  participant Dev as "Maintainer"
  participant GH as "GitHub"
  participant RA as "release-app.yml"
  participant Cat as "data/apps.json"
  participant DM as "deploy-marketplace.yml"
  Dev->>GH: push tag APPID-vX.Y.Z
  GH->>RA: parse-tag (rejects non x.y.z versions)
  RA->>RA: build-desktop, build-mobile or build-extension (selected by app id)
  RA->>GH: create-release (no files attached)
  RA->>Cat: update-catalog commits new version to master
  Cat->>DM: push to master touching data/
  DM->>GH: deploy Pages
```

## Build, test and release flow through the workflows

The organisation allows only `ci.yml`, `pr-policy.yml`, `codeql.yml`, `scorecard.yml`, `scheduled.yml`, `release.yml` and `docs.yml`, with PR jobs behind the `.github` reusable workflow guard and approval gate (`.github` `governance/workflows.json`; backlog EI18). At 0cb927e eApps has 31 workflow files; four have allowlisted names (`ci.yml`, `codeql.yml`, `scorecard.yml`, `release.yml`). [`ci.yml`](../../.github/workflows/ci.yml) does not call the reusable workflow guard or the approval gate. Consolidation is open in [#101](https://github.com/embeddedos-org/eApps/issues/101).

| Workflow | Trigger | Role |
| --- | --- | --- |
| [`ci.yml`](../../.github/workflows/ci.yml) | push to `main`, `master`, `develop`; PR to `main`, `master`; dispatch; `repository_dispatch: dependency-update` | `validate-apps` (validator, generator and web-app tests), `build` (Linux, macOS, Windows `ctest`), `build-categories`, `sanitize` (ASan/UBSan), `js-ts-lane` |
| [`release.yml`](../../.github/workflows/release.yml) | tag `v*.*.*` | Native, cross and WASM builds, checksums, SBOM text, cosign, GitHub Release. Last three runs (v1.7.0 to v1.9.0) failed |
| [`release-app.yml`](../../.github/workflows/release-app.yml) | tag `*-v*` | Per-app release and catalog update (diagram above) |
| [`deploy-marketplace.yml`](../../.github/workflows/deploy-marketplace.yml) | push to `master` on storefront or data paths | GitHub Pages deployment |
| [`codeql.yml`](../../.github/workflows/codeql.yml), [`scorecard.yml`](../../.github/workflows/scorecard.yml) | push, PR, schedule | Code scanning and OpenSSF Scorecard |
| [`ci-native.yml`](../../.github/workflows/ci-native.yml) | push and pull request to `main` only | Does not run: the default branch is `master` (also stated in [`README.md`](../../README.md)) |
| [`cross-repo-dispatch.yml`](../../.github/workflows/cross-repo-dispatch.yml) | push to `master`, `main` | Sends `dependency-update` to EoSim, ebuild, eos |
| [`eosim-sanity.yml`](../../.github/workflows/eosim-sanity.yml), [`simulation-test.yml`](../../.github/workflows/simulation-test.yml) | schedule, dispatch | Install EoSim and run `eosim list` / `eosim doctor` |
| Other build and release files | tags or dispatch | `build-*.yml`, `release-all.yml`, `release-native.yml`, `release-suite*.yml`, `stable-release.yml`, `sync-release-branch.yml`, `nightly.yml`, `weekly.yml`, `mobile-test.yml`, `book-build.yml`, `video-build.yml`, `deploy-pages.yml`, `auto-assign.yml`, `linked-issue.yml` |

## Place in the end-to-end flow

| Stage | eApps involvement | Source |
| --- | --- | --- |
| Stage 10: Operate | Named as an optional application ("eApps, eBrowser, eOffice (optional applications)"); finding 19 records the vendored copies and missing catalog fields (EI21) | End-to-end flow, stage 10 table and finding 19 |
| Stages 4, 5, 7 (build, verification, release) | Not named for eApps. eApps runs its own build, test and release workflows (table above) | Workflow files |
| Stages 9 and 11 (deploy, update) | Not named. No stage says how a catalog package reaches or is updated on a device | End-to-end flow stage tables |

```mermaid
flowchart LR
  s4["Stage 4: native build"] -.-> s5["Stage 5: verification"]
  s5 -.-> s6["Stage 6: composition"]
  s6 -.-> s7["Stage 7: release"]
  s7 -.->|"target: verified catalog"| eapps["eApps catalog"]
  eapps --> s10["Stage 10: operate (optional apps, Z3)"]
  s9["Stage 9: deploy"] -.->|"not specified for app packages"| s10
  s11["Stage 11: update"] -.->|"not specified for app packages"| s10
```

## Current state

- CI at 0cb927e is green (run 49475229319): catalog validation, the named Python tests, 12 C tests on Linux and macOS, category builds and sanitizers. The port layer and `eapps_suite` executable are skipped because the eos headers are absent.
- The EoS entry point [`port/eos/main_eos.c`](../../port/eos/main_eos.c) is a skeleton.
- No suite release since v1.7.0 has produced build artifacts; the v1.9.0 release carries one promo video.

## Target state (v10.2.1)

- All jobs live in allowlisted workflow files behind the reusable workflow guard and approval gate (EI18; ADR-203 decision 5 states the same rule for the composer).
- `ci.yml` gains the ADR-203 "Vendored-copy check" (no copied component trees; catalog fields present) (EI21).
- Application builds enter the native build and verification stages through ebuild and record typed results (ADR-208); releases go through the stage 7 signing path (ADR-205) before an entry appears in the catalog.

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| 27 of 31 workflow files are outside the allowlist; `ci.yml` has no workflow guard or approval gate | [`.github/workflows/`](../../.github/workflows) listing; [`ci.yml`](../../.github/workflows/ci.yml) | EI18; [eApps#101](https://github.com/embeddedos-org/eApps/issues/101) |
| `eapps_suite_init()` is called by every port but defined nowhere; EoS main is a skeleton | `git grep eapps_suite_init`; [`port/eos/main_eos.c`](../../port/eos/main_eos.c) | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| Port layer never compiled in CI | Run 49475229319 log line `Skipping eapps_port` | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| Suite release workflow has failed for the last three tags; no release artifacts | `gh run list --workflow release.yml`; `gh release view v1.9.0` | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| `ci-native.yml` targets a branch that is not the default | [`ci-native.yml`](../../.github/workflows/ci-native.yml) `branches: [main]` | [eApps#101](https://github.com/embeddedos-org/eApps/issues/101) |
| End-to-end flow does not place application packages in stages 7, 9 or 11 | End-to-end flow stage tables | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
