# CGRenderManager 文档索引

所有文档都在本目录（`CGRenderManager\Docs\`）；插件根目录只保留 `README.md`（入口）。使用方从根 README 开始看即可。

## 面向使用者

| 文档 | 内容 |
|---|---|
| [README.md](../README.md) | 插件入口：当前版本、快速开始、五页一览、目录结构 |
| [USER_GUIDE.md](USER_GUIDE.md) | **完整使用手册**：镜头管理 / 渲染参数 / 灯光改名 / 灯光拆解 / 提交渲染 / 隔离机制 / 数据文件 / 故障排查 / 兼容性 |
| [CHANGELOG/README.md](CHANGELOG/README.md) | **修改记录总索引**：每一条修改一个 `.md`，按记录号 + 版本号命名；UI 各版本的界面改动摘要也在对应版本文件里 |

## 面向开发与维护

| 文档 | 内容 |
|---|---|
| [PACKAGING.md](PACKAGING.md) | 打包与分发：源码包 / 预编译包、版本号规则、EngineVersion 精确匹配、本地编译、工作流与 Git 约定 |
| [DIAGNOSTICS.md](DIAGNOSTICS.md) | 开发期诊断脚本（`Tools/Diagnostics/CGScanDiagnostics.cpp.disabled`）的说明与启用步骤 |
| [CHANGELOG/2.2.0.md](CHANGELOG/2.2.0.md) | 含 **Dark Studio UI 2.2 设计系统**（原 `UI_DESIGN_SYSTEM.md`，作为 2.2.0 的附录并入）：色板、字体、间距、卡片 / 胶囊 / 按钮 / 输入控件样式与 `CGUIStyle` StyleSet 用法 |
| [CHANGELOG/README.md](CHANGELOG/README.md) | 修改记录索引与新增记录的方法 |
| [REFACTOR_v2.4.0/CHANGELOG.md](REFACTOR_v2.4.0/CHANGELOG.md) · [REFACTOR_v2.4.1/PHASE2_PROGRESS.md](REFACTOR_v2.4.1/PHASE2_PROGRESS.md) · [REFACTOR_v2.4.2/TEST_MATRIX.md](REFACTOR_v2.4.2/TEST_MATRIX.md) | **v2.4.x 重构记录**：Setting 状态快照与恢复、职责拆分进度、MRQ 提交管线回归矩阵；当前插件版本为 **2.4.5** |
| [REFACTOR_v2.4.2/PHASE2_PIPELINE_REFACTOR.md](REFACTOR_v2.4.2/PHASE2_PIPELINE_REFACTOR.md) · [COMPILE_FIX_001.md](REFACTOR_v2.4.2/COMPILE_FIX_001.md) | v2.4.2 重构基线：MRQ 提交管线职责拆分与编译修复（验证边界以文档内说明为准）；当前插件版本为 **2.4.5** |

## 原 UI 迭代文档去哪了

原散放在 `Docs\` 根目录的 `UI2*.md`、`UI2_PHASE*.md`、`UI_DESIGN_SYSTEM.md`、`README_UI2_FINAL.md` 已**全部按版本并入 `Docs\CHANGELOG\`**，本目录根下不再单独保留这些文件。并入位置：

| 原文档 | 现在在哪 |
|---|---|
| `UI2_FINAL_RELEASE.md`、`UI2_PHASE2_MAIN_WINDOW.md`、`UI2_PHASE2_FIX03.md`、`UI2_PHASE3/4/5` 的基线部分 | [CHANGELOG/2.1.0.md](CHANGELOG/2.1.0.md)（2.1.0 整合版说明 + 归档） |
| `UI2.1.1_COMPILE_FIX.md` | [CHANGELOG/061-2.1.1.md](CHANGELOG/061-2.1.1.md)（归档 UI 细节） |
| `UI2_PHASE6_LIGHTING_DETAIL.md` / `UI2_PHASE7_SETTINGS_FORM.md` / `UI2_PHASE3_SHOT_MANAGEMENT.md` / `UI2_PHASE5_LIGHTING_SUBMIT.md` 中带「（记录 #xx）」的各小节 | 对应 `Docs\CHANGELOG\<记录号3位>-<版本号>.md` 末尾的「归档 UI 细节」小节（如 2.1.17 → `079-2.1.17.md`） |
| `README_UI2_FINAL.md` 的 UI 2.2.x 摘要 | 对应版本文件末尾的「归档 UI 摘要」小节（2.2.5 → `095-2.2.5.md` … 2.2.11 → `101-2.2.11.md`） |
| `UI2_PHASE8_CONSISTENCY_PASS.md` | [CHANGELOG/2.1.31.md](CHANGELOG/2.1.31.md) |
| `UI2.2_RELEASE.md`、`UI_DESIGN_SYSTEM.md`、`README_UI2_FINAL.md` 的 2.2.0 摘要 | [CHANGELOG/2.2.0.md](CHANGELOG/2.2.0.md) |
| `UI2.2.2_SHOTS_RENDER_SETTINGS.md`、`UI2.2.2_HOTFIX01_COMPILE.md` | [CHANGELOG/2.2.2.md](CHANGELOG/2.2.2.md) |

## 目录结构约定

- 根目录 **只放** `README.md` 一份说明文档；其余 `.md` 全部在 `Docs\`。
- 每次修改的记录放在 `Docs\CHANGELOG\`：
  - 有记录号的：`<记录号3位>-<版本号>.md`（如 `101-2.2.11.md`），新记录同时在 `Docs\CHANGELOG\README.md` 索引表首行登记；
  - 随源码包附带、没有记录号的版本：只用版本号命名（如 `2.1.0.md`、`2.2.2.md`）；
  - 界面细节与设计说明直接写进对应版本记录文件，不再另建 `UI2*.md` 过程文档。
- 打包脚本会把 `Docs\` 一起打进预编译包（`Backup\` 被排除）。
