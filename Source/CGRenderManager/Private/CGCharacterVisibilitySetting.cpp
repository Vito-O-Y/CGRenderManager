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
namespace
{
	void ApplyToComponent(UPrimitiveComponent* Component, int32 Mode)
	{
		if (!Component)
		{
			return;
		}

		// 「坚持 / Holdout」：本体渲染黑色且 alpha 为 0，阴影、反射、间接光等保留。
		// 需要项目设置开启 Alpha Output，延迟渲染还需要 Support Primitive Alpha Holdout。
		if (Mode == 3)
		{
			Component->SetVisibility(true, true);
			Component->bCastHiddenShadow = false;
			Component->SetCastShadow(true);
			Component->SetHoldout(true);
			Component->MarkRenderStateDirty();
			return;
		}

		// 其它三种模式都要清掉 Holdout，避免从「坚持」切回后仍保留。
		Component->SetHoldout(false);

		if (Mode == 2)
		{
			Component->SetVisibility(false, true);
			Component->bCastHiddenShadow = false;
			Component->MarkRenderStateDirty();
			return;
		}

		if (Mode == 1)
		{
			Component->SetVisibility(false, true);
			Component->bCastHiddenShadow = true;
			Component->SetCastShadow(true);
			Component->MarkRenderStateDirty();
			return;
		}

		Component->SetVisibility(true, true);
		Component->bCastHiddenShadow = false;
		Component->SetCastShadow(true);
		Component->MarkRenderStateDirty();
	}
}

// ---------- 角色可见----------

UWorld* UCGCharacterVisibilitySetting::ResolveRenderWorld(UMoviePipeline* InPipeline) const
{
	return ResolveIsolationWorld(this, InPipeline);
}

void UCGCharacterVisibilitySetting::ApplyStates() const
{
	for (const FResolvedChar& Entry : Resolved)
	{
		ApplyToComponent(Entry.Component.Get(), Entry.Mode);
	}
}

void UCGCharacterVisibilitySetting::CollectComponents(UWorld* World)
{
	Resolved.Reset();
	if (!World)
	{
		return;
	}

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor)
		{
			continue;
		}

		TInlineComponentArray<UPrimitiveComponent*> Components;
		Actor->GetComponents(Components);
		for (UPrimitiveComponent* Component : Components)
		{
			if (!Component)
			{
				continue;
			}

			USkeletalMeshComponent* SkelComp = Cast<USkeletalMeshComponent>(Component);
			UGroomComponent* GroomComp = Cast<UGroomComponent>(Component);
			UStaticMeshComponent* StaticComp = Cast<UStaticMeshComponent>(Component);
			UGeometryCacheComponent* GeoComp = Cast<UGeometryCacheComponent>(Component);
			if (!SkelComp && !GroomComp && !StaticComp && !GeoComp)
			{
				continue;
			}

			// PIE spawnable 演员的标名字不可靠，用演员名、网格资产名、Groom 资产名多路匹配			

			TArray<FString> Candidates;
			Candidates.Add(Actor->GetActorLabel());
			Candidates.Add(Actor->GetName());
			if (SkelComp && SkelComp->GetSkeletalMeshAsset())
			{
				Candidates.Add(SkelComp->GetSkeletalMeshAsset()->GetName());
			}
			if (GroomComp && GroomComp->GroomAsset)
			{
				Candidates.Add(GroomComp->GroomAsset->GetName());
			}
			if (StaticComp && StaticComp->GetStaticMesh())
			{
				Candidates.Add(StaticComp->GetStaticMesh()->GetName());
			}

			int32 Mode = -1;
			for (const FString& Candidate : Candidates)
			{
				if (Candidate.IsEmpty())
				{
					continue;
				}
				if (const int32* Found = ActorModes.Find(Candidate))
				{
					Mode = *Found;
					break;
				}
			}
			if (Mode < 0)
			{
				for (const TPair<FString, int32>& Pair : ActorModes)
				{
					if (Pair.Key.IsEmpty())
					{
						continue;
					}
					for (const FString& Candidate : Candidates)
					{
						if (!Candidate.IsEmpty() && Candidate.StartsWith(Pair.Key))
						{
							Mode = Pair.Value;
							break;
						}
					}
					if (Mode >= 0)
					{
						break;
					}
				}
			}
			if (Mode < 0)
			{
				continue;
			}

			FResolvedChar Entry;
			Entry.Component = Component;
			Entry.Mode = Mode;
			Resolved.Add(Entry);
			ApplyToComponent(Component, Mode);
		}
	}
}

void UCGCharacterVisibilitySetting::RefreshWorld()
{
	UWorld* World = ResolveIsolationWorld(this, CachedPipeline.Get());
	if (!World)
	{
		if (RenderWorld.IsValid())
		{
			RenderWorld.Reset();
			UE_LOG(LogCGRenderManager, Log, TEXT("[CGRenderManager] 角色可见性：PIE 世界已结束，不再修改任何世界。"));
		}
		return;
	}

	if (World != RenderWorld.Get())
	{
		RenderWorld = World;
		UE_LOG(LogCGRenderManager, Log, TEXT("[CGRenderManager] 角色可见性：作用世界 = %s。"), *DescribeIsolationWorld(World));
		for (ULevelStreaming* StreamingLevel : World->GetStreamingLevels())
		{
			if (StreamingLevel && !StreamingLevel->IsLevelLoaded())
			{
				StreamingLevel->SetShouldBeLoaded(true);
			}
		}
		World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
	}

	// 增量收集：未收集到或每 6 帧重新遍历一次，其余帧只重新应用状态。
	if (Resolved.Num() == 0 || (++CollectTickCounter % 6) == 0)
	{
		CollectComponents(World);
	}

	ApplyStates();
}

void UCGCharacterVisibilitySetting::SetupForPipelineImpl(UMoviePipeline* InPipeline)
{
	Super::SetupForPipelineImpl(InPipeline);
	CachedPipeline = InPipeline;
	RefreshWorld();

	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}

	TWeakObjectPtr<UCGCharacterVisibilitySetting> WeakThis(this);
	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(TEXT("CGRenderCharVis"), 0.0f, [WeakThis](float) -> bool
	{
		UCGCharacterVisibilitySetting* Self = WeakThis.Get();
		if (!Self)
		{
			return false;
		}
		Self->RefreshWorld();
		return true;
	});
}

void UCGCharacterVisibilitySetting::TeardownForPipelineImpl(UMoviePipeline* InPipeline)
{
	Super::TeardownForPipelineImpl(InPipeline);
	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}
	for (const FResolvedChar& Entry : Resolved)
	{
		if (UPrimitiveComponent* Component = Entry.Component.Get())
		{
			Component->SetVisibility(true, true);
			Component->bCastHiddenShadow = false;
			Component->SetCastShadow(true);
			Component->SetHoldout(false);
			Component->MarkRenderStateDirty();
		}
	}
	Resolved.Reset();
	RenderWorld.Reset();
	CachedPipeline.Reset();
}
