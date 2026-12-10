# 版本记录（CGRenderManager）

发布路径固定为 `D:\CGRenderManager_Precompiled_5.6.1.zip`（见 `Tools\PACKAGING.md`）。
打包脚本会排除 `Backup/` 目录，历史快照不会进入发布包。

## 2026-12-10 记录 #35 — UE 5.5 预编译包（v1.0.0）

- 用途：给客户提供 v1.0.0 的 UE 5.5 预编译包。
- 编译环境：UE_5.5（BuildId 37670630），临时工程 `D:\Test_Projects_55`（复制 Source/Config 与 5.6 工程的插件源码，`EngineAssociation` 5.5）。
- 编译：`UnrealEditor-CGRenderManager.dll` 1,502,208 字节，2026-12-10 13:01:40，SHA256 `7EDEBF25EA2702AB90661A2BB04F9864C2B640958DECF5F6BA4D80A95A884430`。
- 打包：`Tools\PackagePrecompiled.ps1 -EngineRoot "C:\Program Files\Epic Games\UE_5.5" -OutputZip D:\CGRenderManager_Precompiled_5.5.zip`
  - `CGRenderManager_Precompiled_5.5.zip`，672,661 字节，2026-12-10 13:01:47
  - SHA256 `F8C20054A34C7492312130EDFB953FA1BD6253CB6586435676EA1667748A83E2`
  - `.uplugin`：`EngineVersion 5.5.0-37670630+++UE5+Release-5.5`、`Installed: true`，无 pdb。
- GitHub Release：v1.0.0 tag 的 Release 被 GitHub 不可变规则锁定（无法追加/修改附件），改用 tag `v1.0.1` 承载同一版本内容（标题仍为 v1.0.0），附件含 5.6.1 包、5.5 包与源码包。

## 2026-12-10 记录 #34 — 源码兼容 UE 5.5（API 版本分支）

- 背景：用户询问源码包能否用于其他 UE 版本。用 UE 5.5 引擎实际编译验证。
- 差异：UE 5.6 起 `UMovieSceneTrack::IsEvalDisabled(const bool bInCheckLocal)`、`IsRowEvalDisabled(int32, const bool bInCheckLocal)`；5.5 及更早无该参数。
- 修改：
  - `SCGLightingScanAndDetail.cpp` 的 `IsTrackDeactivated` 加 `#if !UE_VERSION_OLDER_THAN(5, 6, 0)` 分支；
  - `CGEditorHelpers.h` 增加 `#include "Misc/EngineVersionComparison.h"`。
- 验证：UE 5.5 编译通过（`Test_ProjectsEditor` Win64 Development，DLL 1,502,208 字节）；UE 5.6 编译通过、行为不变。
- 其他版本：5.4/5.3 本机引擎头文件 `ConcurrentLinearAllocator.h` 在现有 MSVC 工具链下报错（引擎环境问题）；5.7 工程级 BuildSettings 冲突，未验证。README 已新增「引擎版本兼容性」一节。

## 2026-12-10 记录 #33 — 起始帧/结束帧输入被静默丢弃（配置与界面不一致）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,546,240 字节，2026-12-10 10:57:03（SHA256 `B14C0CE5E9508D3622DA3610CAB9260AA1C41BEA4ED7CE3B0A077A6C336BCB52`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，681,023 字节，2026-12-10 10:57:12
  - SHA256 `498235485FEE5EC755687050AB5220BD24B1BF1AC92ED1723A032472D8E3B88C`
- 复现证据：U100 的 `Config/CGRenderManager/ShotData.json` 中 Shot470 为 `startFrame: 0, endFrame: 142, frameMode: 1`，而界面显示「起始帧 141 / 结束帧 142」——起始帧的输入被拒后文本框仍显示 141，数据和界面不一致。
- 根因：`SCGShotsPage.cpp` 的 `MakeShotFrameField` 在 `OnTextCommitted` 里校验「起始帧 > 结束帧」时直接 `return`，丢弃本次输入且不回写文本框。用户按「先起始帧 141（当时结束帧仍是默认 100 → 被拒）、再结束帧 142」的顺序填写，最终存下来的是 0–142，生成 Job 也就落到 0–142 而不是 141–142。
- 修复：
  - 去掉「起始帧 > 结束帧」的提交拦截（生成 Job 时 `ApplyOutputSettings` 已用 `Min/Max` 归一，顺序无关）；
  - 提交后把解析后的值 `SetText` 回写文本框，非法输入则恢复为数据里的真实值，保证界面与配置始终一致；
  - 文本框指针用 `TSharedPtr<TSharedPtr<SEditableTextBox>>` 持有，避免构造期捕获到空指针。
- 行为：起止两个字段可任意顺序填写，例如先把起始帧改成 141、再改结束帧 142，`ShotData.json` 会保存 141/142，Job 输出 141–142（结束帧内部 +1）。
- 安装：U100 编辑器（PID 13112）当时正开着占用 DLL，已启动后台任务，等编辑器退出后自动覆盖安装。

## 2026-12-09 记录 #32 — 搜索框增加「清除」按钮

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,545,216 字节，2026-12-09 19:45:56（SHA256 `DB9974E796F216EE8B659EF0398D5682D02ED2B8F413F4F1A3AAD2426111CB72`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，680,255 字节，2026-12-09 19:46:02
  - SHA256 `C0B160CF60736238D4AC28AC9198164EF9DD75CF6BA1484698612B553B8731F6`；包内 DLL 与本地一致；已覆盖安装到 U100
- 改动：
  - `SCGLightingScanAndDetail.cpp`：搜索框右侧新增「清除」按钮（6px 间距、24px 行高内），点击后清空 `LightingActorSearch`、清空输入框文本并 `RebuildLightingActorRows()` 恢复显示全部。
  - `SCGMainWindow.h`：新增 `LightingActorSearchBox`（`TSharedPtr<SEditableTextBox>`）并补充 `#include "Widgets/Input/SEditableTextBox.h"`。
- 行为：清除按钮只清搜索词，不改任何角色的可见性状态，不写配置。

## 2026-12-09 记录 #31 — 角色可见性搜索框固定 230×24

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,541,632 字节，2026-12-09 19:42:39（SHA256 `8722C37E9507F0AEF998AFB04C9FF278698BEF3E420232ADA9EBD024A3AFA8AC`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，678,748 字节，2026-12-09 19:42:48
  - SHA256 `F85825745DBC8FC49C1A775C3A14184B6B2AEBE43796261D447B1D96FE5690F4`；包内 DLL 与本地一致；已覆盖安装到 U100
