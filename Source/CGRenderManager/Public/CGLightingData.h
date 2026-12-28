#pragma once

#include "CoreMinimal.h"
#include "CGLightingData.generated.h"

class UWorld;
class ULevelSequence;
class UMaterialParameterCollection;

/** Actor / 组件可见性状态。 */
UENUM(BlueprintType)
enum class ECGActorVisibility : uint8
{
	Visible    UMETA(DisplayName = "正常显示"),
	ShadowOnly UMETA(DisplayName = "仅阴影"),
	Hidden     UMETA(DisplayName = "完全隐藏"),
	/** 对应组件细节面板 Rendering 里的「坚持 / Holdout」：不显示本体颜色，但保留阴影、反射、间接光等。 */
	Holdout    UMETA(DisplayName = "坚持")
};

/** 小队列使用的渲染模板。 */
UENUM(BlueprintType)
enum class ECGQueueTemplate : uint8
{
	Lumen       UMETA(DisplayName = "Lumen"),
	PathTracing UMETA(DisplayName = "路径追踪"),
	AOV         UMETA(DisplayName = "AOV"),
	ID          UMETA(DisplayName = "ID")
};

/** AOV ID 类型（对应 MoviePipelineObjectIdPass 的 ID 类型），按小队列配置。 */
UENUM(BlueprintType)
enum class ECGAOVIdType : uint8
{
	Full               UMETA(DisplayName = "完整"),
	Material           UMETA(DisplayName = "材质"),
	Actor              UMETA(DisplayName = "Actor"),
	ActorWithHierarchy UMETA(DisplayName = "带层级的Actor"),
	Folder             UMETA(DisplayName = "文件夹"),
	Layer              UMETA(DisplayName = "Actor Layer")
};

/** 子关卡开关。 */
USTRUCT(BlueprintType)
struct FCGSublevelState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, meta = (DisplayName = "子关卡"))
	FString SublevelName;

	/** 子关卡的完整包路径（扫描时记录）。渲染世界没有这条流送时，提交端按它兜底加载，避免依赖编辑器打开关卡。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "子关卡路径"))
	FString SublevelPath;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "启用"))
	bool bEnabled = true;
};

/** 灯光文件夹层类型：普通子文件夹 / Color（渲染全部灯光）/ 自发光（去掉全部灯光）/ 自发光通道（只保留该通道）。 */
UENUM(BlueprintType)
enum class ECGLightLayerKind : uint8
{
	Normal       UMETA(DisplayName = "普通"),
	ColorAll     UMETA(DisplayName = "Color（渲染全部灯光）"),
	EmissiveNone UMETA(DisplayName = "自发光（去掉全部灯光）"),
	EmissiveChannel UMETA(DisplayName = "自发光通道（只保留该通道）"),
	AOV          UMETA(DisplayName = "AOV"),
	ID           UMETA(DisplayName = "ID")
};

/** 灯光子文件夹（用于 Color 层的可选子集）。 */
USTRUCT(BlueprintType)
struct FCGLightSubfolderState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, meta = (DisplayName = "子文件夹"))
	FString FolderName;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "启用"))
	bool bEnabled = true;

	/** 最近一次扫描时该子文件夹里的 Actor 数；-1 表示旧数据未记录（按有 Actor 处理）。0 表示空文件夹，不参与渲染。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "Actor 数"))
	int32 ActorCount = -1;
};

/** 灯光文件夹开关（_Light 文件夹下的子文件夹，或固定层）。 */
USTRUCT(BlueprintType)
struct FCGLightFolderState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, meta = (DisplayName = "文件夹"))
	FString FolderName;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "启用"))
	bool bEnabled = false;

	/** 最近一次扫描时该灯光层里的 Actor 数；-1 表示旧数据未记录（按有 Actor 处理）。0 表示空文件夹，不显示也不渲染。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "Actor 数"))
	int32 ActorCount = -1;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "类型"))
	ECGLightLayerKind Kind = ECGLightLayerKind::Normal;

	/** 灯光层所属的大文件夹（"xxx_Light" 段）。固定层（Color / EmissiveAll / 自发光通道 / AOV / ID）为空。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "大文件夹"))
	FString ParentFolder;

	/** 自发光通道层专用：对应的材质参数集标量参数名（EmissiveChannel 层才有值）。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "参数名"))
	FString ParameterName;

	/** Color 层专用：可选择参与渲染的灯光子文件夹。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "子文件夹"))
	TArray<FCGLightSubfolderState> Children;
};

/** 按名字归类灯光的规则：名字中包含规则文字的灯（点光 / 聚光 / 矩形光 / 平行光 / 天光）也算进指定的灯光层。 */
USTRUCT(BlueprintType)
struct FCGLightNameRule
{
	GENERATED_BODY()

