#pragma once

#include "Containers/Ticker.h"
#include "CoreMinimal.h"
#include "MoviePipelineSetting.h"
#include "CGLightingData.h"
#include "CGRenderStateSnapshot.h"
#include "CGRenderIsolationSettings.generated.h"

class UMoviePipeline;
class UWorld;
class AActor;
class UPrimitiveComponent;
class UMaterialParameterCollection;
class ULevelStreaming;

UENUM(BlueprintType)
enum class ECGFolderIsolationMode : uint8
{
	Normal       UMETA(DisplayName = "普通"),
	ColorAll     UMETA(DisplayName = "Color（全部灯光）"),
	EmissiveNone UMETA(DisplayName = "自发光（去掉灯光）")
};

/** 子关卡可见性：渲染世界内按包名设置加载/显隐，并每帧兜底。 */
UCLASS()
class CGRENDERMANAGER_API UCGSublevelVisibilitySetting : public UMoviePipelineSetting
{
	GENERATED_BODY()

public:
	UPROPERTY() TMap<FString, bool> LevelVisibility;

	virtual FText GetDisplayText() const override { return NSLOCTEXT("CGRenderManager", "SublevelVis", "子关卡可见性"); }
	virtual bool IsValidOnShots() const override { return false; }
	virtual bool IsValidOnPrimary() const override { return true; }
	virtual bool CanBeDisabled() const override { return false; }
	virtual void SetupForPipelineImpl(UMoviePipeline* InPipeline) override;
	virtual void TeardownForPipelineImpl(UMoviePipeline* InPipeline) override;

private:
	UWorld* ResolveRenderWorld(UMoviePipeline* InPipeline) const;
	void ApplyToWorld(UWorld* World) const;
	void ApplyStreamingMethods(UWorld* World);
	void RefreshWorld();
	void CaptureStreamingState(UWorld* World);
	void RestoreStreamingState();
	void ClearStreamingSnapshot();

	TWeakObjectPtr<UMoviePipeline> CachedPipeline;
	TWeakObjectPtr<UWorld> RenderWorld;
	UPROPERTY(Transient)
	FCGRenderStateSnapshot RenderStateSnapshot;
	FTSTicker::FDelegateHandle TickerHandle;
};

/** 文件夹隔离渲染：只保留目标灯光层，隐藏其它「_Light/子文件夹」里的演员；
 *  直接放在 _Light 根下（没有子文件夹）的演员不参与隔离，不会被隐藏。
 *  每帧兜底。 */
UCLASS()
class CGRENDERMANAGER_API UCGFolderIsolationSetting : public UMoviePipelineSetting
{
	GENERATED_BODY()

public:
	UPROPERTY() TArray<FString> TargetFolders;
	UPROPERTY() TArray<FString> CandidateFolders;
	UPROPERTY() ECGFolderIsolationMode Mode = ECGFolderIsolationMode::Normal;
	/** 按名字归类灯光的规则（ActorLabel / 对象名包含规则文字 → 归入的灯光层）。 */
	UPROPERTY() TArray<FCGLightNameRule> LightNameRules;

	virtual FText GetDisplayText() const override { return NSLOCTEXT("CGRenderManager", "FolderIso", "文件夹隔离渲染"); }
	virtual bool IsValidOnShots() const override { return false; }
	virtual bool IsValidOnPrimary() const override { return true; }
	virtual bool CanBeDisabled() const override { return false; }
	virtual void SetupForPipelineImpl(UMoviePipeline* InPipeline) override;
	virtual void TeardownForPipelineImpl(UMoviePipeline* InPipeline) override;

private:
	UWorld* ResolveRenderWorld(UMoviePipeline* InPipeline) const;
	void ApplyVisibility() const;
	void CollectHidden(UWorld* World);
	void RefreshWorld();
	void HandleActorSpawned(AActor* SpawnedActor);
	void RestoreOriginalActorStates();
	void CaptureOriginalStreamingStates(UWorld* World);
	void RestoreOriginalStreamingStates();