- 改动：`Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp` 的 `MakeLightingActorArea`：搜索框 `SBox` 由 `WidthOverride(160.0f)` 改为 `WidthOverride(230.0f).HeightOverride(24.0f)`。

## 2026-12-09 记录 #30 — 角色可见性搜索框固定为 160px

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未运行，直接 UBT 构建）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,541,120 字节，2026-12-09 19:39:54（SHA256 `3FBC7581F91E09E8381683057A1E566E4EA5EFFE6FD99C159A203FBA85649337`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，678,775 字节，2026-12-09 19:40:00
  - SHA256 `F86B7B9C9B7C45C7E86E941A849BA9B8D1E314CE4A5E02B94F137D3B7A70D518`；包内 DLL 与本地一致；已覆盖安装到 U100
- 改动：`Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp` 的 `MakeLightingActorArea` 中，`SEditableTextBox` 外套 `SBox`，`WidthOverride(160.0f)`；搜索框不再随面板拉伸，固定 160px，「搜索：」标签与批量按钮位置不变。

## 2026-12-09 记录 #29 — 角色可见性搜索框 + 批量按钮同态高亮

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未运行，直接 UBT 构建）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,540,608 字节，2026-12-09 19:32:22（SHA256 `059D7FF8961362FFF549840A7BC5A62E9A89F277B66455B97112816E6168119E`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，678,343 字节，2026-12-09 19:32:32
  - SHA256 `119CD85E040996DD8879F152D6E3B2E13E55CABC562B96D09B405975453FEDFC`；已覆盖安装到 U100（包内 DLL 与本地一致，`Installed=true`，`EngineVersion=5.6.0-43139311+++UE5+Release-5.6`）
- 改动：
  - `Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp`：`MakeLightingActorArea` 重写为「搜索框 + 批量按钮行（独立容器 `LightingActorRowsBox`）+ 角色行」；新增 `RebuildLightingActorRows()`（只重建筛选结果，搜索框不失焦）；搜索为角色名大小写不敏感子串匹配，显示「显示 N / 共 M」；批量按钮只作用于当前筛选结果，筛选结果全部处于同一状态时对应按钮高亮（颜色与单角色四态一致）；单个角色按钮点击后仅重建行区、不再重载整页。
  - `Source\CGRenderManager\Private\SCGMainWindow.h`：新增 `LightingActorSearch`、`LightingActorRowsBox`、`LightingActorRowsActors` 与 `RebuildLightingActorRows()` 声明；`SelectLightingShot` / `SelectLightingQueue` 切换时清空搜索词。
  - `README.md`：角色可见性面板说明补充搜索框、筛选范围、批量按钮高亮规则。
- 行为说明：搜索词不持久化，切换镜头/小队列或重开面板后回到「显示全部」；AOV 面板同样适用（过滤 AOV 角色列表）。

## 2026-12-08 记录 #28 — 清理排查期诊断代码（干净构建）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器已关闭）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,522,688 字节，2026-12-08 23:16:02（SHA256 `47573B9CE0B33712469B64189C6F2E2EE3FD844265040B6FACF825594457C453`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，671,228 字节，2026-12-08 23:16:36
  - SHA256 `5C051C071275CDF0535375310BC24B6BF66D64882A88CE2769A6D3E6A4869582`；55 个条目；包内 DLL 与本地一致；已覆盖安装到 U100
- 清理内容（#24–#26 排查期临时代码，全部移除）：
  - `Source\CGRenderManager\Private\CGRenderManager.cpp`：`DumpEditorStreamingLevels` / `DumpWorldContexts` / `DumpSelectionWithMissingWorld` / `DescribeWorld` / `DumpWorldLevels` / `WriteSelectionDumpToFile` / `LogSelectionState`；`HandleEditorSelectionChanged` / `HandleSelectionChangedEvent` / `HandleElementSelectionChanged` 及 `USelection` / TypedElement 订阅；`HandleLevelAddedToWorld` / `HandleLevelRemovedFromWorld` / `HandleWorldCleanup` 及 `FWorldDelegates` 订阅；`TickSelectionWatch` / `CheckSelectionState`（0.2 秒轮询）、`TickLevelVisibilityWatch` / `CheckLevelVisibilityChanges`（0.25 秒眼睛轮询）；`BeginPIE` / `EndPIE` 世界转储；一次性 EndPIE+2s ticker
  - `Source\CGRenderManager\Public\CGRenderManager.h`：删除上述回调、ticker 句柄、`LastSelectionCount`、`LevelEyeCache`
- 保留：
  - #27 的 PIE 关卡复用修复（`CGSublevelVisibilitySetting.cpp`：`EditorWorldHasLevel` 守卫 + 单行 `保留 PIE 内存副本` 日志）；
  - `CGIsolationShared.h` 的只对 PIE/游戏世界生效的世界解析（防编辑器世界被隔离逻辑改动）；
  - 子关卡/文件夹隔离的 Setup/Teardown 作用世界日志（每个 Job 各 2 行，保留用于后续定位问题）。

## 2026-12-08 记录 #27 — PIE 世界复用编辑器关卡导致崩溃（根因修复）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器已关闭）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,560,576 字节，2026-12-08 23:01:38（SHA256 `CC2F60F16A377964A5A3151354161DBEFCC02923F1F264ED21AF02A24365A490`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，687,924 字节，2026-12-08 23:02:28
  - SHA256 `48D8D5CB3AC299E9ED580C35F6F2548B9E4433352BE272790A9FC9AB28204146`
- 根因（#26 诊断包实测抓到）：渲染时 PIE 世界是从编辑器世界复制出来的，`ApplyStreamingMethods` 把 PIE 流送对象（指向 `UEDPIE_0_` 内存包）无条件改指磁盘包路径，PIE 世界因此直接加载并复用编辑器世界里的同一个 `ULevel`。PIE 结束 `RemoveFromWorld` 把该 `ULevel` 的 `OwningWorld` 置空，编辑器世界里的子关卡全部变成「世界为空」——大纲出现灰色条目（原「灰 Shot460_Light」），点它的演员后在 `AssetSelection.cpp:164` 的 `check(ActorInfo.SharedWorld)` 崩溃。
  - 9 个眼睛位在崩溃会话中未被改动（仅启动时刷新过），崩溃前 2 分钟内的 `U100.log` 无任何插件动作。
  - `RectLight_3`（世界为空、PersistentLevel）在选中瞬间被 #26 抢记落盘，直接坐实选择集里混入了世界已销毁的演员。
