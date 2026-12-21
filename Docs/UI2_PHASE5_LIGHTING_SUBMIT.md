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
