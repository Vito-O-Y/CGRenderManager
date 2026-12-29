# CGRenderManager 打包与分发说明

> 本文件记录插件的两种打包方式。后续按此流程执行即可。

---

## 一、两种包的区别

| 包类型 | 适用场景 | 对方是否需要编译 |
|---|---|---|
| **源码包** | 引擎版本不确定、需要改代码 | ✅ 首次打开会自动编译 |
| **预编译包** | 对方引擎版本与本机**完全一致** | ❌ 解压即用 |

建议两个都发，让对方按情况选择。

---

## 二、源码包（推荐默认）

只打包插件目录，**不要带** `Binaries/`、`Intermediate/`。

```powershell
$src = "D:\Plugin_Develop\Test_Projects\Plugins\CGRenderManager"
$dst = "D:\Plugin_Develop\CGRenderManager_v1.0.0.zip"

Remove-Item "$src\Binaries" -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item "$src\Intermediate" -Recurse -Force -ErrorAction SilentlyContinue

Compress-Archive -Path $src -DestinationPath $dst -Force
```

> 若不想破坏本地已编译产物，可用临时目录复制（排除构建目录）再压缩：
> ```powershell
> $stage = "D:\_PackStage"
> New-Item -ItemType Directory -Path "$stage\CGRenderManager" -Force | Out-Null
> robocopy $src "$stage\CGRenderManager" /E /XD Binaries Intermediate Saved .git .vs | Out-Null
> Compress-Archive -Path "$stage\CGRenderManager" -DestinationPath $dst -Force
> Remove-Item $stage -Recurse -Force
> ```

对方：解压到 `<项目>/Plugins/CGRenderManager/`，打开项目 → 同意重新编译。

---

## 三、预编译包（同版本免编译）

### 3.1 前提

- 插件已用**目标引擎版本**编译过一次，存在
  `Binaries/Win64/UnrealEditor-CGRenderManager.dll`；
- 自动更新器已构建，存在
  `Binaries/Win64/CGRenderManagerUpdate.exe`（运行 `powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\BuildUpdateHelper.ps1"`，需要 VS 2022 C++ 工具链；该 exe 与 DLL 一起进入预编译包）；
- 目标平台与编译平台一致（当前为 Win64）。

### 3.2 一键脚本

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File `
  "D:\Plugin_Develop\Test_Projects\Plugins\CGRenderManager\Tools\PackagePrecompiled.ps1" `
  -OutputZip "D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip"
```

脚本会自动完成：

1. 校验 `Binaries/Win64/UnrealEditor-*.dll` 存在；
2. 读取 `Binaries/Win64/UnrealEditor.modules` 的 `BuildId`（= 兼容 changelist）；
3. 在 `C:\Program Files\Epic Games\UE_*` 中找 `CompatibleChangelist` 匹配的引擎；
4. 读 `Engine/Build/Build.version`，拼出精确 `EngineVersion`；
5. 复制源码 + `Binaries`（排除 `.pdb`，因此 `CGRenderManagerUpdate.exe` 随 DLL 一起入包）到临时目录（同时排除 `Binaries`/`Intermediate`/`Saved`/`Backup`）；
6. 写入 `"Installed": true` 和精确 `EngineVersion`；
7. 压缩成 zip 并清理临时目录。

> 也可用 `-EngineRoot "C:\Program Files\Epic Games\UE_5.6"` 手动指定引擎。
> 脚本为 **UTF-8 带 BOM**，避免 Windows PowerShell 5.1 中文乱码。

### 3.4 版本号（面板显示的就是它）

- 插件面板右下角的版本号读取 `CGRenderManager.uplugin` 的 `VersionName`（`SCGMainWindow.cpp` 的 `GetPluginVersionString()`），没有第二份拷贝。
- `PackagePrecompiled.ps1` **默认每次打包把修订号 +1**（如 `2.4.5 → 2.4.6`），整数 `Version` 在当前值上 +1（如 `251 → 252`），`FriendlyName` 的 `CG Render Manager [UI] x.y.z` 前缀自动同步；所有前置校验通过后才写回源 `.uplugin`。
- 刚手动设定版本号、想把当前号原样打出来时，加 `-NoBump` 跳过自增。
- 打包会改源码里的 `.uplugin`：重启编辑器（或重新打开插件面板）后，面板版本号即与新版本一致。

### 3.3 关键坑：`EngineVersion` 必须精确匹配

UE 的插件兼容检查（`PluginManager.cpp`）：

```cpp
EVersionComparison Comparison = FEngineVersion::GetNewest(
    FEngineVersion::CompatibleWith(), Version, nullptr);