- 改动（`Source\CGRenderManager\Private\CGSublevelVisibilitySetting.cpp`）：
  - `ApplyStreamingMethods` 新增编辑器世界关卡查询（`EditorWorldHasLevel`，按包名比对 `GEditor->GetEditorWorldContext().World()->GetLevels()`）；
  - 重建流送对象前加守卫：`bPiePackage && (FindPackage(nullptr, *OldPackagePath) != nullptr || EditorWorldHasLevel(磁盘包路径))` 时保留 PIE 内存副本、不改指磁盘路径，只由 `ApplyToWorld` 改加载/可见标志；
  - 新增 `#include "UObject/Package.h"`。
- 影响面：编辑器没打开关卡时（磁盘包不存在、编辑器世界无同名关卡）仍按原逻辑换成磁盘包重建，保证离屏渲染子关卡能加载，不引入上一版「画面全黑」问题。
- 复测方法：U100 打开 `Shot460_Map` → 渲染一次 → 三个眼睛应保持渲染前的状态 → 手动开 `Shot460_Chars_Light` → 点大纲里的演员，不再崩溃；`U100.log` 应出现 `保留 PIE 内存副本` 日志。

## 2026-12-08 记录 #26 — 选中瞬间抢记（多入口订阅 + 崩溃前落盘）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器开着，-NoHotReloadFromIDE）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,559,552 字节，2026-12-08 20:07:29（SHA256 `B44987B946DD964946E8F25A06043E37292372DDD0C34D3310DE6E6927810665`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，687,016 字节，2026-12-08 20:07:48
  - SHA256 `1AB245CB82E8E83FC9B6411B6258DB3EF6587D02EF76B5CE479305D08D7C7586`
  - 58 个条目；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Source\CGRenderManager\Private\CGRenderManager.cpp`：
    - 订阅 `USelection::SelectObjectEvent`（`UObject*` 形参）、`USelection::SelectionChangedEvent`、`UTypedElementSelectionSet::OnElementSelectionChanged`（签名按引擎为 `void(const UTypedElementSelectionSet*)`）；
    - 订阅 `FWorldDelegates::LevelAddedToWorld` / `LevelRemovedFromWorld` / `WorldCleanup`，记录关卡增删与清理；
    - 新增 `DescribeWorld` / `DumpWorldLevels`（世界、类型、PIE、关卡加载/可见/眼睛/当前包、`bIsBeingRemoved`）；
    - 新增 `WriteSelectionDumpToFile`（`Saved\Logs\CGSelectionDump.log`），选中即落盘，不依赖日志缓冲；
    - 新增 `LogSelectionState` / `CheckSelectionState`（0.2 秒轮询，世界为空/已失效演员优先记录），`TickSelectionWatch` 由 `SelectionWatchdogHandle` 驱动，`ShutdownModule` 移除
  - `Source\CGRenderManager\Public\CGRenderManager.h`：新增上述回调、句柄与辅助函数声明
- 目的：上一版只订阅 `SelectObjectEvent`，日志里没有命中；本次覆盖选择集所有入口（含细节面板刷新路径与 TypedElement），并改为选中瞬间同步写文件，确保在 `AssetSelection.cpp:164` 断言前拿到肇事演员与世界状态。
- 复测方法：U100 打开 `Shot460_Map` → 渲染一次 → 观察三个眼睛 → 手动开 `Shot460_Chars_Light` → 点大纲灰色演员；检查 `U100.log` 的 `[选中记录]`、`[选中变更]`、`[TypedElement]`、`[关卡增删]` 与 `Saved\Logs\CGSelectionDump.log`。

## 2026-12-08 记录 #25 — 眼睛位诊断（bShouldBeVisibleInEditor 变化记录 + 选中抢记）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器已关闭）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,542,144 字节，2026-12-08 19:52:14（SHA256 `775B2805BEDF50BB5D148FD490ED6B6717EE5B63EEFFEFE4FC68B700EDDF8D29`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，680,614 字节，2026-12-08 19:53:05
  - SHA256 `2051D6963B4D0A72F669937144B26DFD5F01A3AAC9C55D4B9BF1EE2EE8314848`
- 改动：
  - `Source\CGRenderManager\Private\CGRenderManager.cpp`：`DumpEditorStreamingLevels` 增加「眼睛=」列（`GetShouldBeVisibleInEditor()`）；新增 `CheckLevelVisibilityChanges`（0.25 秒轮询编辑器世界流送关卡的眼睛位，变化时输出 `[眼睛监视] ... 眼睛 1 → 0`，新增/消失的关卡也记录）；新增 `HandleEditorSelectionChanged`（订阅 `USelection::SelectObjectEvent`，选中瞬间先于属性面板刷新记录演员名 / 类 / 世界 / 关卡 / 外部对象 / 挂起标记，并打印此刻三条关卡的眼睛）
  - `Source\CGRenderManager\Public\CGRenderManager.h`：新增 `LevelEyeCache`（关卡路径 → 上次眼睛值）、`LevelVisibilityTickerHandle`、`SelectObjectEventHandle` 及对应成员函数
- 目的：上一版诊断的盲区是只打了运行时 `bShouldBeVisible`，看不到关卡面板的「眼睛」`bShouldBeVisibleInEditor`。这版会在眼睛位被改写的那一刻打日志，并在点中大纲死条目的同一帧打 `[选中记录]`（先于 `AssetSelection.cpp:164` 断言），从而拿到「谁改的眼睛」与「点中的死演员从哪来」。
- 复测方法：用 U100 打开 `Shot460_Map`，确认三个子关卡眼睛状态 → 渲染一次 → 对照面板 → 再点大纲里那个灰色演员。

## 2026-12-08 记录 #24 — 选择集「世界为空」守卫 + 世界上下文诊断

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,531,392 字节，2026-12-08 19:13:40（SHA256 `FF925C2686AC778F462AA261A28F57D744C2FB33E91D01D071286CC3B27B468D`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，674,670 字节，2026-12-08 19:13:48
  - SHA256 `96752EDC5D1240220E20A862C3EA68E273C13B07ED11F85298F70D56E1B3949D`
- 改动：
  - `Source\CGRenderManager\Public\CGRenderManager.h`：新增 `FTSTicker::FDelegateHandle SelectionWatchdogHandle`
  - `Source\CGRenderManager\Private\CGRenderManager.cpp`：新增 `DumpWorldContexts`（打印 `GEngine->GetWorldContexts()` 的类型 / 世界名，EndPIE 与 EndPIE+2s 各一次）与 `DumpSelectionWithMissingWorld`（每秒检查 `GEditor->GetSelectedActors()`，发现 `GetWorld()==nullptr` 的演员时输出演员名、外部对象、类、Flags、选中总数）；`StartupModule` 挂 1 秒周期的 `CGSelectionWatchdog` ticker，`ShutdownModule` 移除
- 目的：崩溃断言 `AssetSelection.cpp:164 check(ActorInfo.SharedWorld)` 的直接原因是「选择集里存在世界已为空的演员」。新包会在崩溃前把肇事演员写进 `Saved\Logs\U100.log` 的 `[选择守卫]` 行；同时确认 PIE 结束后没有残留的 PIE 世界上下文。用 U100 复现（渲染完后点 Outliner 里的灰色 `Shot460_Light` 下的演员）即可拿到肇事对象。

## 2026-12-08 记录 #23 — 编辑器世界流送状态诊断（排查「渲染完编辑器崩溃」）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未开启）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,528,832 字节，2026-12-08 18:38:51（SHA256 `15936C4E93282755BCAD84D659AA1EB57558E3D934AE1BA8CFB0F98DBBEAAEB3`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，672,592 字节，2026-12-08 18:38:58
  - SHA256 `944FA865DFAA7A82E7A70C69D5CCB0000E1A5AEBA6A6289067EC3C80046195EE`
- 改动：
  - `Source\CGRenderManager\Public\CGRenderManager.h`：新增 `BeginPIEHandle` / `EndPIEHandle`
  - `Source\CGRenderManager\Private\CGRenderManager.cpp`：新增 `DumpEditorStreamingLevels`（打印编辑器世界的流送关卡：包短名、类名、加载 / 可见 / 已加载、已加载的子关卡世界名）；`StartupModule` 挂 `FEditorDelegates::BeginPIE` / `EndPIE`，PIE 结束后 2 秒再转储一次；`ShutdownModule` 解绑
- 目的：用新包在 U100 复测后，日志里会出现 `编辑器世界（BeginPIE）/（EndPIE）/（EndPIE+2s）` 段，用来判定「渲染后三个子关卡被关闭、Outliner 多出灰色 Shot460_Light」是编辑器世界真的被改了，还是面板/选择集保留了已销毁 PIE 世界的条目。

## 2026-12-08 记录 #22 — 隔离设置只作用于 PIE 世界（排查「渲染完编辑器崩溃」）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未开启）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,522,176 字节，2026-12-08 18:22:21（SHA256 `A498CC71DD4261B94093DAD3FE280A1E995D341297C20CD1467B93BDB5FA51C6`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，669,735 字节，2026-12-08 18:22:36
  - SHA256 `66456E2FECCB3CF815E399BFB2CF2CEA73930B319155E84BCD17BB135713F64C`
- 改动：
  - `Source\CGRenderManager\Private\CGIsolationShared.h`：`ResolveIsolationWorld` 改为只返回「存活的 PIE 世界」（新增 `IsUsableIsolationWorld` = `IsValid && IsPlayInEditor`），没有 PIE 世界时返回 `nullptr`，**不再回退到编辑器世界**；新增 `DescribeIsolationWorld`（世界名 / 包路径 / WorldType / PIE 标记）用于日志
  - `Source\CGRenderManager\Private\CGSublevelVisibilitySetting.cpp`：`ApplyToWorld` / `ApplyStreamingMethods` 增加 `IsPlayInEditor` 守卫；`RefreshWorld` 在进入/退出世界时输出作用世界日志；`SetupForPipelineImpl` / `TeardownForPipelineImpl` 输出目标世界
  - `Source\CGRenderManager\Private\CGFolderIsolationSetting.cpp`：`CollectHidden` 增加 PIE 守卫；`RefreshWorld` / `Setup` / `Teardown` 日志带世界身份与恢复数量
  - `Source\CGRenderManager\Private\CGCharacterVisibilitySetting.cpp`：`RefreshWorld` 增加 PIE 守卫与作用世界日志
- 说明：崩溃断言为引擎 `AssetSelection.cpp:164 check(ActorInfo.SharedWorld)`（选择集/面板里存在世界已销毁的演员）。加固目标是排除插件把子关卡/隔离设置写到编辑器世界的可能（编辑器世界一旦被 `SetShouldBeLoaded(false)`/`FlushLevelStreaming`/`Add|RemoveStreamingLevel` 改动，子关卡会卸载、演员随关卡销毁，随后 Outliner/属性刷新即触发断言）。用 U100 重渲染后，观察日志里 `隔离世界 = ...（包 ..., 类型 2, PIE 1）` 是否始终为 PIE 世界、崩溃是否消失。

## 2026-12-08 记录 #21 — 空子文件夹不显示、也不参与渲染

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未开启）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,520,128 字节，2026-12-08 15:44:27（SHA256 `BEB6BA22684E72B2592DC9D62A9EE342DEE47F945519C841E10197B39CAA5927`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，668,006 字节，2026-12-08 15:44:32
  - SHA256 `7A558B1CD78166B82DC86DC87B432B785A0BD57EF6FE4D191FC70DCBD07342BA`
  - 58 条目（55 文件 + 3 目录）；无 `Backup` / `pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地一致
