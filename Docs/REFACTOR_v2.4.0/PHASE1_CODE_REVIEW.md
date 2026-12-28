# v2.4.0 阶段1代码级恢复审查

## 审查范围

- `UCGCharacterVisibilitySetting`
- `UCGFolderIsolationSetting`
- `UCGEmissiveSetting`
- `UCGSublevelVisibilitySetting`
- `FCGRenderStateRestorer` / `FCGRenderStateSnapshot`

## 本轮发现并修正

Character 与 Folder Setting 在扫描前会把 PIE World 中未加载的 Streaming Level 强制设为加载状态，但初版快照只记录了组件/Actor 状态，Teardown 时没有恢复这两个 Setting 主动修改的 Streaming 标志。现已为 Character、Folder 分别增加独立 `StreamingStateSnapshot`，在强制加载之前捕获原始对象、ShouldBeLoaded 和 ShouldBeVisible；在世界切换、重复 Setup、PIE 世界不可用及 Teardown 路径尝试恢复。独立快照避免组件/Actor Restore 清空同一快照的 World 引用。

新增验收项：S19 Character 强制加载后恢复原 Streaming 标志；S20 Folder 强制加载后恢复原 Streaming 标志。

## 静态审查结果

| Setting | 捕获内容 | 恢复路径 | 静态审查 |
|---|---|---|---|
| Character | Primitive Component Visible / CastShadow / CastHiddenShadow / Holdout；扫描时强制加载的 Streaming Level 原始标志 | 世界切换、重复 Setup、Teardown；PIE 世界仍有效时的不可用世界分支 | 通过；UE 运行时待验 |
| Folder | Actor 原始 Hidden；扫描时强制加载的 Streaming Level 原始标志 | 世界切换、重复 Setup、Teardown；PIE 世界仍有效时的不可用世界分支 | 通过；UE 运行时待验 |
| Emissive | 当前 World + MPC 的运行时 Scalar 值，不使用资产默认值代替 | 世界切换、重复 Setup、Teardown | 通过；UE 运行时待验 |
| Sublevel | 原始 Streaming 对象强引用、加载/可见标志；插件创建的替代对象 | 世界切换、重复 Setup、Teardown；World 正在销毁时安全清理快照 | 通过；UE 运行时待验 |

## 其他代码路径审查

- Character 周期重收集调用 CaptureComponent，但快照按 Component 去重，不覆盖首次捕获值。
- Folder 周期重收集调用 CaptureActor，但快照按 Actor 去重，不覆盖首次捕获值。
- Folder ActorSpawned 委托在新 Actor 生成后立即重新收集；新 Actor 在首次隐藏前捕获原始 Hidden 状态。
- Emissive 参数按参数名去重，首次写入前读取运行时 MPC 值；Teardown 写回捕获值。
- Sublevel 原始 Streaming 对象保存在强引用快照中；插件创建的对象单独追踪，恢复时先请求卸载、Flush，再从 World 移除，之后重新加入原始对象并恢复标志。
- 四个 Setting 都在 Setup 前清理已有 Ticker/委托（适用者），并在 Teardown 清理。

## 静态验证

- 49 个 `.h/.cpp` delimiter sanity check：通过。
- 两个新增 StreamingStateSnapshot 的声明/捕获/恢复调用静态检查：通过。
- `CastShadow` 访问和恢复 API 静态检查：通过。
- MPC 运行时读取/恢复调用静态检查：通过。
- 原始 v2.3.15 文件 SHA-256：183/183 通过。
- 插件 ZIP 完整性：通过。

## 未完成的验收

本环境没有 UnrealBuildTool / UE Editor，不能代替用户的 UE5.6 工程执行 C++ 编译、UHT 或 PIE/MRQ。S01-S20 均须在 UE5.6 中实际运行并记录 Teardown 前后状态；连续 Job、Spawnable、Streaming 替换对象和 PIE 结束场景尤其不能由静态检查代替。
