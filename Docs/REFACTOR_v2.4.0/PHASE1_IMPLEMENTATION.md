# v2.4.0 阶段 1：四个 Pipeline Setting 状态快照与恢复

## 实施范围

仅修改以下现有文件：

- `Source/CGRenderManager/CGRenderManager.Build.cs`
- `Source/CGRenderManager/Public/CGRenderIsolationSettings.h`
- `Source/CGRenderManager/Private/CGCharacterVisibilitySetting.cpp`
- `Source/CGRenderManager/Private/CGFolderIsolationSetting.cpp`
- `Source/CGRenderManager/Private/CGEmissiveSetting.cpp`
- `Source/CGRenderManager/Private/CGSublevelVisibilitySetting.cpp`

新增：

- `Source/CGRenderManager/Public/CGRenderStateSnapshot.h`
- `Source/CGRenderManager/Private/Pipeline/State/CGRenderStateRestorer.h`
- `Source/CGRenderManager/Private/Pipeline/State/CGRenderStateRestorer.cpp`

## 共享快照结构

`FCGRenderStateSnapshot` 为每个 MRQ Setting 单独持有，包含：

- Actor 原始隐藏状态
- Primitive Component 原始可见性、Cast Shadow、Cast Hidden Shadow、Holdout
- 原始 `ULevelStreaming` 对象及加载/可见标志
- 本插件创建的替代/兜底 Streaming 对象
- MPC 标量参数实际运行时值
- 对应 World / MPC 弱引用

每个 Setting 独立拥有快照，避免依赖不同 Setting 的 Setup/Teardown 回调顺序。

## 四个 Setting 的修改

### 1. `UCGCharacterVisibilitySetting`

- 首次修改组件前捕获 `GetVisibleFlag()`、`CastShadow`、`bCastHiddenShadow`、`bHoldout`。
- 周期性重新收集时不覆盖原始快照。
- 世界切换、世界不可用和 Teardown 时尝试恢复原值。
- Setup 可重复调用时先清理上一轮状态。

### 2. `UCGFolderIsolationSetting`

- 首次隐藏 Actor 前捕获 `IsHidden()`。
- 周期扫描只重建当前隐藏应用列表，不清空原始快照。
- 动态 Spawnable 仍然通过 ActorSpawned 委托触发重新扫描。
- Teardown 恢复 Actor 原始隐藏状态，不再一律强制显示。
- 世界切换/不可用时解除旧世界委托并恢复旧快照。

### 3. `UCGEmissiveSetting`

- 写入 MPC 前通过 `UKismetMaterialLibrary::GetScalarParameterValue` 捕获当前 World 中的实际运行时值。
- Teardown 恢复捕获值，不再恢复 MPC 资产默认值。
- 世界切换时先恢复旧 World，再对新 World 建立快照。

### 4. `UCGSublevelVisibilitySetting`

- 在修改 Streaming 列表前捕获原始 Streaming 对象和加载/可见标志。
- 原始对象通过快照中的强 UObject 引用保活，避免替换后被 GC。
- 记录本插件创建的替代对象和兜底对象。
- 恢复时先请求卸载插件创建的对象并 Flush，再移除这些对象。
- 将被替换的原始 Streaming 对象重新加入 World，并恢复原始加载/可见标志。
- 世界切换、世界不可用和 Teardown 时执行恢复。

## 设计边界

- 未引入全局协调器。各 MRQ Setting 自行捕获和恢复自身修改的状态，避免依赖 Setting 回调顺序。
- 不改变四个 Setting 的 UMoviePipelineSetting 入口和配置字段语义。
- 不改变 JSON 数据格式。
- 不修改 MRQ 执行器或 UI。

## 当前验证状态

- UE 5.6 首轮实际编译暴露的问题已修复：CastShadow 成员名及 Streaming 快照 const 引用问题。
- 本轮静态差异检查：待重新执行；UE 5.6 需再次编译确认。
- 旧快照成员引用检查：通过（仅保留 Restore 方法名）
- UnrealBuildTool：当前容器不可用，未完成 UE 编译
- UE 运行时测试：尚未完成

## 后续代码审查补充（状态恢复闭环）

代码审查发现 Character 和 Folder Setting 在扫描前会把 PIE World 中未加载的 Streaming Level 强制设为加载状态，但最初快照实现没有恢复这两个 Setting 自己改变的 Streaming 标志。现已为这两个 Setting 分别增加独立的 `StreamingStateSnapshot`：在第一次强制加载前捕获原始 Streaming 对象及 `ShouldBeLoaded` / `ShouldBeVisible` 标志；世界切换、重复 Setup、无可用 PIE World 和 Teardown 路径中恢复。该快照与组件/Actor 快照分开，避免共享 `World` 字段被其中一个 Restore 提前清空。

补充验收项为 S19（Character）和 S20（Folder），两项均需 UE5.6 实测。
