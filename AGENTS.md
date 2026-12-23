# CGRenderManager 工作约定

- 源码唯一位置：`D:\Plugin_Develop\Test_Projects\Plugins\CGRenderManager`；发布包固定输出到 `D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`。打包与版本号流程见 `Docs\PACKAGING.md`；文档索引见 `Docs\README.md`。
- **Git（2026-12-18 用户要求）**：每次修改完源代码并打包完后，都在本仓库做一次**仅本地** Git 提交（`git add -A` + `git commit`），提交信息写清记录号与改动摘要。
- **不碰 GitHub**：不 `push`、不 `fetch` / `pull`，不在远程打 tag，不建/改 Release，不改 remote。本地 `main` 领先 `origin/main` 属预期状态；只有用户明确要求时才推送。
- **U100（`D:\bug\U100`）只读**：不改代码、不写入、不解压覆盖、不替换 DLL；只能只读查看日志用于排查。
- 版本记录写在 `Docs\CHANGELOG\`：一条记录一个文件 `<记录号3位>-<版本号>.md`，并在 `Docs\CHANGELOG\README.md` 索引首行登记；`Backup\` 仅留历史快照。文档统一放在 `Docs\`，根目录只保留 `README.md`。原 UI 迭代过程文档（`UI2*.md`、`README_UI2_FINAL.md`、`UI_DESIGN_SYSTEM.md`）已按版本并入 `Docs\CHANGELOG\` 对应版本文件，不再另建；无记录号的纯 UI 版本用版本号命名（如 `2.2.0.md`）。打包脚本必须保持 UTF-8 BOM（PowerShell 5.1 中文解析）。
