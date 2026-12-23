# 版本记录（CGRenderManager）

发布路径固定为 `D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`（见 `Tools\PACKAGING.md`）；源码工程位于 `D:\Plugin_Develop\Test_Projects`。
打包脚本会排除 `Backup/` 目录，历史快照不会进入发布包。

## 2026-12-23 记录 #101 — 灯光改名页三级勾选框 + 一键改名只改勾选项 + 命名规则默认不勾选（2.2.11）

- 用户需求（m14452）：① Actor 行往右缩进更多（原先和小文件夹行平行）；② 大文件夹 / 小文件夹 / 扫描出的 Actor 行前都加勾选框；③ 「一键改名」只修改勾选了的 Actor；④ 「命名规则」内三个勾选框默认不勾选。
- `CGLightRenameObject.h`：`FCGLightRenameItem` 新增 `bool bSelected = true;`（扫描默认全选）；`bUseBigFolder` / `bUseSmallFolder` 默认 `true` → `false`，`SegmentOrder` 默认改为空数组。
- `SCGLightRenamePage.cpp`：分组改用 Items 下标；Actor 行 `CG.ActorRow` 内加 `CG.CheckBox` + Actor 名，slot 左侧缩进 26px；大 / 小文件夹标题行最前加三态复选框（全选 Checked / 全不选 Unchecked / 部分 Undetermined，点击后整文件夹勾选或取消）；helper `GetRenameFolderCheckState` / `SetRenameFolderSelected`；结果卡计数胶囊追加「已选 N」；`OnRenameLightsClicked` 先判有无勾选项（无则 Warning 返回），循环里跳过未勾选并计入 `UnselectedCount`，日志改为「已改名 X 个，未勾选 Y 个，跳过 Z 个」。
- 文档：`README_UI2_FINAL.md`、`Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 追加 2.2.11 小节；uplugin 2.2.10 → 2.2.11（Version 231），FriendlyName → `CG Render Manager UI 2.2.11`。
- 编译：`Test_ProjectsEditor Win64 Development`，8 action，UBA 7.59 s，总 12.33 s，Result Succeeded。DLL 1,998,848 B（2026-12-23 13:15:10）SHA256 `C0569A0DBD23998EEB10906B1CCCE43EA01E3F3969D1140102E33507757304F5`。
- 打包：`-NoBump` 重打后 zip 920,173 B（2026-12-23 13:17:08）SHA256 `319FBA75F8E06F7382161465EE770022A2E295E67E6091E24DEC87937AD20E24`，79 项；包内 uplugin 2.2.11 / Version 231 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；DLL 与本地一致。未实机点验，未动 U100，未推送。

## 2026-12-23 记录 #100 — 灯光改名页统一 Card → SubCard → 控件（2.2.10）

- 用户需求（m14352）：灯光改名页完全统一到 Dark Studio 语言，从扫描结果树（默认 `SExpandableArea` + `CG.GroupBorder`）这层下手。
- `SCGLightRenamePage.cpp`：去掉页面级 `CG.Panel`；「命名规则」「扫描结果」两卡 `CG.Card`(14,12) 直接竖排 12px 间距；结果卡标题行加计数胶囊 + 按钮；树改为 `CG.SubCard`（大文件夹）→ `CG.SubCard.Inset`（小文件夹）→ `CG.ActorRow`（Actor 行），标题带计数胶囊，折叠状态存 `CGUIState`（`LightRename.Big.*` / `LightRename.Small.*/*`）。扫描 / 改名逻辑与存档不变。
- 文档：`README_UI2_FINAL.md`、`Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 追加 2.2.10 说明；uplugin 2.2.9 → 2.2.10（Version 230，FriendlyName `CG Render Manager UI 2.2.10`）。
- 编译：4 action，UBA 6.55 s，总 9.05 s，Result Succeeded。DLL 1,981,440 B（2026-12-23 11:29:40）SHA256 `E08B732626EBB7176F84B1C46B684523B19BEC5326C14A26C24218E1ACC68139`。
- 打包：zip 910,652 B（2026-12-23 11:30:15）SHA256 `69F3DD49521A3C37E80C1B954A548F4C9FBC02B505ADC5DD0AE17130514FED45`，79 项；包内 uplugin 2.2.10 / Version 230 / Installed=true；DLL 与本地一致。未实机点验，未动 U100，未推送。

## 2026-12-23 记录 #99 — 灯光改名页命名规则/扫描结果改 CG.Card + 渲染参数页副标题（2.2.9）

- 用户需求（m14312）：① 灯光改名页「命名规则」卡与「扫描结果」卡改为 `CG.Card` 一级大卡片；② 渲染参数页添加副标题「从项目的 MoviePipelinePrimaryConfig 资产采集参数」。
- `SCGLightRenamePage.cpp::MakeLightRenamePage`：两处卡片外层 `BorderImage` 由 `CG.SubCard` → `CG.Card`（内部命名组合行仍为 `CG.SubCard`，结果区仍为 `CG.Panel`）。
- `SCGSettingsPage.cpp::MakeRenderSettingsPage`：`MakePageHeader(渲染参数, LOCTEXT("SettingsSubtitle", "从项目的 MoviePipelinePrimaryConfig 资产采集参数"))`，副标题为 Small / TextMuted。
- 文档：`README_UI2_FINAL.md`、`Docs/UI2_PHASE6_LIGHTING_DETAIL.md`、`Docs/UI2_PHASE7_SETTINGS_FORM.md` 追加 2.2.9 说明；uplugin FriendlyName → `CG Render Manager UI 2.2.9`。
- 编译：`Test_ProjectsEditor Win64 Development`，5 action，UBA 7.28 s，总 9.91 s，Result: Succeeded。DLL 1,966,592 B（2026-12-23 11:21:35）SHA256 `46CA7FA4533CD0010B4D21DF268BB9673676831D9C9ABDE8304C5D3244F59604`。
- 打包：自动升版 2.2.8 → 2.2.9（Version 229），FriendlyName `CG Render Manager UI 2.2.9`；`-NoBump` 重打后 zip 903,840 B（2026-12-23 11:21:58）SHA256 `9AFE83AD012643685C49564B81BA95679E426517910CFC4CDCD62E6653CA9F66`，79 项；包内 uplugin 2.2.9 / Version 229 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；DLL 与本地一致。未实机点验，未动 U100，未推送。

## 2026-12-22 记录 #98 — 小队列行选中态最左侧增加 3×12 蓝色竖向强调条（2.2.8）

- 用户需求（m14228）：小队列内的每条队列也增加选中态，最左侧多一条 3×12 的蓝色竖向强调条。
- `SCGLightingPage.cpp::RebuildLightingQueueList`：行内 `SHorizontalBox` 最前（拖动柄之前）新增 AutoWidth 槽（VAlign_Center，右侧 6px），`SBox.WidthOverride(3.0f).HeightOverride(12.0f)`，`Visibility(Index == LightingQueueIndex ? EVisibility::HitTestInvisible : EVisibility::Collapsed)`；内容 `SBorder` + `CG.ShotIndicator`（Accent，圆角 1.5）。
- 文档：`Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 追加 2.2.8 小节；`README_UI2_FINAL.md` 追加 UI 2.2.8 小节；uplugin `FriendlyName` → `CG Render Manager UI 2.2.8`。
- 编译：`Test_ProjectsEditor Win64 Development`，4 action，UBA 13.74 s，总 16.03 s，Result: Succeeded。DLL 1,966,080 B（2026-12-22 21:06:42）SHA256 `23F29155B9EE2DE805C78AE3D157F7D46766F640948FB7B3BE210E7F975E5A24`。
- 打包：自动升版 2.2.7 → 2.2.8（Version 228），改 FriendlyName 后 `-NoBump` 重打：zip 903,077 B（2026-12-22 21:07:04）SHA256 `A14EBC41DE5732B113CE1B3767A0B5810A3DC1DCC0A48008E0A5259F0A426801`，79 项；包内 uplugin 2.2.8 / Version 228 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；DLL 与本地一致。未实机点验，未动 U100，未推送。

## 2026-12-22 记录 #97 — 镜头列表 Shot 按钮升级（CG.Button.Shot / CG.Button.Shot.Selected）（2.2.7）

- 用户需求（m14150）：镜头列表内的 Shot 按钮与现在的 UI 不匹配，给这个按钮做个升级。
- `CGUIStyle.cpp`：新增 `CG.Button.Shot` 与 `CG.Button.Shot.Selected` 两套 FButtonStyle（SubCard 描边 / Selected AccentSoft + Accent 描边，悬停与按下提亮，文字随状态为 TextPrimary / White，零内边距）；新增 `CG.ShotIndicator`（Accent 圆角 1.5 竖条）。
- `SCGLightingPage.cpp::RebuildLightingShotList`：Shot 按钮改用 `FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>` 取新样式，`HAlign_Fill` + `VAlign_Center` + `ContentPadding(10,0)`；选中时左侧显示 3×12 强调条；文字 `CG.Font.Body` + `UseForeground()`（悬停/按下自动提亮）。
- 文档：`Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 追加 2.2.7 小节；`README_UI2_FINAL.md` 追加 UI 2.2.7 小节；uplugin `FriendlyName` → `CG Render Manager UI 2.2.7`。
- 编译：`Test_ProjectsEditor Win64 Development`，5 action，UBA 13.61 s，总 15.89 s，Result: Succeeded。DLL 1,964,544 B（2026-12-22 20:39:52）SHA256 `A447B4523D45E1CC08881B06AD4100A9CB9683CD153F0386C04B8ED2609F0AC5`。
- 打包：自动升版 2.2.6 → 2.2.7（Version 227），改 FriendlyName 后 `-NoBump` 重打：zip 902,187 B（2026-12-22 20:40:43）SHA256 `63C56F8AD9597A177CF6A95EA52FDA145B7F8C824043D7D7983095AF5F752E90`，79 项；包内 uplugin 2.2.7 / Version 227 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；DLL 与本地一致。未实机点验，未动 U100，未推送。

## 2026-12-22 记录 #96 — 修复 24px 名称预设按钮箭头裁切（新增 CG.Button.ComboArrow）+ 模板下拉字号 Tiny → Body（2.2.6）

- 用户反馈（m14083）：1) 收窄到 24px 后预设按钮箭头显示不完整；2) 模板下拉内文字太小。
- 原因：`SComboButton` 默认 `ComboButton` 样式 ButtonStyle 的 `NormalPadding` 为 (8,1,8,1)，加 `.ContentPadding(2,0)` 与 16px 箭头（`FComboButtonStyle` 默认 DownArrowPadding 2），自然宽度约 36px；外层 `SBox.WidthOverride(24.0f)` 把箭头裁掉。
- `CGUIStyle.cpp`：新增 `CG.Button.ComboArrow` FButtonStyle（Panel 底 / Border 描边 / 4px 圆角 / Accent 悬停与按下 / TextPrimary 前景，`NormalPadding` 与 `PressedPadding` 均为 0）。`SCGLightingPage.cpp`：名称预设 `SComboButton` 增加 `.ButtonStyle(CG.Button.ComboArrow)`，保持 `ContentPadding(2,0)` → 总宽 = 2 +（2+16+2）+ 2 = 24px，16px 箭头完整显示。
- `SCGLightingPage.cpp`：模板 `SComboBox<TSharedPtr<FString>>` 的 `OnGenerateWidget_Lambda` 与选中值显示 STextBlock 的字体 `CG.Font.Tiny` → `CG.Font.Body`（8 → 11）。
- 文档：`Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 追加 2.2.6 小节；`README_UI2_FINAL.md` 追加 UI 2.2.6 小节；uplugin `FriendlyName` → `CG Render Manager UI 2.2.6`。
- 编译：`Test_ProjectsEditor Win64 Development`，6 action，UBA 14.35 s，总 16.63 s，Result: Succeeded。DLL 1,958,400 B（2026-12-22 20:32:15）SHA256 `E1CDA1E898265B03DC6C3A31EFF48C6FFFD5AED817D2B1EC1FBB0D2276C06941`。
- 打包：自动升版 2.2.6（Version 226）后 `-NoBump` 重打同步 FriendlyName：zip 898,805 B（2026-12-22 20:32:34）SHA256 `EE5B9E599A0721FD81DE994EABC048DE7E876F2EE26396AFA6022158732455C8`，79 项；包内 uplugin 2.2.6 / Version 226 / Installed=true；DLL 与本地一致。未实机点验，未动 U100，未推送。

## 2026-12-22 记录 #95 — 灯光拆解页细节调整：镜头列表 140px / Shot 按钮 26px、小队列输入框 26px / 预设 24px、角色可见性去表头 + 清除按钮 Secondary（2.2.5）

- 用户需求（m13974）：1) 镜头列表 Shot 按钮高度 26px、字体 Tiny → Body；2) 镜头列表宽度 140px；3) 小队列名称输入框高 26px、名称预设下拉按钮宽 24px；4) 角色可见性删除「角色/可见/仅阴影/完全隐藏/坚持」表头文字；5) 角色可见性「清除」按钮改 Secondary 样式。
- `SCGLightingPage.cpp`：镜头列 `SBox.WidthOverride(172.0f)` → `140.0f`；Shot 按钮槽 `VAlign_Center`，按钮外包 `SBox.HeightOverride(26.0f)`，文字 `CG.Font.Tiny` → `CG.Font.Body`。小队列行：名称输入槽 `VAlign_Center`，`SEditableTextBox` 外包 `SBox.HeightOverride(26.0f)`；预设 `SComboButton` 外包 `SBox.WidthOverride(24.0f)`。
- `SCGLightingScanAndDetail.cpp`：`RebuildLightingActorRows` 删除列头行（「角色」与四态表头 5 个 STextBlock）；角色行四态按钮与 `ActorStateColumnWidths` 不变，注释改为「数据行使用的四态列宽」。搜索框右侧「清除」由 `MakeLightingQuietButton`（`CG.Button.Quiet`）改为 `SButton` + `CG.Button.Secondary`、`ContentPadding(10,4)`、`CG.Font.Small` + `ColorTextPrimary()`，点击逻辑不变。
- 文档：`Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 追加 2.2.5 小节；`README_UI2_FINAL.md` 追加 UI 2.2.5 小节；uplugin `FriendlyName` 同步为 `CG Render Manager UI 2.2.5`。
- 编译：`Test_ProjectsEditor Win64 Development`，5 action，UBA 13.29 s，总 14.18 s，Result: Succeeded。DLL 1,957,376 B（2026-12-22 20:20:38）SHA256 `007861AE3046D12B7A5E785D1A52B610600E8D064DC986F515EC7582A107139D`。
- 打包：自动升版 2.2.4 → **2.2.5**（Version 225）；改 FriendlyName 后 `-NoBump` 重打：zip 898,210 B（2026-12-22 20:21:50）SHA256 `D9AAE04610998300190D6D03AB32412C56DCA242F0AEABEFA8F55169CB34F70F`，79 项；包内 uplugin 2.2.5 / Version 225 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；DLL 与本地一致。未实机点验，未动 U100，未推送。

## 2026-12-22 记录 #94 — 按用户要求退回 2.2.4 的全局输出设置单卡结构（2.2.4）

- 用户指示（m13943）：#93 的两张主卡片改动以 2.2.4 代码为准，退回到一张「全局输出设置」大卡包着 5 张子卡。
- 回退：用 `C:\Users\ywj129\Downloads\CGRenderManager` 的 2.2.4 原件恢复 `CGRenderManager.uplugin`（2.2.4 / Version 246 / FriendlyName `CG Render Manager UI 2.2.4`）、`README_UI2_FINAL.md`、`Source/CGRenderManager/Private/OutputSettings/CGOutputSettingsCustomization.cpp` 三个文件；删除新增的 `Docs/UI2.2.5_OUTPUT_CARDS.md`。当前源码目录与 2.2.4 原包逐文件哈希全部一致（除 `Backup/VERSIONS.md` 记录）。
- 重编译：恢复后的文件 mtime 被 UBT 判为未变化（Target is up to date），touch 后强制重编 4 action，UBA 3.26 s，总 4.11 s，Result: Succeeded。DLL 1,960,448 B（2026-12-22 20:15:43）SHA256 `86269543CD18931EB8482F62EDC3866A088773D684CBDAB6F24347AA21A97BCB`。
- 打包：`-NoBump` 保持 2.2.4；zip 898,901 B（2026-12-22 20:15:52）SHA256 `F1FDA2BAA93507FF7F6BBBF62FF71C3985176F974CCCB7B864DD2C9CEBDAC97F`，79 项；包内 uplugin 2.2.4 / Version 246 / Installed=true，DLL 与本地一致。未实机点验。

## 2026-12-22 记录 #93 — 接管 2.2.4（Dark Studio 2.2）源码；输出设置拆为两张主卡片（2.2.5）（已被 #94 撤回）

- 用户需求（m13780）：读取 `C:\Users\ywj129\Downloads\CGRenderManager` 的 2.2.4 版本源码覆盖进现源码，着重读取新 UI 设计部分，接力制作新 UI。
- 覆盖：`robocopy C:\Users\ywj129\Downloads\CGRenderManager` → 插件目录（/E，exit 3），带来 15 个修改文件 + 4 个新文档（`Docs/UI2.2_RELEASE.md`、`Docs/UI2.2.2_SHOTS_RENDER_SETTINGS.md`、`Docs/UI2.2.2_HOTFIX01_COMPILE.md`、`Docs/UI2_PHASE8_CONSISTENCY_PASS.md`）；uplugin 为 2.2.4 / Version 246。
- 覆后重编：首次 UBT 因 robocopy 保留的旧 mtime 跳过 9 个文件（仅 16 action）；把 Source 下文件 LastWriteTime 置为当前后重编全部 26 action，Result: Succeeded（UBA 17.86 s，总 21.76 s），确认 2.2.4 原代码在本机 UE 5.6 编译通过。
- 2.2.2 设计文档（`UI2.2.2_SHOTS_RENDER_SETTINGS.md`、`UI_DESIGN_SYSTEM.md` 第 12 节）写明全局输出设置拆为「输出目标」与「命名规则与目录结构」两张主卡片，但 2.2.4 代码仍是一张「全局输出设置」`CG.Card` 内 5 张 `CG.SubCard` → 本次按文档补齐：
  - `Source/CGRenderManager/Private/OutputSettings/CGOutputSettingsCustomization.cpp::MakeWidget` 新增本地 `MakeMainCard`（`CG.Card` + Padding 14,12 + `CG.Font.Section` 标题 + 12 底距）；输出目录 / 输出格式 / 输出尺寸归入「输出目标」卡，文件名组合 / 文件夹层级归入「命名规则与目录结构」卡，两卡间距 12；每行仍为 `CG.SubCard`。
  - 删除原「全局输出设置」标题；控件、字体、回调、`UCGOutputSettingsObject` 字段、保存时机与提交逻辑不变。
  - 文档：新增 `Docs/UI2.2.5_OUTPUT_CARDS.md`；`README_UI2_FINAL.md` 追加 UI 2.2.5 小节；uplugin FriendlyName 改为「CG Render Manager UI 2.2」。
- 编译：`Test_ProjectsEditor Win64 Development`，4 action，UBA 4.40 s，总 5.26 s，Result: Succeeded。DLL 1,964,544 B（2026-12-22 20:10:32）SHA256 `EF3EC45C15A01B3F44E1928E1B67B932167E946DC0614DD34182BE4A06038CD5`。
- 打包：自动升版 2.2.4 → **2.2.5**（整数 `Version` 按脚本规则 major*100+minor*10+patch = 225）；`-NoBump` 重打一次同步 FriendlyName。zip 901,834 B（2026-12-22 20:11:54）SHA256 `9F70847E75319C681D07718E2C654B2D58706CFE9EB26D7EF3F0446EE7380033`，80 项，包内 DLL 与本地一致，uplugin `Installed=true` / `EngineVersion` 5.6.0-43139311+++UE5+Release-5.6。未实机点验。

## 2026-12-22 记录 #92 — 小队列拖动插入标记线 3px → 5px（2.1.30）

- 用户需求（m13711）：「插入位置画一条 3px 蓝色标记线，改为 5px」。
- 实现（`Source/CGRenderManager/Private/SCGLightingPage.cpp`）：`SCGQueueDropArea` 的上/下插入线 `SBox` 高度 `HeightOverride(3.0f)` → `HeightOverride(5.0f)`（上边线 `TopIndicator`、下边线 `BottomIndicator` 两处）；颜色 brush `CG.DropIndicator` 与插入位置计算不变。
- 文档：`Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 的 2.1.29 小节描述同步为 5px（历史记录 #91 保留 3px 原貌）。
- 编译：`Test_ProjectsEditor Win64 Development`，4 action，UBA 13.79 s，总 16.42 s，Result: Succeeded。DLL 1,955,840 B（2026-12-22 14:08:10）SHA256 `82E8FABBDD2C40AC80F63978FFB097E7FB0CF852B33D28EDE6B99E5DEA70EADF`。
- 打包：`CGRenderManager_Precompiled_5.6.1.zip` 890,492 B（2026-12-22 14:08:13）SHA256 `04505D3A3BFC5E7A5ED7E5CDF76374256F4849834563BA7F3BE98A4497C3053C`，75 项，自动升版 2.1.29 → **2.1.30**（Version 240）；包内 DLL 与本地一致；uplugin `Installed=true` / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。未实机点验。

## 2026-12-22 记录 #91 — 小队列拖动反馈优化（方案 1）（2.1.29）

- 用户需求（m13578）：「先做 方案 1」= 只做小队列拖动柄的轻量反馈，不改排序语义与数据；拖拽中不再整行蓝底。
- 实现（`Source/CGRenderManager/Private/CGUIStyle.cpp`）：新增 brush `CG.DragHandle`（透明）/ `CG.DragHandle.Hover`（CardHover 底 + Border 描边）/ `CG.DragHandle.Pressed`（AccentDown 底 + Accent 描边）/ `CG.DragPreview`（Card 底 + Accent 描边）/ `CG.DragPreview.Badge`（Accent 底）/ `CG.DropIndicator`（Accent，圆角 1.5）/ `CG.DropTarget`（Accent 0.12 半透明底 + 0.85 描边）。
- 实现（`Source/CGRenderManager/Private/SCGLightingPage.cpp`）：
  - `SCGQueueDragHandle` 自绘三态手柄：悬停 / 按下改背景与字色（Muted → Primary → White，按下纯白）；`OnCursorQuery` 返回 `GrabHand` / `GrabHandClosed`；拖起时 `SetCursorOverride(GrabHandClosed)`。
  - `FCGQueueDragDropOp` 携带序号 / 队列名 / 模板名，`GetDefaultDecorator` 改为迷你预览卡（Accent 序号徽标 + 队列名 + 模板名，`CG.DragPreview` 底卡）；拖起时源行 `SetRenderOpacity(0.45)`，在 `OnDrop`（含拖到空白处 / Esc 取消）中恢复 1.0。
  - `SCGQueueDropArea` 改为 `SOverlay`：行卡（原选中高亮保留）+ 顶部 / 底部 3px `CG.DropIndicator` 插入线（`HitTestInvisible`）+ `CG.DropTarget` 轻微高亮层；新增 `OnDragOver` 持续计算插入位置（同一条目内从上半区移到下半区也会刷新），上半区显示上边线、下半区显示下边线，`OnDrop` 复用同一 `ComputeDropPlace` 结果；去掉原来的整行蓝色底。
  - 行内手柄槽外包 `SBox(18×24)`，构造后 `SetDropArea` 回填所在行；新增 include `Input/CursorReply.h`、`Widgets/SOverlay.h`。
- 排序结果、`LightingData.json` 写入与提交生成 Job 的顺序不变；`README.md` 与 `Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 同步说明。
- 编译：`Test_ProjectsEditor Win64 Development`，5 action，UBA 13.10 s，总 15.10 s，Result: Succeeded。DLL 1,955,840 B（2026-12-22 13:57:07）SHA256 `008F235098981C1F3B083E1E91A07FD0F07E6B0CC9E4A4DE7CEAE0657E72D662`。
- 打包：`CGRenderManager_Precompiled_5.6.1.zip` 890,476 B（2026-12-22 13:57:50）SHA256 `B7754F900CE7C4E5624E7EBBE19EBC694B57CB50C91561E1A50A0148E4811AC0`，75 项，自动升版 2.1.28 → **2.1.29**（Version 239）；包内 DLL 与本地一致；uplugin `Installed=true` / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。未实机点验。

## 2026-12-22 记录 #90 — 删除渲染配置模板四张卡的文字说明（2.1.28）

- 用户需求（m13496）：删除渲染配置模板里 Lumen 下的「实时全局光照配置」，其他三张卡的说明文字同步删除（路径追踪「路径追踪渲染配置」、AOV「多通道渲染配置」、ID「对象标识通道配置」）。
- 实现（`Source/CGRenderManager/Private/SCGSettingsPage.cpp`）：`MakeDarkStudioTemplateCard` 去掉 `Description` 参数与说明文字的 `STextBlock` 槽；标题槽底部 Padding 直接设为 9（原为 说明槽 Padding 3,9）；四个调用点去掉对应的 `LOCTEXT`（LumenTemplateDesc / PathTracingTemplateDesc / AOVTemplateDesc / IDTemplateDesc）。只保留模板名（Lumen / 路径追踪 / AOV / ID）与资产选择框，模板卡片结构、`SObjectPropertyEntryBox`、模板保存逻辑不变。
- 编译：`Test_ProjectsEditor Win64 Development`，4 action，UBA 5.76 s，总 7.63 s，Result: Succeeded。DLL 1,918,464 B（2026-12-22 13:39:01）SHA256 `FE2DF27BB7213808BAEC2B2FA63AC4CAE718C87EFDD14E28A4A4C9922C66A4A7`。
- 打包：`CGRenderManager_Precompiled_5.6.1.zip` 874,916 B（2026-12-22 13:39:58）SHA256 `180E49368A27B0F570DF1FF9AA7A7E404899A779C3CA979F7D0FE21399051A8C`，75 项，自动升版 2.1.27 → **2.1.28**（Version 238）；包内 DLL 与本地一致；uplugin `Installed=true` / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。未实机点验。

## 2026-12-22 记录 #89 — 删除侧边栏底部版本卡的「基于 Unreal Engine Movie Render Queue」文字（2.1.27）

- 用户需求（m13471）：底部版本卡，删除「基于 Unreal Engine Movie Render Queue」这段文字。
- 实现（`Source/CGRenderManager/Private/SCGMainWindow.cpp` → `MakeSidebar`）：删除底部版本卡内第二行槽（`STextBlock`，`LOCTEXT("FooterCaption", "基于 Unreal Engine Movie Render Queue")`，`CG.Font.Small` + `ColorTextMuted`）；保留第一行 `CG RENDER MANAGER · V%s` 版本文字。
- 编译：`Test_ProjectsEditor Win64 Development`，4 action，UBA 5.82 s，总 7.66 s，Result: Succeeded。DLL 1,920,512 B（2026-12-22 13:31:43）SHA256 `55CF49422978BED4A4271BCC6FAC346E0F19BFAAE441CFEA39B46CECAC951DCB`。
- 打包：`CGRenderManager_Precompiled_5.6.1.zip` 875,523 B（2026-12-22 13:31:52）SHA256 `7D033A0BABDFD24A7BE21AB9CA5013A75DF57C5D959F81C7386264312D1E389B`，75 项，自动升版 2.1.26 → **2.1.27**（Version 237）；包内 DLL 与本地一致；uplugin 版本一致。未实机点验。

## 2026-12-22 记录 #88 — 修复侧边栏品牌标题超出宽度被裁切（2.1.26）

- 用户反馈（m13438，附截图）：侧边栏顶部「渲染分层管理器」超出侧边栏宽度，被裁掉一部分文字。
- 原因：侧边栏 236 px，去掉左右 Padding 14 与品牌槽 Padding 4 后内容宽 200 px；左侧 CG 徽标（Bold 14 + Padding 8,7 ≈ 42 px）加右间距 11 px 后，标题可用约 153 px；`CG.Font.Brand`（Bold 17）的 7 个汉字约 159 px，放不下。
- 修复（`Source/CGRenderManager/Private/CGUIStyle.cpp`）：`CG.Font.Brand` 17 → **15**（该样式仅被侧边栏品牌标题使用，其他字体不变）；15 号下 7 个汉字约 140 px，不再裁切。`Docs/UI_DESIGN_SYSTEM.md` 字体表新增 `CG.Font.Brand` 行。
- 编译：`Test_ProjectsEditor Win64 Development`，4 action，UBA 3.50 s，总 5.37 s，Result: Succeeded。DLL 1,921,536 B（2026-12-22 13:27:47）SHA256 `408AA4A1B713820C0E6917DD2C34FAB451DCD79A0FA11FE2489F92C383DCF84A`。
- 打包：`CGRenderManager_Precompiled_5.6.1.zip` 875,706 B（2026-12-22 13:27:57）SHA256 `D9AD82599F2495EFF326B208368502C71E9D413EBDC7E0DE539A75B3C795B323`，75 项，自动升版 2.1.25 → **2.1.26**（Version 236）；包内 DLL 与本地一致；uplugin `Installed=true` / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。未实机点验。

## 2026-12-22 记录 #87 — 导航栏底部统一「重新加载」，删除工作区文字与三页内的重新加载按钮（2.1.25）

- 用户需求（m13345）：1、在导航栏底部增加一个“重新加载”按钮；2、删除导航栏的文字“工作区 / WORKSPACE”；3、删除镜头管理 / 渲染参数 / 灯光拆解内的重新加载按钮。
- 实现（`Source/CGRenderManager/Private/SCGMainWindow.cpp`）：删除 WorkspaceLabel 槽（`工作区  /  WORKSPACE`，`LOCTEXT("WorkspaceLabel", ...)`）；在导航栏 `SSpacer` 与底部版本卡之间新增「重新加载」按钮（`CG.Button.Secondary` + `CG.ButtonText`，`.HAlign(HAlign_Center)`，槽 Padding(4,0,4,0) → 宽 200，与导航按钮同宽）；点击依次 `LoadShots(); RebuildShotList(); LoadSettings(); SyncOutputObjectFromSettings(); SyncTemplatesObjectFromSettings(); RebuildRenderSettings(); LoadLighting(); RebuildLightingShotList(); RebuildLightingQueueList();`，一次重新读取镜头、渲染设置、灯光拆解三块数据。
- 删除三页内的重新加载按钮：`SCGShotsPage.cpp` 去掉「重新加载」槽，把「+ 新增镜头」槽改为 `FillWidth(1.0f).HAlign(HAlign_Right)` 保持靠右；`SCGSettingsPage.cpp` 与 `SCGLightingPage.cpp` 页头改为直接 `MakePageHeader(...)`（去掉右侧按钮槽）。
- 文档：`README.md` 中渲染参数页与灯光拆解页的「重新加载」说明改为导航栏底部统一入口。
- 编译：`Test_ProjectsEditor Win64 Development`，7 action，UBA 32.63 s，总 34.61 s，Result: Succeeded（期间等待编辑器释放 DLL 19 s）。DLL 1,921,536 B（2026-12-22 13:22:33）SHA256 `A836C9120D2588C4EF81EE642E00E90ACAEBEBDE571405A40EFB1BFFE25B4988`。
- 打包：`CGRenderManager_Precompiled_5.6.1.zip` 875,094 B（2026-12-22 13:23:19）SHA256 `0C3E92D307C381376C406B770C64AEFAA7C91633080DD9EDC8BF76BF577F9B08`，75 项，自动升版 2.1.24 → **2.1.25**（Version 235）；包内 DLL 与本地一致；uplugin `Installed=true` / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。未实机点验。

## 2026-12-22 记录 #86 — 统一 CG.ButtonText 字色为纯白，与「+ 新增镜头」按钮一致（2.1.24）

- 用户反馈（m13284）：六个按钮改成 `CG.Button.Primary` 后文字颜色和镜头管理页的「+ 新增镜头」不一样。
- 原因：`+ 新增镜头` 按钮是 `SButton` + 子 `STextBlock`，字色显式 `FLinearColor::White`；而六个按钮是 `.Text(...)` + `CG.ButtonText`，该样式克隆引擎 `ButtonText`（= `NormalText`），其 `ColorAndOpacity` 是 `FSlateColor::UseForeground()`，跟随环境前景色（比纯白暗/偏灰），不是纯白。
- 修复（`Source/CGRenderManager/Private/CGUIStyle.cpp`）：`ButtonTextStyle.SetFontSize(...)` 之后加 `ButtonTextStyle.SetColorAndOpacity(FSlateColor(FLinearColor::White));`。所有 8 个 `.Text(...)` + `CG.ButtonText` 的按钮（六个目标按钮 + 灯光拆解页「重新加载」「+ 添加小队列」）统一为纯白；字号（8 号）、尺寸、悬停/按下底色均不变。
- 编译：`Test_ProjectsEditor Win64 Development`，Result: Succeeded（UBA 2.31 s，总 4.26 s）。DLL 1,931,264 B（2026-12-22 13:11:50）SHA256 `BEB5FFC9DBF918E0353662AC97F0D264A104BD924CE90F51EB12190F2DBE1894`。
- 打包：`CGRenderManager_Precompiled_5.6.1.zip` 878,959 B（2026-12-22 13:11:58）SHA256 `B94913D1222653C3417D243FD5A5E6D25EE1D784AA242634FDA7352E8F7F3D2B`，75 项，自动升版 2.1.23 → **2.1.24**（Version 234）；包内 DLL 与本地一致；uplugin `Installed=true` / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。未实机点验。

## 2026-12-22 记录 #85 — 六个主操作按钮统一为 CG.Button.Primary（2.1.23）

- 用户需求（m13257）：灯光改名页「扫描场景灯光」「一键改名」、灯光拆解页「扫描关卡/定序器」、提交渲染页「提交队列」「重试失败」「打开 MRQ 队列」六个按钮全部改成 `CG.Button.Primary`，大小保持当前的（不传 ContentPadding，沿用样式 NormalPadding (12,7) + SButton 默认 ContentPadding (4,2)）。
- 核对现状：`一键改名`（`SCGLightRenamePage.cpp`）、`提交队列`、`打开 MRQ 队列`（`SCGSubmitPage.cpp`）已经是 `CG.Button.Primary`，未改；把仍是 Secondary 的三个改为 Primary：`SCGLightRenamePage.cpp` 的 `ScanLightsButton`、`SCGLightingPage.cpp` 的 `ScanLighting`、`SCGSubmitPage.cpp` 的 `RetryFailed`（`CG.Button.Secondary` 与 `CG.Button.Primary` 的 NormalPadding / PressedPadding 数值相同，所以尺寸不变）。
- 编译：`Test_ProjectsEditor Win64 Development`，6 action，UBA 12.91 s，总 14.86 s，Result: Succeeded。DLL 1,931,264 B（2026-12-22 13:06:59）SHA256 `18BE6C27C761A760A2FE121448E4E0129A35841C25A4E14962BA2F345464FE77`。
- 打包：`CGRenderManager_Precompiled_5.6.1.zip` 878,448 B（2026-12-22 13:07:08）SHA256 `97D337B4BAD82DFBAF59B8FB5D75A3FCDBB559F18D751C8B7DECE58AF62CD9EF`，75 项，自动升版 2.1.22 → **2.1.23**（Version 233）；包内 DLL 与本地一致；uplugin `Installed=true` / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。未实机点验。

## 2026-12-22 记录 #84 — 全局字号与圆角各缩小一档（2.1.22）

- 用户需求（m13092）：整个插件所有字体缩小 1 个字号；所有圆角（卡片 / 按钮 / 状态标签）缩小 1 px。
- 字体（`Source/CGRenderManager/Private/CGUIStyle.cpp`）：`CG.Font.Brand` 18→17、`Title` 18→17、`PageTitle` 22→21、`Section` 14→13、`Body` 12→11、`Small` 10→9；新增 `CG.ButtonText`（引擎 `ButtonText` = Regular 9 → 8），8 个带 `.Text(...)` 的 SButton 挂 `.TextStyle(&FCGUIStyle::Get().GetWidgetStyle<FTextBlockStyle>(FName(TEXT("CG.ButtonText"))))`；`CG.Input.Text` 的 `TextStyle` 字号 9→8；14 个原先未设字体的 STextBlock 显式设 `Regular 8`（原默认 9）。字面量：`SCGMainWindow.cpp` 15→14、16→15；`SCGLightingScanAndDetail.cpp` `MakeCJKFont(12, Bold)`→11、`MakeCJKFont(9)`→8；`SCGLightRenamePage.cpp` `MakeCJKFont(20)`→19（两处）、11→10、13→12。
- 圆角（`Source/CGRenderManager/Private/CGUIStyle.cpp`，41 处 `FSlateRoundedBoxBrush` 各 -1，0 不变）：Nav 6→5；Card / Card.Hover / Panel 7→6；SubCard 6→5；SubCard.Inset 5→4；Badge.* 5→4；HelpBadge 9→8；ActorRow 6→5；按钮 Primary / Secondary / Nav 6→5、Quiet 5→4、State 5→4；Input / Combo 5→4、CheckBox 3→2。
- 文档：`Docs/UI_DESIGN_SYSTEM.md` 字体表与圆角 / 导航文字数值同步；`Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 追加 2.1.22 小节。
- 编译：`Test_ProjectsEditor Win64 Development`，10 action，UBA 14.96 s，总 17.90 s，Result: Succeeded。DLL 1,931,264 B（2026-12-22 12:59:18）SHA256 `1B72B9EF825C94AE5D0FC910FA5B24929D377C6DB55917AFADA6BC29D06F77F8`。
- 打包：`CGRenderManager_Precompiled_5.6.1.zip` 877,917 B（2026-12-22 13:00:19）SHA256 `4169C0B231934A2B177FA197291E02191B573338AB6AE5D7575C34A89DD51C22`，75 项，自动升版 2.1.21 → **2.1.22**（Version 232）；包内 DLL 与本地一致；uplugin `Installed=true` / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。未实机点验。
- 说明：UE 自带详情面板（`IDetailsView`，如场景自发光 / AOV / ID 类型属性行）的字体由引擎 PropertyEditor 样式决定，不在插件样式表控制范围内。

## 2026-12-22 记录 #83 — 修复固定行高后小队列行内按钮被裁切（按钮覆盖样式 NormalPadding）（2.1.21）

- 用户反馈（m13066 截图 / m13067）：2.1.20 行高固定 36px 后，小队列行里的序号按钮和「复制」「删除」按钮文字只剩一小截（被裁切）。
- 根因：`SButton` 实际内边距 = `ContentPadding` **+** 样式 `NormalPadding`（`SButton.cpp`：`ContentPaddingAttribute.Get() + NormalPaddingAttribute.Get()`）。`CG.Button.Secondary` 的 NormalPadding = (12,7) → 上下再加 14px；序号按钮（ContentPadding (8,3) + Small 10pt 约 15.6）≈ 35.6px，复制/删除（(10,3) + 15.6）≈ 35.6px，远超行卡内 24px 内容区，被外层 `SBox.HeightOverride(32)` 裁掉。
- 修复（`Source/CGRenderManager/Private/SCGLightingPage.cpp` → `RebuildLightingQueueList`）：序号、复制、删除三个 `SButton` 都加 `.NormalPaddingOverride(FMargin(0.0f))` 与 `.PressedPaddingOverride(FMargin(0.0f))`（UE 5.6 SButton 支持），把样式 NormalPadding/PressedPadding 覆盖为 0；按钮高度 = ContentPadding + 文字行高 ≈ 21.6px。行高仍 = 槽位 4 + 行卡 32 = **36px**；输入框 `Padding(9,2)`、行卡 `Padding(4)` 等 2.1.20 的其它调整不变。其它页面按钮不受影响（只改小队列行的三个按钮）。
- `Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 追加 2.1.21 小节；README 不动。
- 编译：`Test_ProjectsEditor Win64 Development`，4 action，14.94 s，Result: Succeeded。DLL 1,925,120 B（2026-12-22 12:51:17）SHA256 `3847D72E8B0BB17456755F9EDD0A4B5B34D7166534CFAEDDD2763EFA0C55C70B`。
- 打包：`CGRenderManager_Precompiled_5.6.1.zip` 874,334 B（2026-12-22 12:51:25）SHA256 `E7D0429E214D05151A36712D4475927F7CF79F3470BEC80AE621D84CA1999578`，75 项，自动升版 2.1.20 → **2.1.21**（Version 231）；包内 DLL 与本地一致；包内 uplugin `Installed=true` / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。未实机点验（待用户截图确认）。

## 2026-12-22 记录 #82 — 小队列行高固定为 36px（2.1.20）

- 用户需求（m13033）：把行高压到指定数值 36px（此前为 AutoHeight，约 42–43px）。
- 改动（`Source/CGRenderManager/Private/SCGLightingPage.cpp` → `RebuildLightingQueueList`）：
  - `LightingQueueList->AddSlot().AutoHeight().Padding(0, 2)` 不变（上下各 2px）；在 `SCGQueueDropArea` 外包 `SNew(SBox).HeightOverride(32.0f)` → 每行总高 = 4 + 32 = **36px**。
  - 行卡内部上下 Padding 4×2 → 内容区 24px；名称输入框增加 `.Padding(FMargin(9.0f, 2.0f))`（原为 `CG.Input.Text` 的 9,6，Body 12pt 行高约 19 → 19+4=23 ≤ 24）。
  - 「复制」「删除」按钮 ContentPadding (10,4) → (10,3)（约 15.6+6=21.6px，保证在 24px 内）；序号按钮 (8,3)、勾选框 18px、模板下拉、预设 `SComboButton` 均已在 24px 内并 `VAlign_Center`。
  - 行内其余控件、拖动排序 / 序号 / 启用勾选 / 模板下拉 / 预设按钮 / 复制 / 删除逻辑均不变；`LightingData.json`、扫描/提交不变。
- `README.md` 第 63 行与 `Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 追加 2.1.20 小节。
- 编译：`Test_ProjectsEditor Win64 Development`，4 action，12.90 s，Result: Succeeded。DLL 1,924,608 B（2026-12-22 11:58:16）SHA256 `CFD3B2B5427F5DC629AB8228047F772542393E2DE7C8EC1A66B198686F6C03E7`。
- 打包：`CGRenderManager_Precompiled_5.6.1.zip` 873,481 B（2026-12-22 11:58:33），SHA256 `E0416DA1C8BE1CF83E29E661CFCAE7EB7164BC26B4FDA4F98FD0EDC56ECD373D`，75 项，自动升版 2.1.19 → **2.1.20**（Version 230）；包内 DLL 与本地一致；包内 uplugin `Installed=true` / `EngineVersion=5.6.0-43139311+++UE5+Release-5.6`，本地 uplugin `Installed=false`。未实机点验（按 100% DPI 的 Slate 字体度量推算，不随字体度量漂移，因为高度已显式固定；若 DPI 缩放 >100% 则按全局 UI 比例放大）。

## 2026-12-22 记录 #81 — 名字归类子卡标题/添加规则按钮/规则行宽度微调（2.1.19）

- 用户反馈（m12921）：① 「名字归类（灯光层）」子卡标题字号改为 10 常规；② 「+ 添加规则」按钮缩小；③ 每条规则行长度缩减一半。
- 改动（`Source/CGRenderManager/Private/SCGLightingScanAndDetail.cpp`）：
  - 子卡标题：`FCGUIStyle::Get().GetFontStyle("CG.Font.Body")`（12）→ `GetFontStyle("CG.Font.Small")`（10 Regular）。
  - 「+ 添加规则」按钮：ContentPadding (8,2) → (5,0)，文本字体改为 `MakeCJKFont(9)`。
  - 规则行：外层再包一层 `SHorizontalBox`——左半 `Slot().FillWidth(0.5f)` 放原整条规则行，右半 `Slot().FillWidth(0.5f)` 放 `SNew(SSpacer)`，规则行占可用宽度一半；`CG.Combo` 的 `WidthOverride` 160 → 120 以适配半宽。
- 不改：`LightingData.json` 字段、扫描 / 提交 / 隔离逻辑、Job 生成、MRQ 执行。
- README 第 86 行、`Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 追加 2.1.19 小节。
- 编译：`Test_ProjectsEditor Win64 Development`，4 action，13.70 s，Result: Succeeded。
- 打包：`CGRenderManager_Precompiled_5.6.1.zip` 873,107 B（2026-12-22 11:52:14），SHA256 `A0B1389FE4B5909396627C0678EDFD0A5B3D95D9FCC63DD57DB9F650E3094F07`，75 项，自动升版 2.1.18 → **2.1.19**（Version 229）；包内 DLL 1,923,584 B SHA256 `C0769F295585AA91856813BF2A49C122277596865AF6AEC69E55E7395CA7C10A`（与本地一致）；包内 uplugin `Installed=true` / `EngineVersion=5.6.0-43139311+++UE5+Release-5.6`，本地 uplugin `Installed=false`。未实机点验。

## 2026-12-22 记录 #80 — 名字归类子卡收小并加大缩进，规则改为一行（2.1.18）

- 用户反馈（m12830）：①「名字归类（灯光层）」作为文件夹开关卡内的独立外框子卡太大，缩进不够，看起来和上层文件夹开关卡平行；② 每条规则改为一行。
- 改动：
  - `CGUIStyle.cpp`：新增画刷 `CG.SubCard.Inset`（底色 `CGUIColors::Panel` 25,29,36，圆角 5，1px Border 描边）——嵌套子卡用更深底色与外层 `CG.SubCard` 区分层级。
  - `SCGLightingScanAndDetail.cpp`：
    - 新增匿名命名空间 `MakeLightingNestedExpandable(HeaderContent, Body, StateKey, bDefaultExpanded)`：HeaderPadding(5,2)、Padding(6,0,6,4)、标题字 `CG.Font.Body`、BorderImage `CG.SubCard.Inset`，仍用引擎 `ExpandableArea` 箭头与 `Lighting.NameRules` 记忆键。
    - 文件夹卡内名字归类槽位 `Padding(0,8,0,0)` → `Padding(26,8,0,0)`（左缩进 26px，比 Color「选择灯光子文件夹」的 20px 还多 6px）。
    - 名字归类标题「名字归类（灯光层）」由 `CG.Font.Section`（14 粗体）改 `CG.Font.Body`（12）；「+ 添加规则」按钮 ContentPadding (10,4) → (8,2)；空状态 padding 收紧。
    - 规则从两行合并为一行：「名字包含」（Small 灰字）+ 自适应宽输入框 + 「归入」（Small 灰字）+ `CG.Combo` 下拉（宽 220 → 160）+ 右侧红字 Quiet「删除」；规则槽 `Padding(2, 首条 4 / 其余 6, 2, 0)`。不再使用 `MakeLightingFieldLabel` 于规则行（Actor 区搜索 / 批量仍在用）。
  - `README.md` 第 86 行描述与 `Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 追加 2.1.18 小节同步。
- 编译：第一次失败——用户编辑器仍占用 DLL（LNK1104，UnrealEditor.exe PID 24608）；编辑器关闭后重试成功（link 2.73 s，BUILD_EXIT=0）。DLL 1,921,536 B（11:43:47）SHA256 `A41CF08A0FD9853482E2419C24BF96E8D4E8CBF05756C0CF0733E730773B4FDA`。
- 打包（自动升版 2.1.17 → 2.1.18，Version 228）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，871,814 B（11:43:56），SHA256 `19B8E8A47969233876D600984EE04F184D636E45944F0C2C576A94F290C2A87E`，75 项；zip 内 DLL 与本地一致；zip uplugin VersionName 2.1.18 / Version 228 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；源 uplugin Installed=false。
- 数据字段、扫描 / 提交逻辑未改。未实机点验（缩进量以视觉为准，必要时可再调）。未改 U100，未 push GitHub。

## 2026-12-22 记录 #79 — 灯光拆解详情区按 Dark Studio 重排：关卡 → 文件夹（含名字归类子卡）→ 角色可见性（2.1.17）

- 需求（用户 m12531 / m12637 / m12651）：先出方案再实施。定稿设计稿：`D:\Plugin_Develop\Worck\ui_mockups\lighting_final.png`。四块并为三段整宽纵向：**关卡开关 → 文件夹开关（灯光层，内含名字归类子区）→ 角色可见性**（原「角色可见性整宽 / 文件夹 0.65 与关卡 0.35 并排 / 名字归类独立折叠块」取消）；关卡开关改自动换行多列；原 4 行说明收进标题旁「?」悬停；名字归类并入文件夹开关卡内作独立外框子卡（独立折叠，沿用 `Lighting.NameRules` 记忆键，默认展开，折叠外层时随之隐藏），自带标题行（标题 + 「N 条」徽标 + 「?」提示 + 右侧「+ 添加规则」）；规则行改两行（`名字包含` 标签 92px + 输入框；`归入` 标签 + 下拉 220px + 右侧红字「删除」），规则间距 10px；角色可见性默认折叠（已保存的展开状态仍优先），`搜索` / `批量` 前加 92px 标签，「清除」「删除」改无底框 Quiet 文字按钮；列头（角色 / 可见 / 仅阴影 / 完全隐藏 / 坚持）+ 每角色一张 `CG.ActorRow` 圆角行卡（名字 TextPrimary + 四个固定列宽 58/68/78/54px 的状态按钮：选中=状态实色，未选中=Quiet 灰字）。
- 实现：
  - `CGUIStyle.cpp`：新增画刷 `CG.HelpBadge`（18×18 圆形仅描边）、`CG.ActorRow`（角色行圆角卡）；新增 `CG.Combo`（引擎 ComboBox 派生，按钮外壳换 CG 输入框外观：normal Panel/Border、hovered CardHover/Accent、padding 10,6；弹出菜单与箭头沿用引擎）。
  - `SCGMainWindow.h`：`MakeLightingExpandable(..., bool bDefaultExpanded = true)`；`MakeLightingFolderArea(const FCGLightingDetailView& View, FCGSmallQueue& Queue)`。
  - `SCGLightingScanAndDetail.cpp`：匿名命名空间新增 `MakeLightingQuietButton` / `MakeLightingHelpIcon` / `MakeLightingFieldLabel` / 列宽常量 `ActorStateColumnWidths`，移除不再使用的 `MakeLightingSmallButton`；改动 `MakeLightingActorArea`、`RebuildLightingActorRows`、`MakeActorStateButton`（未选中 Quiet + ContentPadding(2,3)）、`MakeLightingFolderArea`（说明进「?」、末尾嵌套 `MakeLightingNameRuleArea`）、`MakeLightingNameRuleArea`（提示进「?」、两行规则、`CG.Combo` 下拉、右侧「+ 添加规则」）、`MakeLightingSublevelArea`（`SWrapBox::UseAllottedSize(true)` + InnerSlotPadding 26,1）、`RebuildLightingDetail`（关卡 → 文件夹 → 角色）。
  - 数据字段（LightingData.json）、扫描 / 提交 / 隔离逻辑、MRQ Job 生成均未改。
- 编译：Succeeded（17.11 s，12 action；UBA 15.28 s）。DLL 1,916,416 B（11:35:42）SHA256 `8C5EA98D5A0C3CDE6E489624AF58D0E3E8EC8B60013F62EEBF4D6002992465A5`。
- 打包（自动升版 2.1.16 → 2.1.17，Version 227）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，868,277 B（11:36:27），SHA256 `B96398F398D64770C865B30EDC20F825219F792DCC4D2B7D63A012AFF6318E76`，75 项；zip 内 DLL 与本地一致；uplugin VersionName 2.1.17 / Version 227 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；源 uplugin Installed=false。
- `README.md` 灯光拆解段落同步；`Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 追加 2.1.17 小节。未实机点验，未改 U100，未 push。

## 2026-12-21 记录 #78 — 提交渲染页：删除操作卡，三个按钮移到「任务清单」卡标题右侧，打开 MRQ 队列改为 Primary（2.1.16）

- 需求（用户 m12445）：「1、[提交队列] [重试失败] [打开 MRQ 队列] 三个横排按钮移动到任务清单卡，标题右边；2、[打开 MRQ 队列] 按钮换成 CG.Button.Primary；3、删除整个操作卡」。
- 实现（`SCGSubmitPage.cpp::MakeSubmitPage`）：
  - 删除整张「渲染任务控制台」操作卡（`CG.Card(14,10)`：标题 + 灰色提示「提交前请确认镜头启用状态、灯光拆解队列及输出目录。」+ 三个按钮）；同时移除 `SubmitWorkspaceTitle` / `SubmitWorkspaceHint` 两个 LOCTEXT（源码中已无引用）。
  - 「任务清单 / 执行状态」`CG.Card` 标题由单行 `STextBlock` 改为 `SHorizontalBox`：左 `FillWidth(1.0f).VAlign(VAlign_Center)` 标题（`CG.Font.Section` / TextPrimary），右三个 `AutoWidth().VAlign(VAlign_Center).Padding(6,0,0,0)` 按钮按原顺序横排：**提交队列**（`CG.Button.Primary`）、**重试失败**（`CG.Button.Secondary`）、**打开 MRQ 队列**（`CG.Button.Primary`，原为 `CG.Button.Quiet`）。`IsEnabled_Lambda(!IsRenderInProgress())`、`OnClicked` 绑定、ToolTip 均保持不变。
  - 页头之后只剩一个内容槽：`.FillHeight(1.0f).Padding(0.0f, 14.0f, 0.0f, 0.0f)`（与其他页面页头→内容间距一致）；原操作卡槽的 `Padding(0,8,0,12)` 删除。
- 编译：Succeeded（9.37 s，4 action；UBA 6.40 s）。DLL 1,890,816 B（20:21:26）SHA256 `9E8915ECEB4E024C8D6A88C79E7C1E532B83315C1DACF1CDBE5E47EDECE5CE30`。
- 打包（自动升版 2.1.15 → 2.1.16，Version 226）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，856,412 B（20:21:35），SHA256 `33A05DD6413417AB272D37CE8807E660549C5484DB01E6AA1EF334E4E3392FD9`，75 项；zip 内 DLL 与本地一致；uplugin VersionName 2.1.16 / Version 226 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。
- `Docs/UI2_PHASE5_LIGHTING_SUBMIT.md` 追加 2.1.16 小节；README 提交渲染段落同步。未实机点验，未改 U100，未 push。

## 2026-12-21 记录 #77 — 灯光拆解页去掉「渲染拆解工作区」提示行，重新加载按钮移到页头右侧（2.1.15）

- 需求（用户 m12383）：「1、删除工作区行：左「渲染拆解工作区」灰色文字 ………………… 2、右 [重新加载]（CG.Button.Secondary）移动到页头右边」。
- 实现（`SCGLightingPage.cpp::MakeLightingPage`）：删除原「页头」槽 + 独立的 `.AutoHeight().Padding(0,8,0,10)` 工作区行（含 `LightingWorkspaceHint`「渲染拆解工作区」灰色文字与右侧「重新加载」按钮）；合并为一个页头行：`SHorizontalBox` → 左 `FillWidth(1.0f).VAlign(VAlign_Top)` 槽放 `MakePageHeader("灯光拆解", "组织镜头与小队列，配置灯光层、角色层及 AOV；F12 提交渲染队列")`，右 `AutoWidth().VAlign(VAlign_Top)` 槽放「重新加载」按钮（`CG.Button.Secondary`，点击逻辑不变：`LoadLighting(); RebuildLightingShotList(); RebuildLightingQueueList();`）。三栏容器槽改为 `.FillHeight(1.0f).Padding(0.0f, 14.0f, 0.0f, 0.0f)`（与镜头管理 / 灯光改名页页头→内容间距一致）。`LightingWorkspaceHint` 文本已从源码移除。
- 编译：Succeeded（16.64 s，4 action；UBA 13.71 s）。DLL 1,893,376 B（20:09:58）SHA256 `A73FB3EC266751C69442D2E5D671BE11FA0CD304577A055F560FF25E26D5655C`。
- 打包（自动升版 2.1.14 → 2.1.15，Version 225）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，856,712 B（20:10:07），SHA256 `4EF41FE50C2FD64ECB2576848482963C0D3F920785083F4EA0F86763F814AC4D`，75 项；zip 内 DLL 与本地一致；uplugin VersionName 2.1.15 / Version 225 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；源 uplugin Installed=false。
- `Docs/UI2_PHASE5_LIGHTING_SUBMIT.md` 追加 2.1.15 小节；README 灯光拆解条目同步（页头右侧「重新加载」）。未实机点验，未改 U100，未 push。

## 2026-12-21 记录 #76 — 灯光改名：「命名组合」参考全局输出设置的 UI / 控件排布（2.1.14）

- 需求（用户 m12226）：「灯光改名」页面中的「命名组合」，参考「渲染参数 → 全局输出设置」的 UI 和控件排布。
- 实现：`LightRename/CGLightRenameCustomization.cpp` 新增 `FCGLightRenameCustomization::MakeWidget(UCGLightRenameObject*)`（直接 Slate，对齐 `CGOutputSettingsCustomization.cpp::MakeWidget` 的「文件名组合」行）：`CG.SubCard`(12,10) → 左列 92px 标签「命名组合」（Body / TextSecondary / 顶部对齐，右距 14）+ 右列 FillWidth `SVerticalBox`：`SWrapBox`(UseAllottedSize(true)、槽右距 18、下距 8) 内放默认 `SCheckBox`（Body / TextPrimary）大文件夹 / 小文件夹 / 自定义 + 140px `CG.Input.Text` 输入框（仅勾选自定义可编辑、逐字写入示例、提交 Trim）；下方「示例：…」Small / TextMuted / AutoWrap。
- `SCGLightRenamePage.cpp`：「命名规则」CG.Card 内去掉 `CG.Panel(8) → LightRenameDetailsView`，改为 `FCGLightRenameCustomization::MakeWidget(LightRenameObject)`；`SCGMainWindow.cpp` 不再创建 `LightRenameDetailsView`，`SCGMainWindow.h` 删除该成员；`CGLightRenameCustomization.h` 增加 MakeWidget 声明；旧 `CustomizeDetails` 路径保留（整行显示同一 MakeWidget）。数据与逻辑（SegmentOrder、BuildExampleText、BuildRenamedHead、扫描、一键改名）完全未改。
- 编译：Succeeded（18.40 s）。DLL 1,893,888 B（19:56:24）SHA256 `61E662423D6CD17AC20A7E2DE6D245786C2D3E56545B158BBA0C411DC282018B`。
- 打包（自动升版 2.1.13 → 2.1.14，Version 224）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，855,351 B（19:56:45），SHA256 `511577D84E6222A5AD366370DCA9FCB77F406958B436CC76F87D3D81C1E7E477`，75 项；zip 内 DLL 与本地一致；uplugin VersionName 2.1.14 / Version 224 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。
- `Docs/UI2_PHASE5_LIGHTING_SUBMIT.md` 已追加 2.1.14 小节；README 灯光改名条目同步。未实机点验，未改 U100，未 push。

## 2026-12-21 记录 #75 — 灯光改名：按钮移到「扫描结果」卡标题行右侧（2.1.13）

- 需求（用户 m12193）：页头 SHorizontalBox 只保留左侧（FillWidth）「灯光改名」标题 + 副标题；「扫描结果」卡的标题行 = 左「扫描结果」+ 右侧 SHorizontalBox（[扫描场景灯光] Secondary、[一键改名] Primary）；删除右侧灰字「按大文件夹 / 小文件夹分组」。
- 实现（`SCGLightRenamePage.cpp::MakeLightRenamePage`）：页头去掉右侧按钮槽；「扫描结果」卡标题行右侧 AutoWidth 槽（VAlign_Center）放嵌套 SHorizontalBox 的两个按钮（Primary 左边距 8）；删除 `RenameResultsHint` 文本。命名规则卡、结果区（灰字统计行 / 大 & 小文件夹 SExpandableArea / Actor 灰字 30px 缩进）与全部扫描、改名、分组逻辑不变。
- 编译：Succeeded（10.16 s）。DLL 1,887,744 B（2026-12-21 19:50:44），SHA256 `E747F536F50A0A7B48BDC0D6DD488B1AB7A78535EDDC9E960CC5AE70A253217F`。
- 打包（自动升版 2.1.12 → 2.1.13，Version 223）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，853,142 B（19:50:54），SHA256 `6E4F9F3155ABEC4EF6C021B9B52A5EC20F76EC00CEB9F66E2D77A950D444F105`，75 项；zip 内 DLL 与本地一致；uplugin VersionName 2.1.13 / Version 223 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；源 uplugin Installed=false。
- `Docs/UI2_PHASE5_LIGHTING_SUBMIT.md` 已补记 2.1.13 小节；未在编辑器内实机点验；未改 U100，未推送 GitHub。

## 2026-12-21 记录 #74 — 灯光改名：操作按钮移回页头右侧，删除操作卡（2.1.12）

- 需求（用户 m12156）：页头 SHorizontalBox 左（FillWidth）为「灯光改名」标题 + 副标题；右侧为 [扫描场景灯光] Secondary + [一键改名] Primary；CG.Panel 内不再有操作卡，只保留「命名规则」与「扫描结果」两张 CG.Card。
- 实现（`SCGLightRenamePage.cpp::MakeLightRenamePage`）：页头 SHorizontalBox 追加右侧 AutoWidth 槽（VAlign_Top，左距 12、上距 2），内含嵌套 SHorizontalBox 的两个按钮（Secondary / Primary，Primary 左边距 8）；删除独立操作卡 CG.Card；CG.Panel(16,14) 内为「命名规则」CG.Card（AutoHeight，下间距 10）→「扫描结果」CG.Card（FillHeight）；扫描结果区、折叠组与扫描/改名逻辑不变。
- 编译：Succeeded（10.50 s）。DLL 1,888,768 B（2026-12-21 19:45:18），SHA256 `17B0D37876B2102BA93502A51A1643E9EEEDAA97A6CA98369FBEA083A61CFF54`。
- 打包（自动升版 2.1.11 → 2.1.12，Version 222）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，853,400 B（19:45:28），SHA256 `7964D5ACD88089B7FE314104D7C15CDC9CD4E8825F4C244DC9F4D3EE92895C54`，75 项；zip 内 DLL 与本地一致；uplugin VersionName 2.1.12 / Version 222 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；源 uplugin Installed=false。
- `Docs/UI2_PHASE5_LIGHTING_SUBMIT.md` 已补记 2.1.12 小节；未在编辑器内实机点验；未改 U100，未推送 GitHub。

## 2026-12-21 记录 #73 — 灯光改名页层级重排（2.1.11）

- 需求（用户 m12113）：灯光改名页按新层级——页头 SHorizontalBox 左 FillWidth 的「灯光改名」标题 + 副标题；下方 CG.Panel（Padding 16,14）占满剩余高度（顶部距页头 14）。面板内：操作卡 CG.Card 仅一行，左侧「扫描场景灯光」Secondary +「一键改名」Primary（删除「批量命名工作流」标题与提示文案）；CG.Card「命名规则」标题 → CG.Panel Padding(8) → LightRenameDetailsView；CG.Card「扫描结果」占满剩余高度 → 标题行（左标题 + 右灰字「按大文件夹 / 小文件夹分组」）→ CG.Panel Padding(8) → SScrollBox → LightRenameListBox（灰字统计行「共  N 个文件夹  /  M 个 Actor」；大文件夹 SExpandableArea 13px Bold、小文件夹 11px，默认展开，ToolPanel.GroupBorder；Actor 灰字缩进 30px）。
- 实现（`SCGLightRenamePage.cpp::MakeLightRenamePage`）：页头改 SHorizontalBox + FillWidth MakePageHeader；整页内容包进 CG.Panel(16,14)，三张 CG.Card 之间下间距 10；操作卡去标题/提示、按钮左对齐（Primary 左边距 8）；「命名规则」「扫描结果」两卡结构不变；扫描 / 改名 / 分组逻辑与空态未改。
- 编译：Succeeded（10.39 s）。DLL 1,889,280 B（2026-12-21 19:37:22），SHA256 `9BF7AE9BAEA7221FF5B2EE2E03F1F3D20F3D597AD23E88DEE046726E9869231D`。
- 打包（自动升版 2.1.10 → 2.1.11，Version 221）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，853,161 B（19:37:31），SHA256 `BD671BF451E4D7907B67A93628FCAC31F38CD9C9B1728B54660B319147FF4AF7`，75 项；zip 内 DLL 与本地一致；uplugin VersionName 2.1.11 / Version 221 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；源 uplugin Installed=false。
- `Docs/UI2_PHASE5_LIGHTING_SUBMIT.md` 已补记 2.1.11 小节；未在编辑器内实机点验；未改 U100，未推送 GitHub。

## 2026-12-21 记录 #72 — 镜头管理页按钮移到列表标题行（2.1.10）

- 需求（用户 m12057）：按调整后的镜头管理页层级——副标题改为「统一管理镜头编号与帧范围，设置将保存在当前项目Config中。」；页头仅保留 `MakePageHeader`；「重新加载」「+  新增镜头」从页头移到 CG.Panel 的「镜头列表」标题行右侧（蓝色计数胶囊之后）。
- 实现（`SCGShotsPage.cpp::MakeShotsPage`）：页头 SHorizontalBox 只剩左侧 FillWidth 槽的 MakePageHeader（副标题文案更新）；面板标题行依次为「镜头列表」→ CG.Badge.Info 计数胶囊（Padding 8,1，「共 N 个镜头」Small 白字，随 Shots.Num() 刷新）→ FillWidth(1.0f).HAlign(HAlign_Right) 的「重新加载」Secondary → AutoWidth 左边距 8 的「+  新增镜头」Primary（白字）。按钮行为 / 文字、镜头卡片（CG.Card → CG.SubCard）、空态与数据校验逻辑未改。
- 编译：Succeeded（7.58 s）。DLL 1,889,792 B（2026-12-21 19:30:22），SHA256 `A37589CAA9ED2E5526679442B554F3A4A0FFA60FBEF2E7EF07A7B2D0386DFA6B`。
- 打包（自动升版 2.1.9 → 2.1.10，Version 220）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，852,534 B（19:30:36），SHA256 `19F6A32B726C804BD3F1DB620FCFA0236F9220BCC207086D227125987371C799`，75 项；zip 内 DLL 与本地一致；uplugin VersionName 2.1.10 / Version 220 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。源 uplugin Installed=false。
- `Docs/UI2_PHASE3_SHOT_MANAGEMENT.md` 已补记 2.1.10 小节；未在编辑器内实机点验；未改 U100，未推送 GitHub。

## 2026-12-21 记录 #71 — 回退版本 2.1.9（撤销记录 #70）

- 需求（用户 m12005）：「退回版本 2.1.9」。
- 执行：`git revert --no-commit 12a7e22` 撤销记录 #70（灯光改名 / 灯光拆解 / 提交渲染三页的 CG.Panel → CG.Card → CG.SubCard 层级重构）；工作树与 2.1.9（提交 b24f064）一致（`git diff b24f064` 为空）。uplugin 回到 VersionName 2.1.9 / Version 219。
- 编译：Succeeded（6 actions，UBA 12.77 s，总 16.00 s）。DLL 1,889,280 B（2026-12-21 19:15:44），SHA256 `584BFED8A776EE3504ECFB78FD72D5612449B62D4AB70D6E604C0673BC3ABC1A`。
- 重新打包（`-NoBump`，保持 2.1.9）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，852,074 B（19:15:56），SHA256 `BD682AAB42E3C30F77C6A6A0E5AAC44D41F4252337D89C244249708F02E95E25`，75 项（72 文件）；zip 内 DLL 与本地一致；uplugin VersionName 2.1.9 / Version 219 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。
- Docs 中的 2.1.10 小节随提交一并回退；未实机点验；未动 U100，未推送 GitHub。

## 2026-12-21 记录 #69 — 计数胶囊文字颜色改为白色（2.1.9）

- 需求（用户 m11821）：`[共 N 个镜头]` 胶囊卡色与字色太接近，文字换成白色，其他页面同步。
- 实现：`SCGShotsPage.cpp::MakeShotsPage` 的计数胶囊文字色 `FCGUIStyle::ColorInfo()` → `FLinearColor::White`；`SCGLightingScanAndDetail.cpp` 的 `MakeLightingCountBadge`（角色可见性「显示 N / 共 M」、文件夹「已开 N / M」、名字规则「N 条」、关卡「已开 N / M」）同样改为 `FLinearColor::White`。底色均保持 `CG.Badge.Info`（#1A3352）不变。
- 编译：Succeeded（16.62 s）。DLL 1,889,280 B（2026-12-21 19:02:53），SHA256 `47EBB486146D761154A678820BBF5B5A0258D367BF9F037A6DE33BA27A6DFC33`。
- 打包（自动升版 2.1.8 → 2.1.9，Version 219）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，851,571 B（19:02:57），SHA256 `C538F738807BD9FE7B773E4C5BF20D6694C2D5FDA57866B2CB923A1254E89EEB`，75 项；zip 内 DLL 与本地一致；uplugin VersionName 2.1.9 / Version 219 / Installed=true。
- Docs（UI2_PHASE3、UI2_PHASE6）已补记；未在编辑器内实机点验；未改 U100，未推送 GitHub。

## 2026-12-21 记录 #68 — 镜头管理页排布层级（2.1.8）

- 需求（用户 m11767）：「镜头管理页面的 UI 排布层级」。
- 实现（`SCGShotsPage.cpp`）：
  - `MakeShotsPage`：页头改为 SHorizontalBox —— 左 `MakePageHeader("镜头管理", 说明)`，右「重新加载」（Secondary）与「+ 新增镜头」（Primary）；删除独立「镜头总数」摘要卡与「工作流 / …」提示行；「镜头列表」标题行改为 标题 + 蓝色计数胶囊（CG.Badge.Info，`共 N 个镜头`，随 Shots.Num() 刷新），移除列提示「编号 / 帧设置模式 / 参数」。外层 CG.Panel Padding 16,14，标题行下间距 10。
  - `MakeShotRow`：CG.Card（Padding 14,12）内头部行不变，参数字段 `MakeShotFieldsRow` 整体包进深色 `CG.SubCard`（Padding 12,10）；头部与子卡间距 12→10。层级 CG.Panel → CG.Card（每个镜头）→ CG.SubCard（参数字段）。
  - 空状态、ShotListBox、全部数据与交互逻辑未改。
- 编译：Succeeded（9.45 s）。DLL 1,889,280 B（2026-12-21 18:58:10），SHA256 `3E47568EEFA50BE57FEDBB6BE256E6389F4A8E6F34CDB04A5E201FFA855E9D0D`。
- 打包（自动升版 2.1.7 → 2.1.8，Version 218）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，850,607 B（18:58:19），SHA256 `4FB7D5139BC78E95584CD54E0B9B2873C2BE79B37426ECADBD2A86D90D58A452`，75 项；zip 内 DLL 与本地一致；uplugin VersionName 2.1.8 / Version 218 / Installed=true。
- `Docs/UI2_PHASE3_SHOT_MANAGEMENT.md` 已补记；未在编辑器内实机点验；未改 U100，未推送 GitHub。

## 2026-12-21 记录 #67 — 删除「全局输出设置」说明（2.1.7）

- 需求（用户 m11744）：全局输出设置的说明删除。
- 实现（`SCGSettingsPage.cpp::MakeOutputSection`）：删除 `OutputSectionDesc` 的 STextBlock 槽（说明「统一控制渲染文件的保存位置、格式、命名规则与目录结构。」）；标题槽 Padding bottom 5→10。标题与下方 CG.Card→5×CG.SubCard 结构不变。
- 编译：Succeeded（9.24 s）。DLL 1,890,304 B（2026-12-21 18:53:13），SHA256 `EC7CEB5753CB11746523D932ADA2734DAED8ACCBA59F4D221530781D33E98C89`。
- 打包（自动升版 2.1.6 → 2.1.7，Version 217）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，850,922 B（18:53:16），SHA256 `FBFDA70A7ECBB1733FF2B33627615598D135E7DBFED99246770FBB0871E9A59E`，75 项；zip 内 DLL 与本地一致；uplugin VersionName 2.1.7 / Version 217 / Installed=true。
- 未在编辑器内实机点验；未改 `D:\bug\U100`，未推送 GitHub。

## 2026-12-21 记录 #66 — 输出设置五行各加一层深色子卡片（2.1.6）

- 需求（用户 m11717）：输出目录 / 输出格式 / 输出尺寸 / 文件名组合 / 文件名层级，再各加一层深色卡片分割开。
- 实现（`OutputSettings/CGOutputSettingsCustomization.cpp::MakeWidget`）：新增 `MakeSubCard`（`SBorder` + `CG.SubCard` 画刷 + `Padding(12, 10)`），把五行的 `MakeLabeledRow(...)` 各自包进一张 `CG.SubCard`（填充 `#1C212B`、圆角 6、1px 描边 `#303846`，比外层 `CG.Card` 的 `#222833` 暗）；行间仍保留 `RowGap=10`。层级变为 `CG.Panel` → `CG.Card` → 5 张 `CG.SubCard`。行内标签、控件、间距逻辑未动。
- 编译：4 action，Succeeded（6.10 s）。DLL 1,891,840 B（2026-12-21 18:50:39），SHA256 `B97F91E5227878D155D48CCC897228870D6B2457BB09C596A89ABA6344392766`。
- 打包（自动升版 2.1.5 → 2.1.6，Version 216）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，851,320 B（18:50:47），SHA256 `44287EEB7EF65C31E1B14327A7FC4A045EFF2235286C6566F433AF0BA6C9A465`，75 项；zip 内 DLL 与本地一致；uplugin VersionName 2.1.6 / Version 216 / Installed=true。
- 未在编辑器内实机点验；`Docs/UI2_PHASE7_SETTINGS_FORM.md` 补记；未改 `D:\bug\U100`，未推送 GitHub。

## 2026-12-21 记录 #65 — 输出设置五行包进一张 CG.Card 卡片（2.1.5）

- 需求（用户 m11690）：「输出目录 / 输出格式 / 输出尺寸 / 文件名组合 / 文件名层级」包在一张 `CG.Card` 卡片（`SBorder`）里。
- 实现：`SCGSettingsPage.cpp::MakeOutputSection` 中，在「全局输出设置」标题、说明的下方，用 `SNew(SBorder).BorderImage(FCGUIStyle::Get().GetBrush("CG.Card")).Padding(FMargin(14.0f, 12.0f))` 包住 `FCGOutputSettingsCustomization::MakeWidget(OutputSettingsObject)`（返回五行竖排的 `SVerticalBox`）。外层面板仍为 `CG.Panel`；卡片与「渲染配置模板」区的 `CG.Card` 同款圆角 7 / 描边 1px（色 `#222833`），五行排版与逻辑未动。
- 编译：4 action，Succeeded（8.72 s）。DLL 1,891,328 B（2026-12-21 18:44:12），SHA256 `E4698AA8105409EAF199E6D1CE456D6729AAA0E89477BC48175D8FF9E4A5CCEC`。
- 打包（自动升版 2.1.4 → 2.1.5，Version 215）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，850,856 B（18:44:21），SHA256 `113EED4D6C337C99C9AADC5A5301851EC40EECF58EFC2A89EBE948F78078F113`，75 项；zip 内 DLL 与本地一致；uplugin VersionName 2.1.5 / Version 215 / Installed=true。
- 未在编辑器内实机点验；`Docs/UI2_PHASE7_SETTINGS_FORM.md` 补记；未改 `D:\bug\U100`，未推送 GitHub。

## 2026-12-21 记录 #64 — 修复文件名组合 / 文件名层级勾选按钮未横向排布（2.1.4）

- 现象（用户 m11610）：文件名组合 / 文件名层级的勾选按钮没有横向排布（一行一个）。
- 原因：UE 5.6 `SWrapBox` 的 `PreferredSize` 默认仅 100px，未开启 `UseAllottedSize` 时按固定 100px 换行；而每个勾选按钮都比 100px 宽 → 全部自动换到下一行。（上游 2.1.1 的 `.UseAllottedWidth(true)` 是 Slate 不存在的参数，编译修复时整行删掉后留下这个默认值问题。）
- 修复：`OutputSettings/CGOutputSettingsCustomization.cpp::MakeWidget` 两处 `SNew(SWrapBox)` 加 `.UseAllottedSize(true)`（5.6 正确参数名；`SWrapBox::Tick` 会把 `PreferredSize` 设为 allotted 宽度）→ 按可用宽度横向排布，放不下才换行。其余布局、文案与逻辑未动。
- 编译：4 action，`Result: Succeeded`（6.44 s）。DLL 1,890,816 B（2026-12-21 18:30:13），SHA256 `50F0DE32335AAA274892306E14B12CF0309675CA3981ADB6C84E8E762A9FB545`。
- 打包（自动升版 2.1.3 → 2.1.4，Version 214）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，850,163 B（18:30:23），SHA256 `2600521F8B5E755DEBA07B86766459FC3EDE1702617FD381E6B23928E62AE746`，75 项；zip 内 DLL 哈希与本地一致；uplugin VersionName 2.1.4 / Version 214 / Installed=true。
- 未在编辑器内实机点验；`Docs/UI2_PHASE7_SETTINGS_FORM.md` 补记；未改 `D:\bug\U100`，未推送 GitHub。

## 2026-12-21 记录 #63 — 渲染参数页精简与表单化（2.1.3）

- 需求（用户 m11485）：删除顶部「配置模板 / 输出规则」摘要卡、`WORKSPACE` 提示行、`MoviePipeline` 文字说明、01–04 编号；`LUMEN`→`Lumen`、`PATH TRACING`→`路径追踪`；全局输出设置改为「输出目录：输入 + 浏览；输出格式：横向勾选；输出尺寸：半尺寸；文件名组合：横向勾选 + 示例；文件名层级：横向勾选 + 示例」。
- 实现（只改界面与依赖，不动数据字段、JSON 存档结构与 Job 生成逻辑）：
  - `SCGSettingsPage.cpp`：`MakeRenderSettingsPage` 去掉两张摘要卡与 `SettingsWorkspaceHint` 行，「重新加载设置」按钮移到页眉行右侧（点击逻辑不变）；`MakeConfigTemplatesSection` 删除 `TemplateSectionDesc` 说明槽，标题 padding 5→10；模板标题 `LUMEN`→`Lumen`、`PATH TRACING`→`路径追踪`（`AOV`/`ID` 不变）。
  - `OutputSettings/CGOutputSettingsCustomization.cpp::MakeWidget` 重写为「左标签 + 右控件」两列表单（标签列 92px，行距 10）：**输出目录** = `CG.Input.Text` 输入框 + 新「浏览」按钮（`IDesktopPlatform::OpenDirectoryDialog`，起点为当前输出根目录/项目目录，选中路径把 `\` 换成 `/` 写回 `OutputRoot` 并 `NotifyChanged()` 自动保存；留空仍默认项目目录 / Render）；**输出格式** = EXR / PNG 横向勾选；**输出尺寸** = 半尺寸勾选；**文件名组合** = `SWrapBox` 横向勾选（镜头号 / 小队列名称 / 大文件夹 / 小文件夹 / 自定义1+输入 / 自定义2+输入 / 分隔符+输入），下方为 `示例：…`（`BuildFilePreview`）；**文件名层级** = `SWrapBox` 横向勾选（镜头号 / 小队列名称 / 大文件夹 / 小文件夹），下方为 `示例：…`（`BuildFolderPreview`）；`示例：` 落在右列并与之左对齐。删除 01/02/03/04 标题与分隔线；`示例：` 的双语字面量不变，预览构建逻辑未动；面向 `IDetailsView` 的旧行构建代码保留未删。
  - `CGRenderManager.Build.cs`：私有依赖新增 `DesktopPlatform`；`CGOutputSettingsCustomization.cpp` 新增 `DesktopPlatformModule.h` / `IDesktopPlatform.h` / `Framework/Application/SlateApplication.h` 引用。
  - `README.md` 第二节重写为新布局；新增 `Docs/UI2_PHASE7_SETTINGS_FORM.md`。
- 编译：`Build.bat Test_ProjectsEditor Win64 Development -Project=...Test_Projects.uproject -WaitMutex -NoHotReloadFromIDE`，Build.cs 变更触发 makefile 重建，5 action，`Result: Succeeded`（总 10.21 s）。DLL `UnrealEditor-CGRenderManager.dll` 1,890,816 B（2026-12-21 18:24:22），SHA256 `BA9E86A533E247220CA52CB057EC08FDD1A385829EC8F04309BCA6F59BD79EFF`。
- 打包（自动升版 2.1.2 → 2.1.3，Version 213）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，850,127 B（18:24:51），SHA256 `371EED88EF39891B5F21F137B426A01377AA5D3DF480D1D268FB3A866CFC03C5`，75 项；zip 内 DLL 哈希与本地一致；uplugin VersionName 2.1.3 / Version 213 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6；源码树 uplugin 同步为 2.1.3。
- 未在编辑器内实机点验（本环境不启动编辑器）；未改 `D:\bug\U100`，未推送 GitHub。

## 2026-12-21 记录 #62 — 修复灯光拆解页勾选框未勾选时不可见

- 现象（用户 m11400）：灯光拆解页面的勾选框，未勾选的时候都消失不见（勾选时可见）。
- 原因：#61 新增 `CG.CheckBox` 时把 Starship `Checkbox` 样式的三张底框 Brush 换成了 `FSlateRoundedBoxBrush(Panel, 4, Border, 1)`，没有传 ImageSize（默认 0）。`SCheckBox` 的 CheckBox 分支用 `SImage` 画底框，SImage 的期望尺寸来自 `Brush.ImageSize` → 底框尺寸 0x0；未勾选时勾选图标又是 `FSlateNoResource`（尺寸 0）→ 整个 SOverlay 被布局成 0x0，什么都看不到；勾选时由继承的勾选图标（16x16）撑开尺寸，所以能看到。Starship 原样式底框是 18x18。
- 修复（`CGUIStyle.cpp`）：`CG.CheckBox` 的三张底框 Brush（Background / Hovered / Pressed）统一传 `FVector2f(18, 18)` 的 ImageSize，圆角改 3.0f 与 Starship 对齐。仅样式改动，未动逻辑。
- 编译：4 action，Succeeded（6.38 s）。DLL 1,892,352 B（2026-12-21 18:12:22），SHA256 `846DD1486F439BA3835551DBB007C4EE9F202D58085683D6D171E9F702DAAB0C`。
- 打包（自动升版 2.1.1 → 2.1.2，Version 212）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，补入 `Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 的修复说明后用 `-NoBump` 重打，最终 848,674 B（18:12:49；首包 18:12:31 为 848,470 B，SHA `59D15327…8FAF`），74 项，SHA256 `7882C912A5CD60A384B190F1B0ACD9E4A0501E0BE3F31360466D5C8AE884F757`；zip 内 DLL 哈希与本地一致；uplugin VersionName 2.1.2 / Version 212 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。
- 未在编辑器内点验（按引擎源码定位并修复）；未改 `D:\bug\U100`，未推送 GitHub。

## 2026-12-21 记录 #61 — 导入 2.1.1 源码并接力 Dark Studio 新 UI（灯光拆解详情区 + 小队列行）

- 需求（用户 m11016）：读取 `C:\Users\ywj129\Downloads\CGRenderManager` 的 2.1.1 代码覆盖进现有源码，着重读取新 UI 设计部分，接力制作新 UI。
- 导入：Downloads 的 UI 2.1.1 源码（`CGUIStyle`/`CGUIWidgets` 本地 StyleSet `CGRenderManager.UI`、六页 Dark Studio 界面、`Docs/`、`README_UI2_FINAL.md`）覆盖到工作区；`CGRenderManager.uplugin` 为 VersionName 2.1.0 / Version 210。UBT 编译通过（26 action，22.62 s）。
- 接力内容（只改界面样式，不改数据、存档、扫描规则、Job 生成与 MRQ 执行）：
  - `CGUIStyle.cpp`：新增 `CG.SubCard` 圆角卡片画刷、`CG.Button.State.Visible / ShadowOnly / Hidden / Holdout` 四态实色按钮样式（普通/悬停/按下/描边）、`CG.CheckBox`（Starship Checkbox 深色圆角底框 + 勾选图标）。
  - `SCGMainWindow.h` / `SCGLightingScanAndDetail.cpp`：新增 `MakeLightingExpandable`（`CG.SubCard` 卡片 + 折叠状态沿用 `CGUIState`）；角色可见性、灯光层开关、名字归类、关卡开关等分区的标题行改为「标题 + 计数徽标」；角色搜索框与「清除」、四个批量按钮与每行四态按钮（选中实色、未选中 `CG.Button.Secondary`，状态变更后重建即切换高亮）、Color 子文件夹子区、名字归类规则行（前缀输入框 `CG.Input.Text`、「归入」、下拉文字、删除按钮）全部换成 Dark Studio 样式；说明文字统一小号弱化色。
  - `SCGLightingPage.cpp`：小队列行的拖动把手、序号/复制/删除按钮、启用勾选、队列名输入框与空态文案统一为新样式。
  - 未改动：三栏布局顺序、存档结构、拖拽排序、F12 与模板下拉内容；未修改 `D:\bug\U100`，未推送 GitHub。
  - 新增 `Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 记录本轮改动与验证边界。
- 编译：`Test_ProjectsEditor Win64 Development`，12 action，Succeeded（15.71 s）。DLL 1,892,352 B（2026-12-21 18:04:53），SHA256 `E6F9D30D7A69991F1E0182CA83DB2E7834CA6D2FF3EB1F76D4E95BAA8089412B`。
- 打包（自动升版 2.1.0 → 2.1.1；Version 211）：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，848,254 B（18:06:26，首包 18:05:24 为 846,116 B；补入 `Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 与 README 更新后用 `-NoBump` 重打），SHA256 `279F8099CF20E21E3CFD57302828A50E5D439A92A172677102D6E62A80FDD6A9`（首包 `ED12ABE8…3B232`），74 项，zip 内 DLL 与本地一致，uplugin VersionName 2.1.1 / Version 211 / Installed=true / EngineVersion 5.6.0-43139311+++UE5+Release-5.6。
- 验证边界：已通过 UBT 编译与包结构校验；未在编辑器中逐项点验界面。

## 2026-12-21 记录 #60 — 上传版本 1.0.11 到 GitHub

- 需求（用户 m10947「把版本 1.0.11，上传至github」）：此前 GitHub 操作处于暂停状态，本次由用户明确要求上传。
- 远端检查：`git fetch origin` 后发现用户在网页改过 README（远端 main 多出 `da82601`、`e104c65` 两个提交，把 README 精简为 16 行安装说明）。
- 合并：`git merge origin/main` 只冲突 `README.md`；保留用户网页编辑的精简版（不覆盖其手动修改），合并提交 `c5296b3`（父提交 `7f80f95` + `e104c65`）。合并后代码树 = 1.0.11（`274098d` 的代码）+ 远端 README；`git diff origin/main HEAD -- README.md` 为空。
- 桌面源码包按合并后的树重建：`C:\Users\ywj129\Desktop\CGRenderManager_Source_v1.0.11.zip`，54 项，119,892 B，SHA256 `76643CFFEDCD151FA379EFED18F640B86E0D3F5E8C67D7473DF3D9C4F40A9779`（README 为新版 747 B）。
- 推送 `main` 并打 annotated tag `v1.0.11`；在 GitHub 创建 Release「CGRenderManager v1.0.11」（tag `v1.0.11`），附件：
  - `CGRenderManager_Precompiled_5.6.1.zip`：722,304 B，SHA256 `8E2025D76F72A3AC37F9F7F8469DB259D4315417F4666719E09DB14472B64F87`（即 1.0.11 回退后重打的预编译包，DLL 与记录 #59 相同）；
  - `CGRenderManager_Source_v1.0.11.zip`：119,892 B，SHA256 `76643CFFEDCD151FA379EFED18F640B86E0D3F5E8C67D7473DF3D9C4F40A9779`。
- 备注：未重新编译；未改动 `D:\bug\U100`。

## 2026-12-21 记录 #59 — 所有 UI 回退到版本 1.0.11

- 需求（用户 m10882「现在的UI不好看，所有UI退回版本 1.0.11」）。
- 回退：撤销记录 #54–#58 的全部界面改动（用 `git revert --no-commit 274098d..HEAD`），源码树恢复到 1.0.11（提交 `274098d`）的内容：
  - 灯光拆解页回到方案 A 之前的原三栏排布（没有单列重排 / 折叠收拢 / 标题计数 / 「?」悬停说明 / 卡片 / 胶囊 / chip）；
  - 镜头管理、渲染参数、灯光改名、提交渲染回到 1.0.11 的界面；
  - `Source\CGRenderManager\Private\CGRenderManagerStyle.h` 回到 1.0.11 版本（只剩原色板 + `MakeCJKFont`，公共皮肤扩展撤销）；`SCGMainWindow.h/.cpp`、`CGEditorHelpers.h`、`SCGUIIncludes.h` 中 #54–#58 增加的界面辅助代码一并移除；
  - `README.md` 随回退回到 1.0.11 文案（#54–#58 的界面说明一并撤销）。
- 版本：2.0.3 → 1.0.11（`VersionName` 1.0.11，`Version` 111）；打包使用 `-NoBump` 保持 1.0.11。
- 编译：`Build.bat Test_ProjectsEditor Win64 Development ... -NoHotReloadFromIDE` 成功（19 action，20.12 秒）。DLL 1,606,656 B（2026-12-21 14:40:32），SHA256 `55F53A97520DB251699737CD9AC0F022D43240298C9044D1806F9D94CBFE38AD`。
- 发布包：`D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`（`-NoBump`），722,304 B（2026-12-21 14:40:42），SHA256 `8E2025D76F72A3AC37F9F7F8469DB259D4315417F4666719E09DB14472B64F87`；60 项，包内 DLL 与本地一致（SHA256 同上），`uplugin` VersionName=1.0.11 / Version=111 / Installed=true / EngineVersion=5.6.0-43139311+++UE5+Release-5.6。
- 备注：未改动 `D:\bug\U100`；只做本地提交，未触碰 GitHub；未在编辑器里实际打开确认（需替换 DLL 后重启编辑器）。#54–#58 的版本记录已随这次回退从本文件撤销，仅保留本条目说明。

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
