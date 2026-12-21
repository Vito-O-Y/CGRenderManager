# 版本记录（CGRenderManager）

发布路径固定为 `D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`（见 `Tools\PACKAGING.md`）；源码工程位于 `D:\Plugin_Develop\Test_Projects`。
打包脚本会排除 `Backup/` 目录，历史快照不会进入发布包。

## 2026-12-21 记录 #58 — 公共皮肤套用到渲染参数 / 灯光改名 / 提交渲染三页

- 需求（用户 m10802「继续渲染参数 / 灯光改名 / 提交渲染这三页」）。纯界面样式层：不改存档格式、校验、保存与提交流程。
- 公共皮肤（`Source\CGRenderManager\Private\CGRenderManagerStyle.h`）：新增链接色 `LinkText`（`#6FB1E8`，提交渲染页输出目录链接用）。其余沿用记录 #56 的色板 / 工厂 / 按钮 / 输入框 / 下拉样式。
- 渲染参数（`Private\SCGSettingsPage.cpp`）：「重新加载」改深灰次按钮；去掉外层 `SBorder`，页面改 `SScrollBox → RenderSettingsRoot`；`MakeConfigTemplatesSection`、`MakeOutputSection` 改为 `MakeCard` 圆角卡片（标题行：标题 12 Bold CardTitle + `MakeTagPill`（「4 个资产」/「全局」）+ 摘要 8 CardSummary AutoWrap），原 `TemplatesDetailsView` / `OutputDetailsView` 分别嵌在卡片里。
- 灯光改名（`Private\SCGLightRenamePage.cpp`）：「扫描场景灯光」= 次按钮，「一键改名」= 蓝色主按钮；「命名组合」细节面板与下方列表外层改 `MakeCard` 卡片并加标题行 / 摘要；空态两处灰字改 CardSummary；「共 N 个文件夹 / N 个 Actor」改 `MakeCounterPill` + `MakeTagPill`；大 / 小文件夹分组改卡片内可展开子卡（`&SubCardBrush()` / `&CardBrush()`，字号、内边距相应调整）；树形列表放进卡片内 `SScrollBox`。扫描与改名逻辑未动。
- 提交渲染（`Private\SCGSubmitPage.cpp`）：标题 `PageTitle`、提示 `CardSummary`；「提交队列」= PrimaryButtonStyle，「重试失败」「打开影片渲染队列」= SecondaryButtonStyle；页面主体改 `SScrollBox → SubmitList`（可滚动）。`RebuildSubmitList` 改卡片式：没有镜头时显示空态提示卡片（「还没有镜头。请先在「镜头管理」里新增镜头，再到「灯光拆解」里配置灯光层。」）；每个镜头一张 `MakeCard`，标题行 = 镜头号（11 Bold CardTitle）+ 模板数（TagPill）+ Job 数（CounterPill）+ 右侧输出目录链接（`LinkText`，悬停提示「在资源管理器中打开：…」，点击仍为建目录并 `ExploreFolder`）；每个 Job 一行 `MakeSubCard`（左灯光层名、右状态文字 Bold，颜色沿用 Row.Color）；`SubmitStatusTexts` 映射与 `RefreshSubmitStatuses` 每 0.5 秒刷新逻辑不变。
- 文档：`README.md` 版本行 → 2.0.3；「界面」公共皮肤套用进度改为「五页均已套用」并补 `LinkText`；「二、渲染参数」「灯光改名」「四、提交渲染」各新增界面说明。
- 版本：2.0.2 → 2.0.3（打包脚本默认 +1，`Version` 202 → 203）。
- 编译：`Build.bat Test_ProjectsEditor Win64 Development ... -NoHotReloadFromIDE` 成功（10 action，20.14 秒）。DLL 1,731,584 B（2026-12-21 14:26:10），SHA256 `9255CF7670437173B8EE429DBCAD9634763F339905FA257A9ED7FEFE8ED31CB9`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，773,926 B（2026-12-21 14:26:26），SHA256 `BEC5A634CF8BE758B3C58997B6156AE907007728AB5D656C98532448ADAE2143`；60 项，包内 DLL 与本地一致（SHA256 同上），`uplugin` VersionName=2.0.3 / Version=203 / Installed=true / EngineVersion=5.6.0-43139311+++UE5+Release-5.6。
- 备注：未改动 `D:\bug\U100`；未触碰 GitHub（只做本地提交）；未在编辑器中实际打开查看（界面效果待用户在编辑器确认）。`IDetailsView`（配置模板 / 输出细节 / 命名组合细节）内部仍是引擎原生样式，只换了外层卡片与标题。

## 2026-12-21 记录 #57 — 版本号升级到 2.0.2

- 需求（用户 m10778「版本升级到 2.0.2」）。
- `CGRenderManager.uplugin`：`VersionName` 1.0.14 → **2.0.2**，整数 `Version` 114 → **202**（面板左下角读取 `VersionName`）。源 uplugin 的 `Installed` 仍为 false（打包时只在发布包副本里写 true）。
- `README.md`「版本」行改为 `2.0.2`，并注明本次打包用 `-NoBump` 保持 2.0.2。
- 打包：`PackagePrecompiled.ps1 -OutputZip D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip -NoBump`（版本号不自动 +1）。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，762,038 B（2026-12-21 14:20:06），SHA256 `95A46BBE78CE47A9E0FCC36F925F9CDEF64487F516F04699B951E3628CEA92D4`；60 项，包内 `uplugin` VersionName=2.0.2 / Version=202 / Installed=true / EngineVersion=5.6.0-43139311+++UE5+Release-5.6；包内 DLL 未变（1,705,984 B，SHA256 `C833D0166934C9219046DA10EA96BB72115E141970E51F0C7BC9FF986A89F3BA`，即记录 #56 的构建）。
- 备注：本次只改版本号与文档，**没有代码改动、没有重新编译**；未改动 `D:\bug\U100`；未触碰 GitHub（只做本地提交）；未在编辑器中实际打开查看（面板左下角显示 2.0.2 待用户确认）。

## 2026-12-21 记录 #56 — 公共皮肤 CGRenderManagerStyle 补齐，镜头管理页第一页套用

- 需求（用户 m10656「把 CGRenderManagerStyle 补成一套公共皮肤（卡片 / 胶囊工厂 + 按钮样式 + 输入框 / 下拉样式 + 字面色），再逐页套用，从镜头管理页面开始」）。纯界面样式，不动存档格式、校验与提交流程。
- 公共皮肤（`Source\CGRenderManager\Private\CGRenderManagerStyle.h`）：
  - 字面色：`FieldLabel`、`InputBackground` / `InputOutline` / `InputHoverOutline` / `InputFocusedOutline` / `InputText` / `InputFocusText` / `InputReadOnlyBackground` / `InputReadOnlyOutline` / `InputReadOnlyText`、`ButtonPrimaryFill/Hover/Pressed/Outline/Text`、`ButtonSecondary*`、`ButtonDanger*`、`ButtonDisabledFill/Outline/Text`。`MakeCJKFont(字号, 字重)` 前移为公共函数。
  - 通用 Brush 别名：`CardBrush`、`SubCardBrush`、`CounterPillBrush`、`TagPillBrush`、`ContextBarBrush`、`TemplateBadgeBrush`、`HelpBadgeBrush`（转发原 `Lighting*` 静态圆角笔刷，旧调用不受影响）。
  - 卡片 / 胶囊工厂：`MakeCard(Content, Padding=12,10)`、`MakeSubCard(Content, Padding=10,8)`、`MakePill(Text, Brush, TextColor, FontSize=8)`、`MakeCounterPill(Text)`、`MakeTagPill(Text)`、`MakeTemplatePill(Text)`（`TAttribute<FText>` 实时文字）。
  - 按钮样式：`MakeRoundedButtonStyle(Fill, HoverFill, PressedFill, Outline, Foreground)`（四态 3px 圆角底图 + 1px 描边 + Normal/Pressed Foreground + NormalPadding(12,4) / PressedPadding(12,5,12,3)）；`PrimaryButtonStyle()`、`SecondaryButtonStyle()`、`DangerButtonStyle()`、`ComboBoxFieldButtonStyle()`。
  - 输入框 / 下拉：`InputStyle()`（`FEditableTextBoxStyle`，四态圆角底图、Padding 8,4、字号 9）；`ComboBoxSkinStyle()`（拷贝引擎 `ComboBox` 样式，按钮部分换为输入框配色，ContentPadding(8,3)）。
- 镜头管理页（`Private\SCGShotsPage.cpp`）：`MakeShotsPage` 左栏改 `MakeCard`，标题行「镜头列表」+「共 N 条」计数胶囊（`ShotCountPill`），空态文案颜色改 CardSummary；「新增镜头」= 蓝色主按钮、「重新加载」= 次按钮；`MakeShotFrameModeButton` 选中态用 `PrimaryButtonStyle`、未选 `SecondaryButtonStyle`（删掉旧的 ButtonColorAndOpacity），三个按钮的 Text/OnClicked 不变；`MakeShotHeaderRow` 镜头名改 MakeCJKFont(12, Bold) + CardTitle，删除改 `DangerButtonStyle`；`MakeShotRow` 改 `MakeSubCard(..., 10,8)`；编号 / 起止帧 / 关键帧的标签加 MakeCJKFont(8)+FieldLabel，`SEditableTextBox` 加 `.Style(&InputStyle())`。校验、保存、备份、渲染提交逻辑均未改。
- 页面标题组件（`Private\SCGMainWindow.cpp::MakePageHeader`）：标题改用 `PageTitle`，描述文字改用 `CardSummary`（全插件页面共用，所以仅颜色统一变化）。
- 文档：README「界面」新增「公共皮肤（`CGRenderManagerStyle.h`）」说明（含套用进度）；「一、镜头管理」新增「界面（公共皮肤第一页）」条目。
- 版本：1.0.13 → 1.0.14（Version 114，打包脚本自增）。
- 编译：`Build.bat Test_ProjectsEditor Win64 Development ... -NoHotReloadFromIDE` 成功（10 action，20.23 秒）。DLL 1,705,984 B（2026-12-21 14:15:37），SHA256 `C833D0166934C9219046DA10EA96BB72115E141970E51F0C7BC9FF986A89F3BA`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，762,014 B（2026-12-21 14:16:39），SHA256 `1F254B0FE8AC1B728E5A566811B701EAD3B35B8FFD08E716F74259A5DEC7FFC6`；60 项，包内 DLL 与本地一致（SHA256 同上），`uplugin` VersionName=1.0.14 / Version=114 / Installed=true / EngineVersion=5.6.0-43139311+++UE5+Release-5.6。
- 备注：未改动 `D:\bug\U100`；未触碰 GitHub（只做本地提交）；未在编辑器中实际打开查看（界面效果待用户在编辑器确认）。其余页面（渲染参数 / 灯光改名 / 提交渲染）仍是默认样式，待后续逐页套用。

## 2026-12-21 记录 #55 — 灯光拆解面板按方案 A 示意图补齐样式层（配色 / 圆角卡片 / 勾选 chip / 徽标）

- 需求（用户 m10413「按方案 A 的图继续把这层样式补上」）：#54 只做了重排与收拢，本记录把界面按 `ui_mockups\planA` 示意图做视觉上色（纯界面样式层，不动存档格式、折叠默认值、提交渲染逻辑）。
- 样式（`Source\CGRenderManager\Private\CGRenderManagerStyle.h`）：新增 `HexColor`（sRGB→线性）与方案 A 调色板：卡片底 #23262A / 描边 #3A4047，标题 #E2E6EA、摘要 #8D969F、正文 #CDD3D9，蓝色计数胶囊底 #1C2A38 / 描边 #2C435B / 字 #8FB3D9，灰色胶囊 #2A3036 / #3D454E / #9AA5B0，上下文条 #1A1D20 / #31363C，模板徽标 #173F45 / #2A6A74 / #9FE6EF，未选 chip #181B1F / #6A727B，已选 chip #2B7FD4 / #4B98E6、字 #F2F6FA。新增静态 `FSlateRoundedBoxBrush`：`LightingCardBrush` / `LightingSubCardBrush` / `LightingCounterBrush` / `LightingPillBrush` / `LightingContextBrush` / `LightingTemplateBadgeBrush` / `LightingHelpBrush`（圆角 3~9、1px 描边）；新增 `LightingChipStyle()` 自定义 `FCheckBoxStyle`（`ESlateCheckBoxType::ToggleButton`：未选 / 悬停 / 按下、已选 / 悬停 / 按下、Undetermined 九张圆角底图，Padding(8,4,10,4)）。
- 头文件：`SCGUIIncludes.h` 增 `Widgets/Layout/SUniformGridPanel.h`；`SCGMainWindow.h` 增 `MakeLightingPillText(TAttribute<FText>, const FSlateBrush*, const FLinearColor&)`。
- 面板（`SCGLightingScanAndDetail.cpp`）：`MakeLightingAreaTitle` 用 CardTitle；新增 `MakeLightingPillText`（圆角胶囊），`MakeLightingCounterText` 委托它；`MakeLightingHelpIcon` 改为 17×17 `SBox` 内圆形描边 `SBorder` +「?」；`MakeLightingAreaWithHeader` 改用 `LightingCardBrush` 圆角卡片，HeaderPadding(10,7,10,6)、Padding(10,2,10,10)；`MakeLightingToggleRow` 改为 ToggleButton 型 `SCheckBox` chip（选中时显示「√」、文字与颜色随状态切换，保存回调不变）；角色区计数右对齐（FillWidth SSpacer），搜索/批量/角色行内缩进改为卡片内边距，角色名字号 9 + CardText；关卡开关与灯光层开关（及 Color 下展开的子文件夹）的勾选项改为 `SUniformGridPanel` 4 列等宽 chip 网格，Color 子卡用 `LightingSubCardBrush`；灯光层标题顺序为「灯光层开关」+「?」+ 空白 + 计数胶囊；名字归类子卡改 `LightingSubCardBrush`、标题 10 Bold CardTitle、计数改灰色胶囊、「归入」灰字、输入框/下拉字号 9。
- 页面（`SCGLightingPage.cpp`）：「灯光拆解」标题 `MakeCJKFont(15, Bold)` + PageTitle；上下文条改 `LightingContextBrush`、Padding(10,6)，标签 ContextLabel、当前小队列值 10 Bold ContextValue、模板值改为 `LightingTemplateBadgeBrush` 青色胶囊 + TemplateBadgeText；场景与自发光标题摘要字号 9 + CardSummary。
- 与示意图的差异：Slate 没有 CSS 阴影/渐变，用 1px 描边近似；勾号用字体字符「√」而非 SVG；「添加规则」按 #53 的要求仍紧跟「名字归类规则」「N 条」之后（示意图中在标题行尾）。
- 文档：`README.md` 三、灯光拆解「右栏排布（方案 A）」后新增「方案 A 样式层」说明。
- 编译：`Build.bat Test_ProjectsEditor Win64 Development ... -NoHotReloadFromIDE` 成功（11 action，21.41 秒）。DLL 1,677,824 B（2026-12-21 13:43:00），SHA256 `BF1C02F206CB204B7C5E69A56E51C7D9E6A67C84C110D8F42CBA7BABCF9E12E0`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，751,458 B（2026-12-21 13:43:38），SHA256 `B616C1D1686F1251E77E848AECDE6D9FF5388B9C2CE816C064700DFF6CB2C216`；60 项，包内 DLL 与本地一致，`uplugin` VersionName=1.0.13 / Version=113 / Installed=true / EngineVersion=5.6.0-43139311+++UE5+Release-5.6。
- 备注：未改动 `D:\bug\U100`；未触碰 GitHub（只做本地提交）；未在编辑器中实际打开查看（界面效果待用户在编辑器确认）。

