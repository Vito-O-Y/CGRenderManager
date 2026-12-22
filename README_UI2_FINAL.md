# CG Render Manager - Dark Studio UI 2.2.0

UE 5.5+ source package (UE 5.6.1 is the documented baseline). This revision is a low-risk Dark Studio consistency pass on v2.1.30. It centralizes expandable group borders and tiny typography in the plugin-local style set, then removes remaining page-level legacy style references. No rendering workflow, data schema, JSON persistence, or MRQ behavior was intentionally changed.

See `Docs/UI2_PHASE8_CONSISTENCY_PASS.md` for the exact scope and validation boundary.


## UI 2.2.0

本版本在 UI 2.1.31 基础上统一五个功能页的页头结构，并将导航、镜头标识和灯光拆解选中态迁移到统一的语义颜色 Token。详见 `Docs/UI2.2_RELEASE.md`。

## UI 2.2.5

按 2.2.2 设计文档补齐全局输出设置的卡片层级：拆成「输出目标」（输出目录 / 输出格式 / 输出尺寸）与「命名规则与目录结构」（文件名组合 / 文件夹层级）两张主卡片，行内仍为 `CG.SubCard`。数据、控件与保存回调不变。详见 `Docs/UI2.2.5_OUTPUT_CARDS.md`。
