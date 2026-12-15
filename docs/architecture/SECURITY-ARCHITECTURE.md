# eApps: Security architecture

- Status: Proposed
- Last verified against: master at 0cb927e
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

This file describes assets, trust boundaries and controls. It does not assess the strength of any control.

## Assets

| Asset | Where it lives | Why it matters |
| --- | --- | --- |
| Catalog | [`data/apps.json`](../../data/apps.json) and its GitHub Pages copy | Tells users what to download and from where |
| Catalog schema and capability vocabulary | [`schemas/`](../../schemas) | Define what an entry and an AI capability declaration may contain |
| Release assets and update manifests | GitHub Releases; [`updates/`](../../updates) | Binaries and auto-update pointers for extensions |
| Prebuilt packages | [`dist/`](../../dist) | Packages distributed from the repository |
| Storefront | [`index.html`](../../index.html), [`js/`](../../js), [`css/`](../../css) | Public web page |
| Source code and workflows | Whole repository; [`.github/workflows/`](../../.github/workflows) | Build and release definitions |
| Workflow credentials | Repository secrets referenced by workflows (names only; values are not in the repository) | Allow release, signing and cross-repository dispatch |
| User data handled by apps | For example per-app preference files ([`core/storage/src/prefs.c`](../../core/storage/src/prefs.c)) and Wi-Fi credentials handled by eWiFi ([`apps/ewifi/`](../../apps/ewifi)) | Personal data on the user's device |

## Trust boundaries and zones (ADR-207)

ADR-207 keeps seven trust zones. eApps touches three of them, and the public web, which is outside the device zones:

| Zone or boundary | eApps element |
| --- | --- |
| Z5 (engineering, CI, simulation and offline signing) | GitHub Actions workflows that build, test, release and deploy |
| Public web | GitHub Pages storefront and release downloads, reached by anonymous visitors |
| Z3 (model workers, apps, agents and parsers) | Native, mobile, web and extension apps when they run on a device or host |
| Z1 (identity, policy, keys and audit) | Not in eApps. Identity belongs to eSec; apps that need it must use eSec (target) |
| Z0, Z4, Z6 | Not in eApps. eApps does not own boot, init, device programming or fleet administration |

```mermaid
flowchart LR
  subgraph Z5["Z5: engineering and CI (GitHub Actions)"]
    ci["ci.yml, codeql.yml, scorecard.yml"]
    rel["release.yml, release-app.yml"]
  end
  subgraph WEB["Public web"]
    pages["Storefront (GitHub Pages)"]
    dl["Release downloads"]
  end
  subgraph Z3["Z3: apps on a device or host"]
    app["eApps applications"]
  end
  subgraph Z1["Z1: identity, policy, keys, audit (eSec, target)"]
    sec["eSec"]
  end
  rel -->|"publishes"| dl
  ci -->|"deploy-marketplace.yml"| pages
  pages -->|"links"| dl
  dl -->|"user installs"| app
  app -.->|"target: identity and permission decisions"| sec
```

## Identities, keys and signing (ADR-205)

- `release.yml` requests `id-token: write` and contains a step that signs release archives with Sigstore cosign (keyless) and attaches `.sig.bundle` files ([`.github/workflows/release.yml`](../../.github/workflows/release.yml)). No release at 0cb927e carries these files (see [DATA-FLOW.md](DATA-FLOW.md)).
- [`.github/workflows/build-mobile.yml`](../../.github/workflows/build-mobile.yml) contains an APK signing step that uses `jarsigner` with key material supplied through repository secrets.
- Catalog entries carry no signature or digest; the schema has no field for them ([`schemas/app-metadata.schema.json`](../../schemas/app-metadata.schema.json)).
- [`docs/ai-capability-permissions.md`](../ai-capability-permissions.md) describes a signed capability envelope checked by an installer and OS loader; those components are not in this repository.

## Supply-chain controls

