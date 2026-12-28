# v2.4.1 Phase 2 Progress

## Accepted baseline

- v2.4.0 S01–S20: user confirmed all items passed actual UE validation.
- The v2.4.0 plugin package is the source baseline for this work.
- v2.3.15 baseline remains untouched.

## Implemented in this working copy

### Step 2.1 — helper decomposition

- Added `CGFrameUtils.h`, `CGFileUtils.h`, `CGLightingUtils.h`, `CGTemplateUtils.h`, `CGMRQConfigUtils.h`, and `CGLog.h`.
- Migrated call sites to narrow headers.
- Removed `CGEditorHelpers.h` after confirming no remaining source references.
- Preserved helper function names and bodies; no intended behavior changes.

### Step 2.2 — shot manager initial extraction

- Added Slate-free `Managers/CGShotManager.h/.cpp`.
- Moved shot load/save delegation, unique Shot### creation, and removal operations behind the manager.
- Kept UI refresh, delete confirmation, selected-shot continuity, and cross-domain LightingQueues cleanup in `SCGMainWindow`/`SCGShotsPage`.
- Existing `FCGShotStore` JSON format and implementation remain unchanged.

### Step 2.3 — lighting scanner extraction

- Added Slate-free `Scanning/CGLightingScanner.h/.cpp`.
- Moved level/sublevel and `_Light` folder scanning, Sequencer binding traversal, character classification, and actor-state reconciliation out of `SCGMainWindow`.
- Scanner receives the World explicitly; editor-world fallback remains in the UI call site.
- UI retains scan button handling, selected-queue lookup, scan receipt, persistence, and widget refresh.
- Preserved camera/deactivated-binding exclusions and the existing UE 5.5/5.6 API version guards.

### Step 2.4 — lighting data manager extraction

- Added Slate-free `Managers/CGLightingDataManager.h/.cpp`.
- Moved load/save orchestration, fixed-folder normalization, per-shot queue cleanup, and queue add/remove/copy/reorder operations behind the manager.
- Kept `FCGLightingStore` as the JSON serialization layer; JSON path/schema remain unchanged.
- Kept selected indices, delayed Slate refresh during drag/drop, and page interaction in the UI layer.

## Static checks performed

- 22 utility functions each have exactly one definition in a domain utility header.
- 60 `.h/.cpp` files passed delimiter sanity checks after scanner and data-manager extraction.
- No source references to removed `CGEditorHelpers.h` remain.
- Utility call sites include their required narrow headers.
- Scanner and manager headers/sources have no Slate or `SCGMainWindow` type dependencies.
- Scanner and data-manager declarations/definitions are paired.
- `.uplugin` descriptor parses; Version=247, VersionName=2.4.1.

## Not yet complete

- Render submission pipeline extraction (`CGJobBuilder`, `CGConfigAssembler`, `CGRenderExecutor`, `CGRenderJobTracker`).
- UE 5.6 compile/UHT and functional regression of this v2.4.1 refactor.

The current environment does not contain UnrealBuildTool or Unreal Editor. Do not describe this working copy as UE-compiled or runtime-validated.