- 改动：
  - `Source\CGRenderManager\Public\CGLightingData.h`：`FCGLightFolderState` / `FCGLightSubfolderState` 新增 `int32 ActorCount = -1`（-1 = 旧数据未记录，按有 Actor 处理；0 = 空文件夹）
  - `Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp`：`ScanSublevelsAndFolders` 扫描时统计每个子文件夹的 Actor 数写入 `ActorCount`，日志输出大文件夹/子文件夹数量；`MakeLightingFolderArea` 跳过 `ActorCount == 0` 的普通层与 Color 子项；面板说明文字补充「子文件夹下没有 Actor 时不显示，也不参与渲染」
  - `Source\CGRenderManager\Private\CGEditorHelpers.h`：`EnsureSpecialLightFolders` 构建 Color 子项时只收有 Actor 的普通层，并带上 `ActorCount`
  - `Source\CGRenderManager\Private\SCGSubmitPage.cpp`：`ApplyIsolationSettings` 的候选层/Color 目标层、Job 生成循环与覆盖警告计数都跳过 `ActorCount == 0`
  - `README.md`：文件夹开关（灯光层）说明同步
- 说明：升级前的 `LightingData.json` 没有 `ActorCount`（按 -1 处理），重扫一次后空子文件夹即不再显示/渲染。

