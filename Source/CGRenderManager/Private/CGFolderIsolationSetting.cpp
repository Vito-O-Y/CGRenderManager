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
#include "CGLightingUtils.h"

#include "CGIsolationShared.h"
#include "Pipeline/State/CGRenderStateRestorer.h"

// ---------- 文件夹隔----------

UWorld* UCGFolderIsolationSetting::ResolveRenderWorld(UMoviePipeline* InPipeline) const
{
	return ResolveIsolationWorld(this, InPipeline);
}

void UCGFolderIsolationSetting::ApplyVisibility() const
{
	for (const TWeakObjectPtr<AActor>& WeakActor : HiddenActors)
	{
		if (AActor* Actor = WeakActor.Get())
		{
			if (!Actor->IsHidden())
			{
				Actor->SetActorHiddenInGame(true);
			}
		}
	}
}

void UCGFolderIsolationSetting::CollectHidden(UWorld* World)
{
	// HiddenActors is the current apply list; OriginalActorStates is deliberately retained
	// across rescans so an already-hidden actor is never mistaken for its original state.
	HiddenActors.Reset();
	ScannedActorCount = 0;
	ScannedLightActorCount = 0;
	if (!World || !World->IsPlayInEditor())
	{
		return;
	}

	for (ULevel* Level : World->GetLevels())
	{
		if (!Level)
		{
			continue;
		}
		for (AActor* Actor : Level->Actors)
		{
			if (!Actor || Actor->IsA<APostProcessVolume>())
			{
				continue;
			}

			++ScannedActorCount;

			// 只有「_Light/子文件夹」里的物件，或名字命中名字归类规则的灯光，才参与灯光层隔离；
			// 直接放在 _Light 根下（没有子文件夹）的物件不是灯光层，保持可见。
			const FString Folder = Actor->GetFolderPath().ToString();
			const bool bFolderLayer = IsLightLayerFolderPath(Folder);
			const bool bNameRuleLight = ActorMatchesAnyLightNameRule(Actor, LightNameRules);
			if (!bFolderLayer && !bNameRuleLight)
			{
				continue;
			}
			++ScannedLightActorCount;

			bool bHide = false;
			switch (Mode)
			{
			case ECGFolderIsolationMode::ColorAll:
				bHide = false;
				break;
			case ECGFolderIsolationMode::EmissiveNone:
				bHide = true;
				break;
			default:
				bHide = true;
				for (const FString& Target : TargetFolders)
				{
					if (Target.IsEmpty())
					{
						continue;
					}
					// 文件夹匹配照旧；名字命中「目标层」的前缀规则也算进这一层。
					if ((bFolderLayer && FolderMatchesTarget(Folder, Target))
						|| ActorMatchesLightNameRule(Actor, LightNameRules, Target))
					{
						bHide = false;
						break;
					}
				}
				break;
			}

			if (bHide)
			{
				FCGRenderStateRestorer::CaptureActor(RenderStateSnapshot, Actor);
				Actor->SetActorHiddenInGame(true);
				HiddenActors.Add(Actor);
			}
		}
	}

}

void UCGFolderIsolationSetting::RefreshWorld()
{
	UWorld* World = ResolveIsolationWorld(this, CachedPipeline.Get());
	if (!World)
	{
		if (RenderWorld.IsValid())
		{
			if (UWorld* PreviousWorld = RenderWorld.Get())
			{
				PreviousWorld->RemoveOnActorSpawnedHandler(ActorSpawnedHandle);
			}
			ActorSpawnedHandle.Reset();
			RestoreOriginalActorStates();
			RestoreOriginalStreamingStates();
			RenderWorld.Reset();
		}
		return;
	}

	if (World != RenderWorld.Get())
	{
		if (UWorld* PreviousWorld = RenderWorld.Get())
		{
			PreviousWorld->RemoveOnActorSpawnedHandler(ActorSpawnedHandle);
		}
		RestoreOriginalActorStates();
		RestoreOriginalStreamingStates();
		ActorSpawnedHandle.Reset();
		RenderWorld = World;
		CaptureOriginalStreamingStates(World);
		for (ULevelStreaming* StreamingLevel : World->GetStreamingLevels())
		{
			if (StreamingLevel && !StreamingLevel->IsLevelLoaded())
			{
				StreamingLevel->SetShouldBeLoaded(true);
			}
		}
		World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
		CollectHidden(World);

		// Sequencer 的 Spawnable 演员（例如挂在角色组件上的灯）在世界初始化之后才生成。
		// 绑定生成回调：新演员一出现就重收集并隐藏，不等 60 tick 的周期重扫，避免渲染开头漏出几帧。
		ActorSpawnedHandle = World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &UCGFolderIsolationSetting::HandleActorSpawned));

		LastLoggedHiddenCount = HiddenActors.Num();
		UE_LOG(LogCGRenderManager, Log,
			TEXT("[CGRenderManager] 文件夹隔离：作用世界 = %s，关卡 %d，演员 %d（其中 _Light 子层 %d），目标 [%s]，名字规则 %d 条，隐藏 %d 个。"),
			*DescribeIsolationWorld(World), World->GetLevels().Num(), ScannedActorCount, ScannedLightActorCount,
			*FString::Join(TargetFolders, TEXT(",")), LightNameRules.Num(), HiddenActors.Num());
	}
	else if (HiddenActors.Num() == 0 || (++CollectTickCounter % 60) == 0)
	{
		// 子关卡/演员可能稍后才加载：周期性重新收集，避免漏隐藏。
		CollectHidden(World);

		if (HiddenActors.Num() != LastLoggedHiddenCount)
		{
			LastLoggedHiddenCount = HiddenActors.Num();
			UE_LOG(LogCGRenderManager, Log,
				TEXT("[CGRenderManager] 文件夹隔离：隐藏数量更新为 %d 个（目标 [%s]）。"),
				HiddenActors.Num(), *FString::Join(TargetFolders, TEXT(",")));
		}
	}

	ApplyVisibility();
}

