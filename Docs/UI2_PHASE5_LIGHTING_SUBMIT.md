# UI 2.0 Phase 5 — 灯光改名 / 灯光拆解 / 提交渲染

## 目标
在 UI 2.0 Dark Studio 设计系统下统一三个页面的视觉层级，同时保留现有业务逻辑、数据结构与 MRQ 工作流。

## 页面改造
- 灯光改名：顶部工作流说明与扫描/改名操作区；命名规则卡片；独立滚动的扫描结果卡片。
- 灯光拆解：镜头、小队列、拆解参数三栏工作区；统一卡片与内嵌面板；保留拖拽排序、启用状态、队列复制/删除、模板选择、扫描及 F12 行为。
- 提交渲染：顶部任务控制台；提交、重试、打开原生 MRQ 按钮分级；任务清单和每镜头 Job 状态采用卡片层级。

## 约束
- 不替换 Unreal 原生 Movie Render Queue。
- 不修改引擎代码或 Windows 环境变量。
- 不更改 JSON 保存结构、Job 生成与执行逻辑。
- 使用插件本地 FCGUIStyle，不修改全局 FAppStyle。

## 验证边界
源码结构与压缩包完整性检查不等于 UE 编译。需要在 UE 5.6.1 项目中进行 UBT 编译与交互验证。

## 2.1.11（记录 #73）— 灯光改名页层级重排

- 需求（用户 m12113）：灯光改名页按新层级——页头 SHorizontalBox 左 FillWidth 的「灯光改名」标题 + 副标题；下方 CG.Panel（Padding 16,14）占满剩余高度（顶部距页头 14）。
- 面板内三张 CG.Card：
  - 操作卡：仅一行 SHorizontalBox，左侧「扫描场景灯光」（CG.Button.Secondary）+「一键改名」（CG.Button.Primary，左边距 8）；删除「批量命名工作流」标题与提示文案。
  - 「命名规则」卡 Padding(14,12)：标题 → CG.Panel Padding(8) → LightRenameDetailsView（属性表）。
  - 「扫描结果」卡 Padding(14,12) 占满剩余高度：标题行（左「扫描结果」，右灰字「按大文件夹 / 小文件夹分组」）→ CG.Panel Padding(8) → SScrollBox → LightRenameListBox；灰字统计行「共  N 个文件夹  /  M 个 Actor」（纯文本）；大文件夹 SExpandableArea（ToolPanel.GroupBorder，MakeCJKFont(13, Bold)，默认展开），小文件夹 SExpandableArea（ToolPanel.GroupBorder，MakeCJKFont(11)，默认展开），Actor 灰字名称缩进 30px（布局自 2.1.1 起未变）。
- 未改：扫描、一键改名、结果分组与空态逻辑。

## 2.1.12（记录 #74）— 灯光改名：操作按钮移回页头右侧，删除操作卡

- 需求（用户 m12156）：页头 SHorizontalBox 左（FillWidth）为「灯光改名」标题 + 副标题，右侧为 [扫描场景灯光] Secondary + [一键改名] Primary；CG.Panel 内不再有操作卡，只保留「命名规则」与「扫描结果」两张 CG.Card。
- 实现（`SCGLightRenamePage.cpp::MakeLightRenamePage`）：页头 SHorizontalBox 追加右侧 AutoWidth 槽（VAlign_Top，左距 12、上距 2），内含嵌套 SHorizontalBox 的两个按钮（Primary 左边距 8）；删除独立操作卡 CG.Card（含上一版留下的空卡壳）；CG.Panel 内为「命名规则」CG.Card（AutoHeight，下间距 10）→「扫描结果」CG.Card（FillHeight）；其余不变。

## 2.1.13（记录 #75）— 灯光改名：按钮移到「扫描结果」卡标题行右侧