## 2026-12-21 记录 #54 — 灯光拆解界面按方案 A 重排（只重排 + 收拢）

- 需求（用户 m10206「按照方案 A 修改」）：按 `ui_mockups/planA` 示意图调整右栏：单列重排、场景与自发光/角色可见性默认折叠、标题行计数、说明文字收进「?」悬停提示、名字归类规则并入灯光层开关卡片。只改界面，不动 LightingData / UIState 存档格式和提交渲染逻辑。
- 改动（`SCGMainWindow.h`、`SCGLightingScanAndDetail.cpp`、`SCGLightingPage.cpp`、`CGEditorHelpers.h`）：
  - 新增 `MakeLightingAreaWithHeader(HeaderContent, Body, StateKey, bDefaultExpanded)`（`SExpandableArea` + `HeaderContent`，展开箭头仍由扩展区绘制）及 `MakeLightingAreaTitle` / `MakeLightingCounterText`（TAttribute<FText> 实时计数）/ `MakeLightingHelpIcon`（SBorder "?" + ToolTipText）；`MakeLightingArea` 增加 `bDefaultExpanded=true` 并委托给新函数。
  - 右栏（`MakeLightingPage`）：标题行下先加**上下文条**（「当前小队列 Shot · Queue」「模板 Lumen/路径追踪/AOV/ID」，`GetLightingContextShotText` / `GetLightingContextTemplateText`，Text_Lambda 实时取）；其下 `Lighting.Scene` 可展开区「场景与自发光」（默认折叠）包住原 `SceneEmissiveDetailsView`，标题行摘要「关卡 X · 定序器 Y · 自发光通道 N」（`GetLightingSceneSummaryText`，AOV/ID 不带通道数）；删掉原直接放 DetailsView 的槽。`CGEditorHelpers.h` 新增 `GetQueueTemplateDisplayName`，小队列列表模板文字与上下文条共用。
  - `RebuildLightingDetail` 改为单列：关卡开关 → 灯光层开关 → 角色可见性（去掉 65/35 SHorizontalBox、去掉场景与自发光单独区域与底部名字归类区）。
  - 标题（各模板统一，不再带 AOV/ID 后缀）：`关卡开关`、`灯光层开关`、`角色可见性`，各自 HeaderContent = 标题 + 计数（已开 N / M、已开 N / M、显示 N / 共 M）+ 灯光层标题后的「?」。`MakeLightingActorArea` 默认折叠（`bDefaultExpanded=false`），计数 lambda 读 `LightingActorRowsActors` + `LightingActorSearch`；`RebuildLightingActorRows` 里原来右对齐的「显示 N / 共 M」删除（移入标题行）。
  - 灯光层：删除常驻 4 行说明，原文改由 `?` 的 ToolTipText 显示（AOV/ID 为原单行说明）；循环结束后在卡片底部追加 `MakeLightingNameRuleArea(*Queue)`（Padding 8,8,0,0，仅 Lumen/路径追踪）。
  - 名字归类区：标题「名字归类规则」+ 计数「%d 条」（Text_Lambda）+ 「添加规则」按钮（仍紧跟在标题/计数后、同样默认 SButton）；原 2 行说明从 RuleBody 删除，改挂标题 STextBlock 的 ToolTipText；`Lighting.NameRules` 展开键不变。
- 文档：README 三、灯光拆解 补充「右栏排布（方案 A）」与标题/计数/折叠/? 提示说明（并更正名字归类规则的位置与标题）。
- 编译：`Build.bat Test_ProjectsEditor Win64 Development ... -NoHotReloadFromIDE` 成功（4 action，14.92 秒；首次因改模板下拉一行漏一个 `]` 报 C2059 已修）。DLL 1,632,256 B（2026-12-21 13:22:30），SHA256 `44106F62FCE2AD90D73F9C74E6B17E980A50B116EC46B90EA4CFF7A6E1A76EFA`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，732,280 B，SHA256 `38AFB2F4BFD956CDCA6C9B227C9EDBCF8C2E739CC962D1B706B72EF3D82C1600`；60 项，包内 DLL 与源一致，`uplugin` VersionName=1.0.12 / Version=112 / Installed=true / EngineVersion=5.6.0-43139311+++UE5+Release-5.6。
- 备注：未改动 `D:\bug\U100`；未触碰 GitHub；未在编辑器中实际点击验证（界面效果由用户下次打开编辑器确认）。

## 2026-12-21 记录 #53 — 「添加规则」按钮移到标题行尾，大小与四态按钮一致

- 需求（用户 m10046）：1、大小和四态按钮一样；2、位置跟在「名字归类（灯光层）」标题名后面。
- 实现（`SCGLightingScanAndDetail.cpp::MakeLightingNameRuleArea`）：
  - 删除 `RuleBody` 末尾原来的「添加规则」按钮；改用 `SExpandableArea` 的 `HeaderContent()` 自定义标题行（`InitiallyCollapsed` / `OnAreaExpansionChanged` / `AreaTitleFont`(MakeCJKFont(12, Bold)) / `HeaderPadding(8,4)` / `Padding(4)` / `BorderImage(ToolPanel.GroupBorder)` 与 `MakeLightingArea` 保持一致，展开状态 key 仍为 `Lighting.NameRules`）。
  - `HeaderContent` 为 `SHorizontalBox`：`AutoWidth` 标题 `STextBlock`「名字归类（灯光层）」（MakeCJKFont(12, Bold)）→ `AutoWidth`、左间距 8px 的「添加规则」`SButton`。
  - 按钮构造与 `MakeActorStateButton` 相同（默认 `SButton`，不覆盖 ContentPadding / 字体 / 尺寸），放在 `AutoWidth` 槽里，因此宽高随文字自适应、与四态按钮一致；点击回调逻辑不变（新增规则默认指向第一个普通灯光层 → SaveLighting → RebuildLightingDetail）。
- 文档：README 第 82 行补充按钮位置说明。
- 版本：1.0.10 → 1.0.11（Version 111，打包脚本自增）。
- 编译：`Build.bat Test_ProjectsEditor Win64 Development` 成功（4 action，16.80 秒）；DLL 1,606,656 B（2026-12-21 12:59:07），SHA256 `BA2EC075757FEA19D303EAAF58F27761189BDF33A0AE85B00C3172F5659A16DC`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，722,160 B（2026-12-21 12:59:15），SHA256 `68349BEDC1909E170F17505500A45EE2BF1016AA2E0906136D3F65BDFE1C8E5E`；60 项，包内 DLL 哈希一致，`uplugin` VersionName=1.0.11 / Version=111 / Installed=true。
- 备注：未改动 `D:\bug\U100`；未触碰 GitHub；未在编辑器中实际运行验证。

## 2026-12-21 记录 #52 — 扫描时给扫到的灯光层自动补「层名 → 归入同名层」名字归类规则

- 需求（用户 m09990）：点击「扫描关卡/定序器」、文件夹开关（灯光层）扫到灯光层后，名字归类自动对应创建：`Env → Env`、`Key00 → Key00`、`Key01 → Key01`、`Rim00 → Rim00`、`Fill00 → Fill00`。
- 实现（`SCGLightingScanAndDetail.cpp::ScanSublevelsAndFolders(..., bool bAutoCreateNameRules)`）：第一遍文件夹扫描得到 `LayerParents`（只有 `_Light/子文件夹` 扫到的普通灯光层）后，若 `bAutoCreateNameRules` 为真，则把这些层名排序，跳过固定层保留名（`IsReservedLightLayerName`：Color / EmissiveAll / 自发光通道），对每个层名检查 `Queue.LightNameRules` 是否已有 `NamePrefix` 与 `LayerName` 都等于层名（Trim + IgnoreCase）的规则；没有就追加 `{NamePrefix = 层名, LayerName = 层名}`。
- 第二遍名字规则计数在同一次扫描里立即使用这些新规则：名字包含层名的灯归入同名层（已在文件夹层里的灯不重复计数）；若目标层原本不存在（只靠规则），仍按原逻辑建层。
- 仅按 `_Light` 文件夹扫到的层补，不含规则自建的层；AOV / ID 模板不扫灯光文件夹，不补。日志：`[CGRenderManager] 名字归类（灯光层）：扫描到 N 个灯光层，自动创建 M 条规则（层名包含 → 归入同名层）。`
- 触发：`OnScanLightingClicked()` 改为转发 `ScanLightingQueue(true)`（只有用户点「扫描关卡/定序器」才补）；`RefreshAfterLightNameRuleChanged()` 的重扫改用 `ScanLightingQueue(false)`，改 / 删规则后不再自动补，删掉的规则不会被重扫立刻加回来，再点「扫描关卡/定序器」才补回。新增私有成员 `FReply ScanLightingQueue(bool bAutoCreateNameRules)`（`SCGMainWindow.h`）。
- 文档：README 第 83 行后新增「自动归类（扫描时）」说明（层名 → 同名层、跳过已有、固定层不补、可改可删、再点扫描才补回）。
- 版本：1.0.9 → 1.0.10（Version 110，打包脚本自增）。
- 编译：`Build.bat Test_ProjectsEditor Win64 Development` 成功（11 action，20.33 秒）；DLL 1,602,560 B（2026-12-21 12:53:07），SHA256 `D41F3BDAA5F73260BA24C47EF00C1ACCC6F474581FD5C8C2240D47C9A7BFD23F`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，720,912 B（2026-12-21 12:53:15），SHA256 `EEEACFC0480D774A4E8ED6924CA7441D6297C43CF163186BD6C3AE9030330966`；60 项，包内 DLL 哈希一致，`uplugin` VersionName=1.0.10 / Version=110 / Installed=true。
- 备注：未改动 `D:\bug\U100`；未触碰 GitHub；未在编辑器中实际运行验证。

## 2026-12-21 记录 #51 — 名字归类（灯光层）说明文字按指定两条文案

- 需求（用户 m09966）：说明文字改为：`1、名字中含有“规则”的灯光（点光/聚光/面光/平行光/天光）算进灯光层`；`2、同一个灯可以被归入多个灯光层`。
- 修改（`SCGLightingScanAndDetail.cpp` `MakeLightingNameRuleArea` 的 `LightNameRuleHint`）：删去上一版括号里的补充说明（「名称中任意位置包含规则文字即可…」），只保留用户指定的两行文案（斜杠两侧无空格，句末无标点）。
- 逻辑未改（仍为 `Contains` 包含匹配）。
- 版本：1.0.8 → 1.0.9（Version 109，打包脚本自增）。
- 编译：`Build.bat Test_ProjectsEditor Win64 Development` 成功（4 action，16.61 秒）；DLL 1,601,024 B（2026-12-21 12:47:01），SHA256 `26D62D31EC94E5295850D656FC26CE444FC8F88A44A06708BAA82A935F478482`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，719,583 B（2026-12-21 12:47:09），SHA256 `64EAE152019986762F239D3CB589F9D050E6013C6D3F18BF36CA63D559E0648C`；60 项，包内 DLL 哈希一致，`uplugin` VersionName=1.0.9 / Version=109 / Installed=true。
- 备注：未改动 `D:\bug\U100`；未触碰 GitHub；未在编辑器中实际运行验证。

## 2026-12-21 记录 #50 — 名字归类规则改为真正的「包含」匹配

