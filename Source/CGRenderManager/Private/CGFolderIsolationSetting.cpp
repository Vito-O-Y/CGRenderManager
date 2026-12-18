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
	HiddenActors.Reset();
	ScannedActorCount = 0;
	ScannedLightActorCount = 0;
	TSet<FString> Unrecognized;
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
				// 诊断：路径里看起来有 _Light 却没被识别（结尾多空格、_Light1、_灯光 等），
				// 这类命名会让整个灯光层绕过隔离（表现为「全部灯光都渲染」）。
				if (!Folder.IsEmpty() && Folder.Contains(TEXT("_light"), ESearchCase::IgnoreCase) && Unrecognized.Num() < 5)
				{
					Unrecognized.Add(Folder);
				}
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
				Actor->SetActorHiddenInGame(true);
				HiddenActors.Add(Actor);
			}
		}
	}

	for (const FString& Bad : Unrecognized)
	{
		UE_LOG(LogCGRenderManager, Warning,
			TEXT("[CGRenderManager] 文件夹隔离：路径 \"%s\" 含 _Light 但未被识别为灯光层（要求 _Light 后面还有子文件夹段，或层文件夹本身以 _Light 结尾并挂在父 _Light 目录下）。"),
			*Bad);
	}
}

void UCGFolderIsolationSetting::RefreshWorld()
{
	UWorld* World = ResolveIsolationWorld(this, CachedPipeline.Get());
	if (!World)
	{
		if (!bLoggedNoWorld)
		{
			bLoggedNoWorld = true;
			UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 文件夹隔离：找不到渲染世界，隔离不会生效。"));
		}
		return;
	}
	bLoggedNoWorld = false;

	if (World != RenderWorld.Get())
	{
		RenderWorld = World;
		for (ULevelStreaming* StreamingLevel : World->GetStreamingLevels())
		{
			if (StreamingLevel && !StreamingLevel->IsLevelLoaded())
			{
				StreamingLevel->SetShouldBeLoaded(true);
			}
		}
		World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
		CollectHidden(World);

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

void UCGFolderIsolationSetting::SetupForPipelineImpl(UMoviePipeline* InPipeline)
{
	Super::SetupForPipelineImpl(InPipeline);
	CachedPipeline = InPipeline;
	UE_LOG(LogCGRenderManager, Log,
		TEXT("[CGRenderManager] 文件夹隔离：Setup，目标世界 = %s。"),
		*DescribeIsolationWorld(ResolveIsolationWorld(this, InPipeline)));
	RefreshWorld();

	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}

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

void UCGFolderIsolationSetting::TeardownForPipelineImpl(UMoviePipeline* InPipeline)
{
	Super::TeardownForPipelineImpl(InPipeline);
	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}
	int32 Restored = 0;
	for (const TWeakObjectPtr<AActor>& WeakActor : HiddenActors)
	{
		if (AActor* Actor = WeakActor.Get())
		{
			Actor->SetActorHiddenInGame(false);
			++Restored;
		}
	}
	UE_LOG(LogCGRenderManager, Log,
		TEXT("[CGRenderManager] 文件夹隔离：Teardown，退出世界 = %s，恢复可见 %d 个。"),
		*DescribeIsolationWorld(RenderWorld.Get()), Restored);
	HiddenActors.Reset();
	RenderWorld.Reset();
	CachedPipeline.Reset();
}
