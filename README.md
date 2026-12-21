# CG Render Manager

CG影视渲染分层管理工具 —— 面向 UE 5.5+ 的原生 Movie Render Queue（MRQ）前置管理工具。插件负责镜头、模板、灯光拆解、场景隔离与 Job 生成；最终渲染交给 UE 原生 MRQ。

## 版本

- 插件版本：`2.0.3`（唯一来源是 `.uplugin` 的 `VersionName`，面板左下角自动读取；打包脚本默认每次打包把补丁号 +1，本次由 2.0.2 自动升到 2.0.3）
- 模块类型：Editor
- 目标引擎：UE 5.5+（当前随 5.6.1 编译验证）

## 界面

- 左侧导航底色 `#151515`，宽度 236。
- 导航按钮宽度 200，字号 12，文字居中；标题字号 18。
- 页面：镜头管理 / 渲染参数 / 灯光改名 / 灯光拆解 / 提交渲染。
- **公共皮肤（`CGRenderManagerStyle.h`）**：一套全插件共用的界面样式，别的页面直接引用即可，不用再各写一份。
  - 字面色：页面标题 `PageTitle`、卡片标题 `CardTitle`、摘要 `CardSummary`、正文 `CardText`、字段标签 `FieldLabel`、计数胶囊 `CounterPill*`、标签胶囊 `TagPill*`、模板徽标 `TemplateBadge*`、输入框 `Input*`（底 / 描边 / 悬停 / 聚焦 / 字色 / 只读）、按钮 `ButtonPrimary*` / `ButtonSecondary*` / `ButtonDanger*`；`MakeCJKFont(字号, 字重)` 统一中文字体。
  - 卡片 / 胶囊工厂：`MakeCard(内容, 内边距)`（圆角卡片）、`MakeSubCard(内容, 内边距)`（卡片内的子卡）、`MakePill(文字, 底图, 字色, 字号)`、`MakeCounterPill(文字)`（蓝色计数胶囊）、`MakeTagPill(文字)`（灰色胶囊）、`MakeTemplatePill(文字)`（青色模板徽标）；内边距、圆角、描边都来自 `CardBrush` / `SubCardBrush` 等静态 Brush（`FSlateRoundedBoxBrush`）。
  - 按钮样式：`PrimaryButtonStyle()`（蓝底主按钮）、`SecondaryButtonStyle()`（深灰描边次按钮）、`DangerButtonStyle()`（暗红删除按钮）、`ComboBoxFieldButtonStyle()`（输入框配色的下拉按钮）；每个都带 normal / hovered / pressed / disabled 四态底图与文字色（`FButtonStyle`）。
  - 输入框 / 下拉：`InputStyle()`（`FEditableTextBoxStyle`，深色圆角底 + 聚焦蓝描边，字号 9）；`ComboBoxSkinStyle()`（`FComboBoxStyle`，沿用引擎 ComboBox 结构，按钮部分换为输入框配色，内边距 8,3）。
  - 套用进度：**五页均已套用**——镜头管理（「一、镜头管理」）、渲染参数（「二、渲染参数」）、灯光改名（「界面 → 灯光改名」）、提交渲染（「四、提交渲染」）均已改用上面这套公共皮肤；灯光拆解页（#55）先用的是 `Lighting*` 专用样式（已保留）加同一套色板。页面标题与描述文字统一用 `PageTitle` / `CardSummary`；`IDetailsView`（渲染参数 / 灯光改名 / 灯光拆解里的其他设置）内部仍是引擎原生样式，只换了外层卡片和标题行。
  - 链接色 `LinkText`（淡蓝 `#6FB1E8`）：提交渲染页的输出目录链接用它。
- **灯光改名**：当前只提供界面 —— 「扫描场景灯光」「一键改名」两个按钮 + 原生细节面板（`IDetailsView` + `IDetailCustomization`）的「命名组合」类别。
  - 勾选「大文件夹 / 小文件夹 / 自定义」会**按勾选先后顺序**拼接，末尾固定是**原物件名称（ActorLabel）**；
  - 示例行随勾选、顺序与自定义内容实时变化，例如默认 `示例：大文件夹_小文件夹_原物件名称`；
  - **扫描场景灯光**：扫描当前 Map 中 Outliner 文件夹路径里 `*_Light` 下**子文件夹**的全部 Actor，
    记录原始 ActorLabel 与所属大/小文件夹，并按 `大文件夹 ▾ → 小文件夹 ▾ → ActorLabel` 的树形结构显示在面板下方；
    直接位于 `_Light` 根下（没有子文件夹）的 Actor **会跳过**，并在 Output Log 输出统计。
    层文件夹本身也以 `_Light` 结尾（如 `character_light/env_Light`）时，这一层仍视为灯光层。
  - **一键改名**：命名组合 = `大文件夹_小文件夹_[自定义_]原物件名称`（段顺序＝勾选顺序）。
    「前缀」按段拆开判定：名字只要以 `大文件夹_` 或 `小文件夹_`（启用自定义时还有 `自定义_`）开头，就算带前缀，
    此时**逐层剥掉旧前缀、换成新前缀**；没带前缀则直接在前面加。
    结果与 Actor 当前名字整名比较：一致则跳过，不一致才写回（`SetActorLabel`，Outliner 立即可见，可 Ctrl+Z 撤销）。
