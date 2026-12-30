# CG Render Manager

面向 UE 5.5+ 的 **Movie Render Queue（MRQ）** 前置管理插件（Editor 模块）：负责镜头、模板、灯光拆解、场景隔离与 Job 生成，最终渲染交给 UE 原生 MRQ。当前界面为 **Dark Studio UI 2.2**。

## 当前版本

| 项 | 值 |
|---|---|
| 插件版本 | **3.0.0**（唯一来源：`CGRenderManager.uplugin` 的 `VersionName`，面板自动读取；每次打包脚本 +1） |
| 模块类型 | Editor |
| 目标引擎 | UE 5.5+（随 5.6.1 编译验证；预编译包 `EngineVersion = 5.6.0-43139311+++UE5+Release-5.6`） |
| 预编译发布包 | `D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip` |
| 源码工程 | `D:\Plugin_Develop\Test_Projects\Plugins\CGRenderManager` |
| GitHub 仓库 | [Vito-O-Y/CGRenderManager](https://github.com/Vito-O-Y/CGRenderManager) |
| GitHub 发布 | [CGRenderManager v3.0.0](https://github.com/Vito-O-Y/CGRenderManager/releases/tag/v3.0.0) |

## 快速开始（预编译包）

1. 关闭 Unreal Editor。
2. 解压 `CGRenderManager_Precompiled_5.6.1.zip` 到 `<项目>/Plugins/CGRenderManager/`。
3. 启动 UE 5.6.1 项目，在主工具栏打开 **CG Render Manager**。
4. 按左侧导航使用：镜头管理 → 渲染参数 → 灯光改名 → 灯光拆解 → 提交渲染；点面板左上角 × 关闭。

源码安装、本地编译与兼容性说明见 [Docs/USER_GUIDE.md](Docs/USER_GUIDE.md#10-引擎版本与安装)。

## 五个页面一览

| 页面 | 做什么 |
|---|---|
| **镜头管理** | 新增 / 编辑镜头编号与帧段（默认 / 自定义帧 / 关键帧）；卡底「生效范围」实时说明实际渲染帧段；改号自动迁移小队列数据 |
| **渲染参数** | 选择 4 个 `MoviePipelinePrimaryConfig` 模板（Lumen / 路径追踪 / AOV / ID）；维护全局输出设置（输出目录、EXR/PNG、半尺寸、文件名组合、文件名层级） |
| **灯光改名** | 按场景灯光文件夹结构批量整理 Actor 名称：命名规则 → 扫描场景灯光 → 勾选 → 一键改名 |
| **灯光拆解** | 三栏：镜头 / 小队列 / 详情；按小队列模板配置关卡、定序器、子关卡、灯光层（含名字归类）、角色四态、场景 Fog Holdout 开关 |
| **提交渲染** | 提交前自动预检（警告阻断、提示继续；结果跨页面保留），检查任务清单，生成原生 MRQ Job 并执行渲染；F12 提交，支持重试失败与打开 MRQ 队列 |

每个页面的详细操作、隔离机制、数据文件与故障排查日志见 [Docs/USER_GUIDE.md](Docs/USER_GUIDE.md)。

## 核心概念速览

- **模板**：Lumen / 路径追踪共享一套角色、文件夹、关卡数据；AOV 与 ID 各自独立、使用固定灯光层，每勾选一层生成一个 Job。
- **角色四态**：可见 / 仅阴影 / 完全隐藏 / 坚持（Holdout）；只作用于角色自身组件，不传播给挂载的子组件。
- **场景 Fog Holdout**（2.4.6 新增，2.4.7 修复）：Fog / FogT 家族灯光层（含单层 `Fog` / `FogT`）可分别开启，把非雾、非灯光的场景几何体设为 Holdout；只改 `bHoldout`，不改角色四态；生效的 Job 自动开启累加器透明度。
- **隔离机制**：四个 `UMoviePipelineSetting`（子关卡可见性、文件夹隔离、角色可见性、场景 Fog Holdout）在渲染管线内生效，每帧 ticker 兜底，Teardown 复位。
- **检查更新与自动安装**（2.5.1 新增，2.5.3 更新，2.5.4 自动安装，2.5.6 关闭流程，2.5.7 重启当前工程）：侧边栏底部手动查询 GitHub 最新正式 Release，用 Release 的 `tag_name` 与本地 `VersionName` 按三段版本号比较；仅发现新版本时读取当前引擎 `Build.version`，从 Release 的 `assets` 中匹配 `CGRenderManager_Precompiled_<UE版本>.zip`。附件带 `size` 与 `sha256` digest 且当前插件含独立更新器时，可点击「下载并安装更新」：先检查项目 `Saved/CGRenderManager/Update/Downloads/` 中是否有大小和 SHA-256 均匹配当前 Release 附件的已下载更新包，命中则直接复用，未命中才从 GitHub 下载；校验并暂存到项目的 `Saved/CGRenderManager/Update/`，再点「重启并安装」，直接触发 UE 正常关闭流程（与右上角关闭一致，由编辑器自身提示保存未保存资产/工程），在编辑器关闭阶段启动 `CGRenderManagerUpdate.exe` 等待进程退出、备份旧插件、替换目录并校验新 DLL，随后显式以当前工程的 `.uproject` 重新启动编辑器（不依赖运行时为空的 UE 原启动参数；优先从更新目标插件目录向上解析工程文件，找不到时回退安装时记录的工程路径）。检查、下载、重试、重启共用一个固定位置的操作按钮。更新器缺失或旧附件没有摘要时回退浏览器下载；不会自动检查。

## 文档导航

| 我想… | 去看 |
|---|---|
| 完整功能与操作说明 | [Docs/USER_GUIDE.md](Docs/USER_GUIDE.md) |
| 全部文档索引 | [Docs/README.md](Docs/README.md) |
| 每一次修改 / 版本记录 | [Docs/CHANGELOG/README.md](Docs/CHANGELOG/README.md) |
| 2.4.2 重构基线 | [管线职责拆分](Docs/REFACTOR_v2.4.2/PHASE2_PIPELINE_REFACTOR.md) · [编译修复 001](Docs/REFACTOR_v2.4.2/COMPILE_FIX_001.md) |
| 2.3.14 UI 改动记录 | [Docs/CHANGELOG/121-2.3.14.md](Docs/CHANGELOG/121-2.3.14.md) |
| 2.3.15 修复记录 | [Docs/CHANGELOG/123-2.3.15.md](Docs/CHANGELOG/123-2.3.15.md) |
| 3.0.0 正式版发布记录 | [Docs/CHANGELOG/139-3.0.0.md](Docs/CHANGELOG/139-3.0.0.md) |
| 2.5.4 自动下载安装更新记录 | [Docs/CHANGELOG/135-2.5.4.md](Docs/CHANGELOG/135-2.5.4.md) |
| 2.5.7 重启当前工程修复记录 | [Docs/CHANGELOG/138-2.5.7.md](Docs/CHANGELOG/138-2.5.7.md) |
| 2.5.6 重启安装关闭流程记录 | [Docs/CHANGELOG/137-2.5.6.md](Docs/CHANGELOG/137-2.5.6.md) |
| 2.5.5 在线更新测试修复记录 | [Docs/CHANGELOG/136-2.5.5.md](Docs/CHANGELOG/136-2.5.5.md) |
| 2.5.3 更新预编译包匹配记录 | [Docs/CHANGELOG/134-2.5.3.md](Docs/CHANGELOG/134-2.5.3.md) |
| 2.5.2 更新检查提示文案记录 | [Docs/CHANGELOG/133-2.5.2.md](Docs/CHANGELOG/133-2.5.2.md) |
| 2.5.1 联网检查更新记录 | [Docs/CHANGELOG/132-2.5.1.md](Docs/CHANGELOG/132-2.5.1.md) |
| 2.5.0 版本提升与 GitHub 发布记录 | [Docs/CHANGELOG/131-2.5.0.md](Docs/CHANGELOG/131-2.5.0.md) |
| 2.4.8 Holdout 提示文字记录 | [Docs/CHANGELOG/130-2.4.8.md](Docs/CHANGELOG/130-2.4.8.md) |
| 2.4.7 场景 Fog Holdout 修复记录 | [Docs/CHANGELOG/129-2.4.7.md](Docs/CHANGELOG/129-2.4.7.md) |
| 2.4.6 场景 Fog Holdout 记录 | [Docs/CHANGELOG/128-2.4.6.md](Docs/CHANGELOG/128-2.4.6.md) |
| 2.4.5 打包脚本与 Git 仓库恢复记录 | [Docs/CHANGELOG/127-2.4.5.md](Docs/CHANGELOG/127-2.4.5.md) |
| 2.4.5 预检结果保留 / 警告红色记录 | [Docs/CHANGELOG/126-2.4.5.md](Docs/CHANGELOG/126-2.4.5.md) |
| 2.4.4 提交前预检记录 | [Docs/CHANGELOG/125-2.4.4.md](Docs/CHANGELOG/125-2.4.4.md) |
| 2.4.3 清理记录 | [Docs/CHANGELOG/124-2.4.3.md](Docs/CHANGELOG/124-2.4.3.md) |
| UI 各版本摘要 / 设计系统 | 并入 [Docs/CHANGELOG/README.md](Docs/CHANGELOG/README.md) 对应版本文件（设计系统见 [2.2.0.md](Docs/CHANGELOG/2.2.0.md) 附录） |
| 打包、版本号、Git 约定 | [Docs/PACKAGING.md](Docs/PACKAGING.md) |
| 开发期诊断脚本 | [Docs/DIAGNOSTICS.md](Docs/DIAGNOSTICS.md) |

> 约定：根目录只保留本 README；其余文档都在 `Docs\`；修改记录（含 UI 各版本的改动细节与摘要）在 `Docs\CHANGELOG\` 下按 `<记录号3位>-<版本号>.md` 一条一个文件，索引见 [Docs/CHANGELOG/README.md](Docs/CHANGELOG/README.md)。

## 目录结构

```
CGRenderManager/
├── CGRenderManager.uplugin
├── README.md                        # 唯一入口文档
├── AGENTS.md                        # 内部工作约定
├── Docs/                            # 全部文档
│   ├── README.md                    # 文档索引
│   ├── USER_GUIDE.md                # 使用手册
│   ├── PACKAGING.md                 # 打包与分发
│   ├── DIAGNOSTICS.md               # 诊断脚本说明
│   └── CHANGELOG/                   # 修改记录 + 各版本 UI 改动摘要/设计系统：一条一个 .md + README.md 索引
├── Resources/                       # BrandMark.png（品牌徽标）+ Icon32/64/128.png（同款四层光片图标）
├── Tools/
│   ├── PackagePrecompiled.ps1       # 一键预编译包脚本
│   ├── BuildUpdateHelper.ps1        # 独立更新器构建脚本
│   └── Diagnostics/                 # 诊断脚本归档（不参与编译）
└── Source/
    ├── CGRenderManager/
    │   ├── CGRenderManager.Build.cs
    │   ├── Public/                  # 数据 / 存储 / 设置头：CGShotData、CGRenderSettingsData、CGLightingData、CGLightRenameObject、CGUIState、CGRenderIsolationSettings 等
    │   └── Private/
    │       ├── CGRenderManager.cpp  # 模块入口
    │       ├── CGUIStyle.* / CGUIWidgets.*   # Dark Studio 样式与控件
    │       ├── CGUpdateChecker.* / CGUpdateInstaller.*   # GitHub 检查与自动下载校验
    │       ├── CGEditorHelpers.h / CGIsolationShared.h / SCGUIIncludes.h
    │       ├── SCGMainWindow.*      # 主窗口、导航与更新入口
    │       ├── SCGShotsPage.cpp / SCGSettingsPage.cpp / SCGLightRenamePage.cpp
    │       ├── SCGLightingPage.cpp / SCGLightingScanAndDetail.cpp / SCGSubmitPage.cpp
    │       ├── CG*Store.cpp / CGUIState.cpp
    │       ├── CG*Setting.cpp       # 隔离设置（子关卡 / 文件夹 / 角色 / 自发光 / 场景 Fog Holdout）
    │       └── ConfigTemplates/ OutputSettings/ SceneEmissive/ LightRename/   # 各 IDetailCustomization
    └── ThirdParty/CGRenderUpdateHelper/CGRenderManagerUpdate.cpp   # 编辑器退出后接管替换的独立更新器
```

## 依赖

- Public：`Core` / `CoreUObject` / `Engine`
- Private：`Slate` / `SlateCore` / `UnrealEd` / `LevelEditor` / `ToolMenus` / `Projects` / `Json` / `JsonUtilities` / `HTTP` / `InputCore` / `PropertyEditor` / `AssetRegistry` / `LevelSequence` / `MovieScene` / `UniversalObjectLocator` / `FileUtilities` / `MainFrame` / `MovieRenderPipelineCore` / `MovieRenderPipelineEditor` / `MovieRenderPipelineRenderPasses` / `HairStrandsCore` / `GeometryCache` / `DesktopPlatform`
- 插件依赖：`MovieRenderPipeline` / `HairStrands` / `GeometryCache`

## 打包与分发

- 源码包：压缩插件目录（去掉 `Binaries/`、`Intermediate/`），对方本地编译一次。
- 预编译包：运行 `Tools/PackagePrecompiled.ps1` 生成（自动匹配精确 EngineVersion，免编译）。团队约定用 `-OutputZip` 直接覆盖发布包 `D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`；源码只改本仓库，测试副本（如 `D:\bug\U100`）只读不写。
- 完整流程、版本号规则、EngineVersion 匹配与 Git 本地提交约定见 [Docs/PACKAGING.md](Docs/PACKAGING.md)。
