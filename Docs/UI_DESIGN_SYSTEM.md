# CGRenderManager UI 2.0 — Dark Studio Design System

适用版本：Unreal Engine 5.6.1 / CGRenderManager 1.0.11 基线  
阶段：UI 基础设施与可复用控件（本阶段不重排五个现有页面）

## 1. 设计目标

- 保留 UE Slate 作为唯一 UI 技术，不引入 UMG、WebView 或第三方 UI 框架。
- 视觉定位为影视制作工作站：克制、专业、信息密度清晰。
- 所有颜色、字体和控件样式由 `FCGUIStyle` 统一管理。
- 样式仅注册到 `CGRenderManager.UI`，不修改 `FAppStyle` / `FCoreStyle`，不影响 UE 其他编辑器面板。
- 控件只负责呈现与交互入口，不承载镜头、灯光、MRQ 等业务逻辑。

## 2. 色彩 Tokens

| Token | HEX | 用途 |
|---|---|---|
| Canvas | `#111318` | 页面最底层背景 |
| Sidebar | `#151515` | 左侧导航栏，延续现有约定 |
| Panel | `#191D24` | 页面工作区、次级容器 |
| Card | `#222833` | 卡片主体 |
| Card Hover | `#2A3240` | 卡片/可交互区域悬停 |
| Border | `#303846` | 低对比边框、分隔 |
| Text Primary | `#EBEFF5` | 标题、主要信息 |
| Text Secondary | `#A6B0BE` | 说明、次级信息 |
| Text Muted | `#7B8696` | 辅助信息、禁用提示 |
| Accent | `#3687E8` | 主操作、选中、焦点 |
| Success | `#28B982` | 成功、完成 |
| Warning | `#E5A343` | 等待、警告 |
| Danger | `#E45C62` | 失败、危险操作 |
| Info | `#559CE1` | 信息提示、运行中 |

语义颜色不得仅靠颜色传达状态；状态标签应同时显示“成功 / 等待 / 失败”等文字。

## 3. 字体层级

| Token | 字号 | 字重 | 用途 |
|---|---:|---|---|
| `CG.Font.Brand` | 15 | Bold | 侧边栏品牌标题「渲染分层管理器」（受 236px 侧边栏与 CG 徽标宽度限制） |
| `CG.Font.Title` | 17 | Bold | 标题（备用） |
| `CG.Font.PageTitle` | 21 | Bold | 页面标题 |
| `CG.Font.Section` | 13 | Bold | 卡片标题、分组标题 |
| `CG.Font.Body` | 11 | Regular | 导航、表单标签、正文 |
| `CG.Font.Small` | 9 | Regular | 状态、辅助说明、元信息 |

字体继续使用 UE 默认字体族，依赖引擎的 CJK fallback，不打包额外字体，避免中文缺字和字体授权问题。

## 4. 尺寸与间距

- 左侧导航栏宽度：236 px（保持现有设计）。
- 导航按钮宽度：200 px；最小高度 42 px；文字 11 px。
- 页面外边距：建议 24 px；窄面板可降至 16 px。
- 卡片内边距：16 px；卡片之间 12–16 px。
- 表单标签列：默认 150 px；长标签允许根据页面调整。
- 圆角：卡片 6 px、按钮 5 px、状态标签 4 px。
- 细边框：1 px；避免大面积高亮描边。

## 5. 交互状态

### 按钮

- Primary：唯一主操作，例如“生成 MRQ 队列”“开始扫描”。
- Secondary：常规操作，例如“添加镜头”“刷新”。
- Quiet：低权重操作，例如“清空”“更多”。
- Hover：亮度轻微提升；Pressed：颜色加深并有 1 px 视觉下压。
- Disabled：降低对比度，同时禁用回调，不仅仅改变颜色。

### 输入控件

- 输入框、下拉框、复选框、开关优先沿用 UE 原生 Slate 控件与键盘行为。
- 后续页面迁移时统一设置背景、焦点描边、行高和标签间距。
- 输入错误应显示文字说明，不只显示红色边框。

### 状态标签

- 成功：绿色；等待/警告：橙色；失败：红色；运行中/信息：蓝色；未开始/未知：中性灰。
- 状态标签应短小，不承担按钮功能。

## 6. 可复用控件清单