- 界面（公共皮肤）：「扫描场景灯光」为深灰次按钮，「一键改名」为蓝色主按钮；上方「命名组合」是圆角卡片（标题行 + 摘要），下方「扫描结果」是圆角卡片（标题行「扫描结果」+ 摘要「大文件夹 → 小文件夹 → Actor 名称」），卡片里「N 个文件夹」是蓝色计数胶囊、「N 个 Actor」是灰色胶囊；大 / 小文件夹分组是卡片内的可展开子卡。卡片里的细节面板本身仍是引擎原生样式。

## 一、镜头管理

- 新增镜头：自动分配 `Shot001`、`Shot002`……编号。
- 编辑镜头编号（非空、不重复）与起止帧。起止两个字段可以任意顺序填写（例如先把起始帧从 0 改成 141、再改结束帧），
  生成 Job 时统一按 Min/Max 归一为合法区间，不会因为「另一字段还是旧值」而丢弃本次输入。
- **改镜头编号**时，灯光拆解里以旧编号保存的小队列会同步迁移到新编号（`LightingData.json` 一起写盘），
  不会变成孤立数据，也不会在改回旧编号时「复活」。
- 帧段模式三选一（按钮切换）：
  - **默认模式**：不写自定义帧段，直接渲染 Sequencer 自身的播放区间；
  - **起始帧/结束帧**：按自定义区间渲染（MRQ 的区间左闭右开，结束帧内部按 +1 处理）；
  - **关键帧**：只渲染单帧（起帧 = 关键帧，止帧 = 关键帧 + 1）；关键帧非法时回退为默认模式并输出警告日志。
- 数据保存在 `<Project>/Config/CGRenderManager/ShotData.json`；每次保存先写临时文件再整文件替换，上一版自动备份到 `Config/CGRenderManager/backup/ShotData.json.bak`。
- 删除镜头时会一并删除该镜头在灯光拆解里的全部小队列（`LightingData.json` 同步清理），
  之后新建同名镜头不会带回旧数据。
- 界面（公共皮肤第一页）：左侧镜头列表改成圆角卡片，标题行「镜头列表」+「共 N 条」计数胶囊；每个镜头是卡片内的深色圆角子卡（镜头名加粗、右上角三颗帧段模式按钮按选中态用蓝色主按钮 / 未选用深灰次按钮）：
  - 顶部按钮：新增镜头 = 蓝色主按钮，重新加载 = 深灰次按钮；每个镜头的删除 = 暗红危险按钮。
  - 输入框：镜头编号 / 起始帧 / 结束帧 / 关键帧都换成深色圆角输入框（聚焦蓝描边），标签为灰色小字；数值校验、保存与备份逻辑不变。

## 二、渲染参数

- 上：配置模板（`IDetailsView` + `IDetailCustomization`），四个 `MoviePipelinePrimaryConfig` 资产选择器（Lumen / 路径追踪 / AOV / ID）。ID 模板用于后期按对象 ID 提取，与其它模板互不影响。
- 下：输出细节面板，含输出路径、EXR/PNG、输出尺寸、文件名组合、文件夹层级组合。
  - 注：AOV ID 类型已移到「灯光拆解 → 其他设置 （Aov）」，与具体 AOV 小队列放在一起。
  - **输出尺寸**：勾选「半尺寸」后，创建 Job 时把主设置（`MoviePipelinePrimaryConfig`）里的输出分辨率 X/Y 各除以 2
    （例如 1920×1080 → 960×540）；默认不勾选，沿用主设置里的分辨率。
  - **文件名组合**：分隔符 +（镜头号 / 小队列名称 / 大文件夹 / 小文件夹 / 自定义1 / 自定义2）按勾选顺序拼接，
    所有段统一用同一个分隔符；**勾选但内容为空的段会被跳过**，不会出现连续分隔符。
  - **文件夹层级组合**：镜头号 / 小队列名称 / 小文件夹（这一层没有「大文件夹」选项）。
- 数据保存在 `<Project>/Config/CGRenderManager/RenderSettings.json`；保存同样走临时文件 + 整文件替换，上一版备份到 `Config/CGRenderManager/backup/RenderSettings.json.bak`。
- 界面（公共皮肤）：页面可滚动；上下两块都是圆角卡片——「配置模板」卡片（标题行：「配置模板」+ 灰色胶囊「4 个资产」+ 一行摘要）内嵌原来的配置模板细节面板；「输出设置」卡片（标题行：「输出设置」+ 灰色胶囊「全局」+ 一行摘要）内嵌原来的输出细节面板。顶部「重新加载」为深灰次按钮。卡片内的细节面板本身仍是引擎原生样式。

## 三、灯光拆解（本版完成）

三栏结构（参考图片），右侧「灯光拆解」面板右上角为 **扫描关卡/定序器** 按钮：

