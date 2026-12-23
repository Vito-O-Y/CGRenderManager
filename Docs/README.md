# CGRenderManager 文档索引

所有文档都在本目录（`CGRenderManager\Docs\`）；插件根目录只保留 `README.md`（入口）。使用方从根 README 开始看即可。

## 面向使用者

| 文档 | 内容 |
|---|---|
| [README.md](../README.md) | 插件入口：当前版本、快速开始、五页一览、目录结构 |
| [USER_GUIDE.md](USER_GUIDE.md) | **完整使用手册**：镜头管理 / 渲染参数 / 灯光改名 / 灯光拆解 / 提交渲染 / 隔离机制 / 数据文件 / 故障排查 / 兼容性 |
| [README_UI2_FINAL.md](README_UI2_FINAL.md) | UI 2.2.x 各版本的界面改动摘要（从 2.2.0 到 2.2.11） |
| [CHANGELOG/README.md](CHANGELOG/README.md) | **修改记录总索引**：每一条修改一个 `.md`，按记录号 + 版本号命名 |

## 面向开发与维护

| 文档 | 内容 |
|---|---|
| [PACKAGING.md](PACKAGING.md) | 打包与分发：源码包 / 预编译包、版本号规则、EngineVersion 精确匹配、本地编译、工作流与 Git 约定 |
| [UI_DESIGN_SYSTEM.md](UI_DESIGN_SYSTEM.md) | Dark Studio UI 2.2 设计系统：色板、字体、间距、卡片 / 胶囊 / 按钮 / 输入控件样式与 `CGUIStyle` StyleSet 用法 |
| [DIAGNOSTICS.md](DIAGNOSTICS.md) | 开发期诊断脚本（`Tools/Diagnostics/CGScanDiagnostics.cpp.disabled`）的说明与启用步骤 |
| [CHANGELOG/README.md](CHANGELOG/README.md) | 修改记录索引与新增记录的方法 |

## UI 迭代记录（历史文档，按时间倒序）

这些是每次 UI 改版时写的过程记录，保留作为设计与实现依据；最新界面以 [USER_GUIDE.md](USER_GUIDE.md) 和实际代码为准。

| 文档 | 范围 |
|---|---|
| [README_UI2_FINAL.md](README_UI2_FINAL.md) | UI 2.2.0 → 2.2.11 摘要 |
| [UI2.2.2_SHOTS_RENDER_SETTINGS.md](UI2.2.2_SHOTS_RENDER_SETTINGS.md) | UI 2.2.2：镜头管理 + 渲染参数联合升级 |
| [UI2.2.2_HOTFIX01_COMPILE.md](UI2.2.2_HOTFIX01_COMPILE.md) | UI 2.2.2 Hotfix 01：Slate compile fix |
| [UI2.2_RELEASE.md](UI2.2_RELEASE.md) | UI 2.2.0：Dark Studio 全局视觉升级 |
| [UI2_FINAL_RELEASE.md](UI2_FINAL_RELEASE.md) | Dark Studio UI 2.1 渲染参数面板整合版 |
| [UI2.1.1_COMPILE_FIX.md](UI2.1.1_COMPILE_FIX.md) | UI 2.1.1 编译修复 |
| [UI2_PHASE8_CONSISTENCY_PASS.md](UI2_PHASE8_CONSISTENCY_PASS.md) | UI 2.1.31：全页面一致性收口 |
| [UI2_PHASE7_SETTINGS_FORM.md](UI2_PHASE7_SETTINGS_FORM.md) | 阶段 7：渲染参数页精简与表单化（2.1.3） |
| [UI2_PHASE6_LIGHTING_DETAIL.md](UI2_PHASE6_LIGHTING_DETAIL.md) | 阶段 6：灯光拆解详情区与小队列行（含 2.2.5–2.2.11 各小节） |
| [UI2_PHASE5_LIGHTING_SUBMIT.md](UI2_PHASE5_LIGHTING_SUBMIT.md) | 阶段 5：灯光改名 / 灯光拆解 / 提交渲染 |
| [UI2_PHASE4_RENDER_SETTINGS.md](UI2_PHASE4_RENDER_SETTINGS.md) | 阶段 4：渲染参数页整合（2.1） |
| [UI2_PHASE3_SHOT_MANAGEMENT.md](UI2_PHASE3_SHOT_MANAGEMENT.md) | 阶段 3：镜头管理页 |
| [UI2_PHASE2_MAIN_WINDOW.md](UI2_PHASE2_MAIN_WINDOW.md) | 阶段 2：主窗口与导航 |
| [UI2_PHASE2_FIX03.md](UI2_PHASE2_FIX03.md) | 阶段 2 Fix03（UE 5.6.1 修复） |

## 目录结构约定

- 根目录 **只放** `README.md` 一份说明文档；其余 `.md` 全部在 `Docs\`。
- 每次修改的记录放在 `Docs\CHANGELOG\`：`<记录号3位>-<版本号>.md`（如 `101-2.2.11.md`），新记录同时在 `Docs\CHANGELOG\README.md` 索引表首行登记；`102-2.2.11.md` 起本文档目录按此结构维护。
- 打包脚本会把 `Docs\` 一起打进预编译包（`Backup\` 被排除）。