| Control | Path |
| --- | --- |
| CodeQL code scanning | [`.github/workflows/codeql.yml`](../../.github/workflows/codeql.yml), [`.github/codeql/codeql-config.yml`](../../.github/codeql/codeql-config.yml) |
| OpenSSF Scorecard | [`.github/workflows/scorecard.yml`](../../.github/workflows/scorecard.yml) (`permissions: read-all`) |
| Read-only default token in CI | [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) `permissions: contents: read` |
| Sanitizer build and tests (ASan, UBSan) | [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) job `sanitize` |
| Release no-overwrite check | [`.github/workflows/release.yml`](../../.github/workflows/release.yml) step "Check release does not already exist" |
| Checksums and SBOM files on suite releases | [`.github/workflows/release.yml`](../../.github/workflows/release.yml) (SBOM content is fixed text; see [DEPENDENCY-GRAPH.md](DEPENDENCY-GRAPH.md)) |
| Linked-issue check on pull requests | [`.github/workflows/linked-issue.yml`](../../.github/workflows/linked-issue.yml) |

## Controls present today

| Control | Path |
| --- | --- |
| Code owners, including a security team for selected paths | [`CODEOWNERS`](../../CODEOWNERS) |
| Disclosure policy with private reporting through GitHub Security Advisories | [`SECURITY.md`](../../SECURITY.md) |
| Engineering security standard | [`SECURITY-STANDARDS.md`](../../SECURITY-STANDARDS.md) |
| Recommended branch protection settings (documented; the live settings are not verified here) | [`.github/BRANCH_PROTECTION.md`](../../.github/BRANCH_PROTECTION.md) |
| Fail-closed AI capability vocabulary: unknown capability names fail catalog validation | [`scripts/validate_apps.py`](../../scripts/validate_apps.py), [`schemas/ai-capabilities.registry.json`](../../schemas/ai-capabilities.registry.json), [`tests/test_app_metadata.py`](../../tests/test_app_metadata.py) |
| Strict catalog version format; tag versions checked before they are written | [`scripts/validate_apps.py`](../../scripts/validate_apps.py) `VERSION_RE`; [`.github/workflows/release-app.yml`](../../.github/workflows/release-app.yml) job `parse-tag` |
| eWiFi shell-argument handling helper, with unit tests | [`apps/ewifi/ewifi_shellsafe.c`](../../apps/ewifi/ewifi_shellsafe.c), [`tests/test_ewifi_shellsafe.c`](../../tests/test_ewifi_shellsafe.c) |

## Controls the design requires

These are design requirements, stated generically:

- Every catalog entry names an artifact with a digest, a signature and compatibility fields, and the storefront and installers rely on those fields (EI21; ADR-203 decision 7).
- Signing happens only on the release path, separated from drafting and from untrusted CI, and the signature binds the exact artifact and its evidence (ADR-205).
- Applications run in Z3 with per-app permissions; no app has a direct path to device control, maintenance or signing authority, and identity, policy and audit decisions come from Z1 owners (ADR-207).
- Components consumed from other repositories are pinned by commit and digest, not copied (ADR-203; EI21).
- All CI lanes run in allowlisted workflow files behind the organisation workflow guard and approval gate (EI18), with third-party actions pinned to immutable references (end-to-end flow, stage 7).
- A component with an open private P0 or P1 security finding stays out of every profile until the finding is fixed or owner-accepted (EI15).

Open security findings are tracked through private security advisories (backlog item EI15); this document does not describe them.

## Current state

eApps has repository-level controls (code owners, disclosure policy, CodeQL, Scorecard, read-only CI token, sanitizer job, fail-closed capability vocabulary) and a release workflow with checksum, SBOM and signing steps. No signed release artifact exists yet, the catalog carries no integrity fields, and copies of other components sit in [`desktop-apps/`](../../desktop-apps).

## Target state (v10.2.1)

eApps distributes only signed, compatible packages whose entries are verifiable from the catalog (EI21, ADR-205); apps are Z3 workloads that rely on eSec for identity and permissions (ADR-207); dependencies are pinned (ADR-203); CI runs under the organisation guard and approval gate (EI18).

## Gaps that are not security findings

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| Catalog has no digest, signature or compatibility fields | [`schemas/app-metadata.schema.json`](../../schemas/app-metadata.schema.json) | EI21 |
| CI does not use the organisation workflow guard and approval gate | [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) | EI18; [eApps#101](https://github.com/embeddedos-org/eApps/issues/101) |
| The installer, envelope signing and permission enforcement described in the capability design note have no owning repository in the v10.2.1 design | [`docs/ai-capability-permissions.md`](../ai-capability-permissions.md) "Runtime binding" (refers to an issue "#162" without naming its repository); `architecture.md` ownership table has no installer owner | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
| Identity helper in shared JS overlaps the eSec identity role | [`shared/js/auth.js`](../../shared/js/auth.js) | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
