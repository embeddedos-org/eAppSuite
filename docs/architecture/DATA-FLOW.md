# eApps: Data flow

- Status: Proposed
- Last verified against: master at 0cb927e
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Data objects and formats

| Object | Format | Defined in | Cross-repository contract |
| --- | --- | --- | --- |
| Catalog | JSON object with `meta`, `categories`, `apps` | [`data/apps.json`](../../data/apps.json), [`schemas/app-metadata.schema.json`](../../schemas/app-metadata.schema.json) | None. The contract index has no row for an application catalog entry |
| Catalog entry | `id`, `name`, `category` required; optional `description`, `platform`, `icon`, `repo`, `source`, `version` (`x.y.z`), `releaseUrl`, `downloadUrl`, `tags`, `test_status`, `test_label`, `ai_capabilities`. App entries allow additional properties | [`schemas/app-metadata.schema.json`](../../schemas/app-metadata.schema.json) | None. No digest, signature or compatibility field exists (field census of the 124 entries at 0cb927e) |
| AI capability vocabulary | JSON object `capabilities` mapping dotted names to entries with `default_access` | [`schemas/ai-capabilities.registry.json`](../../schemas/ai-capabilities.registry.json) | None. [`docs/ai-capability-permissions.md`](../ai-capability-permissions.md) describes a binding to eIPC `Message.Capability`; not implemented in this repository |
| App preferences | INI-style text file `<app_id>.ini` in the working directory | [`core/storage/src/prefs.c`](../../core/storage/src/prefs.c) | None |
| Extension update manifests | Chrome `gupdate` XML, Firefox update JSON | [`updates/chrome-updates.xml`](../../updates/chrome-updates.xml), [`updates/firefox-updates.json`](../../updates/firefox-updates.json) | None |
| Release assets | GitHub Release attachments; `release.yml` also writes `SHA256SUMS.txt`, `sbom.cdx.json`, `sbom.spdx.json` and cosign bundles | [`.github/workflows/release.yml`](../../.github/workflows/release.yml) | EC07 (component release) applies in the target state; no release at 0cb927e carries these files (`gh release view v1.9.0` lists one promo video) |
| Prebuilt packages | `.xpi` and `.vsix` files, image README placeholders | [`dist/`](../../dist) | None |

## Flow diagram

Current state.

```mermaid
flowchart LR
  dev["Maintainer edits data/apps.json"] --> pr["Pull request"]
  pr --> ci["ci.yml validate-apps: validate_apps.py + unit tests"]
  tag["Push tag APPID-vX.Y.Z"] --> rel["release-app.yml"]
  rel --> ghrel["GitHub Release (no files attached)"]
  rel -->|"update-catalog: sets apps[id].version, meta.lastUpdated, commits to default branch"| json["data/apps.json on master"]
  pr -->|"merge"| json
  json --> deploy["deploy-marketplace.yml"]
  deploy --> pages["GitHub Pages: index.html fetches data/apps.json"]
  pages --> user["Visitor browser"]
  user -->|"downloadUrl / releaseUrl links"| ghrel
```

## Persistence

| Data | Where it persists | Notes |
| --- | --- | --- |
| Catalog | Git history of [`data/apps.json`](../../data/apps.json); GitHub Pages copy | `meta.lastUpdated` 2025-05-28 at 0cb927e |
| Preferences | `<app_id>.ini` relative to the process working directory | [`core/storage/src/prefs.c`](../../core/storage/src/prefs.c) |
| Release assets | GitHub Releases (162 releases listed by `gh release list`) | No retention policy recorded in this repository |
| CI logs | GitHub Actions run logs | No evidence store (EC06) is used |
| Firebase project configuration | [`service-apps/firebase.json`](../../service-apps/firebase.json) | Deployment not verified |

## Provenance and evidence records produced

- **ADR-205 (provenance, signing separation)**: [`.github/workflows/release.yml`](../../.github/workflows/release.yml) contains steps that generate checksums, two SBOM files and cosign signature bundles for `vX.Y.Z` tags. The SBOM content is fixed text in the workflow (it names LVGL 9.1.0 and SDL2 2.x), not generated from the resolved build. The last three `release.yml` runs (tags v1.7.0, v1.8.0, v1.9.0) concluded `failure` (`gh run list --workflow release.yml`), and no release carries these files, so no provenance record exists yet.
- **ADR-208 (typed evidence)**: the only test evidence is CI run logs, for example run 49475229319 at 0cb927e. Catalog fields `test_status` (114 entries say `passing`), `test_label` and `meta.total_tests` (2883) are written by hand; the README says some `meta` fields are hand-set and not current ([`README.md`](../../README.md), "Status"). No test receipt (EC06) is produced.

## Current state

- The catalog is the single data source for the storefront ([`js/marketplace.js`](../../js/marketplace.js) `DATA_URL = 'data/apps.json'`).
- Catalog versions are written by tag pushes through `release-app.yml` without a build artifact attached (`files:` is commented out in the `create-release` job).
- Catalog consistency at 0cb927e, measured with a Python script over [`data/apps.json`](../../data/apps.json): 26 of 124 entries name a `source` path that does not exist in the repository (for example `desktop-apps/eostudio/`, `extensions/browser/chrome/`), and 114 entries have a `version` that differs from the version in their `releaseUrl` (for example `eoffice-chrome`: `version` 1.7.0, release `eoffice-chrome-v1.0.0`).
- [`data/platform-matrix.json`](../../data/platform-matrix.json) is an empty file (0 bytes).

## Target state (v10.2.1)

- Each catalog entry names an artifact that passed release: digest, signature and compatibility fields (EI21; ADR-203 decision 7), with the signature produced on the release path, not in a drafting environment (ADR-205).
- The catalog is fed by selected, released artifacts (`architecture.md`: "Selected stack artifact" to "eApps, docs and portals: verified catalog"), and compatibility comes from embeddedos-stack records (EC07, EC08) rather than hand edits (ADR-203).
- Test status shown in the catalog is derived from typed evidence for the exact artifact (ADR-208; EC06), or shown as "not run".
- Releases carry an EC07 component manifest and an SBOM generated from the actual build.

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| No digest, signature or compatibility fields in schema or catalog | [`schemas/app-metadata.schema.json`](../../schemas/app-metadata.schema.json) properties; field census of [`data/apps.json`](../../data/apps.json) | EI21 |
| Catalog test status and counts are hand-set, not derived from evidence | 114 `test_status: passing` entries and `meta.total_tests` in [`data/apps.json`](../../data/apps.json); [`README.md`](../../README.md) "Status" | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| Catalog entries point at missing source paths and disagree with their release tags | 26 missing `source` paths; 114 `version`/`releaseUrl` mismatches in [`data/apps.json`](../../data/apps.json) | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| SBOM is fixed text, not generated from the build, and names a different LVGL version from the one the build fetches | [`.github/workflows/release.yml`](../../.github/workflows/release.yml) step "Generate SBOM (CycloneDX v1.5)" (LVGL 9.1.0); [`CMakeLists.txt`](../../CMakeLists.txt) `GIT_TAG release/v9.2` | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| No EC07 component release record or EC06 test receipt is produced | `release.yml` runs for v1.7.0 to v1.9.0 failed; release v1.9.0 assets | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| `data/platform-matrix.json` is empty while the README lists it | [`data/platform-matrix.json`](../../data/platform-matrix.json) (0 bytes); [`README.md`](../../README.md) "Repository layout" | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
