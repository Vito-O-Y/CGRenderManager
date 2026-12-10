# CG Render Manager

CG影视渲染分层管理工具 —— 面向 UE 5.5+ 的原生 Movie Render Queue（MRQ）前置管理工具。插件负责镜头、模板、灯光拆解、场景隔离与 Job 生成；最终渲染交给 UE 原生 MRQ。



## 安装

1. 关闭 Unreal Editor。
2. 将 `CGRenderManager` 文件夹放到项目 `Plugins/CGRenderManager/`。
3. 启动 UE，在主工具栏打开 CG Render Manager。

## 引擎版本兼容性

- **已完整验证**：UE **5.6.1**（本仓库发布包使用的版本，`5.6.0-43139311+++UE5+Release-5.6`，Win64）。
- **源码编译通过**：UE **5.5**。插件里对 API 差异做了版本分支（`#if !UE_VERSION_OLDER_THAN(5, 6, 0)`），主要差异是 UE 5.6 起 `UMovieSceneTrack::IsEvalDisabled` / `IsRowEvalDisabled` 增加了 `bInCheckLocal` 参数。
- **未验证**：UE 5.3 / 5.4 / 5.7
