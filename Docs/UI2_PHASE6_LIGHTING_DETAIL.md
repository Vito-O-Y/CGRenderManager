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


## 2.1.10（记录 #70）— 灯光拆解页三级卡片（补充）

- 外层三栏各为 `CG.Panel` → 列标题行 → `CG.Card` 列表容器（镜头列表 / 小队列 / 拆解参数）；选择、拖拽、F12 等行为未改。详见 `UI2_PHASE5_LIGHTING_SUBMIT.md` 的 2.1.10 节。
- 详情区 `MakeLightingExpandable` 仍是 `CG.SubCard`（位于「拆解参数」的 `CG.Card` 内）；`SCGQueueDropArea` 行 Brush 由 `GetRowImage()` 按状态返回（未选中 CG.SubCard、选中 CG.Card.Hover、拖入 CG.Badge.Info）。
