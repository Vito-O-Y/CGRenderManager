# UI 2.1.1 Phase 6 — 灯光拆解详情区与小队列行（Dark Studio 收尾）

## 目标
在 2.1.1 的 Dark Studio 设计系统（插件本地 `FCGUIStyle` / `CGUIWidgets`）上，把此前仍是旧版 Slate 默认样式的灯光拆解详情区与中列小队列行统一进来。只改界面样式，不改数据、存档结构、扫描规则、Job 生成与 MRQ 执行逻辑。

## 改动
- `CGUIStyle.cpp`：新增 `SubCard` 色与 `CG.SubCard` 圆角卡片画刷；新增 `CG.Button.State.Visible / ShadowOnly / Hidden / Holdout` 四态实色按钮样式（普通 / 悬停 / 按下 / 描边）；新增 `CG.CheckBox`（由 Starship `Checkbox` 派生，换深色圆角底框并保留勾选图标）。
- `SCGMainWindow.h` / `SCGLightingScanAndDetail.cpp`：
  - 新增 `MakeLightingExpandable(HeaderContent, Body, StateKey)`：`SExpandableArea` + `CG.SubCard` 深色圆角卡片 + 自绘标题行，展开状态仍存 `CGUIState`（沿用原分区 key）。
  - 角色可见性（含 AOV / ID）：分区标题 + 「显示 N / 共 M」蓝色计数徽标；搜索框改为 `CG.Input.Text`（`FillWidth`）+ 小号描边「清除」按钮；四个批量按钮与每行四个状态按钮改用 `CG.Button.State.*`（选中时实色）/ `CG.Button.Secondary`（未选中）样式，文字统一 `CG.Font.Small`；行文字 `CG.Font.Body`。按钮样式在每次状态变更后的 `RebuildLightingActorRows` 里按最新状态重建，所以能随点击切换高亮。
  - 灯光层开关 / 文件夹开关（AOV、ID）：分区标题 + 「已开 N / M」计数徽标；说明文字改为 `CG.Font.Small` + `ColorTextMuted`；勾选行用 `CG.CheckBox` + `CG.Font.Body`；Color 层的「选择灯光子文件夹」子区也用 `CG.SubCard`。
  - 名字归类（灯光层）：分区标题 + 「N 条」徽标 + 「添加规则」按钮（紧跟在标题后，内边距与四态按钮一致）；规则行输入框用 `CG.Input.Text`、下拉框文字改为 `CG.Font.Body`、「归入」提示与「删除」（`ColorDanger` 文字）按钮换成新样式。
  - 关卡开关（AOV、ID）：分区标题 + 「已开 N / M」计数徽标。
  - 「请选择镜头/小队列」空态文案字体与颜色统一。
- `SCGLightingPage.cpp`：小队列行拖动把手文字用弱化色；序号按钮、复制、删除按钮改 `CG.Button.Secondary` 小号样式；启用勾选改 `CG.CheckBox`；队列名输入框改 `CG.Input.Text` + `CG.Font.Body`；空态文案改成「点击左侧“+ 添加小队列”创建」并统一字体色。

## 修复（2.1.2 / 记录 #62）
- 现象：灯光拆解页勾选框未勾选时不可见。
- 修复：`CG.CheckBox` 的 Background / Hovered / Pressed 三张圆角底框 Brush 显式传 ImageSize 18×18（`SCheckBox` 用 `SImage` 绘制底框，期望尺寸取自 `Brush.ImageSize`，缺省 0 会让未勾选状态布局成 0×0），圆角 3.0f。

## 未改动
- 布局顺序（三栏：镜头 / 小队列 / 详情；详情内角色 → 文件夹|关卡 → 名字归类）与 1.0.11 一致（方案 A 的单列重排已随 #59 一起回退）。
- JSON 存档结构、扫描与隔离逻辑、四态/坚持语义、拖拽排序、F12、模板下拉与预设按钮的菜单内容。
- 未修改 `D:\bug\U100`；未推送 GitHub。

## 验证边界
- 已通过 UE 5.6 UBT 编译（`Test_ProjectsEditor Win64 Development`，12 action，15.71 s）并打包 2.1.1 预编译包。
- 未在编辑器里实际打开面板逐项点验；若某处间距 / 对比度不理想，下轮按截图微调。

## 2.1.9（记录 #69）— 计数胶囊文字改为白色（同步）

- 需求（用户 m11821）：计数胶囊底色与文字色太接近，文字改白，其他页面同步。
- 实现：`SCGLightingScanAndDetail.cpp` 匿名命名空间的 `MakeLightingCountBadge`（所有灯光拆解页计数胶囊的唯一工厂：「显示 N / 共 M」「已开 N / M」「N 条」「已开 N / M」子关卡）文字色 `FCGUIStyle::ColorInfo()` → `FLinearColor::White`；底色仍为 `CG.Badge.Info`。


