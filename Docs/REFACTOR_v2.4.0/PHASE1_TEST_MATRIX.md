# 阶段 1 功能验收矩阵

以下测试必须在 UE5.5 和 UE5.6 的实际编辑器工程中执行。当前源码包没有随附可运行的 UE 工程或测试地图，因此此表是待执行验收，不应标记为已通过。

| ID | Setting | 场景 | 通过标准 | 状态 |
|---|---|---|---|---|
| S01 | Character | 组件原始 Visible=true | 渲染后仍为 true | 待 UE 验证 |
| S02 | Character | 组件原始 Visible=false | 渲染后仍为 false | 待 UE 验证 |
| S03 | Character | 原始 CastShadow=false | 渲染后仍为 false | 待 UE 验证 |
| S04 | Character | 原始 CastHiddenShadow=true | 渲染后仍为 true | 待 UE 验证 |
| S05 | Character | 原始 Holdout=true | 渲染后仍为 true | 待 UE 验证 |
| S06 | Folder | 原始 Actor Hidden=true 且被隔离 | 渲染后仍隐藏 | 待 UE 验证 |
| S07 | Folder | 原始 Actor Hidden=false 且被隔离 | 渲染后恢复显示 | 待 UE 验证 |
| S08 | Folder | 60 tick 周期重复扫描 | 不覆盖首次捕获的原始状态 | 待 UE 验证 |
| S09 | Folder | 渲染中产生 Sequencer Spawnable | 新 Actor 被正确隔离，结束后恢复其原始状态 | 待 UE 验证 |
| S10 | Emissive | MPC 运行时值与资产默认值不同 | 渲染后恢复运行时值 | 待 UE 验证 |
| S11 | Emissive | 多个参数同时覆盖 | 每个参数分别恢复原值 | 待 UE 验证 |
| S12 | Sublevel | 原始关卡已加载/可见 | 渲染后加载/可见状态一致 | 待 UE 验证 |
| S13 | Sublevel | 原始关卡未加载/不可见 | 渲染后仍未加载/不可见 | 待 UE 验证 |
| S14 | Sublevel | 设置替换 Streaming 对象 | 原始 Streaming 对象重新加入 World | 待 UE 验证 |
| S15 | Sublevel | 设置创建兜底 Streaming 对象 | Teardown 后插件创建对象被卸载并移除 | 待 UE 验证 |
| S16 | All | 连续执行两个 MRQ Job | 第二个 Job 不继承第一个 Job 的状态 | 待 UE 验证 |
| S17 | All | Setup 重复调用 | 旧 Ticker/委托/快照先清理，不重复污染状态 | 待 UE 验证 |
| S18 | All | 世界销毁/PIE 结束 | 不访问无效对象，不触发崩溃 | 待 UE 验证 |

## 编译门禁

1. UE5.5 Editor Target 编译通过。
2. UE5.6 Editor Target 编译通过。
3. UHT 无反射类型错误。
4. 无新增 C++ 编译错误或警告（至少无新增严重警告）。
5. 上表 S01-S18 完成并记录日志/截图后，阶段 1 才能正式验收通过。

## 补充验收项（代码审查发现）

| ID | Setting | 场景 | 通过标准 | 状态 |
|---|---|---|---|---|
| S19 | Character | 角色可见性为扫描而强制加载原本未加载的 Streaming Level | Teardown 后恢复该 Level 原始 ShouldBeLoaded / ShouldBeVisible 标志 | 待 UE 验证 |
| S20 | Folder | 文件夹隔离为扫描而强制加载原本未加载的 Streaming Level | Teardown 后恢复该 Level 原始 ShouldBeLoaded / ShouldBeVisible 标志 | 待 UE 验证 |

## 建议的 UE5.6 实测顺序

1. 先单独运行 Character Setting：准备一个原本未加载的子关卡，关卡内放置一个 Actor，其网格组件命中 `ActorModes`；记录组件 Visible / CastShadow / CastHiddenShadow / Holdout 和子关卡加载标志。执行一个 MRQ Job，确认 Teardown 后所有值回到记录值（S01-S05、S19）。
2. 单独运行 Folder Setting：在 `_Light` 子文件夹中准备两个 Actor，分别设置原始 Hidden=true 和 false；让其中一个参与隔离。执行 MRQ Job，确认两个 Actor 各自恢复原值；等待超过 60 次 ticker 扫描周期后再结束，确保周期扫描没有覆盖快照（S06-S08、S20）。
3. 用 Sequencer Spawnable 在渲染期间生成一个符合隔离规则的 Actor，确认它生成后被隔离，Teardown 后若仍存活则恢复其生成时的 Hidden 状态（S09）。
4. Emissive Setting：先用蓝图在 PIE 运行时把 MPC 标量设置为不同于资产默认值的值；执行覆盖参数的 MRQ Job，确认 Teardown 后恢复运行时值。再同时覆盖多个参数逐一核对（S10-S11）。
5. Sublevel Setting：分别测试原本加载/可见、未加载/不可见的关卡；检查替换对象是否恢复原对象，插件创建的对象是否被卸载并从 World StreamingLevels 移除（S12-S15）。
6. 连续执行两个 Job；第二个 Job 前后记录相同状态，确认不会继承第一个 Job 的覆盖值。再测试重复 Setup 和 PIE 结束（S16-S18）。

每项需保存：测试地图/Job 配置、Teardown 前后状态截图或日志、UE 版本。未在实际 UE 中执行的项目保持“待 UE 验证”。
