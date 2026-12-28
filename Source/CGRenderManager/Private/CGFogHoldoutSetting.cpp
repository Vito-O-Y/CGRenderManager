#include "CGRenderIsolationSettings.h"
#include "CGLog.h"

#include "CGIsolationShared.h"
#include "CGLightingUtils.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponentBase.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "MoviePipeline.h"

namespace
{
	bool IsFogLayerPath(const FString& Folder)
	{
		TArray<FString> Segments;
		Folder.ParseIntoArray(Segments, TEXT("/"), true);
		for (const FString& Segment : Segments)
		{
			if (ClassifyFogHoldoutLayerName(Segment) != ECGFogHoldoutFamily::None)
			{
				return true;
			}
		}
		return false;
	}

	/** 灯光、天光、指数高度雾、局部雾体积 Actor 一律不参与 Holdout。 */
	bool HasLightOrFogComponent(const AActor* Actor)
	{
		TInlineComponentArray<UActorComponent*> Components;
		Actor->GetComponents(Components);
		for (UActorComponent* Component : Components)
		{
			if (Component
				&& (Component->IsA<ULightComponentBase>()
					|| Component->IsA<UExponentialHeightFogComponent>()
					|| Component->IsA<ULocalFogVolumeComponent>()))
			{
				return true;
			}
		}
		return false;
	}
}

UWorld* UCGFogHoldoutSetting::ResolveRenderWorld(UMoviePipeline* InPipeline) const
{
	return ResolveIsolationWorld(this, InPipeline);
}

bool UCGFogHoldoutSetting::IsActorPreserved(const FString& ActorLabel, const FString& ActorName) const
{
	for (const FString& Name : PreservedActorNames)
	{
		if (Name.IsEmpty())
		{
			continue;
		}
		if (ActorLabel.Equals(Name, ESearchCase::IgnoreCase) || ActorName.Equals(Name, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}
	return false;
}

void UCGFogHoldoutSetting::ApplyHoldout(UWorld* World)
{
	if (!World || !bApplyHoldout)
	{
		return;
	}

	int32 ScannedActors = 0;
	int32 SkippedActors = 0;

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor)
		{
			continue;
		}
		++ScannedActors;

		const FString Folder = Actor->GetFolderPath().ToString();
		const FString Label = Actor->GetActorLabel();
		const FString Name = Actor->GetName();
		const bool bSkip = IsActorPreserved(Label, Name)
			|| IsLightFolderPath(Folder)
			|| IsFogLayerPath(Folder)
			|| Label.Contains(TEXT("Fog"), ESearchCase::IgnoreCase)
			|| Name.Contains(TEXT("Fog"), ESearchCase::IgnoreCase)
			|| HasLightOrFogComponent(Actor);
		if (bSkip)
		{
			++SkippedActors;
			continue;
		}

		TInlineComponentArray<UPrimitiveComponent*> Components;
		Actor->GetComponents(Components);
		for (UPrimitiveComponent* Component : Components)
		{
			if (!IsValid(Component))
			{
				continue;
			}

			if (bool* ExistingOriginal = OriginalHoldout.Find(Component))
			{
				// 其它系统可能临时改动：只对由本设置接管（原始为 false）的组件持续保持 Holdout。
				if (!*ExistingOriginal && !Component->bHoldout)
				{
					Component->SetHoldout(true);
					Component->MarkRenderStateDirty();
				}
				continue;
			}

			const bool bWasHoldout = Component->bHoldout;
			OriginalHoldout.Add(Component, bWasHoldout);
			if (!bWasHoldout)
			{
				Component->SetHoldout(true);
				Component->MarkRenderStateDirty();
			}
		}
	}

	int32 TrackedCount = 0;
	int32 AppliedCount = 0;
	TArray<TWeakObjectPtr<UPrimitiveComponent>> StaleComponents;
	for (const TPair<TWeakObjectPtr<UPrimitiveComponent>, bool>& Pair : OriginalHoldout)
	{
		UPrimitiveComponent* Component = Pair.Key.Get();
		if (!IsValid(Component) || Component->GetWorld() != World)
		{
			StaleComponents.Add(Pair.Key);
			continue;
		}
		++TrackedCount;
		if (!Pair.Value)
		{
			++AppliedCount;
			if (!Component->bHoldout)
			{
				Component->SetHoldout(true);
				Component->MarkRenderStateDirty();
			}
		}
	}
	for (const TWeakObjectPtr<UPrimitiveComponent>& Stale : StaleComponents)
	{
		OriginalHoldout.Remove(Stale);
	}

	if (AppliedCount != LastLoggedAppliedCount || TrackedCount != LastLoggedTrackedCount)
	{
		LastLoggedAppliedCount = AppliedCount;
		LastLoggedTrackedCount = TrackedCount;
		UE_LOG(LogCGRenderManager, Log,
			TEXT("[CGRenderManager] Fog Holdout：层 %s，扫描 Actor %d，跳过 %d，接管 Holdout 组件 %d（跟踪 %d）。"),
			*TargetLayerName, ScannedActors, SkippedActors, AppliedCount, TrackedCount);
	}
}

