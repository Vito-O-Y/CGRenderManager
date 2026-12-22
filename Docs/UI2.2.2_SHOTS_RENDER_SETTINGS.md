# CGRenderManager UI 2.2.2 — 镜头管理 + 渲染参数联合升级

目标版本：Unreal Engine 5.5+（当前代码按 UE 5.6.1 API 设计）
基线：UI 2.2.0 Dark Studio

## 合并范围

本版本将原计划 UI 2.2.1（镜头管理）与 UI 2.2.2（渲染参数）合并交付，统一两页的卡片层级、说明信息、控件密度和状态反馈。

## 镜头管理页

- 保留原有镜头列表、镜头编号编辑、帧模式切换、帧输入与关键帧输入。
- 明确「帧范围模式」区域与「镜头参数」区域的视觉层级。
- 进一步区分镜头卡片、参数子卡片与字段标题。
- 保留新增/删除镜头、编号重复校验、灯光队列迁移/清理、帧数校验与保存时机。

## 渲染参数页

- 四种模板卡片增加用途说明及「已指定 / 未指定」实时状态。
- 保留原生 `SObjectPropertyEntryBox` 的浏览、使用所选、清除与软对象路径行为。
- 全局输出设置分为「输出目标」与「命名规则与目录结构」两张主卡片。
- 输出目录、格式、尺寸、文件名字段、分隔符、文件夹层级及预览继续绑定原有 `UCGOutputSettingsObject`。
- 不修改渲染设置数据结构、JSON 存储格式、MRQ Job 生成与执行流程。

## 修改文件

- `Source/CGRenderManager/Private/SCGShotsPage.cpp`
- `Source/CGRenderManager/Private/SCGSettingsPage.cpp`
- `Source/CGRenderManager/Private/OutputSettings/CGOutputSettingsCustomization.cpp`
- `CGRenderManager.uplugin`

## 验证边界

已执行源码差异检查、插件描述 JSON 解析、关键回调/数据成员保留检查与 ZIP 完整性检查。当前执行环境没有 Unreal Engine 5.5/5.6 Editor Build Tool，因此尚未完成 UBT 实际编译，也未能进行编辑器内视觉与交互回归。请在目标 UE 项目中先备份原插件，再替换插件目录并编译 Editor Target。