## 2.1.17（记录 #79）— 详情区四块重排为三段整宽（Dark Studio 设计稿落地）

- 用户确认后的设计稿：`D:\Plugin_Develop\Worck\ui_mockups\lighting_final.png`。详情区取消「角色可见性整宽 → 文件夹 0.65 | 关卡 0.35 并排 → 名字归类独立折叠块」，改为纵向三段：**关卡开关 → 文件夹开关（灯光层，含名字归类子区）→ 角色可见性**。
- `CGUIStyle.cpp`：新增 `CG.HelpBadge`（圆形「?」描边徽标）、`CG.ActorRow`（角色行圆角卡）；新增 `CG.Combo`（引擎 ComboBox 派生，按钮外壳换成 CG 输入框外观）。
- `SCGLightingScanAndDetail.cpp`：
  - 关卡开关：`SWrapBox`（`UseAllottedSize(true)`、列间 26px、行间 1px）自动换行多列。
  - 文件夹开关：说明文字（普通模板 4 行 / AOV、ID 各 1 行）收进标题旁「?」的悬停提示；勾选行保持原竖排与 Color 子文件夹折叠区；卡内末尾嵌套 `MakeLightingNameRuleArea` 子卡（`CG.SubCard` 外框、独立折叠 `Lighting.NameRules`、默认展开、外层折叠时隐藏）。
  - 名字归类：标题行 = 标题 + 「N 条」徽标 + 「?」提示（原两行说明进悬停）+ 右侧「+ 添加规则」；每条规则两行：「名字包含」标签（92px）+ 输入框；「归入」标签 + `CG.Combo` 下拉（220px）+ 右侧红字 Quiet「删除」。规则间距 10px。
  - 角色可见性：`MakeLightingExpandable(..., false)` 默认折叠（`CGUIState` 已存状态优先）；搜索行 = 92px「搜索」标签 + 输入框 + Quiet「清除」；批量行前加 92px「批量」标签；新增列头（角色 / 可见 / 仅阴影 / 完全隐藏 / 坚持）与每角色 `CG.ActorRow` 行卡；四态按钮固定列宽 58/68/78/54px，选中=状态实色，未选中=`CG.Button.Quiet` 灰字、ContentPadding(2,3)。
  - `MakeLightingExpandable` 增加 `bDefaultExpanded`；`MakeLightingFolderArea` 增加 `FCGSmallQueue&` 参数并负责挂名字归类；`RebuildLightingDetail` 按新顺序组装。移除不再使用的 `MakeLightingSmallButton`。
- 不改：`LightingData.json` 字段、扫描 / 提交 / 隔离逻辑、Job 生成、MRQ 执行。
- 编译成功；打包 2.1.17（Version 227），zip 868,277 B SHA256 `B96398F398D64770C865B30EDC20F825219F792DCC4D2B7D63A012AFF6318E76`。未实机点验。


## 2.1.18（记录 #80）— 名字归类子卡收小并加大缩进，规则改一行

- 用户反馈（m12830）：2.1.17 的名字归类（灯光层）子卡「太大了，缩进不够，和上层文件夹开关卡平行了」，且「每条规则改为一行」。
- 嵌套子卡样式：`MakeLightingFolderArea` 里名字归类的槽位 `Padding(0, 8, 0, 0)` → `Padding(26, 8, 0, 0)`（比 Color 层「选择灯光子文件夹」的 20px 缩进还多 6px）；新增 `MakeLightingNestedExpandable` 紧凑折叠区（`HeaderPadding(5,2)`、`Padding(6,0,6,4)`、标题字体 `CG.Font.Body` 12 号、`CG.SubCard.Inset` 更深底色 `CGUIColors::Panel`、圆角 5）；新增画刷 `CG.SubCard.Inset`。
- 子卡标题行：`名字归类（灯光层）` 改 Body 字号（一级分区仍是 Section 14 粗体）＋「N 条」徽标 + 「?」提示 + 右侧「+ 添加规则」（按钮 ContentPadding (10,4) → (8,2)）。
- 规则行：由两行（名字包含 / 归入）合并为**一行** —— `名字包含`（Small 灰字标签）+ 自适应宽输入框 + `归入`（Small 灰字标签）+ `CG.Combo` 下拉（宽 220 → 160）+ 右侧红字 Quiet「删除」；规则槽 `Padding(2, 首条 4 / 其余 6, 2, 0)`。
- 数据字段、扫描 / 提交逻辑不变。