- 需求（用户 m09880）：「要的是真正的“包含”匹配」。
- 匹配（`CGEditorHelpers.h`）：`LightNameMatchesPrefix` 改名 `LightNameMatchesRule(const AActor* Actor, const FString& Keyword)`，`StartsWith` → `Contains(..., ESearchCase::IgnoreCase)`：`ActorLabel` 或对象名任意位置包含规则文字即命中（仍去掉前后空格，空文字不命中）；`ActorMatchesLightNameRule` / `ActorMatchesAnyLightNameRule` 调用同步。
- 数据：`FCGLightNameRule::NamePrefix` 字段名保持不变（兼容已有 `LightingData.json`），`DisplayName` 改为「名字包含」，相关注释同步（`CGLightingData.h`、`CGRenderIsolationSettings.h`）。
- 面板（`SCGLightingScanAndDetail.cpp` `MakeLightingNameRuleArea`）：输入框 `HintText`「名字前缀」→「名字包含」，`ToolTip` 改为包含语义，「添加规则」提示改为「名字包含规则文字的灯」，扫描日志去掉「按名字前缀新建」；`SCGSubmitPage.cpp` 规则清洗局部变量 `Prefix` → `Keyword`；`SCGMainWindow.h` 注释同步。
- 文档：`README.md` 第 82 / 84 / 139 行改为包含语义（名字任意位置包含规则文字即命中）。
- 版本：1.0.7 → 1.0.8（Version 108，打包脚本自增）。
- 编译：`Build.bat Test_ProjectsEditor Win64 Development` 成功（21 action，27.30 秒）；DLL 1,601,024 B（2026-12-21 12:43:53），SHA256 `AFA6BE2B7C6BCB46C26C1BDC45AAD8DCAA005FFBCF642A7A2EA584C1D5CABFDA`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，719,713 B（2026-12-21 12:44:03），SHA256 `B7142ED4AF00C7EF7FA014774CF026C5F8615E76AF6CD07B34182DE4FA7C8C8B`；60 项，包内 DLL 哈希一致，`uplugin` VersionName=1.0.8 / Version=108 / Installed=true / EngineVersion=5.6.0-43139311+++UE5+Release-5.6。
- 备注：未改动 `D:\bug\U100`；未触碰 GitHub；未在编辑器中实际运行验证。

## 2026-12-21 记录 #49 — 名字归类（灯光层）说明文字改为两条

- 需求（用户 m09844）：名字归类（灯光层）说明文字改为：1、名字中含有“规则”的灯光（点光 / 聚光 / 面光 / 平行光 / 天光）算进灯光层；2、同一个灯可以被归入多个灯光层。
- 修改（`SCGLightingScanAndDetail.cpp` `MakeLightingNameRuleArea` 的 `LightNameRuleHint`）：改为两行 `1、名字中含有“规则”的灯光（点光 / 聚光 / 面光 / 平行光 / 天光）算进灯光层（规则为名字前缀，按开头匹配、不区分大小写，同时比对 ActorLabel 与对象名）；\n2、同一个灯可以被归入多个灯光层。`
- 说明：匹配逻辑未改（仍为名字前缀开头匹配 `StartsWith`）；文字里的“面光”对应 `ALight` 的矩形光（RectLight）。
- 版本：1.0.6 → 1.0.7（Version 107，打包脚本自增）。
- 编译：`Build.bat Test_ProjectsEditor Win64 Development` 成功（4 action，18.18 秒）；DLL 1,601,024 B（2026-12-21 12:41:21），SHA256 `F66559A445E83516E6A1A51807478466DA5E918DF96764B14F849080D20E2F10`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，719,379 B（2026-12-21 12:41:29），SHA256 `238B8212EB8985B5F2DCA2940D88485B54E39AC4303405B021433AFDE1B1BDE0`；60 项，包内 DLL 哈希一致，`uplugin` VersionName=1.0.7 / Version=107 / Installed=true。

## 2026-12-18 记录 #48 — 名字归类规则：按名字前缀把灯算进指定灯光层

- 需求（用户 m09509 / m09510）：按「名字里带某个前缀的灯也算进某层」的逻辑添加匹配规则。
- 数据（`CGLightingData.h`）：新增 `FCGLightNameRule { NamePrefix, LayerName }`；`FCGSmallQueue::LightNameRules`（写入 `LightingData.json`，旧数据缺省为空）。
- 匹配（`CGEditorHelpers.h`）：`IsLightActorForNameRule`（`ALight` 点光 / 聚光 / 矩形光 / 平行光 + `ASkyLight` 天光）、`LightNameMatchesPrefix`（`GetActorLabel()` 或 `GetName()` 不区分大小写、StartsWith）、`ActorMatchesLightNameRule` / `ActorMatchesAnyLightNameRule`、`IsReservedLightLayerName`（Color / EmissiveAll / 自发光通道不能当目标）。
- 扫描（`SCGLightingScanAndDetail.cpp::ScanSublevelsAndFolders`）：第二遍扫描灯，命中规则的灯按目标层（大小写不敏感归并到已有层名）计入 `ActorCount`；目标层没有任何文件夹成员时按规则新建这一层（大文件夹取该灯原来的 `_Light` 大文件夹）；同一盏灯已被文件夹计入同一层时不重复计数，可被多条规则归入多个层。日志补充新建层数。
- 运行时（`CGRenderIsolationSettings.h` / `CGFolderIsolationSetting.cpp`）：`UCGFolderIsolationSetting::LightNameRules`；`CollectHidden` 里 `bFolderLayer = IsLightLayerFolderPath(Folder)`、`bNameRuleLight = ActorMatchesAnyLightNameRule(...)`，任一成立即算灯光层物件（参与隐藏判定）；普通 / Color 模式目标层匹配 = 文件夹匹配 **或** `ActorMatchesLightNameRule(Actor, LightNameRules, Target)`；EmissiveAll / 自发光通道模式照旧全隐藏。
- 提交（`SCGSubmitPage.cpp::ApplyIsolationSettings`）：把规则去空、过滤固定层、层名归并后写入 `FolderSetting->LightNameRules`；日志补充规则条数。
- UI（`SCGLightingScanAndDetail.cpp::MakeLightingNameRuleArea` / `SCGMainWindow.h`）：Lumen / 路径追踪模板在灯光拆解面板底部新增可折叠区「名字归类（灯光层）」——每行「前缀输入框 → 归入 → 目标灯光层下拉 → 删除」，「添加规则」默认指向第一个普通灯光层；目标层为现有普通灯光层（有 Actor）的下拉。提交前缀 / 选层 / 删除后 `RefreshAfterLightNameRuleChanged`：保存，关卡已指定就立即调用 `OnScanLightingClicked` 重扫并重建详情。
- 兼容：AOV / ID 不显示、不使用规则；旧 `LightingData.json` 无需迁移。
- 版本：1.0.5 → 1.0.6（Version 106，打包脚本自增）。
- 编译：`Build.bat Test_ProjectsEditor Win64 Development` 成功（21 action，50.77 秒）；DLL 1,601,024 B（2026-12-18 18:16:46），SHA256 `8B5BA12513DD2A65AD917E5D3B65CCCB7F9C13587984DB93FE159553F959C1E5`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，719,414 B（18:17:01），SHA256 `EE5A1AA5EDC802008A7F6D3793B8A61320E0AD31D17A2DB4B54882EA4017D90A`；60 项，不含 Backup；包内 DLL 哈希一致，`uplugin` VersionName=1.0.6 / Version=106 / Installed=true / EngineVersion=5.6.0-43139311+++UE5+Release-5.6。
- 备注：未改动 `D:\bug\U100`；未触碰 GitHub；未在编辑器中实际运行验证。

## 2026-12-18 记录 #47 — 角色四态不再向 AttachChildren 传播可见性（方案 1：改 5 处布尔值）

- 需求（用户 m09440）：方案 1 —— 只改 5 处布尔值，让四态（可见 / 仅阴影 / 隐藏 / 坚持）只作用于角色自身组件，挂在角色插槽上的灯不再被连带隐藏 / 显示。
- 改动：`CGCharacterVisibilitySetting.cpp` 的 `ApplyToComponent` 5 处 `SetVisibility(..., true)` 第二参改为 `false`（`NoPropagation`）：Mode 3 坚持（`true, false`）、Mode 2 隐藏（`false, false`）、Mode 1 仅阴影（`false, false`）、默认可见（`true, false`），以及 `TeardownForPipelineImpl` 复位（`true, false`）。新增一行注释说明「只作用于角色自身组件、不向 AttachChildren 传播」。
- 副作用：其它附着子 Actor（武器 / 道具等）不再跟随角色四态，需要各自单独设状态。
- README：隔离机制表 `UCGCharacterVisibilitySetting` 行补充「只改角色自身组件、`NoPropagation`、附着灯保持各自状态」说明。
- 版本：1.0.4 → 1.0.5（Version 105，打包脚本自增）。
- 编译：UE 5.6 `Build.bat Test_ProjectsEditor Win64 Development` 成功（4 action，555.8 秒）；DLL 1,551,872 B（2026-12-18 17:49:07），SHA256 `E73EE9BC20B07240D56E904D7DB5BD5CD59D401C932A36087F3BEA7C1D22F1C4`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，695,881 B（2026-12-18 17:49:29），SHA256 `28533244BC466D2EE46A80D436579C046B9DD137B94ECEA18680FF1C69C28770`；60 项（比上一版多 `AGENTS.md`），不含 `Backup`；包内 DLL 哈希与本地一致，`uplugin` VersionName=1.0.5 / Version=105 / Installed=true / EngineVersion=5.6.0-43139311+++UE5+Release-5.6。
- 备注：未改动 `D:\bug\U100`；GitHub 未触碰，仅本地提交。

## 2026-12-18 记录 #46 — 文件夹开关（Lumen / 路径追踪）说明文字改为 1~4 分条

- 需求（用户 m09040）：把「文件夹开关（灯光层）」在 Lumen / 路径追踪模板下的说明文字改为 4 条：
  1、只检测 _Light 结尾的大文件夹（大文件夹下必须拥有子文件夹）。
  2、子文件夹不限命名；子文件夹下没有 Actor 时不显示，也不参与渲染。
  3、Color层（启用后默认渲染 _Light 下全部子文件夹）
  4、EmissiveAll层（启用后保留全部自发光通道，渲染时去掉 _Light 下全部子文件夹）
- 修改：`SCGLightingScanAndDetail.cpp` 的 `MakeLightingFolderArea` 中 `LOCTEXT("FolderHint", ...)` 替换为上述 4 行（以 `\n` 分行显示）；AOV / ID 的说明文字不变。README 第 77 行说明同步。
- 版本：1.0.3 → 1.0.4（Version 104，打包脚本自增）。
- 编译：`Build.bat Test_ProjectsEditor Win64 Development` 成功；DLL 1,551,872 B（2026-12-18 13:57:00），SHA256 `82942C006FC87CC90A358B4A42FC7813B547DC4A85134A6F6C2D68F6FC903809`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，694,508 B（13:57:10），SHA256 `4308C822485914424D6D68D43D794FDCDCF4666347FED422222699776C821C21`；59 项，包内 DLL 长度一致，`uplugin` VersionName 1.0.4。

## 2026-12-18 记录 #45 — 角色可见性：生成类绑定取 Possessable 名；隔离只按 ActorLabel / GetName 匹配

- 需求（用户 m08916 / m08955）：角色可见性扫描改为「生成类绑定直接取 Possessable 名」；隔离匹配改为「ActorLabel / GetName 精确匹配，去掉资产名候选」。
- 扫描（`SCGLightingScanAndDetail.cpp`）：新增 `IsSpawnBinding(Sequence, BindingGuid, Spawnable)`——旧式 `FindSpawnable` 命中，或 `Sequence->GetBindingReferences()->GetReferences(Guid)` 中 `CustomBinding->IsA<UMovieSceneSpawnableBindingBase>()`（UE5.6 的 `MovieSceneSpawnableActorBinding`：「转为可生成」后 `FindSpawnable` 为空）。生成类绑定的显示名直接取 `Possessable->GetName()`（运行时演员 Label / 对象名都由它生成）；旧式 Spawnable 没有 Possessable 时仍走 `ResolveBindingDisplayName` 回退链（演员 Label → 模板演员 Label → possessable 名 → spawnable 名 → 绑点名）；普通 possessable（绑定关卡已放置演员）保持 BoundActor Label。新增 include `MovieSceneBindingReferences.h`、`Bindings/MovieSceneSpawnableBinding.h`。
- 隔离（`CGCharacterVisibilitySetting.cpp::CollectComponents`）：候选名只保留 `Actor->GetActorLabel()` 与 `Actor->GetName()`——先 Label 再对象名、全名大小写不敏感匹配、结果不受 `TMap` 遍历顺序影响；不再用 `SkeletalMeshAsset / GroomAsset / StaticMesh` 资产名候选（修复共用网格资产 `gspv_luofengchun` 的两个骨骼互相误伤）。
- 兼容性：旧存档 `LightingData.json` 中按旧名字（模板 Label / 资产名）存的行对不上名字会被丢弃并重置为 Visible，需重新扫描后在各 queue 里重设一次隐藏状态。
- README 同步更新（扫描名字规则、隔离第 3 条）。
- 版本：1.0.2 → 1.0.3（Version 103，打包脚本自增）。
- 编译：`Build.bat Test_ProjectsEditor Win64 Development` 成功；DLL 1,551,872 B（2026-12-18 13:18:34），SHA256 `29E4B62FB4092C8ACB158265EBE6778F66675C2062BFBC08D78ACFB28903BBE1`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，694,502 B（13:18:42），SHA256 `F8830B81EDE222B054FA20EFB5A066F32D693CB96A34A3585D67D989D3201EF2`；59 项、不含 Backup；包内 DLL 哈希一致，`uplugin` 为 Installed=true / VersionName 1.0.3 / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。

## 2026-12-17 记录 #44 — 自发光通道分层：EmissiveAll + 每个 Emissive* 标量参数一个通道层

