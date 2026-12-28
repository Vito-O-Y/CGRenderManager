# v2.4.2 — MRQ 提交管线职责拆分

## 本次拆分

- `Private/Pipeline/CGJobBuilder.h/.cpp`：接收镜头、小队列、灯光层和渲染设置，按原顺序展开并创建原生 MRQ Job；保留原有空数据警告、输出冲突警告、Job 命名、UserData、Sequence/Map、失败回收与列表归属信息。
- `Private/Pipeline/CGConfigAssembler.h/.cpp`：模板资产加载、Setting 组装、隔离/自发光/透明度/输出设置；渲染设置与 Shot 等上下文均显式传入，不依赖 Slate。
- `Private/Pipeline/CGRenderExecutor.h/.cpp`：原生 MRQ Queue/SubSystem 获取、运行中判断、启动与失败 Job 保留；不依赖 Slate。
- `Private/Pipeline/CGRenderJobTracker.h/.cpp`：Job 开始/完成/执行器结束状态转换、失败项收集及重试前状态重置；纯数据操作，不依赖 Slate。
- `SCGSubmitPage.cpp`：保留页面 UI、列表绘制、状态控件刷新及 Slate 生命周期安全的 callback 绑定；作为协调层调用 Pipeline 服务。

## 行为约束

- 继续使用 UE 原生 Movie Render Queue 和 `UMoviePipelinePIEExecutor`。
- 保留提交前运行中保护（ActiveExecutor 在 finalize 阶段仍视为运行中）。
- 保留提交时清空原队列、Job 生成顺序及名称/输出设置行为。
- 保留失败重试只保留失败 Job、已完成项不重跑的语义。
- 未改 UI 布局、文案、颜色、控件尺寸及 JSON 数据结构。

## 验证状态

- 已完成源码级职责迁移与静态检查准备。
- UE Editor / UnrealBuildTool 不在当前执行环境中；本包不宣称已通过 UE 编译或运行时验收。
- 必须在目标 UE 5.5+ 项目中编译，并执行既有 S01–S20 回归及 MRQ 提交/完成/失败/取消/重试验收。