## 2026-12-08 记录 #20 — 灯光拆解页数据面板的展开/收起状态持久化

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未开启）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,517,056 字节，2026-12-08 14:36:07（SHA256 `A0DF21AFD91808DFB7830C1E03E65083EFA0E74390F5A43C7C1771CF53B3EB7A`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，665,713 字节，2026-12-08 14:36:15
  - SHA256 `F9A75113F737878665F19F15FF8809DD17FFB54146178590953C30880E3C0348`
  - 58 条目（55 文件 + 3 目录）；无 `Backup` / `pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地一致
- 改动：
  - 新增 `Source\CGRenderManager\Public\CGUIState.h` / `Private\CGUIState.cpp`：界面状态存储 `CGUIState::IsLightingAreaExpanded` / `SetLightingAreaExpanded`，写入 `<Project>/Config/CGRenderManager/UIState.json` 的 `lightingExpanded` 对象；首次访问懒加载，改动即落盘
  - `Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp`：`MakeLightingArea` 增加 `StateKey` 参数，用 `.InitiallyCollapsed(!状态)` + `.OnAreaExpansionChanged_Lambda` 记录开关；「角色可见性 /（AOV）」「文件夹开关（灯光层）/（AOV）」「关卡开关 /（AOV）」分别用 `Lighting.Actor(AOV)`、`Lighting.Folder(AOV)`、`Lighting.Sublevel(AOV)`；「选择灯光子文件夹」用 `Lighting.ColorChildren`（默认收起，其余默认展开）
  - `Source\CGRenderManager\Private\SCGMainWindow.h`：`MakeLightingArea` 声明同步
  - `README.md`：文件结构补充 `CGUIState.h/.cpp`，数据说明补充 `UIState.json`
- 说明：状态是全局的（不分镜头/小队列），切页、重建面板、重启编辑器都保持；旧版本没有 `UIState.json` 时按默认展开（「选择灯光子文件夹」默认收起）。

## 2026-12-08 记录 #19 — 角色可见性 / 角色可见性（AOV）新增「全部坚持」批量按钮

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未开启）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,505,792 字节，2026-12-08 14:23:34（SHA256 `77A1AD9746BE9679FCDC81AB783BA6360881BA2EFBADB464E19D719D204419F1`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，658,747 字节，2026-12-08 14:23:41
  - SHA256 `126E2F43C207089A2AC26877D7CEE0C96B2C002FE87984870B71B4D5774607A9`
  - 56 条目（53 文件 + 3 目录）；无 `Backup` / `pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地一致
- 改动：
  - `Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp`：`MakeLightingActorArea` 的批量按钮行在「全部隐藏」后新增「全部坚持」（LOCTEXT `AllHoldout`），把该列表全部角色置为 `ECGActorVisibility::Holdout` 并 `SaveLighting()`
  - 同一函数服务普通与 AOV 两个列表，因此「角色可见性」和「角色可见性（AOV）」同时生效
  - `README.md`：批量按钮说明同步（全部可见 / 全部仅阴影 / 全部隐藏 / 全部坚持）

## 2026-12-08 记录 #18 — 扫描角色可见性跳过「停用并禁用评估」的角色

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器未开启）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,502,720 字节，2026-12-08 13:16:21（SHA256 `A40EA2C666420466CFAC2BAC38D18CC21B808F13A1E702F2F5A88541A0E19FB7`）
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，658,051 字节，2026-12-08 13:16:28
  - SHA256 `5D73B5A1833135BDBFDDC05ABFB3859F03525339E129C24A7A90F28C8E65A921`
  - 56 条目（53 文件 + 3 目录）；无 `Backup` / `pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地一致
- 改动：
  - `Source\CGRenderManager\Private\SCGMainWindow.h`：`FCGActorScanContext` 增加 `SkippedDeactivated` 计数
  - `Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp`：
    - 新增 `IsTrackDeactivated` / `IsBindingDeactivated`：轨道自身停用评估（`IsEvalDisabled`）或所有段所在行停用（`IsRowEvalDisabled`）都算停用；绑定的所有轨道都停用时视为「停用并禁用评估」（Spawn 轨道不计入，它只控制生成时机）
    - `CollectBoundActors`：角色判定后跳过这类绑定，不进入「角色可见性 / 角色可见性（AOV）」列表
    - 扫描日志摘要新增「停用并禁用评估 N 个」
  - `README.md`：扫描规则补充该跳过逻辑
- 说明：列表只在新一次扫描时按新规则重建；已有 `LightingData.json` 里的角色需要重新扫描才会移除。

## 2026-12-08 记录 #17 — 角色可见性列表按名称 A-Z 排序

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器开着，`-NoHotReloadFromIDE`）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,500,672 字节，2026-12-08 12:59:41
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，656,580 字节，2026-12-08 12:59:58
  - SHA256 `C12D242AB328920AEA088C9369EB9CA326721E84A568F1042BFED9A5889D5009`
  - 56 条目（53 文件 + 3 目录）；无 `Backup` / `pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地一致（`65CFF477…`）
- 改动：
  - `Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp`：
    - `SyncActorStates`：同步后按 `ActorName` 大小写不敏感 A-Z 排序，扫描结果与 `LightingData.json` 均按名称有序；
    - `MakeLightingActorArea`：构建列表前对当前数组做一次同样的排序，兼容升级前的旧数据（无需重扫也能看到有序列表）。
  - `README.md`：角色可见性说明补充「按 Actor 名称 A-Z 排列」。

