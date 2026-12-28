# API 与行为变更记录

## 公共模块依赖

`MovieRenderPipelineCore` 从 `PrivateDependencyModuleNames` 移至 `PublicDependencyModuleNames`。原因是 `Public/CGRenderIsolationSettings.h` 直接包含 `MoviePipelineSetting.h`，公开类继承 `UMoviePipelineSetting`。这是模块依赖范围修正，不改变运行时功能。

## 新增公共反射类型

新增 `FCGRenderStateSnapshot` 及其子快照 USTRUCT，用于在各 Setting UObject 内以 `UPROPERTY(Transient)` 保存运行时状态。

## 既有 Setting API

四个 `UCG*Setting` 类名、MRQ 生命周期虚函数、配置字段名称和业务参数保持不变。未更改 JSON schema。

## 行为修正

- Actor 隐藏状态不再一律恢复为可见。
- 角色组件不再一律恢复为 Visible=true / CastShadow=true / Holdout=false。
- MPC 不再恢复为资产默认值，而恢复运行时捕获值。
- 子关卡 Streaming 设置恢复原始对象及原始加载/可见标志，并移除本插件创建的替代/兜底 Streaming 对象。
