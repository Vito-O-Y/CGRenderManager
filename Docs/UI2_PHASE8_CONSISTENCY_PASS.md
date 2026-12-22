# UI 2.1.31 — Dark Studio 全页面一致性收口

## 目标
在 v2.1.30 基线上完成一次低风险视觉一致性升级。只调整 Slate 样式引用与插件本地设计 token，不改变页面结构、业务回调、数据模型、JSON 格式、MRQ Job 生成或执行流程。

## 本次升级
- 新增 `CG.GroupBorder`：用于灯光改名树形分组和灯光拆解可折叠分区，统一使用 Dark Studio 的深色子卡底色、细边框和 5px 圆角，不再直接使用 UE 的 `ToolPanel.GroupBorder` 外观。
- 新增 `CG.Font.Tiny` / `CG.Font.TinyBold`：集中管理 8pt 辅助信息与拖拽序号字体。镜头 / 灯光 / 提交页的 8pt 文本不再各自直接请求 CoreStyle 字体。
- 灯光改名页、主窗口页头、灯光拆解页和提交渲染页统一引用插件本地颜色 / 字体 token，消除零散的旧 `CGRenderManagerStyle::MutedText` 和直接 Regular 8pt 样式引用。
- 保留 `FAppStyle` 对 UE 原生控件行为（如可折叠区域箭头、原生资产选择器）的借用；不修改 `FAppStyle` / `FCoreStyle`，不影响编辑器其他面板。
- 插件版本提升至 2.1.31（Version 241）。

## 未改变
- 五个功能页面顺序与入口。
- 镜头编号、帧范围、灯光扫描 / 改名、灯光拆解队列、拖拽排序、输出设置、提交 / 重试、F12 快捷键。
- 所有配置对象、存档路径与 JSON 字段。
- UE 原生 Movie Render Queue 的创建、提交和执行。

## 验证边界
已进行源码级替换检查、插件描述 JSON 校验、括号配对检查和 ZIP 完整性检查。当前环境没有 UE 5.5/5.6 Windows UBT，因此不能声明本包已通过 UE 编译或编辑器实机回归。升级后仍需按 `UI2_FINAL_RELEASE.md` 的检查清单验证。