- 左：**镜头** 列表（120px），每个镜头号前有 `☑` 镜头级开关（优先级高于小队列，关闭即跳过该镜头全部渲染）。
- 中：**小队列** 列表（470px），每行 `拖动柄 ≡ / 序号 / 启用 ☑ / 名称 + 预设▾ / 模板（Lumen·路径追踪·AOV·ID）/ 复制 / 删除`；顶部「+ 添加小队列」；名称默认空白（提示「小队列名称」），名称后的 **▾ 小三角** 内含 **Scene / Characters / Prop / Aov_All / FX**，选中即填入该行名称。**拖动 ≡** 可上下调整小队列顺序：拖到目标行的上半区插到它前面、下半区插到它后面（拖动时目标行高亮），新顺序立即写入 `LightingData.json`，提交时也按这个顺序生成 Job。**复制**会把该小队列的全部设置（名称、启用、模板、关卡、定序器、子关卡、灯光层、角色、AOV 数据）原样复制一份并插在它后面（名称保持原样，同名时输出目录 / Job 名会重复，需自行改名区分）。
- 右：**灯光拆解**（自适应宽度）。
  - **模板区分**：Lumen / 路径追踪共享同一套「角色 / 文件夹 / 关卡」数据；**AOV** 与 **ID** 各自使用独立数据，与 Lumen/路径追踪**完全独立、不做回退**。AOV / ID 都不扫描 `_Light` 子文件夹，只用固定灯光层开关，**每勾选一个层就生成一个独立 Job**（层与层之间只是名字不同，靠输出目录 / 文件名区分）。
    - **文件夹开关（AOV）**：固定 **AOV / AOV1 / AOV2 / AOV3** 四个开关，默认只开 **AOV**，AOV1/2/3 默认关闭。
    - **文件夹开关（ID）**：固定 **ID1 / ID2 / ID3 / ID4** 四个开关，默认只开 **ID1**，ID2/3/4 默认关闭。
    - AOV 队列生成 Job 时，输出目录按队列名判定：**`Aov_All`（兼容 `All_AOV`、大小写、`1/2/3/01/02/03` 等后缀）不加灯光层**，**`Characters` / `Scene` 加灯光层**；文件名始终追加灯光层；AOV / ID 都不做灯光隔离。
    - AOV / ID 队列若还没在自己模板下扫描过关卡/定序器，提交时不会套用别的模板的开关（等于不应用子关卡/角色隔离），并在 Output Log 输出一条警告。
