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
namespace
{
	void ApplyToComponent(UPrimitiveComponent* Component, int32 Mode)
	{
		if (!Component)
		{
			return;
		}

		// 四态只作用于角色自身的组件，不向 AttachChildren 传播可见性：
		// 第二参传 false（NoPropagation），挂在角色上的灯等子组件保持各自状态。
		// 「坚持 / Holdout」：本体渲染黑色且 alpha 为 0，阴影、反射、间接光等保留。
		// 需要项目设置开启 Alpha Output，延迟渲染还需要 Support Primitive Alpha Holdout。
		if (Mode == 3)
		{
			Component->SetVisibility(true, false);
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
			Component->SetVisibility(false, false);
			Component->bCastHiddenShadow = false;
			Component->MarkRenderStateDirty();
			return;
		}

		if (Mode == 1)
		{
			Component->SetVisibility(false, false);
			Component->bCastHiddenShadow = true;
			Component->SetCastShadow(true);
			Component->MarkRenderStateDirty();
			return;
		}

		Component->SetVisibility(true, false);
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

			// 只按 ActorLabel / GetName 全名（大小写不敏感）匹配，不再用网格 / Groom / 静态网格资产名：
			// 资产名不是身份（多个演员可共用同一个网格资产，按资产名会互相误伤）。
			// 先比 Label 再比对象名：生成类绑定的 Label 就是 Possessable 名（扫描时写入的名字），
			// 对象名只是它在 PersistentLevel 里的唯一名（重名时会带后缀）。
			// 不做前缀匹配，避免 hongzhi 误伤场景里的 hongzhi1 / hongzhi01 / hongzhi99。
			const FString Candidates[2] = { Actor->GetActorLabel(), Actor->GetName() };
			int32 Mode = -1;
			for (int32 CandidateIndex = 0; CandidateIndex < 2 && Mode < 0; ++CandidateIndex)
			{
				const FString& Candidate = Candidates[CandidateIndex];
				if (Candidate.IsEmpty())
				{
					continue;
				}
				for (const TPair<FString, int32>& Pair : ActorModes)
				{
					if (!Pair.Key.IsEmpty() && Candidate.Equals(Pair.Key, ESearchCase::IgnoreCase))
					{
						Mode = Pair.Value;
						break;
					}
				}
			}
			if (Mode < 0)
			{
				continue;
			}

			// Capture once, before the first mutation. Periodic recollection must not overwrite this snapshot.
			FCGRenderStateRestorer::CaptureComponent(RenderStateSnapshot, Component);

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
			RestoreOriginalComponentStates();
			RestoreOriginalStreamingStates();
			Resolved.Reset();
			RenderWorld.Reset();
			UE_LOG(LogCGRenderManager, Log, TEXT("[CGRenderManager] 角色可见性：PIE 世界已结束，已尽可能恢复原始组件状态。"));
		}
		return;
	}

	if (World != RenderWorld.Get())
	{
		RestoreOriginalComponentStates();
		RestoreOriginalStreamingStates();
		Resolved.Reset();
		RenderWorld = World;
		CaptureOriginalStreamingStates(World);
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
	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}
	RestoreOriginalComponentStates();
	RestoreOriginalStreamingStates();
	RenderStateSnapshot.ResetAll();
	StreamingStateSnapshot.ResetAll();
	Resolved.Reset();
	RenderWorld.Reset();
	CollectTickCounter = 0;
	Super::SetupForPipelineImpl(InPipeline);
	CachedPipeline = InPipeline;
	RefreshWorld();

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

void UCGCharacterVisibilitySetting::RestoreOriginalComponentStates()
{
	FCGRenderStateRestorer::RestoreComponents(RenderStateSnapshot);
	RenderStateSnapshot.World.Reset();
}

void UCGCharacterVisibilitySetting::CaptureOriginalStreamingStates(UWorld* World)
{
	FCGRenderStateRestorer::CaptureStreamingLevels(StreamingStateSnapshot, World);
}

void UCGCharacterVisibilitySetting::RestoreOriginalStreamingStates()
{
	FCGRenderStateRestorer::RestoreStreamingLevels(StreamingStateSnapshot);
}

void UCGCharacterVisibilitySetting::TeardownForPipelineImpl(UMoviePipeline* InPipeline)
{
	Super::TeardownForPipelineImpl(InPipeline);
	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}
	RestoreOriginalComponentStates();
	RestoreOriginalStreamingStates();
	Resolved.Reset();
	RenderWorld.Reset();
	CachedPipeline.Reset();
}