	TWeakObjectPtr<UMoviePipeline> CachedPipeline;
	TWeakObjectPtr<UWorld> RenderWorld;
	TArray<TWeakObjectPtr<AActor>> HiddenActors;
	// Kept across periodic rescans: never infer the original state from an already-isolated actor.
	UPROPERTY(Transient)
	FCGRenderStateSnapshot RenderStateSnapshot;
	// These settings force-load streaming levels while scanning; keep their original streaming flags separately.
	UPROPERTY(Transient)
	FCGRenderStateSnapshot StreamingStateSnapshot;
	FTSTicker::FDelegateHandle TickerHandle;
	/** 运行中动态生成的演员（Sequencer Spawnable 的灯等）生成即重收集，不等 60 tick 周期。 */
	FDelegateHandle ActorSpawnedHandle;
	/** 周期重收集计数（子关卡/演员可能稍后才加载）。 */
	int32 CollectTickCounter = 0;
	/** 上次写日志的隐藏数量：变化时才打印，避免每帧刷屏。 */
	int32 LastLoggedHiddenCount = -1;
	/** 上次收集时扫到的演员总数 / 被识别为「_Light 子层」的数量（仅用于日志）。 */
	int32 ScannedActorCount = 0;
	int32 ScannedLightActorCount = 0;
};

/** 角色可见性：按 Actor 标签 -> 模式（0 可见 / 1 仅阴影 / 2 隐藏 / 3 坚持 Holdout），作用于骨骼网格/静态网格/Groom/几何缓存组件。 */
UCLASS()
class CGRENDERMANAGER_API UCGCharacterVisibilitySetting : public UMoviePipelineSetting
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TMap<FString, int32> ActorModes;

	virtual FText GetDisplayText() const override { return NSLOCTEXT("CGRenderManager", "CharVis", "角色可见性"); }
	virtual bool IsValidOnShots() const override { return false; }
	virtual bool IsValidOnPrimary() const override { return true; }
	virtual bool CanBeDisabled() const override { return false; }
	virtual void SetupForPipelineImpl(UMoviePipeline* InPipeline) override;
	virtual void TeardownForPipelineImpl(UMoviePipeline* InPipeline) override;

private:
	UWorld* ResolveRenderWorld(UMoviePipeline* InPipeline) const;
	void ApplyStates() const;
	void CollectComponents(UWorld* World);
	void RefreshWorld();
	void RestoreOriginalComponentStates();
	void CaptureOriginalStreamingStates(UWorld* World);
	void RestoreOriginalStreamingStates();

	struct FResolvedChar
	{
		TWeakObjectPtr<UPrimitiveComponent> Component;
		int32 Mode = 0;
	};
	TWeakObjectPtr<UMoviePipeline> CachedPipeline;
	TArray<FResolvedChar> Resolved;
	// Persists across the six-tick recollection cycle.
	UPROPERTY(Transient)
	FCGRenderStateSnapshot RenderStateSnapshot;
	// Character isolation force-loads streaming levels before scanning their components.
	UPROPERTY(Transient)
	FCGRenderStateSnapshot StreamingStateSnapshot;
	TWeakObjectPtr<UWorld> RenderWorld;
	FTSTicker::FDelegateHandle TickerHandle;
	/** 增量收集节流：每 N 帧重新遍历一次世界。 */
	int32 CollectTickCounter = 0;
};

/** 场景 Fog Holdout：把当前 Fog/FogT 灯光层 Job 中未排除的普通几何体设为 Holdout。
 * 独立保存原始 bHoldout，只恢复这一位，不碰可见性/阴影；每帧扫描以覆盖流式加载与 Sequencer Spawnable。 */