## 2026-12-08 记录 #16 — 兼容「层文件夹本身以 _Light 结尾」的命名

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（编辑器开着，`-NoHotReloadFromIDE`）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,497,088 字节，2026-12-08 11:54:15
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，654,643 字节，2026-12-08 11:54:54
  - SHA256 `F248191FBD9B9CD921093AC98441EC88BDA0A6AE2F07873152F9CE0FFF64FDB8`
  - 56 条目（53 文件 + 3 目录）；无 `Backup` / `pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地一致（`82FC24B4…`）
- 改动：
  - `Source\CGRenderManager\Private\CGEditorHelpers.h`：`IsLightLayerFolderPath` 增加兼容分支 —— 最后一个 `_Light` 段是末段时，若上一级也是 `_Light`（如 `character_light/env_Light`），视为灯光层；`_Light` 根下直接放置的演员仍不参与隔离。
  - `Source\CGRenderManager\Private\CGFolderIsolationSetting.cpp`：未识别路径的 Warning 文案同步新规则。
  - `README.md`：灯光改名扫描、隔离机制表格补充该命名兼容说明。
- 背景：外部电脑反馈「扫描正常、隔离失效、渲染全部灯光」；日志显示 `character_light/rim_Light` 等路径被 A 方案规则误判为 `_Light` 根下常驻物件（只 `隐藏 2 个`）。修复后这些路径按灯光层参与隐藏。

## 2026-12-07 记录 #15 — 小队列列表支持拖动调整顺序

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`（先带 `-NoHotReloadFromIDE` 构建；编辑器关闭后常规构建确认 `Target is up to date`）
- DLL：`UnrealEditor-CGRenderManager.dll` 1,496,576 字节，2026-12-07 22:34:34
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，654,247 字节，2026-12-08 10:20:20
  - SHA256 `9D9B9DDFABA0A870B9FDA22A664D956EBA252398D7286670467E4076FAF26FEC`
  - 53 个文件；无 `Backup` / `pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地哈希一致
- 改动：
  - `Private\SCGLightingPage.cpp`：新增 `FCGQueueDragDropOp`（拖放操作，带「移动小队列」预览）、
    `SCGQueueDropArea`（行级放置目标：拖到上半区插到目标前面、下半区插到后面，悬停时整行高亮）、
    `SCGQueueDragHandle`（行首 `≡` 拖动柄，按下 `DetectDrag`，拖动时 `BeginDragDrop`）。
    行结构变为 `≡ / 序号 / 启用 ☑ / 名称 + 预设▾ / 模板 / 复制 / 删除`。
  - `Private\SCGMainWindow.h`：新增 `MoveLightingQueue(int32 FromIndex, int32 ToIndex)`。
  - `MoveLightingQueue`：值移动 `FCGSmallQueue`，`LightingQueueIndex` 跟随被移动项，`SaveLighting()` 立即落盘；
    通过 `FTSTicker` 延迟一帧重建列表（避免在拖放回调里销毁正在参与拖放的控件）。
  - `README.md`：小队列行结构、拖动行为、顺序随 `LightingData.json` 持久化说明同步。
- 说明：顺序就是 `TArray<FCGSmallQueue>` 的顺序，提交时按列表顺序生成 Job；拖动只在同一镜头的小队列之间生效。

## 2026-12-07 记录 #14 — 列表宽度微调、复制/删除调序、复制保留原名

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,463,296 字节，2026-12-07 20:23:54
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，643,341 字节，2026-12-07 20:24:02
  - SHA256 `648E1F4A87F72EBC7EDDBC33E8112F0544E35CB282AECAD5F6325719DA71541B`
  - 包内 DLL 与本地产物哈希一致
- 改动（`Private\SCGLightingPage.cpp`）：
  - 镜头列表 `SBox.WidthOverride` 140 → 120。
  - 小队列列表 450 → 470。
  - 行内按钮顺序改为「复制 / 删除」。
  - `OnCopyLightingQueueClicked` 不再加 `_副本` 后缀，名称原样保留（同名队列的输出目录 / Job 名会重复）。
  - `README.md`：列宽、按钮顺序、复制行为说明同步。

## 2026-12-07 记录 #13 — 小队列列表加宽到 450px + 每行「复制」按钮

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,463,808 字节，2026-12-07 20:17:51
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，643,707 字节，2026-12-07 20:17:59
  - SHA256 `DD354929EE4A07B57825589977B113C08C9485FEBDB934B3312D13DC3A245B31`
  - 包内 DLL 与本地产物哈希一致
- 改动：
  - `Private\SCGLightingPage.cpp`：左侧「小队列」列 `SBox.WidthOverride` 400 → 450；
    每行末尾新增「复制」按钮，调用新增的 `OnCopyLightingQueueClicked(QueueIndex)`。
  - `OnCopyLightingQueueClicked`：整条复制 `FCGSmallQueue`（名称、启用、模板、关卡、定序器、子关卡、
    灯光层、角色、AOV 数据、其他设置），插在原行之后并选中新行；名称自动加 `_副本`（重复再 `_副本2`…），
    避免同一镜头内两条同名队列的输出目录 / Job 名冲突。
  - `Private\SCGMainWindow.h`：新增处理函数声明。
  - `README.md`：小队列列宽、行结构（增加「复制」）说明同步。

## 2026-12-07 记录 #12 — 角色可见性新增「坚持（Holdout）」状态

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,459,200 字节，2026-12-07 18:21:48
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，641,367 字节，2026-12-07 18:21:54
  - SHA256 `92560D0C5DFF7E239E1629D381BDB160AA1BB5D2633389A79E49FFA1B9E831F5`
  - 包内 DLL 与本地产物哈希一致
- 改动：
  - `Public\CGLightingData.h`：`ECGActorVisibility` 增加 `Holdout`（「坚持」），JSON 里按 0/1/2/3 存储，旧数据兼容。
  - `Private\SCGLightingScanAndDetail.cpp`：角色行新增第 4 个按钮「坚持」（选中色 + 提示文字），
    `SaveLighting()` 落盘。
  - `Private\SCGSubmitPage.cpp`：`ActorModes` 映射扩展为 0 可见 / 1 仅阴影 / 2 隐藏 / 3 坚持。
  - `Private\CGCharacterVisibilitySetting.cpp`：`ApplyToComponent` 对模式 3 调 `SetHoldout(true)` 并保持可见；
    其它模式与 Teardown 都调 `SetHoldout(false)`，避免残留。
  - `Public\CGRenderIsolationSettings.h`、`README.md`：说明同步（四态、Holdout 依赖 Alpha Output 项目设置）。

## 2026-12-07 记录 #11 — 灯光拆解页「角色可见性」标题改名

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,453,568 字节，2026-12-07 18:13:58
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，639,005 字节，2026-12-07 18:14:05
  - SHA256 `987BF9246FC3A1CE18DB1C755800153D2842055202BAB7EAF86EF91BA851B8A8`
  - 包内 DLL 与本地产物哈希一致
- 改动：
  - `Private\SCGLightingScanAndDetail.cpp:597`：`LOCTEXT("ActorArea", "角色（可见性）")` → 「角色可见性」；
    `LOCTEXT("ActorAreaAOV", "角色（可见性，AOV）")` → 「角色可见性（AOV）」。
  - `README.md:67`：标题同步为「角色可见性」。

## 2026-12-07 记录 #10 — 隔离诊断日志增强（灯光层识别统计）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,453,568 字节，2026-12-07 13:57:18
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，639,013 字节，2026-12-07 13:57:28
  - SHA256 `C79CAF9350C5A03641E1AC94696577EC36080B786BB188435C6CEEC4A85ACF6D`
  - `Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动（仅日志，不改隔离行为）：
  - `Private\CGFolderIsolationSetting.cpp`：`CollectHidden` 统计扫到的演员总数与被识别为「_Light 子层」的数量，
    日志改为「文件夹隔离：世界 "…"，关卡 N，演员 M（其中 _Light 子层 K），目标 […] ，隐藏 H 个」。
  - 新增诊断：路径含 `_Light`（忽略大小写）但不符合「某段以 _Light 结尾且后面还有子文件夹段」的，
    最多 5 条打 Warning，用于定位结尾多空格、`_Light1`、`_Light_`、`_灯光` 这类命名。
  - `Public\CGRenderIsolationSettings.h`：增加 `ScannedActorCount` / `ScannedLightActorCount` 两个日志字段。

