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

## 2.1.8（记录 #68）— 镜头管理页排布层级

- 需求（用户 m11767）：「镜头管理页面的 UI 排布层级」——与渲染参数页统一的 `CG.Panel → CG.Card → CG.SubCard` 三级层次。
- 页头：`MakeShotsPage` 改为 `SHorizontalBox`：左侧 `MakePageHeader("镜头管理", 说明)`，右侧并排「重新加载」（CG.Button.Secondary）与「+ 新增镜头」（CG.Button.Primary）（与渲染参数页「重新加载设置」在页头右侧一致）。
- 删除独立的「镜头总数」摘要卡片与「工作流 / 新建镜头 → …」提示行；镜头总数改为「镜头列表」标题行后的蓝色计数胶囊（`CG.Badge.Info` + `CG.Font.Small` + `ColorInfo()`，文本「共 N 个镜头」随 `Shots.Num()` 实时刷新）；同时移除原来的「编号 / 帧设置模式 / 参数」占位列提示。
- 外层仍为 `CG.Panel`（Padding 16,14）：标题行（镜头列表 + 计数胶囊）→ `SScrollBox` → `ShotListBox`。
- `MakeShotRow`：外层 `CG.Card`（Padding 14,12）内，头部行（镜头编号徽标 / 帧设置模式三个按钮 / 删除）保持原样；下方参数字段（镜头编号 / 起始帧 / 结束帧 / 关键帧，`MakeShotFieldsRow`）整体包进一张深色 `CG.SubCard`（`#1C212B`、圆角 6、1px 描边 `#303846`，Padding 12,10），头部与子卡间距 10。
- 空状态卡片、`ShotListBox` 节点名、全部交互与数据逻辑（编号校验/改号迁移、帧校验、关键帧、删除级联等）未改。

## 2.1.9（记录 #69）— 计数胶囊文字改为白色

- 需求（用户 m11821）：「共 N 个镜头」的胶囊底色与文字色太接近，文字改为白色，其他页面同步。
- 实现：`SCGShotsPage.cpp::MakeShotsPage` 的「共 N 个镜头」计数胶囊文字色 `FCGUIStyle::ColorInfo()`（#559CE1）→ `FLinearColor::White`（底色仍为 `CG.Badge.Info`，深蓝 #1A3352）。

## 2.1.10（记录 #72）— 镜头管理页按钮移到列表标题行

- 需求（用户 m12057）：按调整后的镜头管理页层级——副标题改为「统一管理镜头编号与帧范围，设置将保存在当前项目Config中。」；页头仅保留 `MakePageHeader`；「重新加载」「+  新增镜头」从页头移到 `CG.Panel` 的「镜头列表」标题行右侧（蓝色计数胶囊之后）。
- 实现：`SCGShotsPage.cpp::MakeShotsPage`：页头 `SHorizontalBox` 仅剩左侧 `FillWidth` 的 `MakePageHeader`（副标题更新）；面板标题行依次为「镜头列表」→ 蓝色计数胶囊（`CG.Badge.Info`，「共 N 个镜头」白色 `CG.Font.Small`，Padding 8,1）→ `FillWidth(1.0f).HAlign(HAlign_Right)` 的「重新加载」`CG.Button.Secondary` → `AutoWidth` 左边距 8 的「+  新增镜头」`CG.Button.Primary`（白字）。按钮的加载 / 新增行为、文字与样式不变。
- 未改：镜头卡片（`CG.Card` → `CG.SubCard`）、空态、数据与校验逻辑。