if (Comparison != EVersionComparison::Neither) { /* 不兼容，弹窗 */ }
```

要求插件的 `EngineVersion` 与 **`FEngineVersion::CompatibleWith()` 完全相等**。

对**启动器版**（非授权版）引擎：

```
CompatibleWith = 主.次.0-兼容Changelist+分支名
```

注意 **Patch 强制为 0**。例如 UE 5.6.1 实际要求：

```
5.6.0-43139311+++UE5+Release-5.6
```

写成 `5.6.1` 会每次弹「designed for build 5.6.1 … 是否继续加载」。

> 授权版（`IsLicenseeVersion = 1`）才用真实 Patch 版本。

### 3.4 对方使用

解压到：

```
<项目>/Plugins/CGRenderManager/
```

或更规范：

```
<项目>/Plugins/Marketplace/CGRenderManager/
```

打开项目**不再提示编译/不兼容**。

---

## 四、注意事项

- 预编译包**只能给引擎版本 + 平台完全一致的机器用**；不一致请发源码包；
- `Installed: true` 后改源码无效，必须重新编译并替换 DLL；
- 换引擎补丁版本（如 5.6.1 → 5.6.2）需要重新编译打包；
- 打包脚本会排除 `.pdb`（体积大且仅调试用），需要调试符号时手动加回；
- 分发前建议确认 `.uplugin` 里：
- `VersionName`（当前 `2.5.7`）
  - `CreatedBy`（当前 `Vito`）
  - `Icons.Icon128`（`Resources/Icon128.png`）
- 启动日志自检：打开编辑器后在 Output Log 搜 `[CGRenderManager]`，应看到
  `EXR 输出 可用 / PNG 输出 可用 / AOV ObjectId Pass 可用`；
  出现「引擎未找到 …」说明该功能在新引擎上路径变了，需要改代码。

---

## 五、本地重新编译（打包前）

```powershell
& "C:\Program Files\Epic Games\UE_5.6\Engine\Build\BatchFiles\Build.bat" `
  Test_ProjectsEditor Win64 Development `
  -Project="D:\Plugin_Develop\Test_Projects\Test_Projects.uproject" `
  -WaitMutex -FromMsBuild -architecture=x64
```

> 编译前必须关闭编辑器与 Live Coding，否则会报
> 「Engine modules are out of date, and cannot be compiled while the engine is running」。
---

## 六、工作流约定（重要）

- **源码只修改这一个位置**：D:\Plugin_Develop\Test_Projects\Plugins\CGRenderManager（源码插件，Installed: false）。
- 改完代码后固定流程：
  1. 关闭编辑器 / Live Coding；
  2. 用 UE 5.6.1 编译；
  3. 生成预编译包并**直接覆盖发布包**：

     ```powershell
     powershell -NoProfile -ExecutionPolicy Bypass -File `
       "D:\Plugin_Develop\Test_Projects\Plugins\CGRenderManager\Tools\PackagePrecompiled.ps1" `
       -OutputZip "D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip"
     ```

- **发布包路径固定为 `D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`**，每次都覆盖同一个文件，
  不保留带版本号/时间戳后缀的副本（文件名里的 5.6.1 指目标引擎小版本，不是插件版本，插件版本看 `.uplugin` 的 `VersionName`）。
