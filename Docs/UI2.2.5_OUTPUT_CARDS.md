# CGRenderManager UI 2.2.5 — 全局输出设置拆分为两张主卡片

## 背景

2.2.2 的设计文档（`Docs/UI2.2.2_SHOTS_RENDER_SETTINGS.md`、`Docs/UI_DESIGN_SYSTEM.md` 第 12 节）约定：
全局输出设置分为「输出目标」与「命名规则与目录结构」两张主卡片。2.2.4 源码里实际仍是一张
`CG.Card`（标题「全局输出设置」）内放 5 张 `CG.SubCard`，本次按文档补齐这一层级。

## 本次改动

只改 `Source/CGRenderManager/Private/OutputSettings/CGOutputSettingsCustomization.cpp`
的 `FCGOutputSettingsCustomization::MakeWidget()` 外层拼装：

- 新增本地 `MakeMainCard(Title, Rows)`：`SBorder(CG.Card)` + `Padding(14, 12)` + 分区标题
  （`CG.Font.Section` / `ColorTextPrimary()`）+ 若干行。
- **输出目标**（第一张主卡片）：输出目录 / 输出格式 / 输出尺寸，三行仍是 `CG.SubCard`。
- **命名规则与目录结构**（第二张主卡片）：文件名组合 / 文件夹层级，两行仍是 `CG.SubCard`。
- 两张主卡片纵向排布，间距 12（与页面内其他主卡片间距一致）。
- 移除原来的「全局输出设置」单卡标题（现在由两张主卡片的标题代替）。

## 不改变

- 所有输入控件、字体、宽度、颜色、行顺序与缩进（`MakeLabeledRow` / `MakeSubCard` 未动）。
- `UCGOutputSettingsObject` 字段、`NotifyChanged()` 回调、JSON 保存结构与保存时机。
- 渲染流程、MRQ Job 生成与提交、模型层面的任何逻辑。
- `CustomizeDetails` 兼容旧 DetailsView 路径不变。

## 修改文件

- `Source/CGRenderManager/Private/OutputSettings/CGOutputSettingsCustomization.cpp`
- 文档：本文件、`README_UI2_FINAL.md`、`Backup/VERSIONS.md`（记录 #93）
- 版本：`CGRenderManager.uplugin`（打包脚本自动升版 2.2.4 → 2.2.5 / Version 247）

## 验证

- UBT `Test_ProjectsEditor Win64 Development` 编译通过（4 action，UBA 4.40 s，总 5.26 s）。
- 未在编辑器中实机点验（需用户打开工程查看实际观感）。