## 2.1.19（记录 #81）— 名字归类子卡标题 / 按钮 / 规则行宽度微调

- 用户反馈（m12921）：①「名字归类（灯光层）」子卡标题字号改为 10 常规；②「+ 添加规则」按钮缩小；③ 每条规则行长度缩减一半。
- 改动（`SCGLightingScanAndDetail.cpp`）：
  - 子卡标题字体 `CG.Font.Body`（12）→ `CG.Font.Small`（10 Regular）。
  - 「+ 添加规则」按钮 ContentPadding (8,2) → (5,0)，文字字体改 `MakeCJKFont(9)`。
  - 规则行外层 `SHorizontalBox`：左半 `FillWidth(0.5f)` 放整条规则（名字包含标签 + 输入框 + 归入标签 + `CG.Combo` + 红字「删除」），右半 `FillWidth(0.5f)` 放 `SSpacer` → 规则行占可用宽度一半；`CG.Combo` 宽 160 → 120。
- 不改：数据字段、扫描 / 提交 / 隔离逻辑。
- 编译成功；打包 2.1.19（Version 229）。


## 2.1.20（记录 #82）— 小队列行高固定为 36px

- 用户需求（m13033）：把小队列列表每行高度压到指定数值 36px。
- 改动（`SCGLightingPage.cpp` 的 `RebuildLightingQueueList`）：
  - 行槽位保持 `Padding(0, 2)`（上下各 2px）；在 `SCGQueueDropArea` 外包一层 `SBox` 并设 `HeightOverride(32.0f)` → 每行总高 = 4 + 32 = **36px**。
  - 行卡内上下 Padding 4×2 → 内容区 24px；为让最高控件（名称输入框）塞进 24px：`SEditableTextBox` 增加 `.Padding(FMargin(9.0f, 2.0f))`（原先取 `CG.Input.Text` 的 9,6）。
  - 「复制」「删除」按钮 ContentPadding (10,4) → (10,3)，其余控件（序号按钮 / 勾选框 / 模板下拉 / 预设 ComboButton）本身更矮，VAlign_Center 居中。
- 不改：列表拖动排序、选择、启用、预设与复制/删除逻辑，数据与提交逻辑。
- 编译成功；打包 2.1.20（Version 230）。


## 2.1.21（记录 #83）— 修复固定 36px 行高后小队列行内按钮被裁切

- 用户反馈（m13066 / m13067）：行高固定 36px 后，小队列行内的序号按钮、「复制」「删除」按钮文字被裁掉。
- 根因：`SButton` 的实际内边距 = `ContentPadding` + 样式 `NormalPadding`（`SButton.cpp` 中 `ContentPaddingAttribute.Get() + NormalPaddingAttribute.Get()`）；`CG.Button.Secondary` 的 NormalPadding 是 (12,7)，上下额外加 14px。序号按钮总高 ≈ 15.6 + 6 + 14 ≈ 35.6px，复制/删除 ≈ 15.6 + 6 + 14 ≈ 35.6px，都远超 36px 行卡内 24px 的内容区，被外层 `SBox.HeightOverride(32)` 裁切。
- 修复（`SCGLightingPage.cpp` → `RebuildLightingQueueList`）：序号、复制、删除三个 `SButton` 增加 `.NormalPaddingOverride(FMargin(0.0f))` 与 `.PressedPaddingOverride(FMargin(0.0f))`，把样式自带的上下内边距覆盖为 0；按钮高度回到 `ContentPadding` + 文字行高（约 21.6px）。行高仍为 36px（槽位 4 + 行卡 32）；输入框 `Padding(9,2)` 等此前调整不变。
- 编译成功（4 action，14.94 s）；打包 2.1.21（Version 231）。

## 2.1.22（记录 #84）— 全局字号、圆角各缩小一档

- 用户需求（m13092）：整个插件所有字体缩小 1 个字号；所有圆角（卡片 / 按钮 / 状态标签）缩小 1 px。
- 字体层级（`CGUIStyle.cpp`）：`CG.Font.Brand` 18→17、`Title` 18→17、`PageTitle` 22→21、`Section` 14→13、`Body` 12→11、`Small` 10→9。新增 `CG.ButtonText`（引擎 `ButtonText` Regular 9 → 8）并挂到 8 个带 `.Text()` 的 SButton；`CG.Input.Text` 内嵌文字样式 9→8；14 个原先未设字体的 STextBlock 显式设 Regular 8（原引擎默认 9）。其余字面量同步 -1：`SCGMainWindow.cpp` 15→14、16→15；`SCGLightingScanAndDetail.cpp` MakeCJKFont 12→11、9→8；`SCGLightRenamePage.cpp` MakeCJKFont 20→19（×2）、11→10、13→12。
- 圆角（`CGUIStyle.cpp`，41 处 `FSlateRoundedBoxBrush` 各 -1）：Nav 6→5；Card / Card.Hover / Panel 7→6；SubCard 6→5；SubCard.Inset 5→4；Badge.* 5→4；HelpBadge 9→8；ActorRow 6→5；按钮 Primary / Secondary / Nav 6→5、Quiet 5→4、State 5→4；Input / Combo 5→4、CheckBox 3→2。
- 引擎默认部件（`IDetailsView` 属性行等）的字体不受插件样式表控制，未变。
- 编译：10 action / 17.90 s，Result: Succeeded。打包 2.1.22（Version 232）。

