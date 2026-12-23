# UI2 阶段 7 — 渲染参数页精简与表单化（2.1.3）

需求来源：用户 m11485。只改界面（`SCGSettingsPage.cpp` / `CGOutputSettingsCustomization.cpp` + `CGRenderManager.Build.cs` 依赖），
不改 `UCGOutputSettingsObject` / `UCGConfigTemplatesObject` 字段、JSON 存档结构与 MRQ Job 生成逻辑。

## 删除

- 页眉下的两张摘要卡（「配置模板」`Lumen / Path Tracing / AOV / ID`、「输出规则」`输出格式 / 文件命名 / 文件夹层级`）。
- `WORKSPACE / 配置模板与输出设置` 提示行（`SettingsWorkspaceHint`）；同行的「重新加载设置」按钮移到页眉行最右侧（逻辑不变）。
- 渲染配置模板区的说明文字（含 `MoviePipelinePrimaryConfig` 的那句 `TemplateSectionDesc`）。
- 输出设置各段的 `01 / 02 / 03 / 04` 编号与分隔线。

## 文案

- 模板卡标题：`LUMEN` → `Lumen`；`PATH TRACING` → `路径追踪`。`AOV` / `ID` 不变。

## 新排版（全局输出设置）

`FCGOutputSettingsCustomization::MakeWidget` 改为「左标签 + 右控件」两列表单（标签列宽 92，行距 10）：

| 左列标签 | 右列控件 |
|---|---|
| 输出目录 | `SEditableTextBox`（`CG.Input.Text`，填满剩余宽度）+「浏览」按钮（`CG.Button.Secondary`） |
| 输出格式 | EXR / PNG 两个勾选按钮横向排布（二选一，逻辑同前） |
| 输出尺寸 | 「半尺寸」勾选按钮 |
| 文件名组合 | 勾选按钮横向排布（`SWrapBox` 自动换行）：镜头号 / 小队列名称 / 大文件夹 / 小文件夹 / 自定义1 + 输入框 / 自定义2 + 输入框 / 分隔符 + 输入框；下方为「示例：…」实时预览（`示例：` 与右列控件左对齐） |
| 文件名层级 | 勾选按钮横向排布（`SWrapBox`）：镜头号 / 小队列名称 / 大文件夹 / 小文件夹；下方为「示例：…」实时预览 |