- 右：**灯光拆解**：
  - **场景 / 其他设置 / 其他设置 （Aov） / 其他设置 （ID）** 使用原生 **Details Panel**（`IDetailsView` + `IDetailCustomization`），类别按当前小队列的模板切换：
    - 场景（两种模式都有）：关卡（地图，`UWorld` 选择器）、定序器（`ULevelSequence` 选择器）。
    - 其他设置（Lumen / 路径追踪）：材质参数集（`UMaterialParameterCollection` 选择器）、屏蔽灯光层自发光、**累加器包含透明度**（勾选后创建 Job 时覆盖为 True；默认不勾选=不覆盖，沿用主设置（模板）里的值）。
    - **其他设置 （Aov）**（AOV 模板）：**AOV ID 类型**（`Full / Material / Actor / ActorWithHierarchy / Folder / Layer`）、**累加器包含透明度**（同上）。
      AOV 模式下材质参数集与「屏蔽灯光层自发光」整体隐藏 —— AOV 渲染不判定自发光，提交时也不会写材质参数集。
    - **其他设置 （ID）**（ID 模板）：**ID 类型**（`Full / Material / Actor / ActorWithHierarchy / Folder / Layer`）、**累加器包含透明度**（同上）。
      ID 模式下材质参数集与「屏蔽灯光层自发光」整体隐藏 —— ID 渲染不判定自发光，提交时也不会写材质参数集。ID 的 ID 类型与 AOV 的 ID 类型各自独立保存。
  - **右栏排布（方案 A：只重排 + 收拢）**：从上到下一条直线——**上下文条**（当前小队列：镜头号 · 小队列名 · 模板）→ **场景与自发光**（默认折叠，标题行摘要显示 关卡 / 定序器 / 自发光通道数）→ **关卡开关** → **灯光层开关**（名字归类规则并入其底部）→ **角色可见性**（默认折叠）。每块都是 `SExpandableArea` 一整行，不再左右并排；每个标题行都带实时计数（「已开 N / M」「显示 N / 共 M」「N 条」），折叠时也能看到。AOV / ID 模板的标题也不再带后缀（「关卡开关」「灯光层开关」「角色可见性」），用顶部上下文条看当前模板。展开状态仍记在 `UIState.json`（新增 `Lighting.Scene` 键）；「场景与自发光」「角色可见性」没有记录时默认折叠，其他块默认展开，已保存的状态不被覆盖。存档格式、提交渲染逻辑均未改。
  - **方案 A 样式层**（`CGRenderManagerStyle.h` 调色板 + 静态圆角笔刷）：右栏标题 15pt 白色加粗；上下文条是深色圆角条（标签灰、当前小队列白色加粗、模板是青色圆角小胶囊）；场景摘要是灰色小字；每块是深色圆角卡片（底 #23262A、1px 描边 #3A4047），名字归类规则是嵌在灯光层卡片里的深色小卡片；计数是蓝色圆角胶囊（「N 条」是灰色胶囊），标题旁的「?」是 17×17 圆形描边；关卡开关、灯光层开关（以及 Color 下展开的子文件夹）的勾选项是 **4 列等宽圆角 chip**：未选为深色描边底，已选为蓝底白字并显示 √。Slate 没有 CSS 阴影/渐变，用 1px 描边近似；「添加规则」按 #53 的要求仍在标题行紧跟「N 条」计数（示意图中在行尾）。
  - **角色可见性**：`SExpandableArea`（默认折叠）；只显示定序器（Sequence）内扫描到的 Actor（排除摄像机），列表按 Actor 名称 **A-Z** 排列；展开后顶部是**搜索框**（按角色名子串过滤，大小写不敏感；留空显示全部），搜索框下面是批量按钮（全部可见 / 全部仅阴影 / 全部隐藏 / 全部坚持）+ 每个 Actor 一行四态按钮（可见 / 仅阴影 / 完全隐藏 / 坚持）。「显示 N / 共 M」写在标题行（N 随搜索实时变化，M 为角色总数）。批量按钮只作用于**当前筛选结果**；当筛选结果里的 Actor 全部处于同一状态时，对应批量按钮高亮（颜色与单角色四态按钮一致），全部为「可见」即高亮「全部可见」。
  - **关卡开关** / **灯光层开关**：`SExpandableArea`；开关行 `☐` 在左、标签在右；标题行带「已开 N / M」计数（只统计会显示出来的开关）。
    - **说明文字收进标题旁的「?」悬停提示**（Lumen / 路径追踪）：1、只检测 `_Light` 结尾的大文件夹（大文件夹下必须拥有子文件夹）。2、子文件夹不限命名；子文件夹下没有 Actor 时不显示，也不参与渲染（`FCGLightFolderState::ActorCount`，旧数据缺失时按有 Actor 处理，重扫一次即可生效）。3、Color层（启用后默认渲染 `_Light` 下全部子文件夹）4、EmissiveAll层（启用后保留全部自发光通道，渲染时去掉 `_Light` 下全部子文件夹）。AOV / ID 模板在同一位置显示各自的一行说明（不扫描 `_Light` 子文件夹；每勾选一个层渲染一个独立 Job），面板里不再常驻这些文字。
    - **固定层（默认存在）**：**Color**（启用后默认渲染 `_Light` 下全部子文件夹；可展开「选择灯光子文件夹」勾选参与渲染的子集）、**EmissiveAll**（保留全部自发光通道，渲染时去掉 `_Light` 下全部子文件夹）、**自发光通道层**（每个通道一层，层名 = 材质参数集里的标量参数名，只保留该通道并去掉全部灯光层）—— 只属于 Lumen / 路径追踪。
    - **自发光通道**：扫描（以及每次重建面板）时读取「材质参数集」里所有名字以 `Emissive` 开头（大小写不敏感）的标量参数，每个参数生成一个「自发光通道」固定层（勾选状态按参数名保留，新通道默认不勾选）。换材质参数集或参数变动后自动增删对应的层。旧数据的 `Emissive00` 改名为 `EmissiveAll` 并保留勾选，`Emissive01` 删除。
    - **AOV 固定层**：**AOV / AOV1 / AOV2 / AOV3**（默认只开 AOV）；**ID 固定层**：**ID1 / ID2 / ID3 / ID4**（默认只开 ID1）。
    - 固定层与扫描子文件夹的开关**默认不勾选**；Color 下的子文件夹默认勾选。
    - **名字归类规则**（只属于 Lumen / 路径追踪，已并入「灯光层开关」卡片底部，仍是可折叠的 `SExpandableArea`，默认展开；标题行是「名字归类规则」+ 计数「N 条」+「添加规则」按钮，说明文字在标题悬停提示里）：按「名字包含 → 目标灯光层」的规则，把名字中包含规则文字的**灯**（`ALight`：点光 / 聚光 / 矩形光 / 平行光，以及 `ASkyLight` 天光）也算进目标灯光层 —— 即使它挂在角色插槽上、已经不在 `_Light/<层>/` 文件夹里（那种灯文件夹扫描扫不到）。规则文字同时比对 `ActorLabel` 与对象名，不区分大小写、**名字任意位置包含即命中**；同一盏灯可被多条规则归入多个层，也仍属于它原来所在的文件夹层。规则行是 `名字包含输入框 → 目标层下拉 → 删除`；「添加规则」按钮在标题行里、紧跟在「N 条」计数后面（大小与角色行的四态按钮一致），默认指向第一个普通灯光层；目标层只能选现有普通灯光层（固定层 Color / EmissiveAll / 自发光通道不能当目标）。改动（提交规则文字 / 选层 / 删除）后立即保存并重扫关卡，层列表马上反映规则。
      - 扫描：被规则命中的灯计入目标层的 `ActorCount`；目标层没有任何文件夹成员时按规则把这一层建出来（大文件夹取该灯原来所在的 `_Light` 大文件夹）。
      - **自动归类（扫描时）**：点击「扫描关卡/定序器」后，文件夹开关（灯光层）里扫到的每个普通灯光层会自动在名字归类里补一条「层名 → 归入同名层」规则（如 `Env → Env`、`Key00 → Key00`、`Fill00 → Fill00`）；已有同名同去向的规则则跳过，固定层（Color / EmissiveAll / 自发光通道）不补。自动补的规则与手动规则一样可改可删；改 / 删规则触发的重扫不会再自动补，只有再点「扫描关卡/定序器」才会补回。
      - 提交渲染：普通灯光层按「文件夹匹配 **或** 名字归类规则归入目标层」显示（`UCGFolderIsolationSetting::LightNameRules`）；Color 层以勾选的子文件夹为目标层，规则归入这些目标层的灯也跟着显示；EmissiveAll 与自发光通道层照旧隐藏全部灯光层物件（包括命中名字规则的灯）；AOV / ID 队列不做灯光隔离，也不使用名字规则。
      - 数据：写在 `LightingData.json` 每个小队列的 `LightNameRules: [{NamePrefix, LayerName}]`（旧数据缺省为空，不需要迁移）。