## 2.1.23（记录 #85）— 六个主操作按钮统一为 CG.Button.Primary

- 用户需求（m13257）：灯光改名页「扫描场景灯光」「一键改名」、灯光拆解页「扫描关卡/定序器」、提交渲染页「提交队列」「重试失败」「打开 MRQ 队列」六个按钮全部用 `CG.Button.Primary`，大小保持现状。
- 现状：`一键改名`、`提交队列`、`打开 MRQ 队列` 已是 Primary；仅把 `扫描场景灯光`（`SCGLightRenamePage.cpp`）、`扫描关卡/定序器`（`SCGLightingPage.cpp`）、`重试失败`（`SCGSubmitPage.cpp`）由 Secondary 改为 Primary。两套样式的 NormalPadding (12,7) / PressedPadding (12,8,12,6) 相同且均未传 ContentPadding，尺寸不变。
- 编译 6 action / 14.86 s 成功；打包 2.1.23（Version 233）。

## 2.1.24（记录 #86）— CG.ButtonText 字色统一为纯白

- 用户反馈（m13284）：六个按钮改为 `CG.Button.Primary` 后字色和镜头管理页「+ 新增镜头」按钮不一致。
- 原因：`+ 新增镜头` 用子 `STextBlock` 且显式 `ColorAndOpacity(FLinearColor::White)`；六个按钮用 `.Text(...)` + `CG.ButtonText`（克隆引擎 `ButtonText`，`ColorAndOpacity = FSlateColor::UseForeground()`，跟随环境前景色而非纯白）。
- 修复（`CGUIStyle.cpp`）：`ButtonTextStyle.SetColorAndOpacity(FSlateColor(FLinearColor::White));`。8 个 `.Text()` + `CG.ButtonText` 的按钮统一纯白；字号、尺寸与底色状态不变。
- 编译成功（UBA 2.31 s / 总 4.26 s）；打包 2.1.24（Version 234）。

## 2.1.25（记录 #87）— 侧边栏底部统一「重新加载」

- 用户需求（m13345）：1、在导航栏底部增加一个“重新加载”按钮；2、删除导航栏的文字“工作区 / WORKSPACE”；3、删除镜头管理 / 渲染参数 / 灯光拆解内的重新加载按钮。
- `SCGMainWindow.cpp`：删除 `WorkspaceLabel` 槽；在 `SSpacer` 与底部版本卡之间插入「重新加载」按钮（`CG.Button.Secondary` + `CG.ButtonText`，`.HAlign(HAlign_Center)`，槽 Padding(4,0,4,0) → 宽 200）；点击 Lambda 依次执行三个页面原先的重新加载逻辑：`LoadShots()/RebuildShotList()`、`LoadSettings()/SyncOutputObjectFromSettings()/SyncTemplatesObjectFromSettings()/RebuildRenderSettings()`、`LoadLighting()/RebuildLightingShotList()/RebuildLightingQueueList()`。
- 删掉三页内的入口：`SCGShotsPage.cpp` 移除「重新加载」槽并把「+ 新增镜头」槽改为 `FillWidth(1.0f).HAlign(HAlign_Right)`；`SCGSettingsPage.cpp`、`SCGLightingPage.cpp` 页头由 `SHorizontalBox`（页头 + 重新加载）简化为单槽 `MakePageHeader(...)`。
- 编译 7 action / 34.61 s 成功；打包 2.1.25（Version 235）。

## 2.1.26（记录 #88）— 修复侧边栏品牌标题被裁切

- 用户反馈（m13438）：侧边栏顶部「渲染分层管理器」超出侧边栏宽度、文字被裁。
- 原因：236 px 侧边栏 − 左右 Padding 14 − 品牌槽 Padding 4 = 200 px；CG 徽标（≈42 px）+ 右间距 11 px 后标题可用约 153 px；`CG.Font.Brand` Bold 17 的 7 个汉字约 159 px。
- 修复：`CGUIStyle.cpp` 中 `CG.Font.Brand` 17 → 15（仅侧边栏品牌标题使用）；其余字体不变。
- 编译 4 action / 5.37 s 成功；打包 2.1.26（Version 236）。

