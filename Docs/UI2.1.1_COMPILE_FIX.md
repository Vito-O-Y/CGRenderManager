# Dark Studio UI 2.1.1 - Compile Fix

Target: Unreal Engine 5.6.1

## Fixes
- Removed `.UseAllottedWidth(true)` from both `SNew(SWrapBox)` constructions in `CGOutputSettingsCustomization.cpp`.
- `SWrapBox::FArguments` in the targeted UE 5.6.1 API does not expose `UseAllottedWidth`; the invalid Slate argument caused the subsequent parser/operator diagnostics around the wrap-box slots.
- Kept the existing `SWrapBox::Slot()` layout, output settings object, persistence callbacks, and MRQ-facing data model unchanged.

## Validation
- Confirmed there are no remaining `UseAllottedWidth` references in the source.
- Confirmed ZIP structure and source file presence.
- A full Unreal Editor build cannot be run in this environment; compile in the target UE 5.6.1 installation before production use.
