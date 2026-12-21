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


## 2.1.10（记录 #70）— 三页面卡片层级对齐（CG.Panel → CG.Card → CG.SubCard）

- 需求（用户 m11852）：灯光改名 / 灯光拆解 / 提交渲染页面也参照渲染参数页的三级结构。
- 灯光改名（`SCGLightRenamePage.cpp`）：
  - `MakeLightRenamePage`：页头改为 `SHorizontalBox`（左 `MakePageHeader("灯光改名", …)`，右「扫描场景灯光」Secondary 与「一键改名」Primary 按钮）；删除「批量命名工作流」CG.Card 计数行。
  - 命名规则：`CG.Panel`(16,14) 标题 + `CG.Card`(14,12) → `CG.SubCard`(12,10) 包 `LightRenameDetailsView`。
  - 扫描结果：`CG.Panel` 标题行（标题 + 蓝色计数胶囊「共 N 个文件夹 / M 个 Actor」+ 右对齐 muted 提示「按大文件夹 / 小文件夹分组」）→ `SScrollBox` → `LightRenameListBox`。
  - `RebuildLightRenameList`：大文件夹 = `CG.Card` 的 `SExpandableArea`（CG.Font.Section，HeaderPadding 10,6，Padding 10,4,10,10）；小文件夹 = `CG.SubCard` 的 `SExpandableArea`（CG.Font.Body，HeaderPadding 8,4，Padding 8,2,8,6）；Actor 名缩进 24、ColorTextSecondary。分组数据、当前 ActorLabel 显示与空态文案不变。
- 灯光拆解（`SCGLightingPage.cpp`）：
  - `MakeLightingPage`：页头改为 `SHorizontalBox`（左 `MakePageHeader`，右「重新加载」Secondary），删除「渲染拆解工作区」提示行。
  - 三列各包 `CG.Panel`(12,12)：列标题行 + `CG.Card`(6) 列表容器 —— 镜头列表（SBox 宽 148 → SScrollBox → `LightingShotList`）、小队列（标题 + 「+ 添加小队列」Primary；`LightingQueueList`）、拆解参数（标题 + 「扫描关卡/定序器」Secondary；两张 `CG.Card`(8) 分别包 `SceneEmissiveDetailsView` 与 `SScrollBox → LightingDetailRoot`）。
  - `RebuildLightingShotList`：每镜头行 = `CG.SubCard`(6,4) 包 `SCheckBox`（CG.CheckBox）+ 名字按钮（选中 `CG.Button.Primary` / 未选中 `CG.Button.Secondary`，ContentPadding 8,3，白色 CG.Font.Body）。
  - `SCGQueueDropArea`：改用 `.BorderImage(this, &SCGQueueDropArea::GetRowImage)`、Padding 8,4；`GetRowImage()`：拖入 → `CG.Badge.Info`，选中 → `CG.Card.Hover`，未选中 → `CG.SubCard`（旧 `GetRowColor()` 的 BorderBackgroundColor 会与 Brush Tint 相乘导致未选中行底色透明，已移除）。
- 提交渲染（`SCGSubmitPage.cpp`）：
  - `MakeSubmitPage`：页头改为 `SHorizontalBox`（左 `MakePageHeader`，右「提交队列」Primary、「重试失败」Secondary、「打开 MRQ 队列」Quiet）；删除「渲染任务控制台」CG.Card 与提示文字；FillHeight `CG.Panel`(16,14) → 标题「任务清单 / 执行状态」→ ScrollBox → `SubmitList`。
  - `RebuildSubmitList`：每镜头 = `CG.Card`(14,12)，头部行（镜头号 0.3 / 「N 个小队列」0.25 / 目录链接 0.45）；每个 Job = `CG.SubCard`(12,8)（LayerName 0.3 + 状态文本 0.25，`SubmitStatusTexts` 映射保持）。提交 / 重试 / 打开 MRQ / F12 与状态刷新逻辑未改。
- 其余：详情分区本来就是 `CG.SubCard`（`MakeLightingExpandable`）；JSON 存档、扫描、隔离逻辑未改；未动 U100，未推送 GitHub。
- 验证：UBT `Test_ProjectsEditor Win64 Development` 编译 Succeeded（6 actions，UBA 12.81 s，总 15.36 s）；未在编辑器内实机点验。