## 2.1.27（记录 #89）— 删除底部版本卡的引擎说明文字

- 用户需求（m13471）：删除底部版本卡里的「基于 Unreal Engine Movie Render Queue」一行。
- `SCGMainWindow.cpp::MakeSidebar` 移除该 `FooterCaption` 槽，只保留 `CG RENDER MANAGER · V%s` 版本号。
- 编译 4 action / 7.66 s 成功；打包 2.1.27（Version 237）。

## 2.1.29（记录 #91）— 小队列拖动反馈优化（方案 1）

- 用户需求（m13578，选择方案 1）：只做小队列拖动柄的轻量反馈，不改排序语义与数据。拖拽中不再整行蓝底。
- `CGUIStyle.cpp` 新增 brush：`CG.DragHandle`（透明）/ `CG.DragHandle.Hover`（CardHover 底 + Border 描边）/ `CG.DragHandle.Pressed`（AccentDown 底 + Accent 描边）/ `CG.DragPreview`（Card 底 + Accent 描边）/ `CG.DragPreview.Badge`（Accent 底）/ `CG.DropIndicator`（Accent，圆角 1.5）/ `CG.DropTarget`（Accent 0.12 半透明底 + 0.85 描边）。
- `SCGLightingPage.cpp`：
  - `SCGQueueDragHandle` 改为自绘三态手柄：悬停 / 按下改背景与字色（Muted → Primary → White）；`OnCursorQuery` 返回 `GrabHand`（按下时 `GrabHandClosed`）；`OnDragDetected` 给拖拽操作设 `SetCursorOverride(GrabHandClosed)`。
  - `FCGQueueDragDropOp` 携带序号 / 队列名 / 模板名，`GetDefaultDecorator` 改为迷你预览卡（Accent 序号徽标 + 队列名 + 模板名，`CG.DragPreview` 卡片）；拖起时源行 `SetRenderOpacity(0.45)`，在 `OnDrop`（含拖到空白处 / Esc 取消）中恢复为 1.0，`DimSourceRow` / `RestoreSourceRow` 定义在 `SCGQueueDropArea` 之后。
- `SCGQueueDropArea` 改为 `SOverlay`：行卡（原选中高亮保留）+ 顶部 / 底部 5px `CG.DropIndicator` 插入线（原 3px，记录 #92 调大；`HitTestInvisible`）+ `CG.DropTarget` 轻微高亮层。新增 `OnDragOver` 持续计算插入位置（同一条目内从上半区移到下半区也能刷新），上半区显示上边线、下半区显示下边线，`OnDrop` 复用同一 `ComputeDropPlace` 结果。去掉原来的整行蓝色底。
  - 行内手柄槽外包 `SBox(18×24)`，构造后 `SetDropArea` 回填所在行；`#include "Input/CursorReply.h"`、`"Widgets/SOverlay.h"`。
- 排序结果、`LightingData.json` 写入与提交生成 Job 的顺序全部不变；README 第 63 行说明同步。
- 编译：5 action，UBA 13.10 s，总 15.10 s，Result: Succeeded。打包 2.1.29（Version 239）。

## 2.2.5（记录 #95）— 镜头列表 / 小队列行 / 角色可见性细节调整

- 镜头列表（`SCGLightingPage.cpp`）：列宽 `SBox.WidthOverride(172.0f)` → `140.0f`；每个镜头的 Shot 按钮外包 `SBox.HeightOverride(26.0f)` 固定 26px 高，按钮文字字体 `CG.Font.Tiny` → `CG.Font.Body`。
- 小队列行（`SCGLightingPage.cpp::RebuildLightingQueueList`）：名称输入框（`SEditableTextBox`）外包 `SBox.HeightOverride(26.0f)` 限制高度 26px，所在槽 `VAlign_Center`；名称预设下拉按钮（`SComboButton`）外包 `SBox.WidthOverride(24.0f)` 收窄至 24px。模板下拉、复制/删除按钮、拖拽行高 32px 不变。
- 角色可见性（`SCGLightingScanAndDetail.cpp::RebuildLightingActorRows`）：删除「角色 / 可见 / 仅阴影 / 完全隐藏 / 坚持」列头行（`ActorColumnName` / `VisVisible` 等表头 STextBlock 移除；`ActorStateColumnWidths` 仍用于每个角色的四态按钮列宽）。
- 角色可见性「清除」按钮：`MakeLightingQuietButton`（`CG.Button.Quiet`）→ `SButton` + `CG.Button.Secondary`，`ContentPadding(10, 4)`，`CG.Font.Small` + `ColorTextPrimary()`，位于搜索框右侧。
- 未改动数据结构、`LightingData.json`、提交流程与 MRQ 行为。编译 5 action / 14.18 s Succeeded；打包自动升版 2.2.4 → **2.2.5**（Version 225），FriendlyName 同步为 `CG Render Manager UI 2.2.5`。

