# eApps: Dependency graph

- Status: Proposed
- Last verified against: master at 0cb927e
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Build and runtime dependencies

| Dependency | Version or pin | Where it is pinned | Used by |
| --- | --- | --- | --- |
| CMake | 3.14 or newer | [`CMakeLists.txt`](../../CMakeLists.txt) `cmake_minimum_required(VERSION 3.14)` | Native build |
| C compiler | C11 | [`CMakeLists.txt`](../../CMakeLists.txt) `CMAKE_C_STANDARD 11` | Native build |
| LVGL | Branch `release/v9.2`, shallow clone, when the submodule is absent | [`CMakeLists.txt`](../../CMakeLists.txt) `FetchContent_Declare(lvgl ...)` | All native apps and ports |
| LVGL (submodule) | Branch `release/v9.1`; no gitlink is committed (`git ls-files -s extern` lists only `lv_conf.h` and `lvgl.h`) | [`.gitmodules`](../../.gitmodules) | Same; not used at 0cb927e because the gitlink is absent |
| LVGL configuration | Repository copy | [`extern/lv_conf.h`](../../extern/lv_conf.h) | Native build |
| SDL2 | `libsdl2-dev` / `brew install sdl2` unpinned; installers declare SDL2 2.0.14 or newer | [`port/CMakeLists.txt`](../../port/CMakeLists.txt) (`find_package(SDL2)`); [`CMakeLists.txt`](../../CMakeLists.txt) CPack `CPACK_DEBIAN_PACKAGE_DEPENDS` | Desktop port |
| eos HAL headers (`<eos/hal_extended.h>`) | Unpinned; path `${CMAKE_SOURCE_DIR}/../eos` by default | [`port/CMakeLists.txt`](../../port/CMakeLists.txt) cache variable `EAPPS_EOS_ROOT` | SDL2 and EoS ports |
| Python | 3.12 in CI; validator and tests use the standard library, plus `pytest` (unpinned) for web-app tests | [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) | Catalog lane |
| Node.js, pnpm | Node 20; pnpm 9 | [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) | Web-app tests, `js-ts-lane` |
| Flutter / Dart | Dart SDK range `>=3.0.0 <4.0.0`; packages by caret ranges | For example [`mobile-apps/dice/pubspec.yaml`](../../mobile-apps/dice/pubspec.yaml) | Mobile apps |
| Python packages of the eDB copy | Lower bounds only (for example `fastapi>=0.110.0`) | [`desktop-apps/edb/pyproject.toml`](../../desktop-apps/edb/pyproject.toml) | Vendored eDB |
| GitHub Actions | Version tags | Workflow files under [`.github/workflows/`](../../.github/workflows) | CI and release |

Lock files: none. `git ls-files` finds no `package-lock.json`, `pnpm-lock.yaml`, `yarn.lock`, `pubspec.lock`, `poetry.lock`, `uv.lock` or `requirements*.txt` at 0cb927e, for 38 `package.json`, 37 `pubspec.yaml` and 15 `pyproject.toml` or `setup.py` files.

## Organisation repositories consumed and consuming

