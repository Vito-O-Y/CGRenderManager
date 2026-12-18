#include "CGRenderIsolationSettings.h"

#include "Editor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GeometryCacheComponent.h"
#include "Engine/Engine.h"
#include "Engine/LevelStreaming.h"
#include "Engine/LevelStreamingAlwaysLoaded.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GroomComponent.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/PackageName.h"
#include "MoviePipeline.h"
#include "CGEditorHelpers.h"

#include "CGIsolationShared.h"

// ---------- 自发光通道 ----------

UWorld* UCGEmissiveSetting::ResolveRenderWorld(UMoviePipeline* InPipeline) const
{
	return ResolveIsolationWorld(this, InPipeline);
}

void UCGEmissiveSetting::Apply()
{
	UWorld* World = ResolveIsolationWorld(this, CachedPipeline.Get());
	UMaterialParameterCollection* CollectionAsset = Collection.LoadSynchronous();
	if (!World || !CollectionAsset || Overrides.Num() == 0)
	{
		return;
	}

	// 世界与参数表都未变则跳过，避免每帧写 MPC。
	bool bSameAsLast = (LastWorld.Get() == World && bHasLastApplied && LastAppliedOverrides.Num() == Overrides.Num());
	for (int32 Index = 0; bSameAsLast && Index < Overrides.Num(); ++Index)
	{
		if (!LastAppliedOverrides[Index].ParameterName.Equals(Overrides[Index].ParameterName, ESearchCase::IgnoreCase)
			|| !FMath::IsNearlyEqual(LastAppliedOverrides[Index].Value, Overrides[Index].Value))
		{
			bSameAsLast = false;
		}
	}
	if (bSameAsLast)
	{
		return;
	}

	// 只写本 Job 需要的通道；参数在当前材质参数集里不存在的跳过并提示（避免静默写无效参数）。
	for (const FCGEmissiveOverride& Override : Overrides)
	{
		const FName ParameterName(*Override.ParameterName);
		bool bParameterFound = false;
		CollectionAsset->GetScalarParameterDefaultValue(ParameterName, bParameterFound);
		if (!bParameterFound)
		{
			UE_LOG(LogCGRenderManager, Warning,
				TEXT("[CGRenderManager] 自发光通道参数 \"%s\" 在材质参数集 %s 里不存在（可能已被改名/删除），本次跳过；请在灯光拆解页重新扫描。"),
				*Override.ParameterName, *GetNameSafe(CollectionAsset));
			continue;
		}
		UKismetMaterialLibrary::SetScalarParameterValue(World, CollectionAsset, ParameterName, Override.Value);
	}

	LastWorld = World;
	LastAppliedOverrides = Overrides;
	bHasLastApplied = true;
}

void UCGEmissiveSetting::SetupForPipelineImpl(UMoviePipeline* InPipeline)
{
	Super::SetupForPipelineImpl(InPipeline);
	CachedPipeline = InPipeline;
	Apply();

	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}

	TWeakObjectPtr<UCGEmissiveSetting> WeakThis(this);
	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(TEXT("CGRenderEmissive"), 0.0f, [WeakThis](float) -> bool
	{
		UCGEmissiveSetting* Self = WeakThis.Get();
		if (!Self)
		{
			return false;
		}
		Self->Apply();
		return true;
	});
}

void UCGEmissiveSetting::TeardownForPipelineImpl(UMoviePipeline* InPipeline)
{
	Super::TeardownForPipelineImpl(InPipeline);
	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}

	// 恢复：把本 Job 写过的通道恢复为材质参数集里的默认值（不硬编码 1.0），避免影响编辑器里的后续渲染。
	if (UMaterialParameterCollection* CollectionAsset = Collection.LoadSynchronous())
	{
		if (UWorld* World = LastWorld.Get())
		{
			if (!World->bIsTearingDown)
			{
				for (const FCGEmissiveOverride& Override : LastAppliedOverrides)
				{
					const FName ParameterName(*Override.ParameterName);
					bool bParameterFound = false;
					const float DefaultValue = CollectionAsset->GetScalarParameterDefaultValue(ParameterName, bParameterFound);
					if (bParameterFound)
					{
						UKismetMaterialLibrary::SetScalarParameterValue(World, CollectionAsset, ParameterName, DefaultValue);
					}
				}
			}
		}
	}

	LastWorld.Reset();
	LastAppliedOverrides.Reset();
	bHasLastApplied = false;
	CachedPipeline.Reset();
}