## 2.2.6（记录 #96）— 24px 预设按钮箭头裁切修复 + 模板下拉字号

- 用户反馈（m14083）：1) 收窄到 24px 后名称预设按钮箭头显示不完整；2) 模板下拉内文字太小。
- 原因：`SComboButton` 默认 `ComboButton` 样式的 ButtonStyle `NormalPadding` 为 (8,1,8,1)，加上内容边距 (2,0) 与 16px 箭头 / 左右各 2px 箭头边距，自然宽度约 36px；外层 `SBox.WidthOverride(24.0f)` 把箭头裁掉。
- 修复：`CGUIStyle.cpp` 新增 `CG.Button.ComboArrow`（与 `CG.Combo` 相同的 Panel 底 / Border 描边 / 4px 圆角 / Accent 悬停外壳，但 `NormalPadding` 与 `PressedPadding` 均为 0）；`SCGLightingPage.cpp` 的名称预设 `SComboButton` 使用 `.ButtonStyle(CG.Button.ComboArrow)` 并保持 `ContentPadding(2,0)`，总宽 = 2 +（2 + 16 + 2）+ 2 = 24px，16px 箭头完整显示。
- 模板下拉：`SComboBox<TSharedPtr<FString>>` 的 `OnGenerateWidget_Lambda` 与显示文本 STextBlock 字体 `CG.Font.Tiny` → `CG.Font.Body`（8 → 11），下拉列表项与当前选中值同步放大。
- 编译 6 action，UBA 14.35 s，总 16.63 s，Result: Succeeded。DLL 1,958,400 B（2026-12-22 20:32:15）SHA256 `E1CDA1E898265B03DC6C3A31EFF48C6FFFD5AED817D2B1EC1FBB0D2276C06941`。打包：自动升版 2.2.5 → **2.2.6**（Version 226），FriendlyName `CG Render Manager UI 2.2.6`；`-NoBump` 重打后 zip 898,805 B（2026-12-22 20:32:34）SHA256 `EE5B9E599A0721FD81DE994EABC048DE7E876F2EE26396AFA6022158732455C8`，79 项，DLL 与本地一致。

## 2.2.7（记录 #97）— 镜头列表 Shot 按钮升级

- 用户反馈（m14150）：镜头列表里的 Shot 按钮与现在的 Dark Studio UI 不匹配，要求升级。
- `CGUIStyle.cpp`：新增 `CG.Button.Shot`（Normal SubCard 底 + Border 描边；Hovered CardHover + Accent 描边；Pressed AccentSoft + Accent 描边；文字 TextSecond → 悬停/按下 TextPrimary；零内边距）与 `CG.Button.Shot.Selected`（Normal AccentSoft 底 + Accent 描边；Hovered AccentStrong + AccentHover；Pressed AccentDown + AccentHover；文字白色）；新增 `CG.ShotIndicator` 竖向强调条画刷（Accent，圆角 1.5）。
- `SCGLightingPage.cpp::RebuildLightingShotList`：Shot 按钮改用 `FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>` 取上述两套样式（未选中 / 选中），`HAlign_Fill` + `VAlign_Center` + `ContentPadding(10,0)`；按钮内容改为 SHorizontalBox：选中时显示左侧 3×12 强调条，文字 `CG.Font.Body` 并把颜色设为 `FSlateColor::UseForeground()`，随按钮状态自动提亮。
- 未改数据、存档、提交流程；编译 5 action，UBA 13.61 s，总 15.89 s，Result Succeeded。DLL 1,964,544 B（2026-12-22 20:39:52）SHA256 `A447B4523D45E1CC08881B06AD4100A9CB9683CD153F0386C04B8ED2609F0AC5`。
- 打包：自动升版 2.2.6 → **2.2.7**（Version 227），FriendlyName `CG Render Manager UI 2.2.7`；`-NoBump` 重打后 zip 902,187 B（2026-12-22 20:40:43）SHA256 `63C56F8AD9597A177CF6A95EA52FDA145B7F8C824043D7D7983095AF5F752E90`，79 项，DLL 与本地一致。

## 2.2.8（记录 #98）— 小队列行选中竖条