- 顶部：**重新加载**（保存是自动的，改动即落盘）；**扫描关卡/定序器** 位于灯光拆解面板右上角。
- **实时同步**：镜头管理页新增 / 删除 / 改名镜头后，灯光拆解页的镜头与小队列列表立即刷新，无需重新加载。
- **扫描关卡/定序器**：按「场景」中**已指定**的资产分别扫描：
  - **关卡（地图）**：`Level.LoadSynchronous()` 加载地图 → 子关卡（关卡开关）、地图内 `_Light` 子文件夹（文件夹开关（灯光层））。
  - **定序器**：`Sequence.LoadSynchronous()` 加载序列 → **递归遍历主序列与所有子序列**的全部绑定。
    - 角色判定按**演员类型**：`SkeletalMeshActor` / `GeometryCacheActor` / `GroomActor` / `StaticMeshActor`；Blueprint 派生的角色由骨骼网格 / Groom / GeometryCache 组件兜底识别。静态网格演员也纳入（AOV 常用的 Plane / 替代物件就是 StaticMeshActor），因此序列里被绑定的普通静态网格物件同样会出现在列表里。
    - **摄像机**（`CameraActor` / `CineCameraActor` / 相机组件）直接跳过，不进入「角色可见性」列表。
    - **「停用并禁用评估」的角色**跳过：绑定下所有轨道在 Sequencer 里被停用并禁用评估（含行级停用）时，
      该角色不进入「角色可见性 / 角色可见性（AOV）」列表；扫描摘要会显示跳过数量。
    - 名字取**真实身份**：**生成类绑定**（旧式 Spawnable，或挂了 `UMovieSceneSpawnableBindingBase` 自定义绑定、如 UE5.6「转为可生成」的 `MovieSceneSpawnableActorBinding`）直接取 **Possessable 名**——运行时演员的 Label / 对象名都由 Possessable 名生成；旧式 Spawnable 没有 Possessable 时回退到 `spawnable 名 → 绑点名`。
      普通 possessable（绑定关卡里已放置的演员）优先级：演员 Label → 模板演员 Label → possessable 名 → spawnable 名 → 绑点名。
      不能用绑点名优先 —— 多个绑定可以共用同一个绑点名（例如 `Shadow` 与 `gspv_lingfeiyu1` 的 BindingName 都是 `gspv_lingfeiyu1`），按绑点名去重会少一个角色。
      > 注意：名字规则变更后，旧存档（`LightingData.json` 里按旧名字存的角色行）对不上会被丢弃并重置为「可见」，改版后需要在各 queue 里重新扫描并设置。
    - 角色都来自序列内部（含转为「可生成」的 spawnable），**不做世界全量扫描、不预加载子关卡**。
    - 每次扫描在 Output Log 输出一行摘要：绑定数 / 角色数 / 跳过摄像机数 / 取不到名字的角色项。
  - 两者都未指定时**不扫描**；仅指定其中一个时只更新对应部分。
- 数据保存在 `<Project>/Config/CGRenderManager/LightingData.json`（`FJsonObjectConverter` 序列化 USTRUCT）；保存同样走临时文件 + 整文件替换，上一版备份到 `Config/CGRenderManager/backup/LightingData.json.bak`。
- 「场景与自发光」「角色可见性 /（AOV）/（ID）」「灯光层开关 /（AOV）/（ID）」「关卡开关 /（AOV）/（ID）」「名字归类规则」「选择灯光子文件夹」这些面板的展开/收起状态单独记录在 `<Project>/Config/CGRenderManager/UIState.json`（`lightingExpanded`），点开或收起时立即写入，切页 / 重开面板 / 重启编辑器后保持。没有记录的块按各自默认值（场景与自发光、角色可见性默认折叠，其余默认展开）。

## 四、提交渲染（渲染队列，本版完成）

