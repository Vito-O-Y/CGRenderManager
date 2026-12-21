# CG Render Manager — Dark Studio UI 2.1 渲染参数面板整合版

## 版本信息
- 插件显示版本：2.1.0
- 目标引擎：Unreal Engine 5.6.1（UE 5.5+ 兼容性仍需对应版本实机验证）
- 插件模块：CGRenderManager（Editor）
- 渲染后端：Unreal Engine 原生 Movie Render Queue（MRQ）

## 整合基线
本版本以第五阶段验证通过的工程为整合基线，保留第一至第五阶段的页面与设计系统，不从早期未经验证的阶段包重新拼接。

## UI 2.1 页面范围
1. 主窗口与导航栏
2. 镜头管理
3. 渲染参数
4. 灯光改名
5. 灯光拆解
6. 提交渲染

## 统一设计规范
- 插件本地 Slate StyleSet：`CGRenderManager.UI`
- 画布、侧栏、面板、卡片、边框、文本与状态色统一由 `FCGUIStyle` 提供。
- 公共控件集中在 `CGUIWidgets`：卡片、分组标题、状态标签、操作按钮、字段行、文本输入框。
- 导航栏宽度：236 px；导航按钮宽度：200 px。
- 导航按钮文字设计字号：12；品牌标题设计字号：18。
- 页面标题、分组标题与正文使用统一字体层级。

## 渲染参数页面 UI 2.1 整合
- 配置模板采用四张 Dark Studio 卡片，内部使用 UE 原生 `SObjectPropertyEntryBox`，保留 MoviePipelinePrimaryConfig 资产浏览、选择、清空与软引用。
- 输出设置改为直接 Slate 控件，不再通过渲染参数页的 `IDetailsView` 呈现。
- 两个区域继续绑定原有 `UCGConfigTemplatesObject` / `UCGOutputSettingsObject`，保存结构与 MRQ Job 应用逻辑不变。

## 功能与架构边界
- 保留镜头管理、渲染参数、灯光改名、灯光拆解、提交渲染页面原有业务入口。
- 不替换或实现自定义渲染引擎；最终渲染仍由 UE 原生 MRQ 执行。
- 不修改 Unreal Engine 引擎源码，不要求修改 Windows 环境变量。
- 不修改全局 `FAppStyle`；插件样式通过独立 `FCGUIStyle` 注册和注销。
- 不主动更改现有 JSON 保存结构及 MRQ Job 创建/执行流程。

## 文件组织
- `Source/CGRenderManager/Private/CGUIStyle.*`：插件局部主题、颜色、字体与 Slate 样式。
- `Source/CGRenderManager/Private/CGUIWidgets.*`：可复用视觉控件。
- `Source/CGRenderManager/Private/SCGMainWindow.*`：主窗口与导航。
- `Source/CGRenderManager/Private/SCG*Page.cpp`：各业务页面。
- `Docs/UI_DESIGN_SYSTEM.md`：设计系统说明。
- `Docs/UI2_PHASE*_*.md`：分阶段改造记录。

## 安装
1. 关闭 Unreal Editor。
2. 将 `CGRenderManager` 文件夹复制到项目的 `Plugins` 目录。
3. 如项目已有同名插件，先备份旧版本，再整体替换；不要将不同阶段的源码混合覆盖。
4. 右键 `.uproject` 生成项目文件（若当前工程需要）。
5. 使用与 UE 5.6.1 对应的 Visual Studio 工具链编译 Editor Target。
6. 启动 UE，在 Plugins 中确认 CG Render Manager 已启用。

## 最终回归检查清单
- [ ] 插件可加载，主工具栏按钮可见，主窗口可打开/关闭。
- [ ] 五个页面均可切换，窗口缩放时布局无明显裁切。
- [ ] 镜头新增、编辑、帧范围/关键帧模式、删除及关联数据同步正常。
- [ ] 渲染模板资产选择、保存/重载、输出路径与格式设置正常。
- [ ] 灯光改名扫描、规则编辑与执行正常。
- [ ] 灯光拆解镜头/队列切换、拖拽排序、复制/删除、参数保存正常。
- [ ] 提交渲染、失败重试、MRQ 队列打开及状态刷新正常。
- [ ] F12 快捷键行为符合原工程预期。
- [ ] 关闭并重新打开编辑器后，配置与队列数据仍可正确恢复。
- [ ] 确认渲染任务仍进入 UE 原生 Movie Render Queue。

## 验证声明
分阶段版本曾由项目使用者分别验证通过。本整合包已进行源码结构、括号配对和 ZIP 完整性检查；当前制作环境没有 Unreal Engine 5.6.1 / Windows UBT 编译环境，因此本次整合**尚未由当前构建过程进行 UE 实机编译或运行回归**。请按上方清单在目标项目中完成最终验证。源码静态检查和 ZIP 检查不能替代 UBT 编译及编辑器交互测试。