- 打包脚本默认输出到插件目录旁；用 `-OutputZip` 指定路径时不要再手工复制，避免忘记同步。
- **版本记录**：`Docs\CHANGELOG\` 下**一条记录一个 `.md`**（文件名 `<记录号3位>-<版本号>.md`，如 `101-2.2.11.md`），总索引见 `Docs\CHANGELOG\README.md`；每条记录含该版的 DLL 大小/时间、发布包 SHA256 与改动摘要。新增记录时同步在索引表首行登记。
  `Backup\` 只保留历史版本快照（目录副本 + 当时的发布包副本）；打包脚本已排除该目录，不会进入发布包；`Docs\` 会随文档打进发布包。
- **不要碰 U100（`D:\bug\U100`）**：
  - 不在里面改代码，也不解压 / 覆盖它的插件目录；
  - 不把新 DLL 复制进去，不同步、不替换；
  - 它只是使用方的测试副本（Installed: true，只加载 DLL），更新由使用方自己解压发布包完成；
  - 需要排查问题时可以**只读**查看它的日志（`D:\bug\U100\Saved\Logs`），但不得写入任何文件。
- 一句话总结：**代码只改 `D:\Plugin_Develop\Test_Projects\Plugins\CGRenderManager`，发只发 `D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`，U100 只读不写。**

## 七、Git 提交与 GitHub 发布约定（重要）

用户于 2026-12-18 要求默认只做本地提交；只有用户明确要求发布到 GitHub 时，才执行远程推送、打 tag 与创建 Release。

- **每次修改完源代码并打包完，都要在插件仓库（`D:\Plugin_Develop\Test_Projects\Plugins\CGRenderManager`）做一次 Git 本地提交**：
  `git add -A` → `git commit -m "..."`；提交信息写清对应的记录号与改动摘要。
- **默认只提交到本地**：不 `push`、不 `fetch` / `pull`，不在远程打 tag，不建/改 Release，不改 remote 配置；本地 `main` 领先 `origin/main` 属预期状态。
- **GitHub 发布（仅在用户明确要求时）**：
  1. 远程 `origin` 为 `https://github.com/Vito-O-Y/CGRenderManager.git`，默认分支 `main`；不得用强推覆盖已有历史。
  2. 更新 `CGRenderManager.uplugin` 版本并使用 `-NoBump` 打包预编译包；另生成源码包 `CGRenderManager_Source_v<版本>.zip`（排除 `Binaries/`、`Intermediate/`、`Saved/`、`Backup/`、`.git/`、`.vs/` 和 `*.pdb`）。
  3. 更新文档与 CHANGELOG、提交后打 annotated tag `v<版本>`，推送 `main` 与 tag。
  4. 创建 GitHub Release `CGRenderManager v<版本> (UE 5.6.1)`，上传预编译包与源码包，Release 说明与 CHANGELOG 写清版本、SHA256 和适用引擎。
     - 预编译附件必须命名为 `CGRenderManager_Precompiled_<UE展示版本>.zip`（如 `CGRenderManager_Precompiled_5.6.1.zip`）；同一 Release 可上传多个 UE 版本（如 5.5、5.6.1）。插件端用 `tag_name` 判断是否有更新；发现更新后读取当前引擎 `Engine/Build/Build.version` 的 Major/Minor/Patch，只在该 Release 的 `assets` 里匹配此命名（三段精确版本优先，二段按主/次兜底），不读取附件内部版本，也不能只放源码包或仅以发布页代替。自动下载安装要求 GitHub Release 附件提供 `size` 与 `sha256` digest，且包内有 `Binaries/Win64/CGRenderManagerUpdate.exe`；缺失时回退浏览器下载。
- 仅做本地提交前，先 `git status` 确认工作区里的改动都是本次源码/文档/版本记录的改动。