- 页面「渲染队列」：
  - 标题「渲染队列」（页面不显示说明文字）。
  - 顶部一行文字提示「快捷键 F12：提交队列」（灯光拆解页标题下也有同样提示）。F12 是全局快捷键，
    在「渲染队列」与「灯光拆解」两页处于激活状态时都生效；键盘焦点在文本输入框内时不响应；
    **渲染进行中不响应**（会打一条警告），避免清空队列打断当前渲染。
  - 按钮：**提交队列** / **重试失败** / **打开影片渲染队列**。模板未配置的小队列会被跳过，
    不会在 MRQ 队列里留下空配置的 Job。**提交队列**在渲染进行中置灰不可用。
  - 列表：按镜头分组——表头为镜头号 / 模板数量 / 输出目录；表头下逐行显示该镜头的 Job（灯光层）及状态：**排队中 / 渲染中 / 渲染完成 / 渲染失败**，每 0.5 秒自动刷新。
  - 界面（公共皮肤）：页面可滚动；每个镜头是一张圆角卡片——标题行「镜头号」+ 灰色胶囊「N 个模板」+ 蓝色胶囊「N 个 Job」+ 右侧淡蓝色输出目录链接（点击自动建目录并在资源管理器中打开），下面每个 Job 是卡片内的深色圆角子卡（左侧灯光层名，右侧状态文字，每 0.5 秒刷新）；顶部「提交队列」是蓝色主按钮，「重试失败」「打开影片渲染队列」是深灰次按钮；还没有镜头时显示一张空态提示卡片。
- **提交队列**：清空 MRQ 队列后生成 Job，并直接**本机开始渲染**（`UMoviePipelinePIEExecutor`）。
  - 小队列只作为大组；按小队列内**勾选的灯光层**逐个生成 Job：`JobName` = `镜头号_小队列名_灯光层名`，`UserData` 记录灯光层。
  - `Map` / `Sequence` 来自小队列；渲染模板从「配置模板」复制。
  - AOV 模板：把该小队列「其他设置 （Aov）→ AOV ID 类型」写入对象 ID Pass（`MoviePipelineObjectIdRenderPass.IdType`），按小队列分别生效。
  - ID 模板：把该小队列「其他设置 （ID）→ ID 类型」写入对象 ID Pass（`MoviePipelineObjectIdRenderPass.IdType`），与 AOV 独立，按小队列分别生效。
  - AOV / ID 模板：`文件夹开关（AOV）` / `文件夹开关（ID）` 里每勾选一个层就生成一个独立 Job（AOV 层与 ID 层之间只是名字不同，Job 名 / 输出目录靠层名区分）。
  - AOV / ID 队列跳过自发光：不写材质参数集，也不做文件夹隔离。其余模板按自发光通道矩阵写入每个 `Emissive*` 标量：普通灯光层 / Color 层勾了「屏蔽灯光层自发光」→ 全部通道写 0，没勾 → 不写任何自发光参数；`EmissiveAll` → 全部写 1；自发光通道层 → 自己写 1、其余通道写 0。旧数据（队列里还没有通道表）回退到单个 `Emissive` 标量（普通灯光层 0、自发光层 1）。写入时参数在材质参数集里找不到会跳过并给出警告；无论写了什么都没变就不重复写，渲染结束把写过的通道恢复为材质参数集里的默认值。
  - 累加器包含透明度：小队列在「其他设置 / 其他设置 （Aov）/ 其他设置 （ID）」勾选后，创建 Job 时把该模板配置里所有延迟渲染 / 路径追踪 Pass（`UMoviePipelineDeferredPassBase`）的 `bAccumulatorIncludesAlpha` 覆盖为 `true`；**默认不勾选=不覆盖，沿用主设置（模板）里的值**。
  - 场景隔离：每个 Job 写入 `UCGSublevelVisibilitySetting`（子关卡可见性）、`UCGFolderIsolationSetting`（文件夹隔离渲染）、`UCGCharacterVisibilitySetting`（角色可见性）；由设置自身在 `SetupForPipelineImpl` 里应用，并注册**每帧 ticker** 持续兜底，`TeardownForPipelineImpl` 恢复。
  - 输出目录按「文件夹层级组合」：镜头号 / 小队列名称 / **小文件夹（= 灯光层）**（勾选 `小文件夹` 时追加；
    AOV 队列名为 `Aov_All` 时不加灯光层；ID 队列始终按层名追加）。
  - 文件名按「文件名组合」逐段拼接，以 `{frame_number}` 收尾。**不再强制追加灯光层** —— 只有勾选「小文件夹」才会带；
    勾选「大文件夹」则加上该灯光层所属的 `xxx_Light`（固定层 Color / Emissive / AOV / ID1~4 没有大文件夹，自动跳过）。
    若文件名与输出目录都不含灯光层，同一队列的多个灯光层会写入同名文件互相覆盖，提交时会在 Output Log 给出警告。
- **打开影片渲染队列**：打开 MRQ 的 `MoviePipelineQueue` 标签页。

## 五、隔离机制（渲染时如何生效）

隔离由 3 个 `UMoviePipelineSetting` 子类在渲染管线内实现，挂在每个 Job 的配置上：

