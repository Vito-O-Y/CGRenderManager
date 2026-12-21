# UI 2.0 Phase 3 — Shot Management Page

Target: Unreal Engine 5.6.1 (plugin baseline supports UE 5.5+ where APIs are available).

## Scope

This phase redesigns only the **镜头管理** page visual presentation. It continues to use the plugin-local `FCGUIStyle` design system introduced in UI 2.0 Phase 1 and the main window/sidebar from Phase 2.

## Visual changes

- Added a compact shot-count summary panel and clearer top action hierarchy.
- Promoted “新增镜头” to the primary action; “重新加载” uses the secondary action style.
- Added a concise workflow hint and a dedicated “镜头列表” content panel.
- Rebuilt each shot as a card with a highlighted shot identifier, frame-mode selector group, and quiet destructive action.
- Applied the local CG input style and typography to shot number, start/end frame, and keyframe fields.
- Added a centered empty state when no shots exist.
- Kept the page within the existing dark studio palette; no global `FAppStyle` or `FCoreStyle` mutation was introduced.

## Functional behavior retained

- New shot numbering remains `Shot001`, `Shot002`, etc., skipping existing identifiers.
- Shot number duplicate validation remains in place.
- Renaming a shot continues to migrate its lighting decomposition queue data.
- Frame mode options remain Default / Custom Range / Keyframe.
- Start/end frame parsing, persistence, and the existing input recovery behavior are unchanged.
- Keyframe input remains a single integer and is persisted through the existing shot store.
- Deleting a shot continues to remove its associated lighting queue data and refresh the linked lighting lists.
- The same `ShotListBox` and existing rebuild flow remain connected to the business logic.

## Files changed

- `Source/CGRenderManager/Private/SCGShotsPage.cpp`
- `Docs/UI2_PHASE3_SHOT_MANAGEMENT.md`

No data schema, JSON format, MRQ job generation, lighting decomposition logic, plugin descriptor, build rules, or engine files were changed.

## Validation boundary

The package was checked for ZIP integrity and source-level structural consistency. It has **not** been compiled or run inside Unreal Engine 5.6.1 in this environment. Please validate it in the target UE installation before production use.
