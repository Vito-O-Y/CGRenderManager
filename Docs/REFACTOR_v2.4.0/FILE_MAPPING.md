# 阶段 0/1 文件映射

| 原文件 | v2.4.0 工作副本处理 | 备注 |
|---|---|---|
| `CGRenderManager.uplugin` | 修改 | 工作副本版本名更新为 2.4.0，内部版本号递增至 246 |
| `CGRenderManager.Build.cs` | 修改 | `MovieRenderPipelineCore` 移至 PublicDependencyModuleNames，因为公共头文件暴露 MRQ Core 类型 |
| `Public/CGRenderIsolationSettings.h` | 修改 | 四个 Setting 增加共享快照成员 |
| `Private/CGCharacterVisibilitySetting.cpp` | 修改 | Capture/Restore 组件原始状态 |
| `Private/CGFolderIsolationSetting.cpp` | 修改 | Capture/Restore Actor 原始隐藏状态 |
| `Private/CGEmissiveSetting.cpp` | 修改 | Capture/Restore MPC 运行时值 |
| `Private/CGSublevelVisibilitySetting.cpp` | 修改 | Capture/Restore 原始 Streaming 对象与插件创建对象 |
| `Public/CGRenderStateSnapshot.h` | 新增 | 共享快照数据结构 |
| `Private/Pipeline/State/CGRenderStateRestorer.h` | 新增 | 统一快照操作接口 |
| `Private/Pipeline/State/CGRenderStateRestorer.cpp` | 新增 | Capture/Restore 实现 |

阶段 1 未删除任何 v2.3.15 文件。原始目录保持未修改。