	/** 规则文字（同时比对 ActorLabel 与对象名，不区分大小写，名字中包含即命中；字段名 NamePrefix 为兼容旧数据保持不变）。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "名字包含"))
	FString NamePrefix;

	/** 归入的灯光层（_Light 下的子文件夹层名，不区分大小写）。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "目标灯光层"))
	FString LayerName;
};

/** 角色 / Actor 可见性规则。 */
USTRUCT(BlueprintType)
struct FCGActorState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, meta = (DisplayName = "Actor"))
	FString ActorName;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "可见性"))
	ECGActorVisibility Visibility = ECGActorVisibility::Visible;
};

/** 镜头下的一个小队列。 */
USTRUCT(BlueprintType)
struct FCGSmallQueue
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, meta = (DisplayName = "启用"))
	bool bEnabled = true;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "小队列名称"))
	FString QueueName;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "模板"))
	ECGQueueTemplate Template = ECGQueueTemplate::Lumen;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "关卡（地图）"))
	TSoftObjectPtr<UWorld> Level;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "定序器"))
	TSoftObjectPtr<ULevelSequence> Sequence;

	/** 勾选后：普通灯光层 / Color 层渲染时把所有自发光通道设为 0（屏蔽自发光）；不勾选则这些层不写自发光参数。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "屏蔽灯光层自发光"))
	bool bHideLightLayerEmissive = false;

	/** 勾选后：当前小队列的 Fog / FogAll（Fog+数字）灯光层 Job 启用独立 Fog Holdout Setting。仅对 Lumen / 路径追踪生效。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "场景 Holdout（Fog / FogAll）"))
	bool bHoldoutFogLayers = false;

	/** 勾选后：当前小队列的 FogT / FogTAll（FogT+数字）灯光层 Job 启用独立 Fog Holdout Setting。仅对 Lumen / 路径追踪生效。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "场景 Holdout（FogT）"))
	bool bHoldoutFogTLayers = false;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "材质参数集"))
	TSoftObjectPtr<UMaterialParameterCollection> MaterialCollection;

	/** 最近一次扫描到的自发光通道：材质参数集里所有名字以 Emissive 开头的标量参数（大小写不敏感），扫描顺序保存。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "自发光通道"))
	TArray<FString> EmissiveChannels;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "关卡开关"))
	TArray<FCGSublevelState> Sublevels;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "文件夹开关"))
	TArray<FCGLightFolderState> LightFolders;

	/** 按名字归类灯光的规则（只对 Lumen / 路径追踪模板生效）。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "名字归类规则"))
	TArray<FCGLightNameRule> LightNameRules;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "角色可见性"))
	TArray<FCGActorState> Actors;

	// AOV 模板专用（与 Lumen/路径追踪分开）。
	UPROPERTY(EditAnywhere, meta = (DisplayName = "AOV 关卡开关"))
	TArray<FCGSublevelState> AOVSublevels;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "AOV 文件夹开关"))
	TArray<FCGLightFolderState> AOVLightFolders;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "AOV 角色可见性"))
	TArray<FCGActorState> AOVActors;

	/** AOV 模板专用：对象 ID Pass 的 ID 类型（在「灯光拆解 → 其他设置 （Aov）」里配置）。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "AOV ID 类型"))
	ECGAOVIdType AOVIdType = ECGAOVIdType::Full;

	/** ID 模板专用：对象 ID Pass 的 ID 类型（与 AOV 独立）。 */
	UPROPERTY()
	ECGAOVIdType IDIdType = ECGAOVIdType::Full;

	// ID 模板专用（与 AOV / Lumen / 路径追踪分开，不扫描 _Light 子文件夹）。
	UPROPERTY(EditAnywhere, meta = (DisplayName = "ID 关卡开关"))
	TArray<FCGSublevelState> IDSublevels;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "ID 文件夹开关"))
	TArray<FCGLightFolderState> IDLightFolders;

	UPROPERTY(EditAnywhere, meta = (DisplayName = "ID 角色可见性"))
	TArray<FCGActorState> IDActors;

	/** 勾选后：创建 Job 时把延迟渲染/路径追踪器的「累加器包含透明度」覆盖为 True；默认不勾选=不覆盖，沿用主设置（模板）里的值。Fog/FogT Holdout 生效的 Job 会自动开启，无需依赖此开关。 */
	UPROPERTY(EditAnywhere, meta = (DisplayName = "累加器包含透明度"))
	bool bAccumulatorIncludesAlpha = false;

	// ---------------------------------------------------------------------
	// 界面内存回执（不进 UPROPERTY，不写 LightingData.json）：上次「扫描关卡/定序器」成功后记下的数量摘要，
	// 供「正在编辑」上下文条显示「已扫描：N 子关卡 · N 灯光层 · N 角色」。重新扫描会覆盖，模板切换后失效。
	// ---------------------------------------------------------------------
	bool bScanReceiptValid = false;
	int32 ScanReceiptSublevels = 0;
	int32 ScanReceiptLightLayers = 0;
	int32 ScanReceiptActors = 0;
};
