# CG Render Manager - Dark Studio UI 2.2.0

UE 5.5+ source package (UE 5.6.1 is the documented baseline). This revision is a low-risk Dark Studio consistency pass on v2.1.30. It centralizes expandable group borders and tiny typography in the plugin-local style set, then removes remaining page-level legacy style references. No rendering workflow, data schema, JSON persistence, or MRQ behavior was intentionally changed.

See `Docs/UI2_PHASE8_CONSISTENCY_PASS.md` for the exact scope and validation boundary.


## UI 2.2.0

本版本在 UI 2.1.31 基础上统一五个功能页的页头结构，并将导航、镜头标识和灯光拆解选中态迁移到统一的语义颜色 Token。详见 `Docs/UI2.2_RELEASE.md`。

## UI 2.2.5

灯光拆解页细节调整：镜头列表列宽 140px、Shot 按钮高 26px（Body 字号）；小队列名称输入框高 26px、名称预设下拉按钮宽 24px；角色可见性移除列表表头，「清除」按钮改为 Secondary 样式。详见 `Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 的 2.2.5 小节。

## UI 2.2.6

修复 24px 名称预设下拉按钮箭头被裁切的问题（新增 `CG.Button.ComboArrow` 零内边距按钮样式），模板下拉列表项与选中值字号由 Tiny 恢复为 Body。

## UI 2.2.7

镜头拆解页镜头列表的 Shot 按钮升级为 Dark Studio 风格（`CG.Button.Shot` / `CG.Button.Shot.Selected`：深色描边小卡，选中蓝色 + 左侧竖向强调条，悬停 / 按下提亮）。详见 `Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 的 2.2.7 小节。

## UI 2.2.8

灯光拆解页小队列列表的选中行最左侧新增一条 3×12 的蓝色竖向强调条（复用 `CG.ShotIndicator`），与镜头列表 Shot 按钮的选中样式保持一致。

## UI 2.2.9

灯光改名页的「命名规则」卡与「扫描结果」卡由 `CG.SubCard` 提升为一级大卡片 `CG.Card`；渲染参数页标题下新增副标题「从项目的 MoviePipelinePrimaryConfig 资产采集参数」。

## UI 2.2.10

灯光改名页统一为「Card → SubCard → 控件」的 Dark Studio 结构：去掉页面外层 `CG.Panel`，「命名规则」「扫描结果」两张 `CG.Card` 直接竖排；扫描结果树的大文件夹改用 `CG.SubCard` 可折叠卡、小文件夹改用 `CG.SubCard.Inset` 嵌套折叠卡、Actor 行改用 `CG.ActorRow`，各级标题带计数胶囊，折叠展开状态按文件夹记忆（`CGUIState`）。详见 `Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 的 2.2.10 小节。

## UI 2.2.11

灯光改名页：扫描结果树的大文件夹 / 小文件夹 / Actor 行前都增加勾选框（文件夹为全选 / 部分选中 / 未选三态），Actor 行比小文件夹行再往右缩进一级；「一键改名」只修改勾选了的 Actor，结果胶囊追加「已选 N」；「命名规则」内三个勾选框默认不勾选。详见 `Docs/UI2_PHASE6_LIGHTING_DETAIL.md` 的 2.2.11 小节。
