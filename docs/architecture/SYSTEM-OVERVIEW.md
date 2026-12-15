# eApps: System overview

- Status: Proposed
- Last verified against: master at 0cb927e
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Purpose and scope

eApps holds the EoS application catalog and the applications listed in it. In scope at 0cb927e:

- **Catalog**: [`data/apps.json`](../../data/apps.json) (124 entries in `apps`, `meta.total_apps` = 124), the JSON schema [`schemas/app-metadata.schema.json`](../../schemas/app-metadata.schema.json), the AI capability vocabulary [`schemas/ai-capabilities.registry.json`](../../schemas/ai-capabilities.registry.json), the validator [`scripts/validate_apps.py`](../../scripts/validate_apps.py) and the generator [`scripts/generate_apps_json.py`](../../scripts/generate_apps_json.py).
- **Storefront**: [`index.html`](../../index.html), [`css/`](../../css), [`js/marketplace.js`](../../js/marketplace.js), published by [`.github/workflows/deploy-marketplace.yml`](../../.github/workflows/deploy-marketplace.yml).
- **Native application suite** (C11, LVGL): 46 folders under [`apps/`](../../apps), shared libraries under [`core/`](../../core), display and input ports under [`port/`](../../port), toolchain files under [`cmake/`](../../cmake). The README states that only eWiFi, eRemote and eBot have substantial code and that most other folders are placeholder screens ([`README.md`](../../README.md), "Native apps in detail").
- **Per-platform folders**: [`mobile-apps/`](../../mobile-apps) (36 Flutter projects), [`web-apps/`](../../web-apps) (33), [`browser-extensions/`](../../browser-extensions) (20), [`dev-tools/`](../../dev-tools) (14), [`cli-tools/`](../../cli-tools) (22), [`enterprise/`](../../enterprise) (12 deployment templates), [`extensions/`](../../extensions) (10), [`service-apps/`](../../service-apps). Folder counts were checked with `find -mindepth 1 -maxdepth 1 -type d`. The README marks most of them as scaffolds.
- **Copies of other repositories**: [`desktop-apps/`](../../desktop-apps) holds `edb` (74 files), `ebrowser` (87 files) and `eoffice` (20 files), 182 files including [`desktop-apps/README.md`](../../desktop-apps/README.md), which lists the source repositories in its "Origin" table.

## Out of scope

- Boot, init and device programming (organisation design: "Explicitly not owned: boot or init, unrestricted installation").
- Building or signing OS images. The catalog lists OS and simulator images (category `os-images`, 13 entries), but the matching files in [`dist/`](../../dist), for example [`dist/eos-liveusb-README.txt`](../../dist/eos-liveusb-README.txt), say "This is a placeholder release".
- Server code for the enterprise templates; the README says it is not in this repository.
- Identity, durable storage and AI inference services, which the design assigns to eSec, eDB and eAI.

## Context diagram

Current state. Dashed edges are relations the design expects but the repository does not implement yet.

```mermaid
flowchart TB
  user["User or visitor (browser)"] --> pages["GitHub Pages storefront"]
  subgraph EAPPS["eApps repository"]
    catalog["data/apps.json + schemas"]
    store["index.html, js/marketplace.js"]
    native["apps/, core/, port/ (C11 + LVGL)"]
    platform["mobile-apps/, web-apps/, extensions, cli-tools, enterprise/"]
    copies["desktop-apps/ (copies of eDB, eBrowser, eOffice)"]
  end
  catalog --> store --> pages
  native -->|"optional, via EAPPS_EOS_ROOT"| eos["eos (hal/include)"]
  native --> lvgl["LVGL (FetchContent or submodule)"]
  native --> sdl2["SDL2 (desktop port)"]
  gh["GitHub Actions and Releases"] -->|"release-app.yml writes version"| catalog
  eapps_ci["eApps workflows"] -->|"repository_dispatch"| others["EoSim, ebuild, eos"]
  stack["embeddedos-stack (composer)"] -.->|"target: pinned refs (ADR-203, EI21)"| copies
  eai["eAI eBot server (HTTP, 127.0.0.1:8080 default)"] <-->|"apps/ebot"| native
```

## Deployment and build targets

