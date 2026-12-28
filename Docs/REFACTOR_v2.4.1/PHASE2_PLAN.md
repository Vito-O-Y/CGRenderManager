# CG Render Manager v2.4.1 — Phase 2 Architecture Refactor

## Objective

Reduce the responsibility concentration in the editor window and submit page by moving domain operations and render-pipeline orchestration into focused non-UI classes. Preserve v2.4.0 behavior and the already accepted S01–S20 state-restoration implementation.

## Mandatory boundaries

- No UI layout, labels, colors, sizing, or interaction changes.
- No JSON key/schema/path changes and no migration behavior changes.
- No change to MRQ job count, ordering, naming, output paths, or native MRQ execution semantics.
- No change to render settings, templates, or the effective config values applied to jobs.
- No change to retry semantics, running-job protection, status display, or callback timing.
- Core/domain/pipeline classes must not depend on Slate or `SCGMainWindow`.
- Configuration templates must be duplicated before per-job mutation; never mutate shared template assets/config objects.
- Keep the v2.4.0 state snapshot/restore logic unchanged unless a compile dependency requires a strictly mechanical adjustment.
- Work only from the v2.4.0 plugin package; never modify the v2.3.15 baseline.

## File-level mapping and order

### 2.1 Split `CGEditorHelpers.h` into domain utilities — implemented

| Old responsibility | New file | Responsibility |
|---|---|---|
| Integer frame parsing | `Private/CGFrameUtils.h` | Strict signed 32-bit frame parsing |
| Atomic JSON save | `Private/CGFileUtils.h` | Temp-write, backup, atomic replacement |
| Lighting folders, paths, naming rules, emissive channel discovery | `Private/CGLightingUtils.h` | Pure/domain-oriented lighting helpers |
| Queue template predicates | `Private/CGTemplateUtils.h` | AOV / ID / separate-data template classification |
| MRQ reflected config helpers | `Private/CGMRQConfigUtils.h` | Enum property assignment and AOV ID type naming |
| Shared log declaration | `Private/CGLog.h` | Module log category declaration |

`CGEditorHelpers.h` was removed after all in-plugin references were migrated. Utility call sites now include their narrow dependency rather than a kitchen-sink header.

### 2.2 Shot domain operations — implemented (initial extraction)

| Existing file | Change | New file |
|---|---|---|
| `Private/SCGShotsPage.cpp` | Delegate load/save/create/remove operations to manager; keep Slate construction and refresh here | `Private/Managers/CGShotManager.h/.cpp` |
| `Private/CGShotStore.cpp` | Remains JSON persistence implementation | unchanged |
| `Public/CGShotStore.h` | Remains persistence API | unchanged |
| `Private/SCGMainWindow.h` | Retains UI-owned shot collection during this compatibility step | unchanged |

The manager is Slate-free. Cross-domain deletion coordination (removing the matching lighting queue and maintaining selected-shot UI state) remains in the window/page layer intentionally.

### 2.3 Lighting scan extraction — implemented

| Existing responsibility | Destination | Required separation |
|---|---|---|
| World/level/folder scan | `Private/Scanning/CGLightingScanner.h/.cpp` | Scanner receives explicit World/Sequence/queue inputs and returns scan results; no Slate references |
| Sequencer binding resolution and actor collection | `CGLightingScanner` private helpers | Preserve camera/deactivated binding exclusions and current actor filtering |
| Scan result reconciliation | `CGLightingScanner` or narrow result utility | Preserve actor-state matching and existing queue/template distinctions |
| UI actions and refresh | `SCGLightingScanAndDetail.cpp` | Keep notifications, selection, save calls, and widget rebuilds in UI layer |

### 2.4 Lighting data manager extraction — implemented

| Existing responsibility | Destination | Required separation |
|---|---|---|
| Queue map load/save | `Private/Managers/CGLightingDataManager.h/.cpp` | Wrap `FCGLightingStore` and own domain-level queue-map operations |
| Add/remove/copy/reorder queues | `CGLightingDataManager` | Preserve naming, ordering, selected index behavior and serialization |
| Shot-to-queue lookup and reconciliation | `CGLightingDataManager` | Preserve current orphan cleanup and per-shot data behavior |
| Slate list rendering and input | `SCGLightingPage.cpp` | Remains in the UI layer |

### 2.5 Render submission pipeline extraction — next

| Existing `SCGSubmitPage.cpp` responsibility | New class | Contract |
|---|---|---|
| Determine selected shots/queues/layers and expand render combinations | `Private/Pipeline/CGJobBuilder.h/.cpp` | Deterministic job descriptors; preserve exact count/order/names |
| Clone template config and apply isolation/output/emissive/AOV settings | `Private/Pipeline/CGConfigAssembler.h/.cpp` | Operate on per-job config copies; no mutation of shared templates |
| Clear/populate native MRQ queue and start executor | `Private/Pipeline/CGRenderExecutor.h/.cpp` | Native MRQ remains the execution engine |
| Bind callbacks and track job status/retry scope | `Private/Pipeline/CGRenderJobTracker.h/.cpp` | Preserve status transitions, callback semantics and retry behavior |
| Slate submit list, buttons, row widgets, user feedback | `SCGSubmitPage.cpp` | UI-only orchestration and presentation |

## Acceptance gates

Every extraction step must pass before moving to the next:

1. Static checks: unique definitions, include dependency checks, no Slate dependency in domain/pipeline headers, no stale call sites.
2. UE 5.6 Editor target compile and UHT pass.
3. Functional regression: shot JSON round-trip and add/delete behavior; lighting scan results and queue data; job count/order/name/output/config equivalence; retry and in-progress protections.
4. S01–S20 state-restoration regression remains green.

No step is marked complete solely from static checks. UE compilation and runtime gates must be recorded separately.
