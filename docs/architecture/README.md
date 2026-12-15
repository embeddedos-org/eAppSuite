# eApps: Architecture document set

- Status: Proposed
- Last verified against: master at 0cb927e
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

This directory is the architecture document set for eApps, written to the organisation [architecture template](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/architecture-template.md). The [adoption map](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/adoption-map.md) assigns eApps the **standard set**: all eight files, each with every required heading, sized to what the repository holds.

## Role in the ecosystem

eApps is a **domain application** repository on runtime layer **L10** (adoption map row "Domain applications (L10)"). The organisation architecture (`architecture.md`, repository ownership table) gives it this target responsibility:

| Field | Value (target, from `architecture.md`) |
| --- | --- |
| Authoritative responsibility | Optional application catalog, compatible signed packages, distribution |
| Explicitly not owned | Boot or init, unrestricted installation |
| Current state recorded by the design | Vendors plain copies of eDB, eBrowser and eOffice (182 files); catalog and schema have no digest, signature or compatibility fields; migration to pinned refs is EI21 |

In the [end-to-end flow](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/end-to-end-flow.md), eApps is named in stage 10 (Operate) as one of the optional applications, and in finding 19 ("application components duplicate core services"). In the glossary trust-zone model, applications run in zone Z3 (model workers, apps, agents and parsers).

What the repository holds today (details in [SYSTEM-OVERVIEW.md](SYSTEM-OVERVIEW.md)):

- the application catalog [`data/apps.json`](../../data/apps.json), its schema [`schemas/app-metadata.schema.json`](../../schemas/app-metadata.schema.json) and validator [`scripts/validate_apps.py`](../../scripts/validate_apps.py);
- a static storefront ([`index.html`](../../index.html), [`js/marketplace.js`](../../js/marketplace.js)) deployed to GitHub Pages;
- a C11/LVGL application suite ([`apps/`](../../apps), [`core/`](../../core), [`port/`](../../port)) built with [`CMakeLists.txt`](../../CMakeLists.txt);
- per-platform application folders (mobile, web, browser and IDE extensions, CLI tools, enterprise templates), most of them scaffolds according to [`README.md`](../../README.md);
- copies of other organisation repositories under [`desktop-apps/`](../../desktop-apps).

```mermaid
flowchart LR
  stack["embeddedos-stack (composer)"] -. "target: selected, pinned artifacts" .-> eapps["eApps (L10, Z3 apps)"]
  eapps --> catalog["data/apps.json catalog"]
  catalog --> store["Storefront on GitHub Pages"]
  eapps --> suite["C/LVGL app suite"]
  suite --> eos["eos HAL headers (EoS port)"]
  eapps -. "vendored copies today (EI21)" .-> copies["eDB, eBrowser, eOffice copies"]
```

## Audited maturity

**Experimental** (Phase 1 audit, 2026-12-15, as printed in the adoption map). The adoption map prints no audit IDs for eApps. The repository README also labels itself "Experimental" ([`README.md`](../../README.md), section "Status").

## Document index

| File | Content |
| --- | --- |
| [SYSTEM-OVERVIEW.md](SYSTEM-OVERVIEW.md) | Purpose, scope, context, build and deployment targets |
| [COMPONENT-DESIGN.md](COMPONENT-DESIGN.md) | Components, public interfaces, extension points |
| [DATA-FLOW.md](DATA-FLOW.md) | Catalog, schemas, preferences, release data and evidence |
| [DEPENDENCY-GRAPH.md](DEPENDENCY-GRAPH.md) | External and organisation dependencies, pins, licences |
| [EXECUTION-FLOW.md](EXECUTION-FLOW.md) | Entry points, app lifecycle, CI, release and end-to-end stage |
| [ERROR-HANDLING.md](ERROR-HANDLING.md) | Error model, pass, fail and not-run semantics, recovery |
| [SECURITY-ARCHITECTURE.md](SECURITY-ARCHITECTURE.md) | Assets, trust boundaries, controls present and required |

## Organisation ADRs