| Target | How it is produced | Evidence at 0cb927e |
| --- | --- | --- |
| Storefront (GitHub Pages) | `deploy-marketplace.yml` uploads the repository root as the Pages artifact on pushes to `master` touching `index.html`, `css/`, `js/`, `data/`, `assets/` | Workflow file present; deployment result not verified here |
| Native suite on Linux, macOS, Windows (SDL2) | `cmake -B build -DBUILD_TESTING=ON` per [`README.md`](../../README.md) | `ci.yml` job `build` ran green at 0cb927e (run 49475229319): 12 of 12 `ctest` tests passed on Linux and macOS, and 11 of 11 on Windows. The Linux and macOS logs show `Skipping eapps_port: <eos/hal_extended.h> not found` and the Windows log shows `Skipping eapps_port: SDL2 not found`, so the port library and the `eapps_suite` executable were not built on any of them |
| EoS cross-build | [`cmake/eos.cmake`](../../cmake/eos.cmake); port sources [`port/eos/`](../../port/eos) | Not built in `ci.yml`; `release-native.yml` (manual dispatch) has an EoS job; not verified |
| WebAssembly, Android, iOS, TV | Toolchain files in [`cmake/`](../../cmake); ports in [`port/`](../../port) | Not verified |
| Installers (NSIS, DMG, DEB, RPM) | CPack settings in [`CMakeLists.txt`](../../CMakeLists.txt) | Not verified; no release asset found (see [EXECUTION-FLOW.md](EXECUTION-FLOW.md)) |
| Per-app tag releases | [`.github/workflows/release-app.yml`](../../.github/workflows/release-app.yml) on any `*-v*` tag | GitHub lists 162 releases; latest suite release `v1.9.0` carries one asset, a promo video (`gh release view v1.9.0`) |

## Current state

- Maturity is Experimental (adoption map; [`README.md`](../../README.md) "Status").
- The catalog validator and C unit tests run in CI ([`.github/workflows/ci.yml`](../../.github/workflows/ci.yml), jobs `validate-apps`, `build`, `build-categories`, `sanitize`, `js-ts-lane`).
- The catalog entries are hand-curated or written by `release-app.yml`; [`scripts/generate_apps_json.py`](../../scripts/generate_apps_json.py) no longer reproduces [`data/apps.json`](../../data/apps.json) (open issue [#83](https://github.com/embeddedos-org/eApps/issues/83)).
- The vendored copies under [`desktop-apps/`](../../desktop-apps) record their origin as branch links (for example `eOffice/tree/main/desktop`) in [`desktop-apps/README.md`](../../desktop-apps/README.md), with no pinned commit or digest.
- [`desktop-apps/README.md`](../../desktop-apps/README.md) still lists `eostudio/` and `eosim/` folders that are not present at 0cb927e.

## Target state (v10.2.1)

- eApps is the optional application catalog and distribution point for **compatible signed packages** (`architecture.md` ownership table). Catalog entries carry digest, signature and compatibility fields (EI21, ADR-203 decision 7).
- No copied component trees: eDB, eBrowser and eOffice are consumed by pinned reference (EI21; ADR-203 verification row "Vendored-copy check" in eApps `ci.yml`).
- The catalog reflects artifacts that went through release (stage 7) and composition (stage 6): the `architecture.md` flow shows "Selected stack artifact" feeding "eApps, docs and portals: verified catalog" (ADR-203).
- Applications run as Z3 workloads with per-app permissions; they hold no device, maintenance or signing authority (ADR-207).
- eApps ratifies ADR-203 by reference in `decisions/RATIFY-ADR-203.md`.

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| Copies of eDB, eBrowser and eOffice instead of pinned references | [`desktop-apps/`](../../desktop-apps) (182 tracked files); [`desktop-apps/README.md`](../../desktop-apps/README.md) "Origin" table uses branch links | EI21 |
| Catalog lists OS and simulator images that eApps does not own and that exist only as placeholder releases | 13 entries with `category: os-images` in [`data/apps.json`](../../data/apps.json); [`dist/eos-liveusb-README.txt`](../../dist/eos-liveusb-README.txt); release `eos-liveusb-v1.0.0` has one README asset; design: eApps does not own boot or init | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| Catalog is not derived from selected stack artifacts; eApps is not pinned by any composer manifest | [`.github/workflows/release-app.yml`](../../.github/workflows/release-app.yml) job `update-catalog` writes versions on tag push; `architecture.md` "Selected stack artifact -> verified catalog" | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| The design names no stage or contract for releasing, installing or updating an application package on a device | End-to-end flow names eApps only in stage 10; EC09 covers firmware programming by eFirmware and eBoot | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| Port layer and EoS port are not compiled in CI | Run 49475229319 log: `Skipping eapps_port: <eos/hal_extended.h> not found`; [`port/CMakeLists.txt`](../../port/CMakeLists.txt) resolves eos from `EAPPS_EOS_ROOT` | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| `desktop-apps/README.md` lists folders that do not exist | `eostudio/` and `eosim/` rows in [`desktop-apps/README.md`](../../desktop-apps/README.md) | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| GitHub release titles make claims the audited maturity does not support | `gh release list`: "v1.4.0 — Production Ready", "v1.9.0 — All Tests Passing"; adoption map maturity Experimental | EI16 |
| Existing documents disagree with the code on app counts and layout | [`docs/architecture.md`](../architecture.md) "38 Apps"; [`SECURITY.md`](../../SECURITY.md) "all 38 applications"; [`CMakeLists.txt`](../../CMakeLists.txt) CPack "41 embedded apps"; 46 folders under [`apps/`](../../apps); [`docs/eapps-architecture.mmd`](../eapps-architecture.mmd) lists `shared/` flutter, libs and python, but [`shared/`](../../shared) holds only `js/` and `README.md` | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