| Repository | Direction | Mechanism | Pinned? |
| --- | --- | --- | --- |
| eos | Consumed | HAL headers from a sibling checkout ([`port/CMakeLists.txt`](../../port/CMakeLists.txt)); `eos_backend_sdl2_register` called in [`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c) | No |
| eDB | Copied | [`desktop-apps/edb/`](../../desktop-apps/edb) (version 3.0.1 in its `pyproject.toml`) | No (copy; added in commit `1bd64d4`, "move eDB embedded database into eApps monorepo") |
| eBrowser | Copied | [`desktop-apps/ebrowser/`](../../desktop-apps/ebrowser) | No (copy) |
| eOffice | Copied | [`desktop-apps/eoffice/`](../../desktop-apps/eoffice) packaging; [`dist/eoffice-firefox-1.0.0.xpi`](../../dist/eoffice-firefox-1.0.0.xpi), [`dist/eoffice-vscode-1.0.0.vsix`](../../dist/eoffice-vscode-1.0.0.vsix) | No (copy) |
| EoSim | Consumed (scheduled job) | `embeddedos-org/.github/.github/actions/install-eosim@master` in [`.github/workflows/eosim-sanity.yml`](../../.github/workflows/eosim-sanity.yml) | No (`@master`) |
| eAI | Consumed at run time | eBot HTTP client ([`apps/ebot/ebot.h`](../../apps/ebot/ebot.h)) | Not applicable; no contract row |
| .github | Consumed | `install-eosim` composite action | No (`@master`) |
| EoSim, ebuild, eos | Notified | `repository_dispatch` events in [`.github/workflows/cross-repo-dispatch.yml`](../../.github/workflows/cross-repo-dispatch.yml) | Not applicable |
| embeddedos-stack | Consuming (listing only) | A local checkout of embeddedos-stack at `bf799e0` lists eApps in `ecosystem.json` as type `web`; no stack manifest pins eApps. Not verified against its default branch | No |

## Dependency diagram

Current state. Dashed edges are copies or unpinned references.

```mermaid
graph LR
  eapps["eApps"]
  lvgl["LVGL (branch release/v9.2)"]
  sdl["SDL2 (system package)"]
  eos["eos (sibling path ../eos)"]
  edb["eDB"]
  ebr["eBrowser"]
  eof["eOffice"]
  esim["EoSim (install-eosim@master)"]
  eai["eAI eBot server (HTTP)"]
  stack["embeddedos-stack"]
  eapps --> lvgl
  eapps --> sdl
  eapps -.->|"headers, unpinned"| eos
  eapps -.->|"copy in desktop-apps/edb"| edb
  eapps -.->|"copy in desktop-apps/ebrowser"| ebr
  eapps -.->|"copy in desktop-apps/eoffice"| eof
  eapps -.->|"scheduled sanity job"| esim
  eapps -->|"apps/ebot"| eai
  stack -.->|"ecosystem.json listing only"| eapps
```

## Licence notes

- eApps is MIT ([`LICENSE`](../../LICENSE), [`NOTICE`](../../NOTICE)).
- The eDB copy carries its own MIT licence ([`desktop-apps/edb/LICENSE`](../../desktop-apps/edb/LICENSE)). The eBrowser and eOffice copies carry no licence file inside their folders; their upstream licences are not verified here.
- LVGL and SDL2 licences are not recorded in this repository; the SBOM text in [`.github/workflows/release.yml`](../../.github/workflows/release.yml) lists them without licence fields. Not verified.

## Current state

Dependencies are taken by branch, by version range or by copy. No dependency is pinned to a commit or digest, and there are no lock files. The CI native build does not have the eos headers, so the port layer is skipped (run 49475229319).

## Target state (v10.2.1)

- Organisation components are consumed by pinned reference with digests, and for eApps with signature and compatibility fields (ADR-203 decision 7, EI21). No copied component trees (ADR-203 verification row, eApps `ci.yml`).
- Component versions that go together are chosen by embeddedos-stack (`stack.lock`, `release.json`, EC08), not by eApps (ADR-203 decision 1).
- The eos HAL dependency is a pinned reference consistent with eos ADR-017 and ADR-019 as cited in ADR-203.
- Releases publish an SBOM generated from the resolved dependencies (EC07; ADR-205).

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| Copies of eDB, eBrowser and eOffice instead of pinned references | [`desktop-apps/`](../../desktop-apps) | EI21 |
| eos and EoSim consumed without pins | [`port/CMakeLists.txt`](../../port/CMakeLists.txt) `EAPPS_EOS_ROOT`; [`.github/workflows/eosim-sanity.yml`](../../.github/workflows/eosim-sanity.yml) `install-eosim@master` | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| LVGL taken by branch, with two different branches in two places; no lock files for JS, Dart or Python | [`.gitmodules`](../../.gitmodules) `release/v9.1`; [`CMakeLists.txt`](../../CMakeLists.txt) `release/v9.2`; `git ls-files` lock-file search returns 0 | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| eApps is listed by the composer but not pinned in any stack manifest | Local embeddedos-stack checkout `bf799e0`: `ecosystem.json` lists eApps; no `manifests/*.yml` entry | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| Upstream licences of the eBrowser and eOffice copies are not recorded | No `LICENSE` in [`desktop-apps/ebrowser/`](../../desktop-apps/ebrowser) or [`desktop-apps/eoffice/`](../../desktop-apps/eoffice) | EI21 (removing the copies removes the question) |
| No single version source (EC07 asks for one per component) | [`CMakeLists.txt`](../../CMakeLists.txt) `VERSION 2.1.0`; [`core/common/include/eapps/version.h`](../../core/common/include/eapps/version.h) `2.0.0`; [`data/apps.json`](../../data/apps.json) `meta.version` 1.8.0; latest tag `v1.9.0`; [`SECURITY.md`](../../SECURITY.md) supports `2.0.x` | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