- 用户需求（m14228）：小队列内的每条队列也增加选中态——最左侧多一条 3×12 的蓝色竖向强调条。
- `SCGLightingPage.cpp::RebuildLightingQueueList`：在小队列行内 `SHorizontalBox` 最前面（拖动柄之前）增加 AutoWidth 槽（VAlign_Center，右侧留 6px），内为 `SBox.WidthOverride(3.0f).HeightOverride(12.0f)`，可见性 `Index == LightingQueueIndex ? HitTestInvisible : Collapsed`，内容 `SBorder` 使用 `CG.ShotIndicator` 画刷（Accent，圆角 1.5）。未选中行该槽位折叠（空 6px 槽位保持左右对齐）。
- 未改数据、存档、拖放排序与提交流程。编译 4 action，UBA 13.74 s，总 16.03 s，Result Succeeded。DLL 1,966,080 B（2026-12-22 21:06:42）SHA256 `23F29155B9EE2DE805C78AE3D157F7D46766F640948FB7B3BE210E7F975E5A24`。
- 打包：自动升版 2.2.7 → **2.2.8**（Version 228），FriendlyName `CG Render Manager UI 2.2.8`；`-NoBump` 重打后 zip 903,077 B（2026-12-22 21:07:04）SHA256 `A14EBC41DE5732B113CE1B3767A0B5810A3DC1DCC0A48008E0A5259F0A426801`，79 项，DLL 与本地一致。

## 2.2.9（记录 #99）— 灯光改名页两张一级卡片 + 渲染参数副标题

- 用户需求（m14312）：① 灯光改名页「命名规则」卡、「扫描结果」卡改用 `CG.Card` 一级大卡片；② 渲染参数页添加副标题「从项目的 MoviePipelinePrimaryConfig 资产采集参数」。
- `SCGLightRenamePage.cpp::MakeLightRenamePage`：两处外层 `SBorder` 的 `BorderImage` 由 `CG.SubCard` 改为 `CG.Card`（外层仍是 `CG.Panel` 页面主容器；内层的命名组合 `CG.SubCard` 与结果区 `CG.Panel` 不变）。
- `SCGSettingsPage.cpp::MakeRenderSettingsPage`：`MakePageHeader` 第二参数由 `FText::GetEmpty()` 改为 `LOCTEXT("SettingsSubtitle", "从项目的 MoviePipelinePrimaryConfig 资产采集参数")`（Small / TextMuted 副标题，位于主标题下）。
- 编译 5 action，UBA 7.28 s，总 9.91 s，Result Succeeded。DLL 1,966,592 B（2026-12-23 11:21:35）SHA256 `46CA7FA4533CD0010B4D21DF268BB9673676831D9C9ABDE8304C5D3244F59604`。
- 打包：自动升版 2.2.8 → **2.2.9**（Version 229），FriendlyName `CG Render Manager UI 2.2.9`；`-NoBump` 重打后 zip 903,840 B（2026-12-23 11:21:58）SHA256 `9AFE83AD012643685C49564B81BA95679E426517910CFC4CDCD62E6653CA9F66`，79 项，DLL 与本地一致。

## 2.2.10（记录 #100）— 灯光改名页统一「Card → SubCard → 控件」

- 用户需求（m14352）：让灯光改名页也完全统一到 Dark Studio 语言，从扫描结果树（默认 `SExpandableArea` + `CG.GroupBorder`）这层下手。
- `SCGLightRenamePage.cpp::MakeLightRenamePage`：去掉页面外层 `CG.Panel` 与结果区 `CG.Panel`；「命名规则」「扫描结果」两张 `CG.Card`（Padding 14,12）直接竖排，间距 12px；结果卡标题行 = 标题 + 计数胶囊（`CG.Badge.Info`，白字 Small；`Visibility_Lambda` 无结果时折叠，`Text_Lambda` 显示「共 N 个文件夹  /  M 个 Actor」）+ 右侧 [扫描场景灯光][一键改名]（`CG.Button.Primary`）；滚动区 `SScrollBox` 直接放 `LightRenameListBox`。
- `SCGLightRenamePage.cpp::RebuildLightRenameList`：删除原「共 N 个文件夹 / M 个 Actor」灰字行（改为标题胶囊）。树三级：
  - 大文件夹：`MakeLightingExpandable`（`CG.SubCard`，Section 字号标题 + 胶囊「N 个子文件夹 · M 个 Actor」），StateKey `LightRename.Big.<大文件夹>`；
  - 小文件夹：新增 `MakeRenameNestedExpandable`（`CG.SubCard.Inset`，Body 字号标题 + 胶囊「N 个 Actor」，HeaderPadding 5,2 / Padding 6,0,6,4），StateKey `LightRename.Small.<大文件夹>/<小文件夹>`；
  - Actor 行：`SBorder CG.ActorRow`（Padding 10,4）内 Body 字号 `TextPrimary` 的 Actor 名（原 Tiny/TextMuted 纯文字）。
  - 展开状态走 `CGUIState::IsLightingAreaExpanded` / `SetLightingAreaExpanded`（默认展开，与灯光拆解分区共用同一持久化 map）。
