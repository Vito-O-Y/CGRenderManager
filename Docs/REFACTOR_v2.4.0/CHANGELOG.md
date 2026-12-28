# v2.4.0 重构记录

## 阶段 0

- 工作副本插件描述符更新为 2.4.0（内部版本号 246）。

- 建立 v2.3.15 原始只读副本。
- 建立独立 v2.4.0 工作副本。
- 生成原始文件 SHA-256 清单。

## 阶段 1

- 新增共享 Pipeline 状态快照结构。
- 新增 `FCGRenderStateRestorer`。
- 修正角色组件、Actor、MPC、子关卡 Streaming 的状态恢复逻辑。
- 修正 MRQ Core 公共模块依赖。
- 未删除旧文件，未修改 UI、MRQ Job 生成流程及 JSON schema。

## 未完成事项

- UE5.5 / UE5.6 编译尚待真实 Unreal Engine 环境验证。
- 阶段 1 测试矩阵 S01-S18 尚待实际 PIE/MRQ 验证。


## UE 5.6 首轮编译错误修复

- `UPrimitiveComponent` 的 Cast Shadow 状态读取改为 `CastShadow`，恢复改为 `SetCastShadow()`；Hidden Shadow 恢复改为 `SetCastHiddenShadow()`。
- `UCGSublevelVisibilitySetting::ApplyStreamingMethods` 移除 `const`，使其可以安全记录本次运行创建的 Streaming 对象到 Setting 自己的状态快照。
- 本次修改针对 UE 5.6 实际编译报告的 C2039 / C2664；等待用户再次编译验证。

## v2.4.0 阶段1补充修正

- Character Visibility 与 Folder Isolation 在强制加载 Streaming Levels 前独立捕获原始加载/可见标志。
- 两个 Setting 在世界切换、重复 Setup、Teardown 时恢复其主动修改的 Streaming 状态。
- 测试矩阵新增 S19、S20，覆盖两个 Setting 的 Streaming 状态恢复。
