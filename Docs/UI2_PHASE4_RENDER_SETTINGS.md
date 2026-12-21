# UI 2.1 — Render Settings Page Integration

Target: Unreal Engine 5.6.1. Baseline: `CGRenderManager_UI2.0_Final_UE5.6.1.zip`.

## Implementation

- Replaced the template `IDetailsView` presentation with four Dark Studio template cards (Lumen / Path Tracing / AOV / ID).
- Each card embeds Unreal Editor's native `SObjectPropertyEntryBox`, restricted to `UMoviePipelinePrimaryConfig`; browse, use-selected, clear, and soft-object-path behavior remain native.
- Template changes write to the existing `UCGConfigTemplatesObject` soft-object properties, then synchronize to the existing render settings store.
- Replaced the output `IDetailsView` presentation with a direct Slate widget built by `FCGOutputSettingsCustomization::MakeWidget`.
- Output path, EXR/PNG, half-size, filename toggles/order, custom name fields, folder hierarchy, and live previews bind to the existing `UCGOutputSettingsObject`.
- Both data objects retain their existing fields and save path. MRQ job creation/application code is unchanged.
- Scene emissive and light rename DetailsViews are untouched. Plugin-local `FCGUIStyle` remains the sole styling source for the new page surfaces and text.

## Files changed

- `CGRenderManager.uplugin`
- `Source/CGRenderManager/Private/SCGSettingsPage.cpp`
- `Source/CGRenderManager/Private/SCGMainWindow.cpp`
- `Source/CGRenderManager/Private/SCGMainWindow.h`
- `Source/CGRenderManager/Private/SCGUIIncludes.h`
- `Source/CGRenderManager/Private/OutputSettings/CGOutputSettingsCustomization.h/.cpp`
- `Source/CGRenderManager/Public/CGConfigTemplatesObject.h`
- `Source/CGRenderManager/Public/CGOutputSettingsObject.h`

## Validation boundary

Source-level checks and ZIP integrity checks only. This package was not compiled or launched in Unreal Engine 5.6.1 in the current environment. Please build the Editor target and perform the render-settings regression checklist in `UI2_FINAL_RELEASE.md`.
