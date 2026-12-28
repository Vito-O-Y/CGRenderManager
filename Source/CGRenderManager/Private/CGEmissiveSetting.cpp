#include "CGRenderIsolationSettings.h"
#include "CGLog.h"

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

#include "CGIsolationShared.h"
#include "Pipeline/State/CGRenderStateRestorer.h"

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

	// A pipeline can switch PIE worlds. Restore the old world's values before capturing the new world.
	if (LastWorld.IsValid() && LastWorld.Get() != World)
	{
		RestoreOriginalParameters();
		LastWorld.Reset();
		LastAppliedOverrides.Reset();
		bHasLastApplied = false;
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
			continue;
		}
		FCGRenderStateRestorer::CaptureMPCScalar(RenderStateSnapshot, World, CollectionAsset, ParameterName);
		UKismetMaterialLibrary::SetScalarParameterValue(World, CollectionAsset, ParameterName, Override.Value);
	}

	LastWorld = World;
	LastAppliedOverrides = Overrides;
	bHasLastApplied = true;
}

void UCGEmissiveSetting::SetupForPipelineImpl(UMoviePipeline* InPipeline)
{
	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}
	RestoreOriginalParameters();
	RenderStateSnapshot.ResetAll();
	LastWorld.Reset();
	LastAppliedOverrides.Reset();
	bHasLastApplied = false;
	Super::SetupForPipelineImpl(InPipeline);
	CachedPipeline = InPipeline;
	Apply();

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

void UCGEmissiveSetting::RestoreOriginalParameters()
{
	FCGRenderStateRestorer::RestoreMPCScalars(RenderStateSnapshot);
}

void UCGEmissiveSetting::TeardownForPipelineImpl(UMoviePipeline* InPipeline)
{
	Super::TeardownForPipelineImpl(InPipeline);
	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}

	// Restore the actual runtime values captured immediately before the first write, not MPC asset defaults.
	RestoreOriginalParameters();

	LastWorld.Reset();
	LastAppliedOverrides.Reset();
	bHasLastApplied = false;
	CachedPipeline.Reset();
}