- 需求（用户 m08038 / m08039）：材质参数集里所有名字以 `Emissive` 开头的标量参数各算一个「自发光通道」；删除旧的 `Emissive01`，`Emissive00` 改名 `EmissiveAll`（只保留这一个固定的「全通道」自发光层），其余按 m08038 方案实现。
- 数据（`CGLightingData.h`）：`ECGLightLayerKind` 增加 `EmissiveChannel`；`FCGLightFolderState` 增加 `ParameterName`；`FCGSmallQueue` 增加 `EmissiveChannels`（扫描到的通道表）。注释同步。
- 扫描 / 固定层（`CGEditorHelpers.h`）：新增 `ScanEmissiveChannels()`（取 `UMaterialParameterCollection::GetScalarParameterNames()` 里以 Emissive 开头的标量参数，忽略大小写，保持参数集顺序）；`EnsureSpecialLightFolders(Folders, Channels)` 生成 Color / EmissiveAll / 每个通道的 EmissiveChannel 层 / 普通层（旧 `Emissive00` → `EmissiveAll` 保留勾选，`Emissive01` 丢弃）。三处调用（`SCGLightingPage.cpp` 的 `LoadLighting` / `OnAddLightingQueueClicked`、`SCGLightingScanAndDetail.cpp` 的扫描同步）改传 `Queue.EmissiveChannels`。
- 面板（`SCGLightingScanAndDetail.cpp` / `SCGMainWindow.h`）：新增 `RefreshEmissiveChannels()`——每次重建灯光拆解面板时、以及换了材质参数集时重扫通道表并补齐/移除通道层；换 MPC 时延迟一帧重建详情视图。面板提示文字更新；`CGSceneEmissiveObject.h` 注释 / ToolTip 更新。
- 提交（`SCGSubmitPage.cpp`）：`ApplyIsolationSettings` 把 `EmissiveChannel` 当作 `EmissiveNone`（隐藏所有 `_Light` 演员）；`ApplyEmissiveSetting` 改为生成 `FCGEmissiveOverride` 参数表：普通灯光层 / Color 勾了屏蔽 → 全通道 0，未勾 → 不写任何自发光参数；`EmissiveAll` → 全通道 1；通道层 → 自己 1、其余 0；旧数据无通道表回退到单个 `Emissive` 标量。
- Setting（`CGRenderIsolationSettings.h` / `CGEmissiveSetting.cpp`）：`UCGEmissiveSetting` 的 `Value` 换成 `Overrides`（`FCGEmissiveOverride{ParameterName, Value}`）参数表；`Apply()` 整表脏检查后逐个写 MPC（参数在材质参数集里不存在则跳过并 Warning）；`TeardownForPipelineImpl` 按 `GetScalarParameterDefaultValue` 恢复材质参数集里的默认值（不再硬编码 1.0）。
- README 同步更新（其他设置、固定层 / 自发光通道说明、提交矩阵、隔离机制表）。
- 构建：`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（21 action，总执行 337 秒）。
- 构建 DLL：`Binaries/Win64/UnrealEditor-CGRenderManager.dll`，1,552,896 字节，2026-12-17 23:35:58，SHA256 `52296f89bc65104149d9b9cca8304695e035c8ccea449fe9837c0d951b05c32c`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，693,437 字节，2026-12-17 23:36:06，SHA256 `1b19309125e9d685bd410ed1775e1844fac11d09714de80b4631d2543f3a28c9`（59 条目，包内 `VersionName=1.0.2`、`Version=102`、`Installed=true`、`EngineVersion=5.6.0-43139311+++UE5+Release-5.6`）。
- 备注：未改动 `D:\bug\U100`（只改源码工程并出包）；`.uplugin` 版本由打包脚本自动从 1.0.1 升到 1.0.2。

## 2026-12-12 记录 #43 — 工程迁移到 D:\Plugin_Develop（源码 / 发布包新位置）

- 需求（用户 m07886）：源码插件位置改为 `D:\Plugin_Develop\Test_Projects`，发布包位置改为 `D:\Plugin_Develop`。
- 变更：
  - 文档路径全部更新：`Tools/PACKAGING.md`（示例、命令、约定）、`README.md`（团队约定行）、`VERSIONS.md` 顶部固定发布路径；历史记录保持原样。
  - 迁移后从新工程路径重新编译：`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（31 action，395 秒），`Intermediate` 里的旧绝对路径已由 UBT 重新生成。
  - 用 `-NoBump` 重新打包（纯迁移、无代码改动，版本保持 1.0.1）。
- 构建 DLL：`Binaries/Win64/UnrealEditor-CGRenderManager.dll`，1,532,416 字节，2026-12-12 17:29:43，SHA256 `22c83b5e15d447c5939ba1272c3c5bd932d56e52f6589922ebce4cd76fa740ec`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，682,881 字节，2026-12-12 17:29:51，SHA256 `239b3e483130e45edfb535c9319495bd60049fe9accf94be91d59d2d06197486`（59 条目，包内 `VersionName=1.0.1`、`Installed=true`、`EngineVersion=5.6.0-43139311+++UE5+Release-5.6`）。
- 安装：`D:\bug\U100\Plugins\CGRenderManager`（编辑器已关闭，覆盖 DLL，校验一致）。
- 备注：旧位置 `D:\Test_Projects` 已不存在；插件目录里的 `.git` 随目录一起迁移，仓库可继续本地提交（GitHub 发布仍暂停）。

## 2026-12-12 记录 #42 — 面板版本号改为 1.0.1，打包自动迭代版本号

- 需求（用户 m07751）：面板版本号改成 1.0.1；后续每次修改/打包自动迭代版本号，并同步到面板。
- 修改：
  - `CGRenderManager.uplugin`：`VersionName` 由 `1.0.0` 改为 `1.0.1`，整数 `Version` 改为 `101`。
  - `Tools/PackagePrecompiled.ps1`：新增 `-NoBump`；默认每次打包把 `.uplugin` 的补丁号 +1，同时写回整数 `Version = 主*100 + 次*10 + 修订`；写文件保持 UTF-8 带 BOM。
  - `Tools/PACKAGING.md` 新增 3.4「版本号（面板显示的就是它）」；`README.md` 版本行改为 1.0.1。
- 面板同步：`SCGMainWindow.cpp` 的 `GetPluginVersionString()` 直接读 `.uplugin` 的 `VersionName`（无缓存、无第二份拷贝），打包后重启编辑器或重开面板即显示新版本号，无需改代码/重新编译。
- 验证：去掉 `-NoBump` 测试一次，输出 `1.0.2 -> 1.0.3`（自增生效）；随后把版本改回 1.0.1 并用 `-NoBump` 出包。
- 构建：无代码改动，未触发编译。
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，682,569 字节，2026-12-12 11:11:16，SHA256 `40e0af9b30495774c5a92cb96f3baf4f2d9030b322a7b2b5acea66349d2fad75`（包内 `VersionName=1.0.1`、`Installed=true`、`EngineVersion=5.6.0-43139311+++UE5+Release-5.6`）。
- 安装：`D:\bug\U100\Plugins\CGRenderManager`（DLL 未变，1,532,416 / `1c935fb5…`；`.uplugin` 版本改为 1.0.1，保留 Installed/EngineVersion）。

## 2026-12-12 记录 #41 — ID 独立设置面板「其他设置 （ID）」

- 需求（用户 m07640）：ID 模板要有独立设置面板，含 ID 类型（Full / Material / Actor / ActorWithHierarchy / Folder / Layer）；ID 模式下材质参数集与「屏蔽灯光层自发光」整体隐藏，提交时也不写材质参数集。
- 修改：
  - 数据：`CGLightingData.h` 的 `FCGSmallQueue` 增加 `IDIdType`（与 `AOVIdType` 独立保存）。
  - 面板对象：`CGSceneEmissiveObject.h` 增加 `bIDMode` 与 `IDIdType`（`DisplayName="ID 类型"`）。
  - 面板：`CGSceneEmissiveCustomization.cpp` 改为三分支——AOV 显示「其他设置 （Aov）」、ID 显示「其他设置 （ID）」、其余显示「其他设置」；ID 分支隐藏材质参数集 / 屏蔽灯光层自发光，只保留 ID 类型与累加器包含透明度。
  - 同步：`SCGLightingScanAndDetail.cpp` 的 `SyncSceneEmissiveFromQueue` / `OnSceneEmissiveChanged` 同步 `bIDMode` 与 `IDIdType`。
  - 提交：`SCGSubmitPage.cpp` 的 `ApplyAOVIdSetting` 改名为 `ApplyObjectIdTypeSetting`，AOV 队列写 `AOVIdType`、ID 队列写 `IDIdType`（`MoviePipelineObjectIdRenderPass.IdType`）。
- README 同步更新（其他设置 （ID）、提交规则、累加器说明）。
- 构建：`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（21 action，24.66 秒）。
- DLL：`UnrealEditor-CGRenderManager.dll`，1,532,416 字节，2026-12-12 11:06:26，SHA256 `1c935fb569cfe70c50518753d27afe04b120dc416ab770d844f2a5aa467608a7`。
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，682,108 字节，2026-12-12 11:06:41，SHA256 `1ad3ff52fe71b45c1e2619dfe174ddd40288e68bc018a4146f6919d72ce32723`。
- 安装：`D:\bug\U100\Plugins\CGRenderManager`（编辑器已关闭，覆盖安装，DLL 校验一致）。

## 2026-12-12 记录 #40 — 新增 ID 模板 + AOV/ID 独立灯光层开关（每层一个 Job）

- 需求（用户 m07239）：配置模板增加第 4 个 `MoviePipelinePrimaryConfig` 选择器（ID）；小队列模板选项同步为 Lumen / 路径追踪 / AOV / ID；预设 ▾ 增加 FX（顺序 Scene / Characters / Prop / Aov_All / FX）；AOV 固定层扩为 AOV/AOV1/AOV2/AOV3（默认只开 AOV）；ID 使用完全独立的模板与数据、不扫描 `_Light` 子文件夹，固定层 ID1~ID4（默认只开 ID1）；AOV/ID 每勾选一层生成一个独立 Job。
- 修改：
  - 模板：`CGRenderSettingsData.h` 增加 `ECGRenderTemplateType::ID`、`FCGRenderSettings::IDTemplate`；`CGConfigTemplatesObject.h` 增加 `IDConfig`；`CGConfigTemplatesCustomization.cpp` 增加 `AddProperty`；`CGRenderSettingsStore.cpp` 的 `TemplateTypeFromInt`（3→ID）与 `NormalizeSettings`（循环 4 种）同步；`SCGSettingsPage.cpp` 增加 ID 的 `SyncTemplatesObjectFromSettings` / `SyncSettingsFromTemplatesObject` 分支。
  - 数据：`CGLightingData.h` 增加 `ECGQueueTemplate::ID`、`ECGLightLayerKind::ID`、`FCGSmallQueue::{IDSublevels, IDLightFolders, IDActors}`。
  - 固定层：`CGEditorHelpers.h` 用 `RebuildFixedLightFolders` 统一实现，`EnsureAOVLightFolders` 固定 AOV/AOV1/AOV2/AOV3、`EnsureIDLightFolders` 固定 ID1~ID4；新增 `IsIDTemplate` / `IsSeparateDataTemplate`。
  - 灯光拆解：`SCGMainWindow.h` 的 `FCGLightingDetailView` 增加 `bID`，扫描/同步接口由 `bool bAOV` 改为 `ECGQueueTemplate`；`SCGLightingScanAndDetail.cpp` 三套数据各自扫描与同步，区域标题/展开状态键增加 ID 版本（`角色可见性（ID）`、`文件夹开关（ID）`、`关卡开关（ID）`），AOV/ID 均不扫描 `_Light` 子文件夹；`SCGMainWindow.cpp` 模板下拉增加「ID」；`SCGLightingPage.cpp` 模板映射/显示增加 ID，预设顺序改为 Scene / Characters / Prop / Aov_All / FX。
  - 提交：`SCGSubmitPage.cpp` 的 `ApplyIsolationSettings` / `ApplyOutputSettings` 由模板推导 AOV/ID（AOV/ID 不做文件夹隔离、不写材质参数集与自发光），子关卡/角色按各自数组取；`OnGenerateMRQJobs` 增加 ID 空数据警告，AOV/ID 层数组分别生成 Job。
- README 同步更新（模板选择器、预设、模板区分、固定层、提交与输出规则）。
- 构建：`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（22 action，322 秒）。
- DLL：`UnrealEditor-CGRenderManager.dll`，1,530,368 字节，2026-12-12 10:55:34，SHA256 `dd980d9c37e92e9cc125456f76bbd6e0cc2a230eda367c0a3c9ca030299c6c52`。
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，681,687 字节，2026-12-12 10:55:47，SHA256 `c6af4968680db36832f25f87a319d4d80df36b9804050c04c55ef31a92e05b9d`。
- 安装：`D:\bug\U100\Plugins\CGRenderManager`（编辑器已关闭，覆盖安装，DLL 校验一致）。


## 2026-12-11 记录 #39 — 扫描把「静态网格演员」纳入角色

- 需求：AOV 用的 Plane / 替代物件就是 StaticMeshActor，之前扫描只认 Skeletal / Groom / GeometryCache，这类绑定被滤掉，用户要求把静态网格演员也当成角色扫进来。
- 修改：`SCGLightingScanAndDetail.cpp` 的 `IsCharacterClass()` 增加 `Class->IsChildOf(AStaticMeshActor::StaticClass())`（新增 `#include "Engine/StaticMeshActor.h"`）；`README.md` 角色判定说明补充 `StaticMeshActor`。
- 构建：`Test_ProjectsEditor` Win64 Development，Succeeded（15 action，87 秒）。
- 产物：`Binaries/Win64/UnrealEditor-CGRenderManager.dll`，1,522,688 字节，2026-12-11 21:44:00，SHA256 `e680c4126f91a662719a69962e35b17f1b917628ad0f2f3d643d2538ea330633`。
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，678,458 字节，2026-12-11 21:44:39，SHA256 `5ba47598311ad676c9d5c1f17bef697787e4bd86be087cae2c6531a587cb5445`。
- 安装：`D:\bug\U100\Plugins\CGRenderManager`（编辑器已关闭，直接覆盖 Binaries）。

## 2026-12-11 记录 #38 — 角色可见性匹配改为「全名」，修复同名前缀物体被误隐藏

