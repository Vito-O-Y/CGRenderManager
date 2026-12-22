# CGRenderManager UI 2.2.0 — Dark Studio 全局视觉升级

## 版本基线

- 基于 `CGRenderManager_Source_v2.1.30.zip` 中的插件源码及随包 UI 2.1.31 一致性收口版本。
- 插件版本：`2.2.0`（Version 242）。
- 目标：UE 5.5+；源码结构按 UE 5.6.1 使用的 Slate API 组织。

## UI 2.2 本次实际改动

### 全局页面页头

五个功能页均经由 `SCGMainWindow::MakePageHeader` 生成页头。本次统一为左侧 3px Accent 定位条、21pt 页面标题和 9pt 次级说明。空说明仍不占空间，不改变各页面的布局调用方式。

### 统一选中态

- 新增 `AccentSoft` / `AccentStrong` 两个语义颜色 Token。
- 新增 `CG.Selection.Background` / `CG.Selection.Border` 插件本地 Brush。
- 主导航选中项、镜头编号标识、灯光拆解镜头选中态统一调用主题 Token。
- 不再由上述页面分别维护相近的蓝色常量。

### 字体 Token 收口

新增 `CG.Font.BrandMark` 与 `CG.Font.Chevron`，主窗口品牌徽标和导航箭头改为从插件样式集中获取。

### 兼容与边界

- 保留原五个功能页面、导航顺序、业务委托、配置对象、JSON 字段和存档路径。
- 保留镜头帧段、灯光扫描 / 改名、灯光拆解、队列拖拽排序、输出配置、MRQ Job 生成 / 提交 / 重试与 F12 行为。
- 不修改 MRQ 执行流程，不修改 UE 引擎源码，不修改 Windows 环境变量。
- 不修改 `FAppStyle` / `FCoreStyle` 全局定义；只查询 UE 标准 Brush，并注册插件自己的 `CGRenderManager.UI` Style Set。

## 文件改动

- `Source/CGRenderManager/Private/CGUIStyle.h`
- `Source/CGRenderManager/Private/CGUIStyle.cpp`
- `Source/CGRenderManager/Private/SCGMainWindow.cpp`
- `Source/CGRenderManager/Private/SCGShotsPage.cpp`
- `Source/CGRenderManager/Private/SCGLightingPage.cpp`
- `CGRenderManager.uplugin`
- `Docs/UI_DESIGN_SYSTEM.md`

## 验证状态

- 插件描述 JSON：通过解析校验。
- 新增样式 Token：声明 / 定义 / 使用点静态核对通过。
- 选中态颜色迁移：静态检索确认目标页面不再保留原先对应的硬编码蓝色。
- ZIP：完整性测试通过。
- Unreal Build Tool 编译、Slate 实际布局、高 DPI 与窄窗口交互：尚未验证；需要在 Windows + UE 5.5/5.6 编辑器中编译和回归。此包不宣称已通过实机编译。

## UE 内回归清单

1. 启用插件并重新编译 Editor Target。
2. 打开「渲染分层管理器」，确认五个页面页头左侧均出现一致的细蓝色定位条。
3. 检查导航选中、镜头编号标识、灯光拆解镜头选择的蓝色层级一致。
4. 检查窗口宽度变化、DPI 缩放和中文字体回退。
5. 逐页验证控件点击、输入、折叠、拖拽和滚动。
6. 实际生成 MRQ Job，确认任务数量、输出路径、配置与执行行为未变化。
