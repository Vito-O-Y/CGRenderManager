# v2.4.2 编译修复 001

## 用户报告

UE 编译器报告 `MoviePipelineExecutorJob.h` 不存在，分别发生在 `CGJobBuilder.cpp` 与 `CGRenderExecutor.cpp`。

## 根因与修复

`UMoviePipelineExecutorJob` 并不由独立的 `MoviePipelineExecutorJob.h` 声明。在 Movie Render Pipeline Core 中，该类由 `MoviePipelineQueue.h` 声明。两个源文件原本已经包含 `MoviePipelineQueue.h`，因此删除错误的独立头文件包含即可；不需要删除 Job 创建、配置、状态跟踪或失败 Job 保留逻辑，也不需要新增模块依赖。

Epic API 文档将 `UMoviePipelineExecutorJob` 的头文件及 Include Path 均标记为 `MoviePipelineQueue.h`：
https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/MovieRenderPipelineCore/UMoviePipelineExecutorJob?application_version=5.8

## 验证边界

已完成源码级检查与 ZIP 完整性检查。当前构建环境没有 UnrealBuildTool，故本修复尚未经过 UE 5.5/5.6 实际编译；需要在用户项目中重新编译确认。