void UCGFogHoldoutSetting::RefreshWorld()
{
	UWorld* World = ResolveIsolationWorld(this, CachedPipeline.Get());
	if (!World)
	{
		if (RenderWorld.IsValid())
		{
			RestoreOriginalStates();
			RenderWorld.Reset();
			LastLoggedTrackedCount = -1;
			LastLoggedAppliedCount = -1;
		}
		return;
	}

	if (World != RenderWorld.Get())
	{
		RestoreOriginalStates();
		RenderWorld = World;
		LastLoggedTrackedCount = -1;
		LastLoggedAppliedCount = -1;
		UE_LOG(LogCGRenderManager, Log,
			TEXT("[CGRenderManager] Fog Holdout：Setup 世界 = %s，层 %s，角色优先名单 %d 个。"),
			*DescribeIsolationWorld(World), *TargetLayerName, PreservedActorNames.Num());
	}

	ApplyHoldout(World);
}

void UCGFogHoldoutSetting::RestoreOriginalStates()
{
	int32 Restored = 0;
	for (const TPair<TWeakObjectPtr<UPrimitiveComponent>, bool>& Pair : OriginalHoldout)
	{
		UPrimitiveComponent* Component = Pair.Key.Get();
		if (!IsValid(Component) || Pair.Value)
		{
			// 原始就是 Holdout 的组件从未被本设置修改，无需恢复。
			continue;
		}
		UWorld* World = Component->GetWorld();
		if (!World || World->bIsTearingDown)
		{
			continue;
		}
		Component->SetHoldout(false);
		Component->MarkRenderStateDirty();
		++Restored;
	}
	OriginalHoldout.Reset();

	if (Restored > 0)
	{
		UE_LOG(LogCGRenderManager, Log,
			TEXT("[CGRenderManager] Fog Holdout：层 %s，恢复原始 bHoldout=false 的组件 %d 个。"),
			*TargetLayerName, Restored);
	}
}

void UCGFogHoldoutSetting::SetupForPipelineImpl(UMoviePipeline* InPipeline)
{
	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}
	RestoreOriginalStates();
	RenderWorld.Reset();
	CachedPipeline.Reset();
	LastLoggedTrackedCount = -1;
	LastLoggedAppliedCount = -1;

	Super::SetupForPipelineImpl(InPipeline);
	CachedPipeline = InPipeline;
	if (!bApplyHoldout)
	{
		return;
	}

	RefreshWorld();

	TWeakObjectPtr<UCGFogHoldoutSetting> WeakThis(this);
	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(TEXT("CGRenderFogHoldout"), 0.0f, [WeakThis](float) -> bool
	{
		UCGFogHoldoutSetting* Self = WeakThis.Get();
		if (!Self)
		{
			return false;
		}
		Self->RefreshWorld();
		return true;
	});
}

void UCGFogHoldoutSetting::TeardownForPipelineImpl(UMoviePipeline* InPipeline)
{
	Super::TeardownForPipelineImpl(InPipeline);
	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}
	RestoreOriginalStates();
	RenderWorld.Reset();
	CachedPipeline.Reset();
	LastLoggedTrackedCount = -1;
	LastLoggedAppliedCount = -1;
}