- 需求（用户 m12193）：页头 SHorizontalBox 只保留左侧（FillWidth）的「灯光改名」标题 + 副标题；「扫描结果」卡的标题行 = 左侧标题「扫描结果」+ 右侧 SHorizontalBox（[扫描场景灯光] Secondary、[一键改名] Primary）；删除原右侧灰字「按大文件夹 / 小文件夹分组」。
- 实现（`SCGLightRenamePage.cpp::MakeLightRenamePage`）：页头去掉右侧按钮槽；「扫描结果」卡标题行右侧 AutoWidth 槽（VAlign_Center）放嵌套 SHorizontalBox 的两个按钮（Primary 左边距 8）；删除 `RenameResultsHint` 文本。命名规则卡、结果区（统计行 / SExpandableArea / Actor 列表）与全部逻辑不变。

## 2.1.14（记录 #76）— 灯光改名：「命名组合」参考全局输出设置的 UI / 控件排布

- 需求（用户 m12226）：「灯光改名」页面中的「命名组合」，参考「渲染参数 → 全局输出设置」的 UI 和控件排布。
- 实现（`LightRename/CGLightRenameCustomization.cpp::FCGLightRenameCustomization::MakeWidget`，直接 Slate，不再经过 DetailsView）：
  - 「命名规则」CG.Card 内去掉原 `CG.Panel(8) → LightRenameDetailsView`，改为 `MakeWidget(LightRenameObject)`（返回一个 `SVerticalBox`，内含一张 `CG.SubCard` 子卡片）。
  - 子卡片 `CG.SubCard`（Padding 12,10）→ `SHorizontalBox`：左列固定宽 92 的标签「命名组合」（Body 字体、TextSecondary、顶部对齐、右距 14）；右列 FillWidth、顶部对齐 = 竖向列：[`SWrapBox`（`UseAllottedSize(true)`，每个勾选槽右距 18、下距 8）→ 默认 `SCheckBox` + 文字（Body、TextPrimary）：大文件夹 / 小文件夹 / 自定义 + 自定义输入框（`SBox` 宽 140、`CG.Input.Text` 样式、Font Body、仅勾选「自定义」时可编辑、`OnTextChanged` 实时写入 `CustomText` 供示例跟随、提交时 Trim）；自定义输入框与勾选同一行（间距 8）] → 下方「示例：…」`STextBlock`（Small、TextMuted、AutoWrap，`示例：` 与右列控件同一条竖线，`BuildExampleText()` 实时刷新）。
  - 复选框与文字样式、字体（Default Starship SCheckBox、Body 12 号）、`92px` 标签列、`18/8` WrapBox 槽间距、`140` 宽输入框均与 `CGOutputSettingsCustomization.cpp::MakeWidget` 的「文件名组合」行一致。
  - `SCGMainWindow::CreateDetailViews` 不再创建 `LightRenameDetailsView`，`SCGMainWindow.h` 删除该成员（`FCGLightRenameCustomization::CustomizeDetails` 保留为兼容路径，内容改为 `WholeRowContent()[MakeWidget(...)]`）；`FCGLightRenameCustomization.h` 新增 `static TSharedRef<SWidget> MakeWidget(UCGLightRenameObject*)`。
  - 语义不变：勾选顺序即拼接顺序（`SetSegmentToggle` 维护 `SegmentOrder`）、`_` 连接、末尾固定「原物件名称（ActorLabel）」、`一键改名` 仍调用 `BuildRenamedHead` / 旧前缀剥离逻辑（`CGLightRenameObject.h` 未改）。
- 编译：Succeeded（18.40 s）。DLL 1,893,888 B（2026-12-21 19:56:24），SHA256 `61E662423D6CD17AC20A7E2DE6D245786C2D3E56545B158BBA0C411DC282018B`。
- 打包（自动升版 2.1.13 → 2.1.14，Version 224）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，855,351 B（19:56:45），SHA256 `511577D84E6222A5AD366370DCA9FCB77F406958B436CC76F87D3D81C1E7E477`，75 项；zip 内 DLL 与本地一致；uplugin VersionName 2.1.14 / Version 224 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；源 uplugin Installed=false。
- 未在编辑器内实机点验；未改 U100；未推送 GitHub。