## 2026-12-07 记录 #9 — 隔离链路诊断日志（排查「换电脑后屏蔽失效」）

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,450,496 字节，2026-12-07 13:53:11
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，637,069 字节，2026-12-07 13:53:18
  - SHA256 `F96A50528B9490CE0E270F4188CA8705839718E0DF66D82E4341A36AE3DAC073`
- 改动（仅日志，不改行为）：
  - `Private\SCGSubmitPage.cpp`：每个 Job 提交时打印「隔离配置：队列 / 层，模式，目标文件夹，子关卡数，角色数」；AOV 队列打印不隔离。
  - `Private\CGFolderIsolationSetting.cpp`：渲染世界解析失败告警一次；世界就绪时打印世界名 / 关卡数 / 目标 / 隐藏演员数；隐藏数量变化时再打印。
  - `Public\CGRenderIsolationSettings.h`：`UCGFolderIsolationSetting` 增加 `LastLoggedHiddenCount`、`bLoggedNoWorld` 两个日志状态字段。
  - `Private\CGSublevelVisibilitySetting.cpp`：世界就绪时打印子关卡配置条数与流送关卡条数。

## 2026-12-07 记录 #8 — 「累加器包含透明度」提示文字改为指定文案

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,448,448 字节，2026-12-07 13:45:50
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，635,184 字节，2026-12-07 13:45:58
  - SHA256 `5ECA6906116D42A12DA16F602BA915D470424C00301FBC2C4F70C4F9391ABEDD`
  - `Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Public\CGSceneEmissiveObject.h`：`bAccumulatorIncludesAlpha` 的 ToolTip 改为
    「默认不勾选=不覆盖，沿用主设置（模板）里的值。」（`meta=(ToolTip=...)`）
  - `Public\CGLightingData.h`：`FCGSmallQueue::bAccumulatorIncludesAlpha` 注释同步
  - `README.md`：两处说明同步为「默认不勾选=不覆盖，沿用主设置（模板）里的值。」

## 2026-12-07 记录 #7 — 其他设置/其他设置（Aov）新增「累加器包含透明度」

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,448,960 字节，2026-12-07 13:39:01
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，635,155 字节，2026-12-07 13:39:07
  - SHA256 `8836BA55C503229BD15E05B80296EBA824DB4B5E36EEAE018A3FEF49CF8CB683`
  - `Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Source\CGRenderManager\CGRenderManager.Build.cs`：新增 `MovieRenderPipelineRenderPasses` 依赖。
  - `Public\CGLightingData.h`：`FCGSmallQueue` 新增 `bAccumulatorIncludesAlpha`（默认 false，随 JSON 落盘）。
  - `Public\CGSceneEmissiveObject.h`：新增 `bAccumulatorIncludesAlpha`，显示名「累加器包含透明度」。
  - `Private\SceneEmissive\CGSceneEmissiveCustomization.cpp`：「其他设置」与「其他设置 （Aov）」两个类别各追加该行。
  - `Private\SCGLightingScanAndDetail.cpp`：面板 ↔ 小队列双向同步。
  - `Private\SCGSubmitPage.cpp`：新增 `ApplyAccumulatorAlpha`，勾选时对 Job 配置中所有 `UMoviePipelineDeferredPassBase` 写 `bAccumulatorIncludesAlpha = true`，并输出日志；未勾选不写。
- 行为：默认不勾选 = 不覆盖 MRQ 主设置；勾选 = 该小队列生成的每个 Job 都覆盖为 True（Lumen / 路径追踪 / AOV 模板均生效）。

## 2026-12-07 记录 #6 — 灯光拆解详情面板类别改名

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,444,864 字节，2026-12-07 12:44:10
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，632,988 字节，2026-12-07 12:44:18
  - SHA256 `998F5224E0791C2EC735566CA2739A62A57A7400353628649350FEF13126282C`
  - `Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Source\CGRenderManager\Private\SceneEmissive\CGSceneEmissiveCustomization.cpp`：类别显示名改为
    「场景」→ 不变、「自发光」→ **其他设置**、「AOV 设置」→ **其他设置 （Aov）**；
    内部类别标识（`Emissive` / `AOV`）与属性归属不变，仅改显示名。
  - `README.md`、`CGSceneEmissiveObject.h`、`SCGLightingScanAndDetail.cpp`、`SCGMainWindow.cpp` 注释同步。
- 说明：只改类别标题，字段、数据与提交逻辑无变化。

## 2026-12-07 记录 #5 — 灯光拆解小队列名称预设新增 `Prop`

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,444,352 字节，2026-12-07 10:31:53
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，632,976 字节，2026-12-07 10:31:59
  - SHA256 `F79540910E6E598D40771DDAF415A27BC1A73A284A9E45D3328F6D170337193C`
  - `Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Source\CGRenderManager\Private\SCGLightingPage.cpp`：名称后的 ▾ 预设菜单由 `Scene / Characters / Aov_All` 扩展为 `Scene / Characters / Aov_All / Prop`（选中即写入该小队列名称）。
  - `README.md`：小队列列表说明同步补充 `Prop`。
- 说明：`Prop` 仅作为名称快捷填充，不改变模板类型与隔离逻辑（AOV 判定仍按模板 / `Aov_All` 队列名）。