| 设置类 | 作用 |
|---|---|
| `UCGSublevelVisibilitySetting` | 子关卡开关：**勾选 = 固定加载**（`ULevelStreamingAlwaysLoaded`），**取消 = 蓝图流送**（`ULevelStreamingDynamic`）；渲染世界的流送列表里没有的子关卡，按扫描记录的完整包路径兜底加载 |
| `UCGFolderIsolationSetting` | 文件夹隔离：按灯光层隐藏其它 `_Light/子文件夹` 里的演员；Color 用勾选的子文件夹，EmissiveAll 与自发光通道层全隐藏；**直接放在 `_Light` 根下（没有子文件夹）的演员不参与隔离，始终可见**；层文件夹本身以 `_Light` 结尾（如 `character_light/env_Light`）时照常参与隔离；**名字归类规则**命中的灯（`ALight` / `ASkyLight`，比对 ActorLabel 与对象名，不区分大小写、名字包含规则文字即命中）即使不在 `_Light` 文件夹里也算目标灯光层的物件，普通灯光层与 Color 层（按勾选的目标层）会把它显示出来，其它层照常隐藏它 |
| `UCGCharacterVisibilitySetting` | 角色可见性：可见 / 仅阴影 / 隐藏 / 坚持（Holdout），作用于骨骼网格 / Groom / 静态网格 / GeometryCache 组件。四态只改**角色自身组件**的可见性（`SetVisibility(..., NoPropagation)`），不向 AttachChildren 传播：挂在角色插槽上的灯等子组件保持各自状态，不会被连带隐藏 / 显示；其它附着子 Actor 也不再跟随角色四态 |

> **坚持（Holdout）**：直接写组件的 `bHoldout`（Actor 细节面板 Rendering → 坚持），本体渲染黑色且 alpha 为 0，阴影、反射、间接光保留。需要项目设置开启 **Alpha Output**；延迟渲染还需要 **Support Primitive Alpha Holdout**，否则不生效。

关键流程：

1. `SetupForPipelineImpl` 首次解析渲染世界并应用（此时 PIE 世界可能还没起来）。
2. **每帧 `FTSTicker` 重新解析世界**：PIE 世界出现后立即切过去并重新收集；世界变化时重装流送方法。
3. **角色每帧重新收集**：Seq 里的 spawnable 演员随播放生成，按 **ActorLabel / GetName** 全名匹配（大小写不敏感，先 Label 后对象名）；生成类绑定的 Label 就是 Possessable 名（扫描写入的名字），对象名因重名带后缀时仍能靠 Label 命中。**不再用网格 / Groom / 静态网格资产名做候选**（多个演员可共用同一资产，按资产名会互相误伤，如 `gspv_luofengchun`）。不做前缀匹配，因此 `hongzhi` 不会误伤 `hongzhi1`、`hongzhi01`、`hongzhi99` 等同名前缀物体。
4. **子关卡名称匹配与兜底加载**：扫描时同时记录短名与完整包路径（`SublevelPath`），渲染世界的流送列表按完整包名 / 归一化短名比较；勾选了但流送列表里没有的子关卡（蓝图流送、编辑器没打开关卡时渲染世界从地图资产新建），按包路径新建 `ULevelStreamingAlwaysLoaded` 强制加载——旧数据只有短名时，先在磁盘 Content 中解析一次完整路径。换流送类时 `WorldAsset` 指向磁盘包（去掉 PIE 世界的 `UEDPIE_<n>_` 前缀，否则会去加载不存在的内存包）；已经加载在内存里的关卡不重建，避免重复加载。
5. `TeardownForPipelineImpl` 收尾：停止 ticker、把改动过的可见性复位（不保存渲染前快照）。

## 六、后续阶段

- 场景隔离执行：渲染前状态快照 + 渲染后精确恢复（目前只在 `TeardownForPipelineImpl` 里复位可见性，
  不做快照，因此渲染前手动隐藏的演员在渲染后会被复位为可见）。
- MRQ 窗口内嵌进度。

## 目录结构

```
CGRenderManager/
├── CGRenderManager.uplugin
├── README.md
├── Resources/                        # Icon32/64/128.png
├── Tools/
│   ├── PACKAGING.md
│   ├── PackagePrecompiled.ps1
│   └── Diagnostics/                  # 开发期诊断脚本归档（不参与编译）
│       ├── README.md
│       └── CGScanDiagnostics.cpp.disabled
└── Source/CGRenderManager/
    ├── CGRenderManager.Build.cs
    ├── Public/
    │   ├── CGRenderManager.h
    │   ├── CGShotData.h
    │   ├── CGShotStore.h
    │   ├── CGRenderSettingsData.h
    │   ├── CGRenderSettingsStore.h
    │   ├── CGConfigTemplatesObject.h
    │   ├── CGOutputSettingsObject.h
    │   ├── CGSceneEmissiveObject.h
    │   ├── CGLightingData.h
    │   ├── CGLightingStore.h
    │   ├── CGUIState.h             # 面板展开/收起状态持久化（UIState.json）
    │   └── CGRenderIsolationSettings.h
    └── Private/
        ├── CGRenderManager.cpp
        ├── CGEditorHelpers.h         # 帧号解析、灯光层路径判定、枚举反射等公共函数
        ├── CGIsolationShared.h       # 隔离设置共用的渲染世界解析
        ├── CGRenderManagerStyle.h    # 面板配色 / CJK 字体
        ├── SCGUIIncludes.h           # 面板实现文件的公共 include
        ├── CGShotStore.cpp
        ├── CGRenderSettingsStore.cpp
        ├── CGLightingStore.cpp
        ├── CGUIState.cpp
        ├── CGSublevelVisibilitySetting.cpp
        ├── CGFolderIsolationSetting.cpp
        ├── CGCharacterVisibilitySetting.cpp
        ├── CGEmissiveSetting.cpp
        ├── SCGMainWindow.h
        ├── SCGMainWindow.cpp
        ├── SCGShotsPage.cpp
        ├── SCGSettingsPage.cpp
        ├── SCGLightingPage.cpp
        ├── SCGLightingScanAndDetail.cpp
        ├── SCGSubmitPage.cpp
        ├── ConfigTemplates/
        │   ├── CGConfigTemplatesCustomization.h
        │   └── CGConfigTemplatesCustomization.cpp
        ├── OutputSettings/
        │   ├── CGOutputSettingsCustomization.h
        │   └── CGOutputSettingsCustomization.cpp
        └── SceneEmissive/
            ├── CGSceneEmissiveCustomization.h
            └── CGSceneEmissiveCustomization.cpp
```

