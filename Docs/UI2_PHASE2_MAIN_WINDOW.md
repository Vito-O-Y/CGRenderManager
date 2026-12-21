# CGRenderManager UI 2.0 — Phase 2: Main Window & Navigation

Target: Unreal Engine 5.6.1
Base: CGRenderManager V1.0.11 + UI 2.0 Design System

## Scope

This phase updates only the application shell and navigation presentation. The existing page implementations, page ordering, data stores, MRQ operations, shortcuts, and business delegates are intentionally retained.

## Main window layout

- Workspace canvas: `#111318`
- Sidebar: `#151515`
- Main work surface: `#191D24`
- Sidebar width: `236 px`
- Navigation item width: `200 px`
- Navigation item minimum height: `42 px`
- Main workspace inset: `10 px`
- Main content padding: `26 x 24 px`

## Sidebar hierarchy

1. Brand block: blue CG mark, product title, workspace caption.
2. Workspace label.
3. Five existing navigation entries, in their original order:
   - 镜头管理
   - 渲染参数
   - 灯光改名
   - 灯光拆解
   - 提交渲染
4. Footer: plugin version and Movie Render Queue caption.

The active navigation item uses a muted blue surface, a blue leading indicator, and primary text. Inactive entries use secondary text; hover and pressed states use low-opacity neutral surfaces.

## Style ownership

All new style keys are registered in the plugin-local `FCGUIStyle` style set. No `FAppStyle` or `FCoreStyle` global values are changed. `FAppStyle` is only queried for standard engine brushes/fonts where needed.

New style keys:

- `CG.Canvas`
- `CG.Sidebar`
- `CG.Nav.Background`
- `CG.Button.Nav`
- `CG.Font.Brand`

## Changed source files

- `Source/CGRenderManager/Private/CGUIStyle.cpp`
- `Source/CGRenderManager/Private/SCGMainWindow.cpp`

## Validation notes

Static source review was performed after the edits. This environment does not contain an Unreal Engine 5.6.1 installation, so UBT compilation and in-editor visual verification remain required. In particular, validate Slate layout at narrow and wide tab sizes, navigation selection updates, hover/pressed states, and CJK font fallback.

## UE 5.6.1 编译兼容性修正（根据用户错误截图）

- 修正 `CGUIStyle.cpp` 中 `FSlateRoundedBoxBrush` 的头文件引用路径：
  - 原：`Styling/SlateRoundedBoxBrush.h`
  - 新：`Brushes/SlateRoundedBoxBrush.h`
- `FSlateRoundedBoxBrush` 属于 SlateCore 的 Brushes 公共头文件；模块依赖已包含 `SlateCore`，无需修改引擎或环境变量。
- Visual Studio 的“compiler is not a preferred version”属于工具链版本警告，不是本次 C1083 的根因；`MSB3073` 是 UBT 因前序编译失败退出的结果。
- 本次仅按截图中的确定错误修正，未在本环境中执行 UE 5.6.1 实机编译。