- 现象：在 Seq 里把 `hongzhi` 设为隐藏后，场景里 `hongzhi1`、`hongzhi01`、`hongzhi99` 等名字以 `hongzhi` 开头的物体也被一起隐藏。
- 根因：`CGCharacterVisibilitySetting.cpp` 的 `CollectComponents()` 在精确名没命中后会走兜底前缀匹配 `Candidate.StartsWith(Pair.Key)`，任何以该名字开头的演员/组件都会被套用同一个状态。
- 修改：删除前缀兜底，改为遍历 `ActorModes` 做**大小写不敏感的全名匹配**（`Candidate.Equals(Pair.Key, ESearchCase::IgnoreCase)`）；候选名来源不变（演员 Label、Actor Name、骨骼网格资产名、Groom 资产名、静态网格资产名）。
- 影响：只有名字完全一致的演员会被作用；PIE 中 spawnable 演员的 Label 与 Seq 绑定名一致，正常情况仍能命中。
- README：角色可见性说明改为「全名匹配（大小写不敏感），不做前缀匹配」。
- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,522,688 字节，2026-12-11 20:06:39，SHA256 `4E6CE94438CA910763826FBD10FB3786140D952078510697497AE71BA6E762A2`
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，678,245 字节，2026-12-11 20:06:50
  - SHA256 `18E221EB3EA008F5DD38C93A523C88767418831CE8923E1DF97983FF777C1890`

## 2026-12-10 记录 #37 — 备份目录规范 + UI 去重

- 目的：按用户要求把配置备份统一放到 `Config/CGRenderManager/backup/`，并收敛 UI 层重复代码。
- 修改：
  1. `CGEditorHelpers.h` 的 `SaveJsonAtomically()`：`.bak` 由“与配置文件同目录”改为 `Config/CGRenderManager/backup/<文件名>.bak`（自动创建目录，四类配置统一）；临时文件仍在原文件旁。
  2. `SCGMainWindow.cpp`：抽出 `MakePluginDetailsViewArgs()`，四个 `IDetailsView`（输出/配置模板/场景其他设置/灯光改名）不再各复制一份 `FDetailsViewArgs` 配置。
  3. `SCGLightingScanAndDetail.cpp`：新增 `ApplyBulkActorVisibility()` 与 `MakeActorStateButton()`；“全部可见/全部仅阴影/全部隐藏/全部坚持”四个批量按钮收敛为一个 `MakeBulkButton` 局部工厂，角色行四个状态按钮收敛为 `MakeActorStateButton`，点击与高亮逻辑只保留一份。
  4. `SCGShotsPage.cpp`：新增 `MakeShotFrameModeButton()`，“默认模式/起始帧结束帧/关键帧”三个按钮共用同一套高亮与切换逻辑。
  5. `SCGLightingPage.cpp`：`SCGQueueDropArea::OnDrop` 里两条语句挤在同一行的格式问题修复（行为不变）。
- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,522,688 字节，2026-12-10 20:18:02，SHA256 `CDC6E33C91BCCE82FEBC271203120459FEB73BEE036CDF96119F6380FCCCF305`
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，678,235 字节，2026-12-10 20:18:17
  - SHA256 `F4E3C567C967B1AF90DCB52165B18D220D1696E805E0546940EEBBD865A880A3`
  - 59 个条目；`.uplugin` 为 `Installed: true`、`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与构建产物 SHA 一致。
- README：三处数据存储说明改为 `Config/CGRenderManager/backup/*.bak`。

## 2026-12-10 记录 #36 — P0：镜头改号迁移 + 配置原子保存

- 目的：按代码审查的 P0 清单处理两项数据安全问题；复制小队列去重按用户要求不做。
- 修改：
  1. 镜头改号迁移：`SCGShotsPage.cpp` 的 `MakeShotNumberField` 改编号时，把 `LightingQueues` 里旧编号的队列整体迁移到新编号（`Find` → `Remove` → `FindOrAdd + Append`，写回 `LightingData.json`，日志记录迁移条数）。改回旧编号不会再“复活”旧数据，也不会丢失原队列配置。
  2. 配置原子保存：`CGEditorHelpers.h` 新增 `SaveJsonAtomically()` —— 先写 `<文件>.tmp`，旧文件复制为 `<文件>.bak`，最后 `IFileManager::Move` 整文件替换；失败清理临时文件。`CGLightingStore`、`CGShotStore`、`CGRenderSettingsStore`、`CGUIState` 的保存全部改走该函数（统一 UTF-8 无 BOM）。
- README：镜头管理补充「改号迁移」说明；三处数据存储说明补充 `.bak` 备份。
- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,547,776 字节，2026-12-10 20:04:37，SHA256 `516F203067D370040CC3EE5025EFCDEC87702524DF26387088ED546A3837FDD7`
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，683,293 字节，2026-12-10 20:05
  - SHA256 `00E1F1D32B380E729A929A8071F2DDD8764E464E6DEF55C79F67FD80D3E5B0D1`
  - 59 个条目；`.uplugin` 为 `Installed: true`、`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与构建产物 SHA 一致。
- 未做：`Load` 失败可见（返回值 + UI 提示 + 坏文件另存）本轮不涉及，按用户要求暂缓。

## 2026-12-10 记录 #35 — UE 5.5 预编译包（v1.0.0）

- 用途：给客户提供 v1.0.0 的 UE 5.5 预编译包。
- 编译环境：UE_5.5（BuildId 37670630），临时工程 `D:\Test_Projects_55`（复制 Source/Config 与 5.6 工程的插件源码，`EngineAssociation` 5.5）。
- 编译：`UnrealEditor-CGRenderManager.dll` 1,502,208 字节，2026-12-10 13:01:40，SHA256 `7EDEBF25EA2702AB90661A2BB04F9864C2B640958DECF5F6BA4D80A95A884430`。
- 打包：`Tools\PackagePrecompiled.ps1 -EngineRoot "C:\Program Files\Epic Games\UE_5.5" -OutputZip D:\CGRenderManager_Precompiled_5.5.zip`
  - `CGRenderManager_Precompiled_5.5.zip`，672,661 字节，2026-12-10 13:01:47
  - SHA256 `F8C20054A34C7492312130EDFB953FA1BD6253CB6586435676EA1667748A83E2`
  - `.uplugin`：`EngineVersion 5.5.0-37670630+++UE5+Release-5.5`、`Installed: true`，无 pdb。
- GitHub Release：v1.0.0 tag 的 Release 被 GitHub 不可变规则锁定（无法追加/修改附件），改用 tag `v1.0.1` 承载同一版本内容（标题仍为 v1.0.0），附件含 5.6.1 包、5.5 包与源码包。

## 2026-12-10 记录 #34 — 源码兼容 UE 5.5（API 版本分支）

- 背景：用户询问源码包能否用于其他 UE 版本。用 UE 5.5 引擎实际编译验证。
- 差异：UE 5.6 起 `UMovieSceneTrack::IsEvalDisabled(const bool bInCheckLocal)`、`IsRowEvalDisabled(int32, const bool bInCheckLocal)`；5.5 及更早无该参数。
- 修改：
  - `SCGLightingScanAndDetail.cpp` 的 `IsTrackDeactivated` 加 `#if !UE_VERSION_OLDER_THAN(5, 6, 0)` 分支；
  - `CGEditorHelpers.h` 增加 `#include "Misc/EngineVersionComparison.h"`。
- 验证：UE 5.5 编译通过（`Test_ProjectsEditor` Win64 Development，DLL 1,502,208 字节）；UE 5.6 编译通过、行为不变。
- 其他版本：5.4/5.3 本机引擎头文件 `ConcurrentLinearAllocator.h` 在现有 MSVC 工具链下报错（引擎环境问题）；5.7 工程级 BuildSettings 冲突，未验证。README 已新增「引擎版本兼容性」一节。

## 2026-12-10 记录 #33 — 起始帧/结束帧输入被静默丢弃（配置与界面不一致）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,546,240 字节，2026-12-10 10:57:03（SHA256 `B14C0CE5E9508D3622DA3610CAB9260AA1C41BEA4ED7CE3B0A077A6C336BCB52`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，681,023 字节，2026-12-10 10:57:12
  - SHA256 `498235485FEE5EC755687050AB5220BD24B1BF1AC92ED1723A032472D8E3B88C`
- 复现证据：U100 的 `Config/CGRenderManager/ShotData.json` 中 Shot470 为 `startFrame: 0, endFrame: 142, frameMode: 1`，而界面显示「起始帧 141 / 结束帧 142」——起始帧的输入被拒后文本框仍显示 141，数据和界面不一致。
- 根因：`SCGShotsPage.cpp` 的 `MakeShotFrameField` 在 `OnTextCommitted` 里校验「起始帧 > 结束帧」时直接 `return`，丢弃本次输入且不回写文本框。用户按「先起始帧 141（当时结束帧仍是默认 100 → 被拒）、再结束帧 142」的顺序填写，最终存下来的是 0–142，生成 Job 也就落到 0–142 而不是 141–142。
- 修复：
  - 去掉「起始帧 > 结束帧」的提交拦截（生成 Job 时 `ApplyOutputSettings` 已用 `Min/Max` 归一，顺序无关）；
  - 提交后把解析后的值 `SetText` 回写文本框，非法输入则恢复为数据里的真实值，保证界面与配置始终一致；
  - 文本框指针用 `TSharedPtr<TSharedPtr<SEditableTextBox>>` 持有，避免构造期捕获到空指针。
- 行为：起止两个字段可任意顺序填写，例如先把起始帧改成 141、再改结束帧 142，`ShotData.json` 会保存 141/142，Job 输出 141–142（结束帧内部 +1）。
- 安装：U100 编辑器（PID 13112）当时正开着占用 DLL，已启动后台任务，等编辑器退出后自动覆盖安装。

## 2026-12-09 记录 #32 — 搜索框增加「清除」按钮

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,545,216 字节，2026-12-09 19:45:56（SHA256 `DB9974E796F216EE8B659EF0398D5682D02ED2B8F413F4F1A3AAD2426111CB72`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，680,255 字节，2026-12-09 19:46:02
  - SHA256 `C0B160CF60736238D4AC28AC9198164EF9DD75CF6BA1484698612B553B8731F6`；包内 DLL 与本地一致；已覆盖安装到 U100
- 改动：
  - `SCGLightingScanAndDetail.cpp`：搜索框右侧新增「清除」按钮（6px 间距、24px 行高内），点击后清空 `LightingActorSearch`、清空输入框文本并 `RebuildLightingActorRows()` 恢复显示全部。
  - `SCGMainWindow.h`：新增 `LightingActorSearchBox`（`TSharedPtr<SEditableTextBox>`）并补充 `#include "Widgets/Input/SEditableTextBox.h"`。
- 行为：清除按钮只清搜索词，不改任何角色的可见性状态，不写配置。

## 2026-12-09 记录 #31 — 角色可见性搜索框固定 230×24

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,541,632 字节，2026-12-09 19:42:39（SHA256 `8722C37E9507F0AEF998AFB04C9FF278698BEF3E420232ADA9EBD024A3AFA8AC`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，678,748 字节，2026-12-09 19:42:48
  - SHA256 `F85825745DBC8FC49C1A775C3A14184B6B2AEBE43796261D447B1D96FE5690F4`；包内 DLL 与本地一致；已覆盖安装到 U100
- 改动：`Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp` 的 `MakeLightingActorArea`：搜索框 `SBox` 由 `WidthOverride(160.0f)` 改为 `WidthOverride(230.0f).HeightOverride(24.0f)`。

## 2026-12-09 记录 #30 — 角色可见性搜索框固定为 160px

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未运行，直接 UBT 构建）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,541,120 字节，2026-12-09 19:39:54（SHA256 `3FBC7581F91E09E8381683057A1E566E4EA5EFFE6FD99C159A203FBA85649337`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，678,775 字节，2026-12-09 19:40:00
  - SHA256 `F86B7B9C9B7C45C7E86E941A849BA9B8D1E314CE4A5E02B94F137D3B7A70D518`；包内 DLL 与本地一致；已覆盖安装到 U100
- 改动：`Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp` 的 `MakeLightingActorArea` 中，`SEditableTextBox` 外套 `SBox`，`WidthOverride(160.0f)`；搜索框不再随面板拉伸，固定 160px，「搜索：」标签与批量按钮位置不变。

## 2026-12-09 记录 #29 — 角色可见性搜索框 + 批量按钮同态高亮

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未运行，直接 UBT 构建）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,540,608 字节，2026-12-09 19:32:22（SHA256 `059D7FF8961362FFF549840A7BC5A62E9A89F277B66455B97112816E6168119E`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，678,343 字节，2026-12-09 19:32:32
  - SHA256 `119CD85E040996DD8879F152D6E3B2E13E55CABC562B96D09B405975453FEDFC`；已覆盖安装到 U100（包内 DLL 与本地一致，`Installed=true`，`EngineVersion=5.6.0-43139311+++UE5+Release-5.6`）
- 改动：
  - `Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp`：`MakeLightingActorArea` 重写为「搜索框 + 批量按钮行（独立容器 `LightingActorRowsBox`）+ 角色行」；新增 `RebuildLightingActorRows()`（只重建筛选结果，搜索框不失焦）；搜索为角色名大小写不敏感子串匹配，显示「显示 N / 共 M」；批量按钮只作用于当前筛选结果，筛选结果全部处于同一状态时对应按钮高亮（颜色与单角色四态一致）；单个角色按钮点击后仅重建行区、不再重载整页。
  - `Source\CGRenderManager\Private\SCGMainWindow.h`：新增 `LightingActorSearch`、`LightingActorRowsBox`、`LightingActorRowsActors` 与 `RebuildLightingActorRows()` 声明；`SelectLightingShot` / `SelectLightingQueue` 切换时清空搜索词。
  - `README.md`：角色可见性面板说明补充搜索框、筛选范围、批量按钮高亮规则。
- 行为说明：搜索词不持久化，切换镜头/小队列或重开面板后回到「显示全部」；AOV 面板同样适用（过滤 AOV 角色列表）。

## 2026-12-08 记录 #28 — 清理排查期诊断代码（干净构建）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器已关闭）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,522,688 字节，2026-12-08 23:16:02（SHA256 `47573B9CE0B33712469B64189C6F2E2EE3FD844265040B6FACF825594457C453`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，671,228 字节，2026-12-08 23:16:36
  - SHA256 `5C051C071275CDF0535375310BC24B6BF66D64882A88CE2769A6D3E6A4869582`；55 个条目；包内 DLL 与本地一致；已覆盖安装到 U100
- 清理内容（#24–#26 排查期临时代码，全部移除）：
  - `Source\CGRenderManager\Private\CGRenderManager.cpp`：`DumpEditorStreamingLevels` / `DumpWorldContexts` / `DumpSelectionWithMissingWorld` / `DescribeWorld` / `DumpWorldLevels` / `WriteSelectionDumpToFile` / `LogSelectionState`；`HandleEditorSelectionChanged` / `HandleSelectionChangedEvent` / `HandleElementSelectionChanged` 及 `USelection` / TypedElement 订阅；`HandleLevelAddedToWorld` / `HandleLevelRemovedFromWorld` / `HandleWorldCleanup` 及 `FWorldDelegates` 订阅；`TickSelectionWatch` / `CheckSelectionState`（0.2 秒轮询）、`TickLevelVisibilityWatch` / `CheckLevelVisibilityChanges`（0.25 秒眼睛轮询）；`BeginPIE` / `EndPIE` 世界转储；一次性 EndPIE+2s ticker
  - `Source\CGRenderManager\Public\CGRenderManager.h`：删除上述回调、ticker 句柄、`LastSelectionCount`、`LevelEyeCache`
- 保留：
  - #27 的 PIE 关卡复用修复（`CGSublevelVisibilitySetting.cpp`：`EditorWorldHasLevel` 守卫 + 单行 `保留 PIE 内存副本` 日志）；
  - `CGIsolationShared.h` 的只对 PIE/游戏世界生效的世界解析（防编辑器世界被隔离逻辑改动）；
  - 子关卡/文件夹隔离的 Setup/Teardown 作用世界日志（每个 Job 各 2 行，保留用于后续定位问题）。

## 2026-12-08 记录 #27 — PIE 世界复用编辑器关卡导致崩溃（根因修复）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器已关闭）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,560,576 字节，2026-12-08 23:01:38（SHA256 `CC2F60F16A377964A5A3151354161DBEFCC02923F1F264ED21AF02A24365A490`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，687,924 字节，2026-12-08 23:02:28
  - SHA256 `48D8D5CB3AC299E9ED580C35F6F2548B9E4433352BE272790A9FC9AB28204146`
- 根因（#26 诊断包实测抓到）：渲染时 PIE 世界是从编辑器世界复制出来的，`ApplyStreamingMethods` 把 PIE 流送对象（指向 `UEDPIE_0_` 内存包）无条件改指磁盘包路径，PIE 世界因此直接加载并复用编辑器世界里的同一个 `ULevel`。PIE 结束 `RemoveFromWorld` 把该 `ULevel` 的 `OwningWorld` 置空，编辑器世界里的子关卡全部变成「世界为空」——大纲出现灰色条目（原「灰 Shot460_Light」），点它的演员后在 `AssetSelection.cpp:164` 的 `check(ActorInfo.SharedWorld)` 崩溃。
  - 9 个眼睛位在崩溃会话中未被改动（仅启动时刷新过），崩溃前 2 分钟内的 `U100.log` 无任何插件动作。
  - `RectLight_3`（世界为空、PersistentLevel）在选中瞬间被 #26 抢记落盘，直接坐实选择集里混入了世界已销毁的演员。
- 改动（`Source\CGRenderManager\Private\CGSublevelVisibilitySetting.cpp`）：
  - `ApplyStreamingMethods` 新增编辑器世界关卡查询（`EditorWorldHasLevel`，按包名比对 `GEditor->GetEditorWorldContext().World()->GetLevels()`）；
  - 重建流送对象前加守卫：`bPiePackage && (FindPackage(nullptr, *OldPackagePath) != nullptr || EditorWorldHasLevel(磁盘包路径))` 时保留 PIE 内存副本、不改指磁盘路径，只由 `ApplyToWorld` 改加载/可见标志；
  - 新增 `#include "UObject/Package.h"`。
- 影响面：编辑器没打开关卡时（磁盘包不存在、编辑器世界无同名关卡）仍按原逻辑换成磁盘包重建，保证离屏渲染子关卡能加载，不引入上一版「画面全黑」问题。
- 复测方法：U100 打开 `Shot460_Map` → 渲染一次 → 三个眼睛应保持渲染前的状态 → 手动开 `Shot460_Chars_Light` → 点大纲里的演员，不再崩溃；`U100.log` 应出现 `保留 PIE 内存副本` 日志。

## 2026-12-08 记录 #26 — 选中瞬间抢记（多入口订阅 + 崩溃前落盘）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器开着，-NoHotReloadFromIDE）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,559,552 字节，2026-12-08 20:07:29（SHA256 `B44987B946DD964946E8F25A06043E37292372DDD0C34D3310DE6E6927810665`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，687,016 字节，2026-12-08 20:07:48
  - SHA256 `1AB245CB82E8E83FC9B6411B6258DB3EF6587D02EF76B5CE479305D08D7C7586`
  - 58 个条目；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Source\CGRenderManager\Private\CGRenderManager.cpp`：
    - 订阅 `USelection::SelectObjectEvent`（`UObject*` 形参）、`USelection::SelectionChangedEvent`、`UTypedElementSelectionSet::OnElementSelectionChanged`（签名按引擎为 `void(const UTypedElementSelectionSet*)`）；
    - 订阅 `FWorldDelegates::LevelAddedToWorld` / `LevelRemovedFromWorld` / `WorldCleanup`，记录关卡增删与清理；
    - 新增 `DescribeWorld` / `DumpWorldLevels`（世界、类型、PIE、关卡加载/可见/眼睛/当前包、`bIsBeingRemoved`）；
    - 新增 `WriteSelectionDumpToFile`（`Saved\Logs\CGSelectionDump.log`），选中即落盘，不依赖日志缓冲；
    - 新增 `LogSelectionState` / `CheckSelectionState`（0.2 秒轮询，世界为空/已失效演员优先记录），`TickSelectionWatch` 由 `SelectionWatchdogHandle` 驱动，`ShutdownModule` 移除
  - `Source\CGRenderManager\Public\CGRenderManager.h`：新增上述回调、句柄与辅助函数声明
- 目的：上一版只订阅 `SelectObjectEvent`，日志里没有命中；本次覆盖选择集所有入口（含细节面板刷新路径与 TypedElement），并改为选中瞬间同步写文件，确保在 `AssetSelection.cpp:164` 断言前拿到肇事演员与世界状态。
- 复测方法：U100 打开 `Shot460_Map` → 渲染一次 → 观察三个眼睛 → 手动开 `Shot460_Chars_Light` → 点大纲灰色演员；检查 `U100.log` 的 `[选中记录]`、`[选中变更]`、`[TypedElement]`、`[关卡增删]` 与 `Saved\Logs\CGSelectionDump.log`。

## 2026-12-08 记录 #25 — 眼睛位诊断（bShouldBeVisibleInEditor 变化记录 + 选中抢记）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器已关闭）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,542,144 字节，2026-12-08 19:52:14（SHA256 `775B2805BEDF50BB5D148FD490ED6B6717EE5B63EEFFEFE4FC68B700EDDF8D29`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，680,614 字节，2026-12-08 19:53:05
  - SHA256 `2051D6963B4D0A72F669937144B26DFD5F01A3AAC9C55D4B9BF1EE2EE8314848`
- 改动：
  - `Source\CGRenderManager\Private\CGRenderManager.cpp`：`DumpEditorStreamingLevels` 增加「眼睛=」列（`GetShouldBeVisibleInEditor()`）；新增 `CheckLevelVisibilityChanges`（0.25 秒轮询编辑器世界流送关卡的眼睛位，变化时输出 `[眼睛监视] ... 眼睛 1 → 0`，新增/消失的关卡也记录）；新增 `HandleEditorSelectionChanged`（订阅 `USelection::SelectObjectEvent`，选中瞬间先于属性面板刷新记录演员名 / 类 / 世界 / 关卡 / 外部对象 / 挂起标记，并打印此刻三条关卡的眼睛）
  - `Source\CGRenderManager\Public\CGRenderManager.h`：新增 `LevelEyeCache`（关卡路径 → 上次眼睛值）、`LevelVisibilityTickerHandle`、`SelectObjectEventHandle` 及对应成员函数
- 目的：上一版诊断的盲区是只打了运行时 `bShouldBeVisible`，看不到关卡面板的「眼睛」`bShouldBeVisibleInEditor`。这版会在眼睛位被改写的那一刻打日志，并在点中大纲死条目的同一帧打 `[选中记录]`（先于 `AssetSelection.cpp:164` 断言），从而拿到「谁改的眼睛」与「点中的死演员从哪来」。
- 复测方法：用 U100 打开 `Shot460_Map`，确认三个子关卡眼睛状态 → 渲染一次 → 对照面板 → 再点大纲里那个灰色演员。

## 2026-12-08 记录 #24 — 选择集「世界为空」守卫 + 世界上下文诊断

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,531,392 字节，2026-12-08 19:13:40（SHA256 `FF925C2686AC778F462AA261A28F57D744C2FB33E91D01D071286CC3B27B468D`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，674,670 字节，2026-12-08 19:13:48
  - SHA256 `96752EDC5D1240220E20A862C3EA68E273C13B07ED11F85298F70D56E1B3949D`
- 改动：
  - `Source\CGRenderManager\Public\CGRenderManager.h`：新增 `FTSTicker::FDelegateHandle SelectionWatchdogHandle`
  - `Source\CGRenderManager\Private\CGRenderManager.cpp`：新增 `DumpWorldContexts`（打印 `GEngine->GetWorldContexts()` 的类型 / 世界名，EndPIE 与 EndPIE+2s 各一次）与 `DumpSelectionWithMissingWorld`（每秒检查 `GEditor->GetSelectedActors()`，发现 `GetWorld()==nullptr` 的演员时输出演员名、外部对象、类、Flags、选中总数）；`StartupModule` 挂 1 秒周期的 `CGSelectionWatchdog` ticker，`ShutdownModule` 移除
- 目的：崩溃断言 `AssetSelection.cpp:164 check(ActorInfo.SharedWorld)` 的直接原因是「选择集里存在世界已为空的演员」。新包会在崩溃前把肇事演员写进 `Saved\Logs\U100.log` 的 `[选择守卫]` 行；同时确认 PIE 结束后没有残留的 PIE 世界上下文。用 U100 复现（渲染完后点 Outliner 里的灰色 `Shot460_Light` 下的演员）即可拿到肇事对象。

## 2026-12-08 记录 #23 — 编辑器世界流送状态诊断（排查「渲染完编辑器崩溃」）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未开启）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,528,832 字节，2026-12-08 18:38:51（SHA256 `15936C4E93282755BCAD84D659AA1EB57558E3D934AE1BA8CFB0F98DBBEAAEB3`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，672,592 字节，2026-12-08 18:38:58
  - SHA256 `944FA865DFAA7A82E7A70C69D5CCB0000E1A5AEBA6A6289067EC3C80046195EE`
- 改动：
  - `Source\CGRenderManager\Public\CGRenderManager.h`：新增 `BeginPIEHandle` / `EndPIEHandle`
  - `Source\CGRenderManager\Private\CGRenderManager.cpp`：新增 `DumpEditorStreamingLevels`（打印编辑器世界的流送关卡：包短名、类名、加载 / 可见 / 已加载、已加载的子关卡世界名）；`StartupModule` 挂 `FEditorDelegates::BeginPIE` / `EndPIE`，PIE 结束后 2 秒再转储一次；`ShutdownModule` 解绑
- 目的：用新包在 U100 复测后，日志里会出现 `编辑器世界（BeginPIE）/（EndPIE）/（EndPIE+2s）` 段，用来判定「渲染后三个子关卡被关闭、Outliner 多出灰色 Shot460_Light」是编辑器世界真的被改了，还是面板/选择集保留了已销毁 PIE 世界的条目。

## 2026-12-08 记录 #22 — 隔离设置只作用于 PIE 世界（排查「渲染完编辑器崩溃」）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未开启）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,522,176 字节，2026-12-08 18:22:21（SHA256 `A498CC71DD4261B94093DAD3FE280A1E995D341297C20CD1467B93BDB5FA51C6`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，669,735 字节，2026-12-08 18:22:36
  - SHA256 `66456E2FECCB3CF815E399BFB2CF2CEA73930B319155E84BCD17BB135713F64C`
- 改动：
  - `Source\CGRenderManager\Private\CGIsolationShared.h`：`ResolveIsolationWorld` 改为只返回「存活的 PIE 世界」（新增 `IsUsableIsolationWorld` = `IsValid && IsPlayInEditor`），没有 PIE 世界时返回 `nullptr`，**不再回退到编辑器世界**；新增 `DescribeIsolationWorld`（世界名 / 包路径 / WorldType / PIE 标记）用于日志
  - `Source\CGRenderManager\Private\CGSublevelVisibilitySetting.cpp`：`ApplyToWorld` / `ApplyStreamingMethods` 增加 `IsPlayInEditor` 守卫；`RefreshWorld` 在进入/退出世界时输出作用世界日志；`SetupForPipelineImpl` / `TeardownForPipelineImpl` 输出目标世界
  - `Source\CGRenderManager\Private\CGFolderIsolationSetting.cpp`：`CollectHidden` 增加 PIE 守卫；`RefreshWorld` / `Setup` / `Teardown` 日志带世界身份与恢复数量
  - `Source\CGRenderManager\Private\CGCharacterVisibilitySetting.cpp`：`RefreshWorld` 增加 PIE 守卫与作用世界日志
- 说明：崩溃断言为引擎 `AssetSelection.cpp:164 check(ActorInfo.SharedWorld)`（选择集/面板里存在世界已销毁的演员）。加固目标是排除插件把子关卡/隔离设置写到编辑器世界的可能（编辑器世界一旦被 `SetShouldBeLoaded(false)`/`FlushLevelStreaming`/`Add|RemoveStreamingLevel` 改动，子关卡会卸载、演员随关卡销毁，随后 Outliner/属性刷新即触发断言）。用 U100 重渲染后，观察日志里 `隔离世界 = ...（包 ..., 类型 2, PIE 1）` 是否始终为 PIE 世界、崩溃是否消失。

## 2026-12-08 记录 #21 — 空子文件夹不显示、也不参与渲染

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未开启）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,520,128 字节，2026-12-08 15:44:27（SHA256 `BEB6BA22684E72B2592DC9D62A9EE342DEE47F945519C841E10197B39CAA5927`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，668,006 字节，2026-12-08 15:44:32
  - SHA256 `7A558B1CD78166B82DC86DC87B432B785A0BD57EF6FE4D191FC70DCBD07342BA`
  - 58 条目（55 文件 + 3 目录）；无 `Backup` / `pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地一致
- 改动：
  - `Source\CGRenderManager\Public\CGLightingData.h`：`FCGLightFolderState` / `FCGLightSubfolderState` 新增 `int32 ActorCount = -1`（-1 = 旧数据未记录，按有 Actor 处理；0 = 空文件夹）
  - `Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp`：`ScanSublevelsAndFolders` 扫描时统计每个子文件夹的 Actor 数写入 `ActorCount`，日志输出大文件夹/子文件夹数量；`MakeLightingFolderArea` 跳过 `ActorCount == 0` 的普通层与 Color 子项；面板说明文字补充「子文件夹下没有 Actor 时不显示，也不参与渲染」
  - `Source\CGRenderManager\Private\CGEditorHelpers.h`：`EnsureSpecialLightFolders` 构建 Color 子项时只收有 Actor 的普通层，并带上 `ActorCount`
  - `Source\CGRenderManager\Private\SCGSubmitPage.cpp`：`ApplyIsolationSettings` 的候选层/Color 目标层、Job 生成循环与覆盖警告计数都跳过 `ActorCount == 0`
  - `README.md`：文件夹开关（灯光层）说明同步
- 说明：升级前的 `LightingData.json` 没有 `ActorCount`（按 -1 处理），重扫一次后空子文件夹即不再显示/渲染。

## 2026-12-08 记录 #20 — 灯光拆解页数据面板的展开/收起状态持久化

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未开启）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,517,056 字节，2026-12-08 14:36:07（SHA256 `A0DF21AFD91808DFB7830C1E03E65083EFA0E74390F5A43C7C1771CF53B3EB7A`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，665,713 字节，2026-12-08 14:36:15
  - SHA256 `F9A75113F737878665F19F15FF8809DD17FFB54146178590953C30880E3C0348`
  - 58 条目（55 文件 + 3 目录）；无 `Backup` / `pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地一致
- 改动：
  - 新增 `Source\CGRenderManager\Public\CGUIState.h` / `Private\CGUIState.cpp`：界面状态存储 `CGUIState::IsLightingAreaExpanded` / `SetLightingAreaExpanded`，写入 `<Project>/Config/CGRenderManager/UIState.json` 的 `lightingExpanded` 对象；首次访问懒加载，改动即落盘
  - `Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp`：`MakeLightingArea` 增加 `StateKey` 参数，用 `.InitiallyCollapsed(!状态)` + `.OnAreaExpansionChanged_Lambda` 记录开关；「角色可见性 /（AOV）」「文件夹开关（灯光层）/（AOV）」「关卡开关 /（AOV）」分别用 `Lighting.Actor(AOV)`、`Lighting.Folder(AOV)`、`Lighting.Sublevel(AOV)`；「选择灯光子文件夹」用 `Lighting.ColorChildren`（默认收起，其余默认展开）
  - `Source\CGRenderManager\Private\SCGMainWindow.h`：`MakeLightingArea` 声明同步
  - `README.md`：文件结构补充 `CGUIState.h/.cpp`，数据说明补充 `UIState.json`
- 说明：状态是全局的（不分镜头/小队列），切页、重建面板、重启编辑器都保持；旧版本没有 `UIState.json` 时按默认展开（「选择灯光子文件夹」默认收起）。

## 2026-12-08 记录 #19 — 角色可见性 / 角色可见性（AOV）新增「全部坚持」批量按钮

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未开启）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,505,792 字节，2026-12-08 14:23:34（SHA256 `77A1AD9746BE9679FCDC81AB783BA6360881BA2EFBADB464E19D719D204419F1`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，658,747 字节，2026-12-08 14:23:41
  - SHA256 `126E2F43C207089A2AC26877D7CEE0C96B2C002FE87984870B71B4D5774607A9`
  - 56 条目（53 文件 + 3 目录）；无 `Backup` / `pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地一致
- 改动：
  - `Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp`：`MakeLightingActorArea` 的批量按钮行在「全部隐藏」后新增「全部坚持」（LOCTEXT `AllHoldout`），把该列表全部角色置为 `ECGActorVisibility::Holdout` 并 `SaveLighting()`
  - 同一函数服务普通与 AOV 两个列表，因此「角色可见性」和「角色可见性（AOV）」同时生效
  - `README.md`：批量按钮说明同步（全部可见 / 全部仅阴影 / 全部隐藏 / 全部坚持）

## 2026-12-08 记录 #18 — 扫描角色可见性跳过「停用并禁用评估」的角色

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未开启）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,502,720 字节，2026-12-08 13:16:21（SHA256 `A40EA2C666420466CFAC2BAC38D18CC21B808F13A1E702F2F5A88541A0E19FB7`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，658,051 字节，2026-12-08 13:16:28
  - SHA256 `5D73B5A1833135BDBFDDC05ABFB3859F03525339E129C24A7A90F28C8E65A921`
  - 56 条目（53 文件 + 3 目录）；无 `Backup` / `pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地一致
- 改动：
  - `Source\CGRenderManager\Private\SCGMainWindow.h`：`FCGActorScanContext` 增加 `SkippedDeactivated` 计数
  - `Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp`：
    - 新增 `IsTrackDeactivated` / `IsBindingDeactivated`：轨道自身停用评估（`IsEvalDisabled`）或所有段所在行停用（`IsRowEvalDisabled`）都算停用；绑定的所有轨道都停用时视为「停用并禁用评估」（Spawn 轨道不计入，它只控制生成时机）
    - `CollectBoundActors`：角色判定后跳过这类绑定，不进入「角色可见性 / 角色可见性（AOV）」列表
    - 扫描日志摘要新增「停用并禁用评估 N 个」
  - `README.md`：扫描规则补充该跳过逻辑
- 说明：列表只在新一次扫描时按新规则重建；已有 `LightingData.json` 里的角色需要重新扫描才会移除。

## 2026-12-08 记录 #17 — 角色可见性列表按名称 A-Z 排序

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器开着，`-NoHotReloadFromIDE`）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,500,672 字节，2026-12-08 12:59:41
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，656,580 字节，2026-12-08 12:59:58
  - SHA256 `C12D242AB328920AEA088C9369EB9CA326721E84A568F1042BFED9A5889D5009`
  - 56 条目（53 文件 + 3 目录）；无 `Backup` / `pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地一致（`65CFF477…`）
- 改动：
  - `Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp`：
    - `SyncActorStates`：同步后按 `ActorName` 大小写不敏感 A-Z 排序，扫描结果与 `LightingData.json` 均按名称有序；
    - `MakeLightingActorArea`：构建列表前对当前数组做一次同样的排序，兼容升级前的旧数据（无需重扫也能看到有序列表）。
  - `README.md`：角色可见性说明补充「按 Actor 名称 A-Z 排列」。

## 2026-12-08 记录 #16 — 兼容「层文件夹本身以 _Light 结尾」的命名

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器开着，`-NoHotReloadFromIDE`）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,497,088 字节，2026-12-08 11:54:15
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，654,643 字节，2026-12-08 11:54:54
  - SHA256 `F248191FBD9B9CD921093AC98441EC88BDA0A6AE2F07873152F9CE0FFF64FDB8`
  - 56 条目（53 文件 + 3 目录）；无 `Backup` / `pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地一致（`82FC24B4…`）
- 改动：
  - `Source\CGRenderManager\Private\CGEditorHelpers.h`：`IsLightLayerFolderPath` 增加兼容分支 —— 最后一个 `_Light` 段是末段时，若上一级也是 `_Light`（如 `character_light/env_Light`），视为灯光层；`_Light` 根下直接放置的演员仍不参与隔离。
  - `Source\CGRenderManager\Private\CGFolderIsolationSetting.cpp`：未识别路径的 Warning 文案同步新规则。
  - `README.md`：灯光改名扫描、隔离机制表格补充该命名兼容说明。
- 背景：外部电脑反馈「扫描正常、隔离失效、渲染全部灯光」；日志显示 `character_light/rim_Light` 等路径被 A 方案规则误判为 `_Light` 根下常驻物件（只 `隐藏 2 个`）。修复后这些路径按灯光层参与隐藏。

## 2026-12-07 记录 #15 — 小队列列表支持拖动调整顺序

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（先带 `-NoHotReloadFromIDE` 构建；编辑器关闭后常规构建确认 `Target is up to date`）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,496,576 字节，2026-12-07 22:34:34
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，654,247 字节，2026-12-08 10:20:20
  - SHA256 `9D9B9DDFABA0A870B9FDA22A664D956EBA252398D7286670467E4076FAF26FEC`
  - 53 个文件；无 `Backup` / `pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地哈希一致
- 改动：
  - `Private\SCGLightingPage.cpp`：新增 `FCGQueueDragDropOp`（拖放操作，带「移动小队列」预览）、
    `SCGQueueDropArea`（行级放置目标：拖到上半区插到目标前面、下半区插到后面，悬停时整行高亮）、
    `SCGQueueDragHandle`（行首 `≡` 拖动柄，按下 `DetectDrag`，拖动时 `BeginDragDrop`）。
    行结构变为 `≡ / 序号 / 启用 ☑ / 名称 + 预设▾ / 模板 / 复制 / 删除`。
  - `Private\SCGMainWindow.h`：新增 `MoveLightingQueue(int32 FromIndex, int32 ToIndex)`。
  - `MoveLightingQueue`：值移动 `FCGSmallQueue`，`LightingQueueIndex` 跟随被移动项，`SaveLighting()` 立即落盘；
    通过 `FTSTicker` 延迟一帧重建列表（避免在拖放回调里销毁正在参与拖放的控件）。
  - `README.md`：小队列行结构、拖动行为、顺序随 `LightingData.json` 持久化说明同步。
- 说明：顺序就是 `TArray<FCGSmallQueue>` 的顺序，提交时按列表顺序生成 Job；拖动只在同一镜头的小队列之间生效。

## 2026-12-07 记录 #14 — 列表宽度微调、复制/删除调序、复制保留原名

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,463,296 字节，2026-12-07 20:23:54
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，643,341 字节，2026-12-07 20:24:02
  - SHA256 `648E1F4A87F72EBC7EDDBC33E8112F0544E35CB282AECAD5F6325719DA71541B`
  - 包内 DLL 与本地产物哈希一致
- 改动（`Private\SCGLightingPage.cpp`）：
  - 镜头列表 `SBox.WidthOverride` 140 → 120。
  - 小队列列表 450 → 470。
  - 行内按钮顺序改为「复制 / 删除」。
  - `OnCopyLightingQueueClicked` 不再加 `_副本` 后缀，名称原样保留（同名队列的输出目录 / Job 名会重复）。
  - `README.md`：列宽、按钮顺序、复制行为说明同步。

## 2026-12-07 记录 #13 — 小队列列表加宽到 450px + 每行「复制」按钮

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,463,808 字节，2026-12-07 20:17:51
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，643,707 字节，2026-12-07 20:17:59
  - SHA256 `DD354929EE4A07B57825589977B113C08C9485FEBDB934B3312D13DC3A245B31`
  - 包内 DLL 与本地产物哈希一致
- 改动：
  - `Private\SCGLightingPage.cpp`：左侧「小队列」列 `SBox.WidthOverride` 400 → 450；
    每行末尾新增「复制」按钮，调用新增的 `OnCopyLightingQueueClicked(QueueIndex)`。
  - `OnCopyLightingQueueClicked`：整条复制 `FCGSmallQueue`（名称、启用、模板、关卡、定序器、子关卡、
    灯光层、角色、AOV 数据、其他设置），插在原行之后并选中新行；名称自动加 `_副本`（重复再 `_副本2`…），
    避免同一镜头内两条同名队列的输出目录 / Job 名冲突。
  - `Private\SCGMainWindow.h`：新增处理函数声明。
  - `README.md`：小队列列宽、行结构（增加「复制」）说明同步。

## 2026-12-07 记录 #12 — 角色可见性新增「坚持（Holdout）」状态

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,459,200 字节，2026-12-07 18:21:48
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，641,367 字节，2026-12-07 18:21:54
  - SHA256 `92560D0C5DFF7E239E1629D381BDB160AA1BB5D2633389A79E49FFA1B9E831F5`
  - 包内 DLL 与本地产物哈希一致
- 改动：
  - `Public\CGLightingData.h`：`ECGActorVisibility` 增加 `Holdout`（「坚持」），JSON 里按 0/1/2/3 存储，旧数据兼容。
  - `Private\SCGLightingScanAndDetail.cpp`：角色行新增第 4 个按钮「坚持」（选中色 + 提示文字），
    `SaveLighting()` 落盘。
  - `Private\SCGSubmitPage.cpp`：`ActorModes` 映射扩展为 0 可见 / 1 仅阴影 / 2 隐藏 / 3 坚持。
  - `Private\CGCharacterVisibilitySetting.cpp`：`ApplyToComponent` 对模式 3 调 `SetHoldout(true)` 并保持可见；
    其它模式与 Teardown 都调 `SetHoldout(false)`，避免残留。
  - `Public\CGRenderIsolationSettings.h`、`README.md`：说明同步（四态、Holdout 依赖 Alpha Output 项目设置）。

## 2026-12-07 记录 #11 — 灯光拆解页「角色可见性」标题改名

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,453,568 字节，2026-12-07 18:13:58
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，639,005 字节，2026-12-07 18:14:05
  - SHA256 `987BF9246FC3A1CE18DB1C755800153D2842055202BAB7EAF86EF91BA851B8A8`
  - 包内 DLL 与本地产物哈希一致
- 改动：
  - `Private\SCGLightingScanAndDetail.cpp:597`：`LOCTEXT("ActorArea", "角色（可见性）")` → 「角色可见性」；
    `LOCTEXT("ActorAreaAOV", "角色（可见性，AOV）")` → 「角色可见性（AOV）」。
  - `README.md:67`：标题同步为「角色可见性」。

## 2026-12-07 记录 #10 — 隔离诊断日志增强（灯光层识别统计）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,453,568 字节，2026-12-07 13:57:18
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，639,013 字节，2026-12-07 13:57:28
  - SHA256 `C79CAF9350C5A03641E1AC94696577EC36080B786BB188435C6CEEC4A85ACF6D`
  - `Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动（仅日志，不改隔离行为）：
  - `Private\CGFolderIsolationSetting.cpp`：`CollectHidden` 统计扫到的演员总数与被识别为「_Light 子层」的数量，
    日志改为「文件夹隔离：世界 "…"，关卡 N，演员 M（其中 _Light 子层 K），目标 […] ，隐藏 H 个」。
  - 新增诊断：路径含 `_Light`（忽略大小写）但不符合「某段以 _Light 结尾且后面还有子文件夹段」的，
    最多 5 条打 Warning，用于定位结尾多空格、`_Light1`、`_Light_`、`_灯光` 这类命名。
  - `Public\CGRenderIsolationSettings.h`：增加 `ScannedActorCount` / `ScannedLightActorCount` 两个日志字段。

## 2026-12-07 记录 #9 — 隔离链路诊断日志（排查「换电脑后屏蔽失效」）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,450,496 字节，2026-12-07 13:53:11
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，637,069 字节，2026-12-07 13:53:18
  - SHA256 `F96A50528B9490CE0E270F4188CA8705839718E0DF66D82E4341A36AE3DAC073`
- 改动（仅日志，不改行为）：
  - `Private\SCGSubmitPage.cpp`：每个 Job 提交时打印「隔离配置：队列 / 层，模式，目标文件夹，子关卡数，角色数」；AOV 队列打印不隔离。
  - `Private\CGFolderIsolationSetting.cpp`：渲染世界解析失败告警一次；世界就绪时打印世界名 / 关卡数 / 目标 / 隐藏演员数；隐藏数量变化时再打印。
  - `Public\CGRenderIsolationSettings.h`：`UCGFolderIsolationSetting` 增加 `LastLoggedHiddenCount`、`bLoggedNoWorld` 两个日志状态字段。
  - `Private\CGSublevelVisibilitySetting.cpp`：世界就绪时打印子关卡配置条数与流送关卡条数。

## 2026-12-07 记录 #8 — 「累加器包含透明度」提示文字改为指定文案

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,448,448 字节，2026-12-07 13:45:50
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，635,184 字节，2026-12-07 13:45:58
  - SHA256 `5ECA6906116D42A12DA16F602BA915D470424C00301FBC2C4F70C4F9391ABEDD`
  - `Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Public\CGSceneEmissiveObject.h`：`bAccumulatorIncludesAlpha` 的 ToolTip 改为
    「默认不勾选=不覆盖，沿用主设置（模板）里的值。」（`meta=(ToolTip=...)`）
  - `Public\CGLightingData.h`：`FCGSmallQueue::bAccumulatorIncludesAlpha` 注释同步
  - `README.md`：两处说明同步为「默认不勾选=不覆盖，沿用主设置（模板）里的值。」

## 2026-12-07 记录 #7 — 其他设置/其他设置（Aov）新增「累加器包含透明度」

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,448,960 字节，2026-12-07 13:39:01
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，635,155 字节，2026-12-07 13:39:07
  - SHA256 `8836BA55C503229BD15E05B80296EBA824DB4B5E36EEAE018A3FEF49CF8CB683`
  - `Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Source\CGRenderManager\CGRenderManager.Build.cs`：新增 `MovieRenderPipelineRenderPasses` 依赖。
  - `Public\CGLightingData.h`：`FCGSmallQueue` 新增 `bAccumulatorIncludesAlpha`（默认 false，随 JSON 落盘）。
  - `Public\CGSceneEmissiveObject.h`：新增 `bAccumulatorIncludesAlpha`，显示名「累加器包含透明度」。
  - `Private\SceneEmissive\CGSceneEmissiveCustomization.cpp`：「其他设置」与「其他设置 （Aov）」两个类别各追加该行。
  - `Private\SCGLightingScanAndDetail.cpp`：面板 ↔ 小队列双向同步。
  - `Private\SCGSubmitPage.cpp`：新增 `ApplyAccumulatorAlpha`，勾选时对 Job 配置中所有 `UMoviePipelineDeferredPassBase` 写 `bAccumulatorIncludesAlpha = true`，并输出日志；未勾选不写。
- 行为：默认不勾选 = 不覆盖 MRQ 主设置；勾选 = 该小队列生成的每个 Job 都覆盖为 True（Lumen / 路径追踪 / AOV 模板均生效）。

## 2026-12-07 记录 #6 — 灯光拆解详情面板类别改名

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,444,864 字节，2026-12-07 12:44:10
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，632,988 字节，2026-12-07 12:44:18
  - SHA256 `998F5224E0791C2EC735566CA2739A62A57A7400353628649350FEF13126282C`
  - `Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Source\CGRenderManager\Private\SceneEmissive\CGSceneEmissiveCustomization.cpp`：类别显示名改为
    「场景」→ 不变、「自发光」→ **其他设置**、「AOV 设置」→ **其他设置 （Aov）**；
    内部类别标识（`Emissive` / `AOV`）与属性归属不变，仅改显示名。
  - `README.md`、`CGSceneEmissiveObject.h`、`SCGLightingScanAndDetail.cpp`、`SCGMainWindow.cpp` 注释同步。
- 说明：只改类别标题，字段、数据与提交逻辑无变化。

## 2026-12-07 记录 #5 — 灯光拆解小队列名称预设新增 `Prop`

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,444,352 字节，2026-12-07 10:31:53
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，632,976 字节，2026-12-07 10:31:59
  - SHA256 `F79540910E6E598D40771DDAF415A27BC1A73A284A9E45D3328F6D170337193C`
  - `Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Source\CGRenderManager\Private\SCGLightingPage.cpp`：名称后的 ▾ 预设菜单由 `Scene / Characters / Aov_All` 扩展为 `Scene / Characters / Aov_All / Prop`（选中即写入该小队列名称）。
  - `README.md`：小队列列表说明同步补充 `Prop`。
- 说明：`Prop` 仅作为名称快捷填充，不改变模板类型与隔离逻辑（AOV 判定仍按模板 / `Aov_All` 队列名）。

## 2026-12-06 记录 #4 — 渲染参数页「输出尺寸 / 半尺寸」

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,444,352 字节，2026-12-06 23:08:54
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，632,953 字节，2026-12-06 23:09:03
  - SHA256 `484814019A9FCE63A6D516DA13F20B974474A1570AA303AABB3A4A043F4B8378`
  - 53 个文件 + 3 个目录条目；无 `Backup`/`pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Source\CGRenderManager\Public\CGOutputSettingsObject.h`：新增 `bool bHalfResolution`（`OutputRaw`，显示名「半尺寸」），由自定义细节行接管。
  - `Source\CGRenderManager\Public\CGRenderSettingsData.h`：`FCGGlobalOutputSettings` 新增 `bool bHalfResolution = false`（默认关闭）。
  - `Source\CGRenderManager\Private\CGRenderSettingsStore.cpp`：`RenderSettings.json` 的 `output` 对象读写 `halfResolution`。
  - `Source\CGRenderManager\Private\SCGSettingsPage.cpp`：`SyncOutputObjectFromSettings` / `SyncSettingsFromOutputObject` 双向同步 `bHalfResolution`。
  - `Source\CGRenderManager\Private\OutputSettings\CGOutputSettingsCustomization.cpp`：新增「输出尺寸 ☑半尺寸」自定义行（位于「输出格式」与「文件名组合」之间），并隐藏同名原生属性。
  - `Source\CGRenderManager\Private\SCGSubmitPage.cpp`：`ApplyOutputSettings` 中勾选时把 Job 的 `UMoviePipelineOutputSetting::OutputResolution` X/Y 各除以 2（最小 1 像素），并在日志输出换算结果；分辨率非法（≤0）时打 Warning 并跳过。默认不写覆盖，沿用主配置分辨率。
  - `README.md`：渲染参数页输出细节说明补充「输出尺寸」。

## 2026-12-06 记录 #3 — 子关卡兜底加载（断点 B）

- 目录快照：`Backup\2026-12-06_pre-B\`（`Source\` + `README.md` + `CGRenderManager.uplugin` + `CGRenderManager_Precompiled_5.6.1_pre-B.zip`）
- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,441,280 字节，2026-12-06 00:47:17
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，631,247 字节，2026-12-06 00:48:23（README 同步后重打）
  - SHA256 `B737DFC627AC3AB25DEF34E2B4C0195ECB81F4A9D3021DA821392086327E0DF5`
  - 53 个文件；无 `Backup`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Source\CGRenderManager\Public\CGLightingData.h`：`FCGSublevelState` 新增 `FString SublevelPath`（完整包路径），JSON 由反射自动读写。
  - `Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp`：扫描记录完整包路径；重建子关卡列表以本次扫描为准（旧数据重扫一次即补路径），保留原开关状态。
  - `Source\CGRenderManager\Private\SCGSubmitPage.cpp`：`ApplyIsolationSettings` 优先用 `SublevelPath` 作为 `LevelVisibility` 的键。
  - `Source\CGRenderManager\Private\CGSublevelVisibilitySetting.cpp`：
    - `MakeDiskPackagePath` / `ResolveStreamingWorldAssetPath`：去掉包名里的 `UEDPIE_<n>_` 前缀，按「配置里的完整路径 → 旧对象路径去前缀 → 磁盘 Content 搜短名」解析真实磁盘包路径；
    - `ApplyStreamingMethods` 换流送类时把 `WorldAsset` 指向磁盘路径（原来直接沿用 PIE 世界的 `UEDPIE_0_` 内存包，磁盘不存在 → 加载失败 → 子关卡整体不出现、画面全黑，日志表现为 `Failed to load package '.../UEDPIE_0_Shot470_Scene_Light'`）；已经加载在内存里的关卡不再重建，避免重复加载一份；
    - 对勾选、但渲染世界流送列表里没有的子关卡，按磁盘路径创建 `ULevelStreamingAlwaysLoaded` 兜底加载；路径解析失败打 Warning。
  - `README.md`：隔离机制表格与关键流程补充「兜底加载 / PIE 前缀解析」说明。
- 背景：编辑器没打开关卡时，渲染世界从地图资产新建，蓝图流送子关卡在管线初始化阶段还不存在；原实现只处理世界流送列表里已有的项，勾选的子关卡被静默跳过 → 子关卡开关与灯光层隔离失效、画面变黑。本记录修复这个断点。

## 2026-12-05 记录 #2 — A 方案：`_Light` 根下物件不再被隔离隐藏

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,432,576 字节，2026-12-05 17:18:05
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，624,341 字节，2026-12-05 17:18:56
  - SHA256 `CCF9B18D16964B1FAA777553ACAA8FB6BC3E2ECFF9BE23C3A9341F7D28029A63`
  - 53 个文件；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Source\CGRenderManager\Private\CGEditorHelpers.h`：新增 `IsLightLayerFolderPath(const FString&)` ——
    路径中最后一个 `_Light` 段后面还有段才算灯光层；直接放在 `_Light` 根下的 Actor 不算。
  - `Source\CGRenderManager\Private\CGFolderIsolationSetting.cpp`：`CollectHidden` 由 `IsLightFolderPath` 改用
    `IsLightLayerFolderPath`，Color / 普通灯光层 / Emissive 三种 Job 都不再隐藏 `_Light` 根下物件
    （天空大气、色彩校正区域等常驻场景物件）。
  - `Source\CGRenderManager\Public\CGRenderIsolationSettings.h`：`UCGFolderIsolationSetting` 注释同步。
  - `README.md`：隔离机制表格补充「根下物件不参与隔离」。
  - `Tools\PackagePrecompiled.ps1`：`robocopy /XD` 增加 `Backup`，历史快照不进入发布包。
  - `Tools\PackagePrecompiled.ps1` 文件恢复 UTF-8 BOM（否则 Windows PowerShell 5.1 按 ANSI 解析中文会报错）。

## 2026-12-05 记录 #1 — A 方案之前的版本（已快照）

- 目录快照：`Backup\2026-12-05_pre-A\`（`Source\` + `README.md` + `CGRenderManager.uplugin`）
- DLL：1,432,064 字节，2026-12-04 10:47:43（源码与 DLL 同步，`sources newer than DLL: 0`）
- 发布包副本：`Backup\2026-12-05_pre-A\CGRenderManager_Precompiled_5.6.1_5744C419.zip`
  - 623,522 字节，SHA256 `5744C4194DB99DF83FD9A52649FAF592C9E1AF052B63646ABD328562F49A1475`
- 该版本包含（截至快照时）：
  - 五页导航：镜头管理 / 渲染参数 / 灯光改名 / 灯光拆解 / 提交渲染；F12 提交队列（仅镜头管理、灯光拆解页响应）。
  - 灯光改名页：扫描 / 一键改名；`_Light` 根下无子文件夹的 Actor 跳过；「前缀按段判定、逐层剥掉旧前缀再换新前缀」。
  - 灯光拆解页：扫描子关卡 / 灯光层 / Seq 绑定角色（按演员类型判定），Color 子文件夹勾选，AOV 独立数据。
  - 文件名组合 / 输出目录组合（大文件夹 + 小文件夹 + 自定义，可调分隔符，空段跳过）。
  - 子关卡 / 文件夹 / 角色三种隔离设置 + 自发光设置，每帧兜底、Teardown 恢复。
  - 此版本的已知问题：Color 与单层渲染时，`_Light` 根下的天空大气 / 色彩校正等物件被误隐藏 → 记录 #2 修复。