## 依赖

- Public：`Core` / `CoreUObject` / `Engine`
- Private：`Slate` / `SlateCore` / `UnrealEd` / `LevelEditor` / `ToolMenus` / `Projects` / `Json` / `JsonUtilities` / `InputCore` / `PropertyEditor` / `AssetRegistry` / `LevelSequence` / `MovieScene` / `UniversalObjectLocator` / `MovieRenderPipelineCore` / `MovieRenderPipelineEditor` / `MovieRenderPipelineRenderPasses` / `HairStrandsCore` / `GeometryCache`
- 插件依赖：`MovieRenderPipeline` / `HairStrands` / `GeometryCache`

## 安装

1. 关闭 Unreal Editor。
2. 将 `CGRenderManager` 文件夹放到项目 `Plugins/CGRenderManager/`。
3. 右键 `.uproject` 生成项目文件，编译 Editor Target。
4. 启动 UE，在主工具栏打开 CG Render Manager。

## 引擎版本兼容性

- **已完整验证**：UE **5.6.1**（本仓库发布包使用的版本，`5.6.0-43139311+++UE5+Release-5.6`，Win64）。
- **源码编译通过**：UE **5.5**。插件里对 API 差异做了版本分支（`#if !UE_VERSION_OLDER_THAN(5, 6, 0)`），主要差异是 UE 5.6 起 `UMovieSceneTrack::IsEvalDisabled` / `IsRowEvalDisabled` 增加了 `bInCheckLocal` 参数。
- **未验证**：UE 5.4 / 5.3（本机 5.4 引擎自身头文件 `ConcurrentLinearAllocator.h` 在现有 MSVC 工具链下报 `__has_feature` 未定义，属于引擎/工具链环境问题，不是插件问题）；UE 5.7（工程级 `UndefinedIdentifierWarningLevel` 构建配置冲突未验证）。
- 换引擎版本时请**只用源码包**（不要拷贝预编译包的 `Binaries`），删除 `Binaries/Intermediate` 后重新生成工程文件并编译；`.uplugin` 的源码版本不带 `EngineVersion`/`Installed` 字段，不会锁版本。

## 打包与分发

源码包 / 预编译包的完整打包流程见 [Tools/PACKAGING.md](Tools/PACKAGING.md)。

- 源码包：压缩插件目录（去掉 Binaries/Intermediate），对方本地编译一次；
- 预编译包：运行 Tools/PackagePrecompiled.ps1 一键生成（自动匹配精确 EngineVersion，免编译）。
  按团队约定，生成时用 `-OutputZip` 直接覆盖发布包 `D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip`；源码只改本目录，测试副本（如 `D:\bug\U100`）只读不写（详见 Tools/PACKAGING.md）。

## 故障排查日志（诊断用，正式发布可保留）

插件在 `Saved/Logs/<项目名>.log` 里输出以下诊断行，用来排查「渲染后子关卡被关 / 点演员崩溃」这类编辑器状态问题：

- `[眼睛监视]`：每 0.25 秒对比编辑器世界流送关卡的「眼睛」`bShouldBeVisibleInEditor`，变化时打印 `眼睛 1 → 0`，新增/消失的流送关卡也会记录（关卡面板的眼睛就是这个位，运行时的 `可见=` 不是它）。
- `[选中记录]`：订阅 `USelection::SelectObjectEvent`，在选中瞬间、属性面板刷新之前记录演员名 / 类 / 世界 / 关卡 / 外部对象 / 挂起标记，并打印那一刻三条流送关卡的眼睛。
- `[选择守卫]`：每秒检查选择集里是否有 `GetWorld()==nullptr` 的演员（引擎会在属性面板刷新时 `AssetSelection.cpp:164` 断言）。
- `[编辑器世界（BeginPIE/EndPIE/EndPIE+2s）]` 与 `[世界上下文]`：确认渲染前后插件只作用于 PIE 世界、没有残留的 PIE 世界。
