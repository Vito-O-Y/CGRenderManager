# 诊断脚本归档

诊断脚本归档在 `Tools\Diagnostics\`（不参与插件编译）；本文说明它的来历与重新启用方法。

`Tools\Diagnostics\CGScanDiagnostics.cpp.disabled` 是开发期用来排查「扫描关卡/定序器 → 角色」链路的临时诊断代码。

它原先位于 `Source/CGRenderManager/Private/CGScanDiagnostics.cpp`，会作为 `CG.ScanDiag` 控制台命令
编译进插件，并且内含硬编码的项目路径（`/Game/Shots/Sc06/...`），属于发布前应移除的内容，
现已移出 `Source`（不再参与编译，也不会出现在插件二进制里）。

需要再次排查时：

1. 把 `Tools/Diagnostics/CGScanDiagnostics.cpp.disabled` 复制回 `Source/CGRenderManager/Private/CGScanDiagnostics.cpp`（并去掉 `.disabled` 后缀）；
2. 按当前工程修改文件末尾 `FAutoConsoleCommand` 里默认的 Map / Sequence 路径；
3. 重新编译，在编辑器控制台执行 `CG.ScanDiag <MapPath> <SequencePath>`；
4. 排查完成后再次移出 `Source`，避免跟着插件一起发出去。
