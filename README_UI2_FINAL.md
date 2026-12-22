# CG Render Manager - Dark Studio UI 2.2.0

UE 5.5+ source package (UE 5.6.1 is the documented baseline). This revision is a low-risk Dark Studio consistency pass on v2.1.30. It centralizes expandable group borders and tiny typography in the plugin-local style set, then removes remaining page-level legacy style references. No rendering workflow, data schema, JSON persistence, or MRQ behavior was intentionally changed.

See `Docs/UI2_PHASE8_CONSISTENCY_PASS.md` for the exact scope and validation boundary.


## UI 2.2.0

本版本在 UI 2.1.31 基础上统一五个功能页的页头结构，并将导航、镜头标识和灯光拆解选中态迁移到统一的语义颜色 Token。详见 `Docs/UI2.2_RELEASE.md`。