UCLASS()
class CGRENDERMANAGER_API UCGFogHoldoutSetting : public UMoviePipelineSetting
{
	GENERATED_BODY()

public:
	/** 由配置组装阶段按小队列开关和当前灯光层名计算；为 false 时不修改场景。 */
	UPROPERTY() bool bApplyHoldout = false;
	/** 角色可见性名单中的 ActorLabel / 对象名：由 UCGCharacterVisibilitySetting 接管，本设置不处理。 */
	UPROPERTY() TArray<FString> PreservedActorNames;
	/** 仅用于诊断日志的当前灯光层名。 */
	UPROPERTY() FString TargetLayerName;

	virtual FText GetDisplayText() const override { return NSLOCTEXT("CGRenderManager", "FogHoldout", "场景 Holdout"); }
	virtual bool IsValidOnShots() const override { return false; }
	virtual bool IsValidOnPrimary() const override { return true; }
	virtual bool CanBeDisabled() const override { return false; }
	virtual void SetupForPipelineImpl(UMoviePipeline* InPipeline) override;
	virtual void TeardownForPipelineImpl(UMoviePipeline* InPipeline) override;

private:
	UWorld* ResolveRenderWorld(UMoviePipeline* InPipeline) const;
	void RefreshWorld();
	void ApplyHoldout(UWorld* World);
	void RestoreOriginalStates();
	bool IsActorPreserved(const FString& ActorLabel, const FString& ActorName) const;

	TWeakObjectPtr<UMoviePipeline> CachedPipeline;
	TWeakObjectPtr<UWorld> RenderWorld;
	/** 组件 → 接管前的 bHoldout。只记录原始值；弱引用避免延长组件生命周期。 */
	TMap<TWeakObjectPtr<UPrimitiveComponent>, bool> OriginalHoldout;
	FTSTicker::FDelegateHandle TickerHandle;
	int32 LastLoggedTrackedCount = -1;
	int32 LastLoggedAppliedCount = -1;
};

/** 自发光通道写入项：参数名 + 写入值（0 屏蔽 / 1 保留）。 */
USTRUCT()
struct FCGEmissiveOverride
{
	GENERATED_BODY()

	UPROPERTY() FString ParameterName;
	UPROPERTY() float Value = 1.0f;
};

/** 自发光通道：按 Job 把材质参数集里各 Emissive* 标量参数设为 0 / 1（未列出的参数不动）。 */
UCLASS()
class CGRENDERMANAGER_API UCGEmissiveSetting : public UMoviePipelineSetting
{
	GENERATED_BODY()

public:
	UPROPERTY() TSoftObjectPtr<UMaterialParameterCollection> Collection;
	/** 本 Job 要写的自发光通道参数表；为空表示不写任何参数。 */
	UPROPERTY() TArray<FCGEmissiveOverride> Overrides;

	virtual FText GetDisplayText() const override { return NSLOCTEXT("CGRenderManager", "EmissiveSetting", "自发光通道"); }
	virtual bool IsValidOnShots() const override { return false; }
	virtual bool IsValidOnPrimary() const override { return true; }
	virtual bool CanBeDisabled() const override { return false; }
	virtual void SetupForPipelineImpl(UMoviePipeline* InPipeline) override;
	virtual void TeardownForPipelineImpl(UMoviePipeline* InPipeline) override;

private:
	UWorld* ResolveRenderWorld(UMoviePipeline* InPipeline) const;
	void Apply();
	void RestoreOriginalParameters();

	UPROPERTY(Transient)
	FCGRenderStateSnapshot RenderStateSnapshot;
	TWeakObjectPtr<UMoviePipeline> CachedPipeline;
	FTSTicker::FDelegateHandle TickerHandle;
	/** 上次写入的世界与参数表，世界和参数表都未变时跳过写 MPC。 */
	TWeakObjectPtr<UWorld> LastWorld;
	TArray<FCGEmissiveOverride> LastAppliedOverrides;
	bool bHasLastApplied = false;
};
