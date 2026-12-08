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

// ---------- 自发光屏蔽 ----------

UWorld* UCGEmissiveSetting::ResolveRenderWorld(UMoviePipeline* InPipeline) const
{
	return ResolveIsolationWorld(this, InPipeline);
}

void UCGEmissiveSetting::Apply()
{
	UWorld* World = ResolveIsolationWorld(this, CachedPipeline.Get());
	UMaterialParameterCollection* CollectionAsset = Collection.LoadSynchronous();
	if (!World || !CollectionAsset)
	{
		return;
	}

	// 值未变则跳过，避免每帧写 MPC。
	if (LastWorld.Get() == World && FMath::IsNearlyEqual(LastAppliedValue, Value))
	{
		return;
	}

	UKismetMaterialLibrary::SetScalarParameterValue(World, CollectionAsset, TEXT("Emissive"), Value);
	LastWorld = World;
	LastAppliedValue = Value;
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

	// 恢复默认值 1.0，避免影响编辑器里的后续渲染。
	if (UMaterialParameterCollection* CollectionAsset = Collection.LoadSynchronous())
	{
		if (UWorld* World = LastWorld.Get())
		{
			if (!World->bIsTearingDown)
			{
				UKismetMaterialLibrary::SetScalarParameterValue(World, CollectionAsset, TEXT("Emissive"), 1.0f);
			}
		}
	}

	LastWorld.Reset();
	LastAppliedValue = -1.0f;
	CachedPipeline.Reset();
}