## 2026-12-06 记录 #4 — 渲染参数页「输出尺寸 / 半尺寸」

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,444,352 字节，2026-12-06 23:08:54
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，632,953 字节，2026-12-06 23:09:03
  - SHA256 `484814019A9FCE63A6D516DA13F20B974474A1570AA303AABB3A4A043F4B8378`
  - 53 个文件 + 3 个目录条目；无 `Backup`/`pdb`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Source\CGRenderManager\Public\CGOutputSettingsObject.h`：新增 `bool bHalfResolution`（`OutputRaw`，显示名「半尺寸」），由自定义细节行接管。
  - `Source\CGRenderManager\Public\CGRenderSettingsData.h`：`FCGGlobalOutputSettings` 新增 `bool bHalfResolution = false`（默认关闭）。
  - `Source\CGRenderManager\Private\CGRenderSettingsStore.cpp`：`RenderSettings.json` 的 `output` 对象读写 `halfResolution`。
  - `Source\CGRenderManager\Private\SCGSettingsPage.cpp`：`SyncOutputObjectFromSettings` / `SyncSettingsFromOutputObject` 双向同步 `bHalfResolution`。
  - `Source\CGRenderManager\Private\OutputSettings\CGOutputSettingsCustomization.cpp`：新增「输出尺寸 ☑半尺寸」自定义行（位于「输出格式」与「文件名组合」之间），并隐藏同名原生属性。
  - `Source\CGRenderManager\Private\SCGSubmitPage.cpp`：`ApplyOutputSettings` 中勾选时把 Job 的 `UMoviePipelineOutputSetting::OutputResolution` X/Y 各除以 2（最小 1 像素），并在日志输出换算结果；分辨率非法（≤0）时打 Warning 并跳过。默认不写覆盖，沿用主配置分辨率。
  - `README.md`：渲染参数页输出细节说明补充「输出尺寸」。

## 2026-12-06 记录 #3 — 子关卡兜底加载（断点 B）

- 目录快照：`Backup\2026-12-06_pre-B\`（`Source\` + `README.md` + `CGRenderManager.uplugin` + `CGRenderManager_Precompiled_5.6.1_pre-B.zip`）
- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,441,280 字节，2026-12-06 00:47:17
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，631,247 字节，2026-12-06 00:48:23（README 同步后重打）
  - SHA256 `B737DFC627AC3AB25DEF34E2B4C0195ECB81F4A9D3021DA821392086327E0DF5`
  - 53 个文件；无 `Backup`；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Source\CGRenderManager\Public\CGLightingData.h`：`FCGSublevelState` 新增 `FString SublevelPath`（完整包路径），JSON 由反射自动读写。
  - `Source\CGRenderManager\Private\SCGLightingScanAndDetail.cpp`：扫描记录完整包路径；重建子关卡列表以本次扫描为准（旧数据重扫一次即补路径），保留原开关状态。
  - `Source\CGRenderManager\Private\SCGSubmitPage.cpp`：`ApplyIsolationSettings` 优先用 `SublevelPath` 作为 `LevelVisibility` 的键。
  - `Source\CGRenderManager\Private\CGSublevelVisibilitySetting.cpp`：
    - `MakeDiskPackagePath` / `ResolveStreamingWorldAssetPath`：去掉包名里的 `UEDPIE_<n>_` 前缀，按「配置里的完整路径 → 旧对象路径去前缀 → 磁盘 Content 搜短名」解析真实磁盘包路径；
    - `ApplyStreamingMethods` 换流送类时把 `WorldAsset` 指向磁盘路径（原来直接沿用 PIE 世界的 `UEDPIE_0_` 内存包，磁盘不存在 → 加载失败 → 子关卡整体不出现、画面全黑，日志表现为 `Failed to load package '.../UEDPIE_0_Shot470_Scene_Light'`）；已经加载在内存里的关卡不再重建，避免重复加载一份；
    - 对勾选、但渲染世界流送列表里没有的子关卡，按磁盘路径创建 `ULevelStreamingAlwaysLoaded` 兜底加载；路径解析失败打 Warning。
  - `README.md`：隔离机制表格与关键流程补充「兜底加载 / PIE 前缀解析」说明。
- 背景：编辑器没打开关卡时，渲染世界从地图资产新建，蓝图流送子关卡在管线初始化阶段还不存在；原实现只处理世界流送列表里已有的项，勾选的子关卡被静默跳过 → 子关卡开关与灯光层隔离失效、画面变黑。本记录修复这个断点。

## 2026-12-05 记录 #2 — A 方案：`_Light` 根下物件不再被隔离隐藏

- 编译：UE 5.6，`Test_ProjectsEditor` Win64 Development，`Result: Succeeded`
- DLL：`UnrealEditor-CGRenderManager.dll` 1,432,576 字节，2026-12-05 17:18:05
- 发布包：`D:\CGRenderManager_Precompiled_5.6.1.zip`，624,341 字节，2026-12-05 17:18:56
  - SHA256 `CCF9B18D16964B1FAA777553ACAA8FB6BC3E2ECFF9BE23C3A9341F7D28029A63`
  - 53 个文件；`Installed: true`；`EngineVersion 5.6.0-43139311+++UE5+Release-5.6`；包内 DLL 与本地产物哈希一致
- 改动：
  - `Source\CGRenderManager\Private\CGEditorHelpers.h`：新增 `IsLightLayerFolderPath(const FString&)` ——
    路径中最后一个 `_Light` 段后面还有段才算灯光层；直接放在 `_Light` 根下的 Actor 不算。
  - `Source\CGRenderManager\Private\CGFolderIsolationSetting.cpp`：`CollectHidden` 由 `IsLightFolderPath` 改用
    `IsLightLayerFolderPath`，Color / 普通灯光层 / Emissive 三种 Job 都不再隐藏 `_Light` 根下物件
    （天空大气、色彩校正区域等常驻场景物件）。
  - `Source\CGRenderManager\Public\CGRenderIsolationSettings.h`：`UCGFolderIsolationSetting` 注释同步。
  - `README.md`：隔离机制表格补充「根下物件不参与隔离」。
  - `Tools\PackagePrecompiled.ps1`：`robocopy /XD` 增加 `Backup`，历史快照不进入发布包。
  - `Tools\PackagePrecompiled.ps1` 文件恢复 UTF-8 BOM（否则 Windows PowerShell 5.1 按 ANSI 解析中文会报错）。

## 2026-12-05 记录 #1 — A 方案之前的版本（已快照）

- 目录快照：`Backup\2026-12-05_pre-A\`（`Source\` + `README.md` + `CGRenderManager.uplugin`）
- DLL：1,432,064 字节，2026-12-04 10:47:43（源码与 DLL 同步，`sources newer than DLL: 0`）
- 发布包副本：`Backup\2026-12-05_pre-A\CGRenderManager_Precompiled_5.6.1_5744C419.zip`
  - 623,522 字节，SHA256 `5744C4194DB99DF83FD9A52649FAF592C9E1AF052B63646ABD328562F49A1475`
- 该版本包含（截至快照时）：
  - 五页导航：镜头管理 / 渲染参数 / 灯光改名 / 灯光拆解 / 提交渲染；F12 提交队列（仅镜头管理、灯光拆解页响应）。
  - 灯光改名页：扫描 / 一键改名；`_Light` 根下无子文件夹的 Actor 跳过；「前缀按段判定、逐层剥掉旧前缀再换新前缀」。
  - 灯光拆解页：扫描子关卡 / 灯光层 / Seq 绑定角色（按演员类型判定），Color 子文件夹勾选，AOV 独立数据。
  - 文件名组合 / 输出目录组合（大文件夹 + 小文件夹 + 自定义，可调分隔符，空段跳过）。
  - 子关卡 / 文件夹 / 角色三种隔离设置 + 自发光设置，每帧兜底、Teardown 恢复。
  - 此版本的已知问题：Color 与单层渲染时，`_Light` 根下的天空大气 / 色彩校正等物件被误隐藏 → 记录 #2 修复。