- 未改扫描 / 改名逻辑、数据与存档字段。
- 编译：`Test_ProjectsEditor Win64 Development`，4 action（SCGLightRenamePage.cpp），UBA 6.55 s，总 9.05 s，Result Succeeded。DLL 1,981,440 B SHA256 `E08B732626EBB7176F84B1C46B684523B19BEC5326C14A26C24218E1ACC68139`。
- 打包：自动升版 2.2.9 → **2.2.10**（Version 230），FriendlyName `CG Render Manager UI 2.2.10`；`-NoBump` 重打后 zip 910,652 B（2026-12-23 11:30:15）SHA256 `69F3DD49521A3C37E80C1B954A548F4C9FBC02B505ADC5DD0AE17130514FED45`，79 项；包内 uplugin 2.2.10 / Version 230 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；DLL 与本地一致。
- 未实机点验，未改 U100，未推送。

## 2.2.11（记录 #101）— 灯光改名页三级勾选框 + 一键改名只改勾选项 + 命名规则默认不勾选

- 用户需求（m14452）：① Actor 行往右缩进更多（原先和小文件夹行平行）；② 大文件夹 / 小文件夹 / 扫描出的 Actor 行前都加勾选框；③ 「一键改名」只修改勾选了的 Actor；④ 「命名规则」内三个勾选框默认不勾选。
- `CGLightRenameObject.h`：`FCGLightRenameItem` 新增 `bool bSelected = true;`（扫描时默认全选；每次「扫描场景灯光」`Items.Reset()` 重建后恢复全选）；`bUseBigFolder` / `bUseSmallFolder` 默认值 `true` → `false`，`SegmentOrder` 默认改为空数组 `TArray<FString> SegmentOrder;`（勾选顺序从第一次勾选开始累计，初始不再预置 大 → 小）。
- `SCGLightRenamePage.cpp`：树的分组值由显示名字符串改为 Items 下标（`TMap<FString, TMap<FString, TArray<int32>>>`，Actor 仍按当前显示名排序）；Actor 行改为 `CG.ActorRow` 内 `[SCheckBox（CG.CheckBox）][Actor 名]`，勾选框 `IsChecked_Lambda` / `OnCheckStateChanged_Lambda` 读写 `LightRenameObject->Items[Index].bSelected`。
- 大文件夹 / 小文件夹标题行最前增加三态复选框：全选 `Checked`、全不选 `Unchecked`、部分勾选 `Undetermined`（照片沿用引擎 `Checkbox` 的 indeterminate 图标）；点击后把该文件夹（大文件夹包含其下全部小文件夹）下的所有 Actor 设为勾选 / 取消勾选；helper `GetRenameFolderCheckState` / `SetRenameFolderSelected`（匿名 namespace）实现，大文件夹用小文件夹参数传空串表示不限小文件夹。
- Actor 行 slot 左侧 Padding 由 0 改为 **26px**，视觉上比小文件夹标题行再缩进一级。
- 结果卡计数胶囊的 `Text_Lambda` 追加「已选 N」：`共 N 个文件夹  /  M 个 Actor  /  已选 K`。
- `OnRenameLightsClicked`：先检查是否有勾选项（没有则 Warning 日志并直接返回，不改名）；循环里 `!Item.bSelected` 的条目跳过并计入 `UnselectedCount`；日志改为「已改名 X 个，未勾选 Y 个，跳过 Z 个（Actor 失效 / 无前缀 / 名字已与命名组合一致）」。
- 编译：`Test_ProjectsEditor Win64 Development`，8 action（含 CGLightRenameCustomization.cpp、SCGMainWindow.cpp、SCGLightRenamePage.cpp 等），UBA 7.59 s，总 12.33 s，Result Succeeded。DLL 1,998,848 B（2026-12-23 13:15:10）SHA256 `C0569A0DBD23998EEB10906B1CCCE43EA01E3F3969D1140102E33507757304F5`。
- 打包：自动升版 2.2.10 → **2.2.11**（Version 231）；改 FriendlyName 后 `-NoBump` 重打：zip 920,173 B（2026-12-23 13:17:08）SHA256 `319FBA75F8E06F7382161465EE770022A2E295E67E6091E24DEC87937AD20E24`，79 项；包内 uplugin 2.2.11 / Version 231 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；DLL 与本地一致。
- 未实机点验，未改 U100，未推送。