| ADR | Relation | Ratification status in this repository |
| --- | --- | --- |
| [ADR-203](https://github.com/embeddedos-org/.github/blob/master/decisions/ADR-203-one-composer-one-contract-index-domain-owned-schemas.md) One composer, one contract index, domain-owned schemas | Reference (ref), per the adoption map | Not started: there is no `decisions/` directory at 0cb927e, so `decisions/RATIFY-ADR-203.md` does not exist. Repository consequence in ADR-203: replace vendored copies with pinned references (EI21); verification row: "eApps contains no copied component trees; `apps.json` entries carry digest, signature and compatibility fields" in eApps `ci.yml` |

Other organisation ADRs are cited in the target-state sections for the constraints they place on eApps but are not ratified here: [ADR-205](https://github.com/embeddedos-org/.github/blob/master/decisions/ADR-205-separate-draft-evidence-generation-signing-and-field-authority.md) (signing and evidence separation), [ADR-206](https://github.com/embeddedos-org/.github/blob/master/decisions/ADR-206-hardware-silicon-and-low-level-homes.md) and [ADR-207](https://github.com/embeddedos-org/.github/blob/master/decisions/ADR-207-runtime-domains-trust-zones-and-local-control-authority.md) (both referenced by EI21; ADR-207 lists eApps among repositories that must move code), and [ADR-208](https://github.com/embeddedos-org/.github/blob/master/decisions/ADR-208-typed-evidence-per-target-operation-and-artifact.md) (typed evidence; a timeout or stub is never a pass).

## Contracts produced and consumed

The [contract index](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/contracts/contract-index.csv) (EC01 to EC19) names eApps as neither producer nor consumer in any row. Two rows apply indirectly:

| Contract | How it applies | Status in eApps |
| --- | --- | --- |
| EC07 Component release | Producer is "each producer repository"; the owned backlog item EI21 references EC07 | No component manifest, SBOM generated from the build, or signed release artifact exists (see [DATA-FLOW.md](DATA-FLOW.md)) |
| EC09 Programming and installation | Referenced by EI21; producers are eFirmware and eBoot | eApps does not program or install devices; the design does not say which contract covers installing an application package (see [SYSTEM-OVERVIEW.md](SYSTEM-OVERVIEW.md) gaps) |

## Backlog items owned

| Item | Title | GitHub issue | eApps role |
| --- | --- | --- | --- |
| EI21 | Component boundary migrations | [eOffice#140](https://github.com/embeddedos-org/eOffice/issues/140) | Co-owner. Acceptance criterion for eApps: "eApps vendored copies are replaced with pinned refs; the catalog schema and apps.json gain digest, signature and compatibility fields". Gates G1, G3, G9; depends on EI02 |

Related open issues in this repository that the gaps tables cite: [#101](https://github.com/embeddedos-org/eApps/issues/101) (consolidate CI workflows, approval-gated PR CI), [#83](https://github.com/embeddedos-org/eApps/issues/83) (generator no longer reproduces `apps.json`).

## Repository-local ADRs

None. There is no `docs/adr/` or `decisions/` directory at 0cb927e. Existing design notes live in [`docs/`](../../docs): [`docs/architecture.md`](../architecture.md), [`docs/marketplace-architecture.md`](../marketplace-architecture.md), [`docs/ai-capability-permissions.md`](../ai-capability-permissions.md), [`docs/wasm-app-model-study.md`](../wasm-app-model-study.md) and [`docs/wasm-runtime-integration.md`](../wasm-runtime-integration.md). They are not ADRs and carry no ratification status.

## Organisation design

- Package: <https://github.com/embeddedos-org/.github/tree/master/docs/ecosystem>
- End-to-end flow: <https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/end-to-end-flow.md>
- Adoption issue: <https://github.com/embeddedos-org/eApps/issues/103>
- Backlog issues: EI21 <https://github.com/embeddedos-org/eOffice/issues/140>

## How to keep the set current

1. Update the "Last verified against" line in every file when a statement is re-checked against a new commit.
2. Any change that adds, moves or removes a path cited here updates the citing file in the same pull request.
3. When EI21 lands (pinned references, new catalog fields), update [DEPENDENCY-GRAPH.md](DEPENDENCY-GRAPH.md), [DATA-FLOW.md](DATA-FLOW.md) and the gaps tables.
4. When `decisions/RATIFY-ADR-203.md` is added, update the ADR table above.
5. Security findings never go into these files; they go to private advisories (EI15).

## Current state

At 0cb927e eApps holds the catalog ([`data/apps.json`](../../data/apps.json)), its schema and validator, a GitHub Pages storefront, a C11/LVGL suite whose launcher is a placeholder ([`apps/suite/suite.c`](../../apps/suite/suite.c)), per-platform folders that are mostly scaffolds, and copies of eDB, eBrowser and eOffice under [`desktop-apps/`](../../desktop-apps). It has no `decisions/` directory, and no contract index row names it.

## Target state (v10.2.1)

eApps is the optional application catalog and distribution point for compatible signed packages (`architecture.md` ownership table). It consumes eDB, eBrowser and eOffice by pinned reference, its catalog entries carry digest, signature and compatibility fields (EI21, ADR-203 decision 7), and it records its ADR-203 reference in `decisions/RATIFY-ADR-203.md`.

## Gap tracking

The gaps in this set that no existing backlog item covered are tracked in [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) (one checklist; P1 gaps have their own linked issues). Organisation-level gaps found in the same pass became backlog items EI27 to EI35 in the [ecosystem backlog](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/backlog/ecosystem-backlog.yaml).

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| ADR-203 not ratified in this repository | No `decisions/` directory at 0cb927e; ADR-203 ratification table row "eApps: `decisions/RATIFY-ADR-203.md` (ref)" | [eApps#103](https://github.com/embeddedos-org/eApps/issues/103) |
| No contract index row names eApps; the catalog entry and application package formats have no EC ID | `contract-index.csv` rows EC01 to EC19; [`schemas/app-metadata.schema.json`](../../schemas/app-metadata.schema.json) is local only | [eApps#106](https://github.com/embeddedos-org/eApps/issues/106) |