void UCGFolderIsolationSetting::HandleActorSpawned(AActor* SpawnedActor)
{
	UWorld* World = RenderWorld.Get();
	if (!World || !SpawnedActor)
	{
		return;
	}

	// 新生成的演员可能参与灯光层隔离（如 Sequencer Spawnable 的灯）：立即重收集并套用隐藏，
	// 不能等 RefreshWorld 的 60 tick 周期重扫——那段窗口会让它漏进渲染的头几帧。
	CollectHidden(World);
	ApplyVisibility();

	if (HiddenActors.Num() != LastLoggedHiddenCount)
	{
		LastLoggedHiddenCount = HiddenActors.Num();
		UE_LOG(LogCGRenderManager, Log,
			TEXT("[CGRenderManager] 文件夹隔离：新演员 %s 生成，立即重收集，隐藏 %d 个（目标 [%s]）。"),
			*SpawnedActor->GetActorLabel(), HiddenActors.Num(), *FString::Join(TargetFolders, TEXT(",")));
	}
}

void UCGFolderIsolationSetting::SetupForPipelineImpl(UMoviePipeline* InPipeline)
{
	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}
	if (UWorld* PreviousWorld = RenderWorld.Get())
	{
		PreviousWorld->RemoveOnActorSpawnedHandler(ActorSpawnedHandle);
	}
	ActorSpawnedHandle.Reset();
	RestoreOriginalActorStates();
	RestoreOriginalStreamingStates();
	RenderStateSnapshot.ResetAll();
	StreamingStateSnapshot.ResetAll();
	RenderWorld.Reset();
	CollectTickCounter = 0;
	LastLoggedHiddenCount = -1;
	Super::SetupForPipelineImpl(InPipeline);
	CachedPipeline = InPipeline;
	UE_LOG(LogCGRenderManager, Log,
		TEXT("[CGRenderManager] 文件夹隔离：Setup，目标世界 = %s。"),
		*DescribeIsolationWorld(ResolveIsolationWorld(this, InPipeline)));
	RefreshWorld();

	TWeakObjectPtr<UCGFolderIsolationSetting> WeakThis(this);
	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(TEXT("CGRenderFolderIso"), 0.0f, [WeakThis](float) -> bool
	{
		UCGFolderIsolationSetting* Self = WeakThis.Get();
		if (!Self)
		{
			return false;
		}
		Self->RefreshWorld();
		return true;
	});
}

void UCGFolderIsolationSetting::RestoreOriginalActorStates()
{
	const int32 Restored = FCGRenderStateRestorer::RestoreActors(RenderStateSnapshot);
	RenderStateSnapshot.World.Reset();
	UE_LOG(LogCGRenderManager, Log, TEXT("[CGRenderManager] 文件夹隔离：恢复原始 Actor 隐藏状态 %d 个。"), Restored);
	HiddenActors.Reset();
}

void UCGFolderIsolationSetting::CaptureOriginalStreamingStates(UWorld* World)
{
	FCGRenderStateRestorer::CaptureStreamingLevels(StreamingStateSnapshot, World);
}

void UCGFolderIsolationSetting::RestoreOriginalStreamingStates()
{
	FCGRenderStateRestorer::RestoreStreamingLevels(StreamingStateSnapshot);
}

void UCGFolderIsolationSetting::TeardownForPipelineImpl(UMoviePipeline* InPipeline)
{
	Super::TeardownForPipelineImpl(InPipeline);
	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}
	UE_LOG(LogCGRenderManager, Log,
		TEXT("[CGRenderManager] 文件夹隔离：Teardown，退出世界 = %s。"),
		*DescribeIsolationWorld(RenderWorld.Get()));
	if (UWorld* World = RenderWorld.Get())
	{
		World->RemoveOnActorSpawnedHandler(ActorSpawnedHandle);
	}
	ActorSpawnedHandle.Reset();
	RestoreOriginalActorStates();
	RestoreOriginalStreamingStates();
	HiddenActors.Reset();
	RenderWorld.Reset();
	CachedPipeline.Reset();
}