代码位于 `Source/CGRenderManager/Private/CGUIWidgets.h/.cpp`：

| 控件 | 职责 | 业务耦合 |
|---|---|---|
| `SCGCard` | 卡片容器，可选标题、说明和内容插槽 | 无 |
| `SCGSectionHeader` | 页面内分组标题与说明 | 无 |
| `SCGStatusBadge` | 语义状态标签 | 无，颜色/文案由调用者传入 |
| `SCGActionButton` | Primary / Secondary / Quiet 三种操作按钮 | 无，点击通过 `FOnClicked` 注入 |
| `SCGFieldRow` | 左侧标签/说明 + 右侧输入控件插槽 | 无 |
| `SCGTextInput` | 使用 CG 主题的单行文本输入框，转发文本变化/提交委托 | 无 |
| `SCGUIStyleGallery` | 开发期控件展示页，包含按钮、状态、输入框、下拉框、复选框和进度条 | 无 |

控件示例：

```cpp
SNew(SCGCard)
    .Title(LOCTEXT("OutputCard", "输出设置"))
    .Description(LOCTEXT("OutputCardHelp", "设置渲染文件的保存位置与格式。"))
    .ContentPadding(FMargin(0.0f, 14.0f, 0.0f, 0.0f))
    [
        SNew(SCGFieldRow)
        .Label(LOCTEXT("OutputPath", "输出目录"))
        .Description(LOCTEXT("OutputPathHelp", "所有镜头任务的根目录。"))
        [
            SNew(SCGTextInput)
            .Text(FText::FromString(OutputPath))
            .HintText(LOCTEXT("OutputPathHint", "选择输出目录"))
        ]
    ];

SNew(SCGTextInput)
    .Text(FText::FromString(OutputPath))
    .HintText(LOCTEXT("OutputPathHint", "选择输出目录"))
    .OnTextCommitted_Lambda([](const FText& NewText, ETextCommit::Type CommitType) { /* 在页面层处理并保存 NewText */ });

SNew(SCGActionButton)
    .Text(LOCTEXT("GenerateJobs", "生成渲染队列"))
    .Variant(SCGActionButton::EVariant::Primary)
    .OnClicked(this, &SCGMainWindow::OnGenerateMRQJobs);

SNew(SCGStatusBadge)
    .Text(LOCTEXT("JobSuccess", "已完成"))
    .Color(FCGUIStyle::ColorSuccess())
    .Background(FLinearColor(0.08f, 0.25f, 0.20f, 1.0f));
```

## 7. 在 UE 内预览控件

可在开发分支临时将模块 Tab Spawner 中的 `SNew(SCGMainWindow)` 替换为 `SNew(SCGUIStyleGallery)`，启动编辑器后即可在插件窗口查看控件展示。验证结束后恢复原来的主窗口构造，不要把 Gallery 作为正式功能页面。

## 8. 生命周期

- `FCGUIStyle::Initialize()` 在模块 `StartupModule()` 中调用。
- `FCGUIStyle::Shutdown()` 在模块 `ShutdownModule()` 中调用。
- 不要在每个 Widget Construct 中重复注册/注销 Style。
- Widget 不缓存临时构造的 Brush；通过已注册 Style Set 获取长期有效的 Brush。
- 所有回调由页面持有者传入；控件不保存裸业务对象、不读写 JSON、不访问 MRQ。

## 9. 本阶段变更范围

已新增主题注册、颜色/字体 Tokens、按钮样式与基础控件；并将主题初始化接入模块生命周期。

本阶段刻意不改造现有页面布局、不改变任何业务事件、不修改数据结构和 MRQ 提交逻辑。后续页面迁移应逐页替换控件，完成一个页面即进行 UE 5.6.1 编译与交互回归。

## 10. 后续页面迁移顺序

1. 主窗口 / 导航栏 / 页面标题：建立整体视觉基调。
2. 镜头管理：卡片、镜头行、帧段编辑和选中态。
3. 渲染参数：模板卡片、输出设置分组、折叠高级设置。
4. 灯光拆解：树状层级、详情卡片、批量操作和搜索。
5. 提交渲染：任务统计、队列表格、状态标签和进度展示。

每一页只替换呈现层，保留原有函数、数据对象、保存时机和委托绑定。
