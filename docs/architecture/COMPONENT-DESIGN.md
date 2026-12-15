# eApps: Component design

- Status: Proposed
- Last verified against: master at 0cb927e
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Component table

Owners are the review teams named in [`CODEOWNERS`](../../CODEOWNERS). Whether those teams exist and who is in them is not verified here; named owners and backups per repository are open decision OD-7.

| Component | Path | Responsibility | Owner (CODEOWNERS) |
| --- | --- | --- | --- |
| Catalog | [`data/apps.json`](../../data/apps.json) | List of applications with `meta`, `categories` (12) and `apps` (124) | `@embeddedos-org/eapps-maintainers` (default) |
| Catalog schema | [`schemas/app-metadata.schema.json`](../../schemas/app-metadata.schema.json) | JSON Schema (draft 2020-12) for the catalog; app entries require `id`, `name`, `category` | default |
| AI capability registry | [`schemas/ai-capabilities.registry.json`](../../schemas/ai-capabilities.registry.json) | Curated vocabulary for the optional `ai_capabilities` field | default |
| Validator | [`scripts/validate_apps.py`](../../scripts/validate_apps.py) | Standard-library check of the catalog: required keys, unique IDs, category references, `x.y.z` versions, `test_status` enum, registry lookup for capabilities | default |
| Generator | [`scripts/generate_apps_json.py`](../../scripts/generate_apps_json.py) | Older script that writes a catalog; no longer reproduces the committed file (issue [#83](https://github.com/embeddedos-org/eApps/issues/83)) | default |
| Storefront | [`index.html`](../../index.html), [`js/marketplace.js`](../../js/marketplace.js), [`css/`](../../css) | Loads `data/apps.json` with `fetch`, renders filters and cards | default |
| Core: common | [`core/common/`](../../core/common) | App registry, types, version, expression parser, math, string and date utilities | `@embeddedos-org/eapps-core` |
| Core: ui | [`core/ui/`](../../core/ui) | Theme, widgets, canvas, game engine, TV layout on LVGL | `eapps-core` |
| Core: storage | [`core/storage/`](../../core/storage) | Per-app key/value preferences in `<app_id>.ini` files ([`core/storage/src/prefs.c`](../../core/storage/src/prefs.c)) | `eapps-core` |
| Core: network | [`core/network/`](../../core/network) | HTTP interface; the platform files return `-1` with `TODO` comments ([`core/network/src/http_posix.c`](../../core/network/src/http_posix.c)) | `eapps-core`, `eapps-security` |
| Core: platform | [`core/platform/`](../../core/platform) | Clipboard, system information, keep-awake, process launch and tick per platform | `eapps-core` |
| Ports | [`port/`](../../port) | LVGL display and input ports and `main` entry points for SDL2, EoS, web, Android, iOS, TV | `@embeddedos-org/eapps-platform` (EoS port also `eos-core`) |
| Native apps | [`apps/`](../../apps) | 46 app folders, each a static library exposing `<app>_info` and `<app>_lifecycle` | `@embeddedos-org/eapps-apps`; some folders also `eapps-security` |
| C unit tests | [`tests/CMakeLists.txt`](../../tests/CMakeLists.txt) | Registry, utilities, game engine, prefs, lifecycle, eRemote, eWiFi, eBot | default |
| Python tests | [`tests/`](../../tests) | Catalog, generator and web-app regression tests; structure checks | default |
| Platform folders | `mobile-apps/`, `web-apps/`, `browser-extensions/`, `dev-tools/`, `cli-tools/`, `enterprise/`, `extensions/`, `service-apps/` | Per-platform apps and templates, mostly scaffolds per [`README.md`](../../README.md) | default |
| Shared JS helpers | [`shared/js/`](../../shared/js) | API client and auth helpers for extensions and web apps; default base URL `https://embeddedos-org.github.io/api` (endpoint not verified) | default |
| Vendored copies | [`desktop-apps/`](../../desktop-apps) | Copies of eDB (`edb/`), eBrowser (`ebrowser/`) and eOffice desktop packaging (`eoffice/`) | default |
| Update manifests | [`updates/`](../../updates) | Chrome and Firefox extension auto-update manifests pointing at eApps release downloads | default |
| Workflows | [`.github/workflows/`](../../.github/workflows) | 31 workflow files: CI, builds, releases, Pages, scheduled jobs | `@embeddedos-org/eapps-infra` |

## Public interfaces

| Interface | Defined in | Consumers |
| --- | --- | --- |
| Catalog format (`meta`, `categories`, `apps[]`) | [`schemas/app-metadata.schema.json`](../../schemas/app-metadata.schema.json) | Storefront, validator, `release-app.yml`. No organisation contract (EC) covers it |
| Validator CLI: `python3 scripts/validate_apps.py [apps.json] [registry.json]`, exit 0 valid, 1 invalid | [`scripts/validate_apps.py`](../../scripts/validate_apps.py) | `ci.yml` job `validate-apps` |
| App registry C API (`eapps_registry_init`, `_register`, `_find`, `_search`, `_list_by_category`, `_get_lifecycle`, `_count`, `_get_all`) | [`core/common/include/eapps/registry.h`](../../core/common/include/eapps/registry.h) | [`tests/test_registry.c`](../../tests/test_registry.c); no other caller of `eapps_registry_register` at 0cb927e |
| App descriptor and lifecycle (`eapps_app_info_t`, `eapps_app_lifecycle_t` with `init`, `deinit`, `on_show`, `on_hide`) | [`core/common/include/eapps/types.h`](../../core/common/include/eapps/types.h) | Every app folder, for example [`apps/snake/snake.h`](../../apps/snake/snake.h) |
| Preferences API | [`core/storage/include/eapps/prefs.h`](../../core/storage/include/eapps/prefs.h) | Apps; [`tests/test_prefs.c`](../../tests/test_prefs.c) |
| HTTP API (`eapps_http_get`, `_post`, `_download`) | [`core/network/include/eapps/http.h`](../../core/network/include/eapps/http.h) | Declared; implementations return `-1` |
| Platform API | [`core/platform/include/eapps/platform.h`](../../core/platform/include/eapps/platform.h) | Apps |
| Port entry point `eapps_suite_init()` | Declared `extern` in [`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c) and the Android, iOS and TV mains | No definition found with `git grep` at 0cb927e |
| eBot client to an eAI eBot server (`/v1/chat`, `/v1/complete`, `/v1/status`, `/v1/models`; default `127.0.0.1:8080`) | [`apps/ebot/ebot.h`](../../apps/ebot/ebot.h) | Tested against a loopback server in [`tests/test_ebot.c`](../../tests/test_ebot.c). No organisation contract covers this API |

## Component diagram

```mermaid
flowchart TB
  subgraph CAT["Catalog lane"]
    json["data/apps.json"]
    schema["schemas/app-metadata.schema.json"]
    reg["schemas/ai-capabilities.registry.json"]
    val["scripts/validate_apps.py"]
    gen["scripts/generate_apps_json.py (drifted, #83)"]
    sf["index.html + js/marketplace.js"]
    schema -.->|"mirrored by"| val
    reg --> val
    json --> val
    gen -.->|"no longer reproduces"| json
    json --> sf
  end
  subgraph NAT["Native lane (C11 + LVGL)"]
    apps["apps/* (46 static libraries)"]
    suite["apps/suite (placeholder screen)"]
    common["core/common (registry, utils)"]
    ui["core/ui"]
    st["core/storage (prefs)"]
    net["core/network (stubs)"]
    plat["core/platform"]
    port["port/* (main + LVGL ports)"]
    apps --> ui --> common
    apps --> st
    apps --> net
    apps --> plat
    suite --> apps
    port --> suite
  end
  lvgl["LVGL"] --> ui
  eoshal["eos hal/include (optional)"] --> port
```

## Extension points

- **Add a native app**: follow [`docs/adding-apps.md`](../adding-apps.md); add the folder under [`apps/`](../../apps), add `add_subdirectory` in [`CMakeLists.txt`](../../CMakeLists.txt) under the matching `EAPPS_BUILD_*` option, and link it in [`apps/suite/CMakeLists.txt`](../../apps/suite/CMakeLists.txt).
- **Add a catalog entry**: add an object to `apps[]` in [`data/apps.json`](../../data/apps.json); the validator enforces the rules listed above.
- **Add an AI capability name**: extend [`schemas/ai-capabilities.registry.json`](../../schemas/ai-capabilities.registry.json); names not in the registry fail validation ([`docs/ai-capability-permissions.md`](../ai-capability-permissions.md)).
- **Add a platform port**: add a toolchain file in [`cmake/`](../../cmake) and a port folder with display, input and `main` sources selected in [`port/CMakeLists.txt`](../../port/CMakeLists.txt).
- **Build options**: `EAPPS_BUILD_PRODUCTIVITY`, `_MEDIA`, `_GAMES`, `_CONNECTIVITY`, `_SECURITY`, `_WEB`, `_SUITE` (default `ON`) and `EAPPS_BUILD_STANDALONE` (default `OFF`) in [`CMakeLists.txt`](../../CMakeLists.txt).

## Current state

- The catalog lane is the most complete component: schema, validator with unit tests ([`tests/test_app_metadata.py`](../../tests/test_app_metadata.py)) and a storefront.
- The native lane builds its libraries and 12 C tests in CI (run 49475229319). The launcher flow that [`docs/architecture.md`](../architecture.md) describes (registry-driven grid, `suite_init()`) is not present: [`apps/suite/suite.c`](../../apps/suite/suite.c) is a 36-line placeholder screen, and `eapps_suite_init` has no definition in the repository.
- [`core/network/`](../../core/network) declares an HTTP API whose implementations return `-1`; eBot has its own socket client in [`apps/ebot/ebot.c`](../../apps/ebot/ebot.c).
- [`desktop-apps/`](../../desktop-apps) holds copies of components owned by other repositories (eDB, eBrowser, eOffice).
- [`shared/js/auth.js`](../../shared/js/auth.js) defines a login helper; the design assigns identity to eSec.

## Target state (v10.2.1)

- eApps components cover the catalog, the storefront and the applications; components owned elsewhere (eDB storage, eBrowser, eOffice) are referenced by pinned reference, not copied (EI21, ADR-203).
- Catalog entries gain digest, signature and compatibility fields, and the schema enforces them (EI21).
- Applications that need identity, storage or AI use eSec, eDB and eAI interfaces rather than local implementations, following the same rule EI21 sets for eOffice (ADR-207 domain ownership).
- Cross-repository interfaces used by apps (for example the eBot HTTP API) are recorded in the contract index or replaced by an existing contract (ADR-203 decision 2).

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| Vendored components owned by eDB, eBrowser and eOffice | [`desktop-apps/edb/`](../../desktop-apps/edb), [`desktop-apps/ebrowser/`](../../desktop-apps/ebrowser), [`desktop-apps/eoffice/`](../../desktop-apps/eoffice) | EI21 |
| Launcher flow documented but not implemented; `eapps_suite_init` undefined; registry has no runtime caller | [`apps/suite/suite.c`](../../apps/suite/suite.c); `git grep eapps_suite_init` finds only `extern` declarations and calls in `port/*/main_*.c`; [`docs/architecture.md`](../architecture.md) "Data Flow" | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| eBot uses an eAI HTTP API that no contract index row covers | [`apps/ebot/ebot.h`](../../apps/ebot/ebot.h) endpoints; contract index EC11 covers model bundles, not this API | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| Shared JS auth helper is a repository-local identity client; design assigns identity to eSec | [`shared/js/auth.js`](../../shared/js/auth.js); `architecture.md` ownership table (eSec: identity) | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) (EI21 covers the same move for eOffice only) |
| Generator drifted from the catalog | [`scripts/generate_apps_json.py`](../../scripts/generate_apps_json.py) | [eApps#83](https://github.com/embeddedos-org/eApps/issues/83) |
| Named owners and backups not decided | [`CODEOWNERS`](../../CODEOWNERS) lists teams only; OD-7 | EI01 (OD-7 is recorded at G0 under EI01) |