## 2.1.15（记录 #77）— 灯光拆解页头整理：「渲染拆解工作区」行移除，重新加载按钮移到页头右侧

- 需求（用户 m12383）：删除工作区行（左「渲染拆解工作区」灰色文字 + 右「重新加载」）；「重新加载」（`CG.Button.Secondary`）移动到页头右边。
- `SCGLightingPage.cpp::MakeLightingPage`：
  - 删除独立的「渲染拆解工作区」行（`LightingWorkspaceHint` 文本，`STextBlock` 灰色）以及原「重新加载」所在的整行槽；
  - 页头行改为 `SHorizontalBox`：左 `FillWidth(1.0f).VAlign(VAlign_Top)` → `MakePageHeader(LOCTEXT("LayersTitle","灯光拆解"), LOCTEXT("LightingShortcutHint","组织镜头与小队列，配置灯光层、角色层及 AOV；F12 提交渲染队列"))`；右 `AutoWidth().VAlign(VAlign_Top)` → 「重新加载」按钮（`CG.Button.Secondary`，`OnClicked` 逻辑不变）；
  - 三栏容器槽 `.FillHeight(1.0f)` 改为 `.FillHeight(1.0f).Padding(0.0f, 14.0f, 0.0f, 0.0f)`，与镜头管理页 / 灯光改名页的页头到内容间距一致。
- 编译：Succeeded（16.64 s，4 action）。DLL 1,893,376 B（20:09:58）SHA256 `A73FB3EC266751C69442D2E5D671BE11FA0CD304577A055F560FF25E26D5655C`。
- 打包（自动升版 2.1.14 → 2.1.15，Version 225）：856,712 B（20:10:07）SHA256 `4EF41FE50C2FD64ECB2576848482963C0D3F920785083F4EA0F86763F814AC4D`，75 项；uplugin VersionName 2.1.15 / Version 225 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。
- 未实机点验，未改 U100，未推送。

## 2.1.16（记录 #78）— 提交渲染页：删除操作卡，三个按钮移到「任务清单 / 执行状态」卡标题行右侧

- 需求（用户 m12445）：1) [提交队列] [重试失败] [打开 MRQ 队列] 三个横排按钮移到任务清单卡标题右边；2) [打开 MRQ 队列] 改为 `CG.Button.Primary`；3) 删除整个操作卡。
- `SCGSubmitPage.cpp::MakeSubmitPage`：
  - 删除「渲染任务控制台」操作卡（`CG.Card(14,10)`，含 `SubmitWorkspaceTitle` / `SubmitWorkspaceHint` 文字与三个按钮）；两个 LOCTEXT 一并移除。
  - 「任务清单 / 执行状态」卡标题行改为 `SHorizontalBox`：左侧 `FillWidth(1.0f).VAlign(VAlign_Center)` 标题（`CG.Font.Section`，TextPrimary）；右侧三个 `AutoWidth().VAlign(VAlign_Center).Padding(6,0,0,0)` 按钮：提交队列（`CG.Button.Primary`，渲染中禁用）、重试失败（`CG.Button.Secondary`，渲染中禁用）、打开 MRQ 队列（`CG.Button.Primary`，原 `CG.Button.Quiet`）。工具提示与点击逻辑不变。
  - 内容槽：`.FillHeight(1.0f).Padding(0.0f, 14.0f, 0.0f, 0.0f)`，页头→任务清单卡之间不再有其他内容。
- 编译 Succeeded（9.37 s，4 action）。DLL 1,890,816 B（20:21:26）SHA256 `9E8915ECEB4E024C8D6A88C79E7C1E532B83315C1DACF1CDBE5E47EDECE5CE30`。
- 打包（自动升版 2.1.15 → 2.1.16，Version 226）：856,412 B（20:21:35）SHA256 `33A05DD6413417AB272D37CE8807E660549C5484DB01E6AA1EF334E4E3392FD9`，75 项；uplugin VersionName 2.1.16 / Version 226 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。
- 未实机点验，未改 U100，未推送。