- 「浏览」按钮：新增 `DesktopPlatform` 私有依赖；点击调用
  `IDesktopPlatform::OpenDirectoryDialog(FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr), "选择输出目录", StartDir, ChosenDir)`，
  起始目录取当前有效输出根目录（不存在则项目目录），选中的绝对路径把 `\` 换成 `/` 写回 `OutputRoot` 并 `NotifyChanged()`（自动保存）。
  留空仍按 `ResolveOutputRoot` 的默认规则（项目目录 / Render）。
- 原有 `MakeOutputPathRow` 等面向 `IDetailsView` 的旧行构造代码未删除（仍被 `CustomizeDetails` 引用），本次只替换 `MakeWidget` 路径。
- 旧的 `MakeLabel` / `MakeSubTitle` / `MakeDivider` 已不再使用（`MakeGroupBorder` 仍被旧行引用而保留）。

## 验证边界

- 本机 UE 5.6 UBT 编译通过（`Test_ProjectsEditor Win64 Development`）。
- 未在编辑器内实机点验（本环境不启动编辑器）；目录选择框走引擎标准 `IDesktopPlatform::OpenDirectoryDialog`。
- 改动文件：`SCGSettingsPage.cpp`、`OutputSettings/CGOutputSettingsCustomization.cpp`、`CGRenderManager.Build.cs`、`README.md`、本文件。

## 2.1.4 修正（记录 #64）— 勾选按钮没有横向排布

- 现象（用户 m11610）：文件名组合 / 文件名层级的勾选按钮一行一个，没有横向排布。
- 原因：UE 5.6 的 `SWrapBox` 默认 `PreferredSize = 100.f`；未开启 `UseAllottedSize` 时它按这 100px 换行，而几乎每个勾选按钮都比 100px 宽 → 全部自动换行。（上游 2.1.1 写过 `.UseAllottedWidth(true)`，该参数在 Slate 里不存在，编译修复时删掉后留下默认 100px。）
- 修复：`MakeWidget` 里两处 `SNew(SWrapBox)` 都加上 `.UseAllottedSize(true)`（5.6 的正确参数名，`SWrapBox::Tick` 会把 `PreferredSize` 同步为实际 allotted 宽度）——先按可用宽度横向排，放不下再换行。其余不动。

## 2.1.5（记录 #65）— 输出设置五行包进一张 CG.Card 卡片

- 需求（用户 m11690）：「输出目录 / 输出格式 / 输出尺寸 / 文件名组合 / 文件名层级」包在一张 `CG.Card` 卡片（`SBorder`）里。
- 实现（`SCGSettingsPage.cpp::MakeOutputSection`）：在「全局输出设置」标题与说明下方，把 `FCGOutputSettingsCustomization::MakeWidget(OutputSettingsObject)` 包进 `SNew(SBorder).BorderImage(FCGUIStyle::Get().GetBrush("CG.Card")).Padding(FMargin(14.0f, 12.0f))`。五行仍由 `MakeWidget` 的 `SVerticalBox` 竖排，行间距与控件不变；外层面板仍是 `CG.Panel`，结构与「渲染配置模板」区（Panel 内多张 CG.Card）一致。

## 2.1.6（记录 #66）— 五行各加一层深色子卡片分隔

- 需求（用户 m11717）：输出目录 / 输出格式 / 输出尺寸 / 文件名组合 / 文件名层级，再各加一层深色卡片分割开。
- 实现（`OutputSettings/CGOutputSettingsCustomization.cpp::MakeWidget` 末尾）：新增局部 `MakeSubCard` lambda —— `SNew(SBorder).BorderImage(FCGUIStyle::Get().GetBrush("CG.SubCard")).Padding(FMargin(12.0f, 10.0f))`；五行的 `MakeLabeledRow(...)` 各包在一张 `CG.SubCard` 里（`CG.SubCard`：填充 `#1C212B`、圆角 6、描边 1px `#303846`，比外层 `CG.Card` 的 `#222833` 更暗），行与行之间仍保留 `RowGap = 10px` 间距。层级：`CG.Panel`（全局输出设置标题/说明）→ `CG.Card`（整组五行）→ 5 × `CG.SubCard`（每行一张）。

## 2.1.7（记录 #67）— 删除「全局输出设置」说明

- 需求（用户 m11744）：删除「全局输出设置」标题下的说明文字。
- 实现（`SCGSettingsPage.cpp::MakeOutputSection`）：移除 `OutputSectionDesc`（「统一控制渲染文件的保存位置、格式、命名规则与目录结构。」）的 `STextBlock` 槽；标题槽底部间距由 5 改为 10，与模板区标题保持一致。标题与下方 CG.Card 卡片结构不变。

## 2.1.28（记录 #90）— 删除渲染配置模板卡片的说明文字

- 需求（用户 m13496）：删除渲染配置模板四张卡（Lumen / 路径追踪 / AOV / ID）标题下的说明文字（「实时全局光照配置」等四句同步删除）。
- 实现（`SCGSettingsPage.cpp::MakeDarkStudioTemplateCard`）：去掉 `Description` 参数及说明文字的 `STextBlock` 槽；标题槽底部 Padding 改为 9；四个调用点移除对应的 `LOCTEXT`。只保留标题与 `SObjectPropertyEntryBox` 资产选择框。
- 编译 4 action / 7.63 s 成功；打包 2.1.28（Version 238）。

## 2.2.9（记录 #99）— 渲染参数页副标题

- 需求（用户 m14312）：渲染参数页标题下添加副标题「从项目的 MoviePipelinePrimaryConfig 资产采集参数」。
- `SCGSettingsPage.cpp::MakeRenderSettingsPage`：`MakePageHeader(渲染参数, LOCTEXT("SettingsSubtitle", "从项目的 MoviePipelinePrimaryConfig 资产采集参数"))`；使用共用页头样式（Small / TextMuted，主标题下自动换行）。
