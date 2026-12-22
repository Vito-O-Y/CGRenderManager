# UI 2.2.2 Hotfix 01 — Slate compile fix

针对 UE 5.6 编译截图中的 `SCGSettingsPage.cpp` 错误进行修复。

## 根因

`MakeDarkStudioTemplateCard()` 在 `STextBlock` 构造参数链中调用了 `.IsVolatile(true)`。当前目标 UE Slate 的 `STextBlock::FArguments` 不提供该参数，因此首先触发 C2039；后续 `[]`、C2679、C7732 属于 Slate `SNew` 宏展开后的级联语法错误。

## 修复

移除状态徽标 `STextBlock` 上两处不受支持的 `.IsVolatile(true)`。状态仍由原有 `Text_Lambda` 与 `ColorAndOpacity_Lambda` 实时读取，不改变资产指派逻辑或 UI 状态行为。

## 验证边界

已检查该文件不再包含 `.IsVolatile`，并执行源码结构与 ZIP 完整性检查。当前环境未安装对应 Unreal Engine 5.6 Build Tool，故不能声称 UBT 实机编译通过；请在项目中重新编译 Editor Target。
