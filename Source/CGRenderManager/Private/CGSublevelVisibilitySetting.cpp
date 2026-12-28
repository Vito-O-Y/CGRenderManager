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
#include "UObject/Package.h"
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
	FString NormalizeLevelName(const FString& InName)
	{
		const int32 TokenPos = InName.Find(TEXT("UEDPIE_"));
		if (TokenPos == INDEX_NONE)
		{
			return InName;
		}

		int32 Cursor = TokenPos + 7;
		while (Cursor < InName.Len() && FChar::IsDigit(InName[Cursor]))
		{
			++Cursor;
		}
		if (Cursor < InName.Len() && InName[Cursor] == TEXT('_'))
		{
			++Cursor;
		}
		return InName.Left(TokenPos) + InName.Mid(Cursor);
	}

	/** 去掉包短名前的 UEDPIE_<数字>_ 前缀：PIE 世界的流送对象指向的是内存包，磁盘上只有去掉前缀的真实资产。 */
	FString MakeDiskPackagePath(const FString& InPackagePath)
	{
		if (InPackagePath.IsEmpty())
		{
			return FString();
		}

		const FString LongDir = FPackageName::GetLongPackagePath(InPackagePath);
		FString ShortName = FPackageName::GetShortName(InPackagePath);
		int32 PrefixPos = ShortName.Find(TEXT("UEDPIE_"), ESearchCase::CaseSensitive, ESearchDir::FromStart);
		if (PrefixPos == 0)
		{
			int32 Cursor = 7;
			while (Cursor < ShortName.Len() && FChar::IsDigit(ShortName[Cursor]))
			{
				++Cursor;
			}
			if (Cursor < ShortName.Len() && ShortName[Cursor] == TEXT('_'))
			{
				++Cursor;
			}
			ShortName = ShortName.Mid(Cursor);
		}

		return LongDir.IsEmpty() ? ShortName : LongDir + TEXT("/") + ShortName;
	}

	/**
	 * 解析一个流送对象该指向哪个磁盘包：
	 * 优先用配置里记录的完整包路径，其次用旧对象路径去掉 PIE 前缀，最后按短名在磁盘 Content 里找一次。
	 * 路径都无效时返回空串，由调用方决定是否保留旧资产。
	 */
	FString ResolveStreamingWorldAssetPath(const FString& ConfigKey, const FString& OldPackagePath)
	{
		TArray<FString> Candidates;
		Candidates.Add(MakeDiskPackagePath(ConfigKey));
		Candidates.Add(MakeDiskPackagePath(OldPackagePath));

		for (const FString& Candidate : Candidates)
		{
			if (!Candidate.IsEmpty() && FPackageName::IsValidLongPackageName(Candidate) && FPackageName::DoesPackageExist(Candidate))
			{
				return Candidate;
			}
		}

		const FString ShortName = FPackageName::GetShortName(MakeDiskPackagePath(ConfigKey));
		if (!ShortName.IsEmpty())
		{
			FString Resolved;
			if (FPackageName::SearchForPackageOnDisk(ShortName, &Resolved) && !Resolved.IsEmpty() && FPackageName::DoesPackageExist(Resolved))
			{
				return Resolved;
			}
		}

		return FString();
	}
}

// ---------- 子关卡可见----------

UWorld* UCGSublevelVisibilitySetting::ResolveRenderWorld(UMoviePipeline* InPipeline) const
{
	return ResolveIsolationWorld(this, InPipeline);
}

void UCGSublevelVisibilitySetting::ApplyToWorld(UWorld* World) const
{
	// 只改 PIE/游戏世界：编辑器世界的流送开关一旦被改掉，会卸载编辑器里的子关卡，
	// 其演员随之销毁，Outliner/属性面板随后刷新时就会命中「演员世界为空」的断言。
	if (!World || !World->IsPlayInEditor())
	{
		return;
	}

	bool bChanged = false;
	for (ULevelStreaming* StreamingLevel : World->GetStreamingLevels())
	{
		if (!StreamingLevel)
		{
			continue;
		}

		const FString PackageName = StreamingLevel->GetWorldAssetPackageName();
		const FString ShortName = FPackageName::GetShortName(PackageName);
		bool bWanted = false;
		bool bFound = false;
		for (const TPair<FString, bool>& Pair : LevelVisibility)
		{
			if (Pair.Key == PackageName
				|| NormalizeLevelName(Pair.Key) == NormalizeLevelName(PackageName)
				|| NormalizeLevelName(FPackageName::GetShortName(Pair.Key)) == NormalizeLevelName(ShortName))
			{
				bWanted = Pair.Value;
				bFound = true;
				break;
			}
		}

		if (!bFound)
		{
			continue;
		}

		if (bWanted)
		{
			// 勾选：固定加载（关卡流送强制加载并可见）
			if (!StreamingLevel->ShouldBeLoaded())
			{
				StreamingLevel->SetShouldBeLoaded(true);
				bChanged = true;
			}
			if (!StreamingLevel->GetShouldBeVisibleFlag())
			{
				StreamingLevel->SetShouldBeVisible(true);
				bChanged = true;
			}
		}
		else
		{
			// 去掉勾选：不强制加载/可见，交给关卡流送（蓝图）控制
			if (StreamingLevel->GetShouldBeVisibleFlag())
			{
				StreamingLevel->SetShouldBeVisible(false);
				bChanged = true;
			}
			if (StreamingLevel->ShouldBeLoaded())
			{
				StreamingLevel->SetShouldBeLoaded(false);
				bChanged = true;
			}
		}

		
	}

	if (bChanged)
	{
		World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
	}
}

void UCGSublevelVisibilitySetting::ApplyStreamingMethods(UWorld* World)
{
	if (!World || !World->IsPlayInEditor())
	{
		return;
	}

	// 编辑器世界里已经加载的关卡不能被 PIE 世界复用，否则 PIE 结束时会把同一个 ULevel 的世界置空。
	UWorld* EditorWorld = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	auto EditorWorldHasLevel = [EditorWorld](const FString& PkgName) -> bool
	{
		if (!EditorWorld || PkgName.IsEmpty())
		{
			return false;
		}
		for (ULevel* L : EditorWorld->GetLevels())
		{
			if (L && L->GetPackage() && L->GetPackage()->GetName().Equals(PkgName, ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
		return false;
	};

	TArray<ULevelStreaming*> Levels = World->GetStreamingLevels();
	TSet<FString> MatchedKeys;
	TSet<FString> CreatedPaths;
	for (ULevelStreaming* Old : Levels)
	{
		if (!Old)
		{
			continue;
		}

		const FString PackageName = Old->GetWorldAssetPackageName();
		const FString ShortName = FPackageName::GetShortName(PackageName);
		bool bWanted = false;
		bool bFound = false;
		FString MatchedKey;
		for (const TPair<FString, bool>& Pair : LevelVisibility)
		{
			if (Pair.Key == PackageName
				|| NormalizeLevelName(Pair.Key) == NormalizeLevelName(PackageName)
				|| NormalizeLevelName(FPackageName::GetShortName(Pair.Key)) == NormalizeLevelName(ShortName))
			{
				bWanted = Pair.Value;
				bFound = true;
				MatchedKey = Pair.Key;
				break;
			}
		}

		if (!bFound)
		{
			continue;
		}

		MatchedKeys.Add(MatchedKey);

		UClass* TargetClass = bWanted
			? ULevelStreamingAlwaysLoaded::StaticClass()
			: ULevelStreamingDynamic::StaticClass();

		const FString OldPackagePath = Old->GetWorldAssetPackageName();
		// PIE 世界复制出来的流送对象指向内存包（UEDPIE_0_ 前缀），磁盘上并不存在。
		// 换成 AlwaysLoaded 后引擎按这个路径去加载必然失败，整个子关卡都不会出现（画面全黑）。
		// 所以只要旧对象带 PIE 前缀，就要解析成磁盘上真实存在的包路径后重建。
		// 但如果该级别已经加载在内存里（编辑器世界复制过来的），重建反而会重复加载一份，直接沿用。
		const bool bPiePackage = !MakeDiskPackagePath(OldPackagePath).Equals(OldPackagePath, ESearchCase::IgnoreCase);
		if (Old->GetLoadedLevel() != nullptr || (Old->IsA(TargetClass) && !bPiePackage))
		{
			continue;
		}

		// 渲染世界是从「编辑器世界」复制出来的时候，PIE 流送对象指向的 UEDPIE_0_ 包在内存里已经存在，
		// 它才是与编辑器关卡相互独立的副本。如果把它改指磁盘路径，PIE 世界会直接复用编辑器世界里的
		// 同一个 ULevel；PIE 结束清理世界时 RemoveFromWorld 把该 ULevel 的 OwningWorld 置空，
		// 编辑器世界里的关卡随之变成「世界为空」，点它的演员就会命中 AssetSelection.cpp:164 断言。
		// 所以只要 UEDPIE 包在内存里，就保留原流送对象，只由 ApplyToWorld 改加载/可见标志。
		if (bPiePackage && (FindPackage(nullptr, *OldPackagePath) != nullptr || EditorWorldHasLevel(MakeDiskPackagePath(OldPackagePath))))
		{
			UE_LOG(LogCGRenderManager, Log,
				TEXT("[CGRenderManager] 子关卡 \"%s\" 保留 PIE 内存副本（%s），不改指磁盘路径。"), *MatchedKey, *OldPackagePath);
			continue;
		}

		const FString DiskPath = ResolveStreamingWorldAssetPath(MatchedKey, OldPackagePath);
		if (DiskPath.IsEmpty())
		{
			continue;
		}

		// 换流送类只能重建对象，因此把原来这条子关卡上的层级设置一并带过去，
		// 否则优先级 / LOD / 变换 / 阻塞加载会丢失，只剩一个裸的 WorldAsset。
		ULevelStreaming* New = NewObject<ULevelStreaming>(World, TargetClass);
		New->SetWorldAsset(TSoftObjectPtr<UWorld>(FSoftObjectPath(DiskPath)));
		New->SetPriority(Old->GetPriority());
		New->SetLevelLODIndex(Old->GetLevelLODIndex());
		New->LevelTransform = Old->LevelTransform;
		New->bShouldBlockOnLoad = Old->bShouldBlockOnLoad;

		// 加载/可见状态先沿用原值，随后由 ApplyToWorld 按开关表修正，避免中途强制全开。
		New->SetShouldBeLoaded(Old->ShouldBeLoaded());
		New->SetShouldBeVisible(Old->GetShouldBeVisibleFlag());

		World->AddStreamingLevel(New);
		FCGRenderStateRestorer::TrackCreatedStreamingLevel(RenderStateSnapshot, New);
		World->RemoveStreamingLevel(Old);
	}

	// 兜底：勾选了、但渲染世界的流送列表里根本没有这条子关卡。
	// 这类子关卡通常由关卡蓝图在运行时创建（蓝图流送），编辑器没打开关卡时渲染世界从地图资产新建，
	// 初始化阶段它们还不存在；不主动加载的话，其演员在渲染世界里根本不存在，灯光层开关与隔离都无从谈起。
	// 扫描时已记录完整包路径，这里直接按包路径建一条 AlwaysLoaded 强制加载。
	for (const TPair<FString, bool>& Pair : LevelVisibility)
	{
		if (!Pair.Value || MatchedKeys.Contains(Pair.Key))
		{
			continue;
		}

		const FString DiskPath = ResolveStreamingWorldAssetPath(Pair.Key, FString());
		if (DiskPath.IsEmpty())
		{
			continue;
		}

		if (CreatedPaths.Contains(DiskPath))
		{
			continue;
		}

		ULevelStreamingAlwaysLoaded* Fallback = NewObject<ULevelStreamingAlwaysLoaded>(World);
		Fallback->SetWorldAsset(TSoftObjectPtr<UWorld>(FSoftObjectPath(DiskPath)));
		Fallback->SetShouldBeLoaded(true);
		Fallback->SetShouldBeVisible(true);
		World->AddStreamingLevel(Fallback);
		FCGRenderStateRestorer::TrackCreatedStreamingLevel(RenderStateSnapshot, Fallback);
		CreatedPaths.Add(DiskPath);

		UE_LOG(LogCGRenderManager, Log,
			TEXT("[CGRenderManager] 子关卡 \"%s\" 不在渲染世界的流送列表里，已按包路径 \"%s\" 兜底加载。"),
			*Pair.Key, *DiskPath);
	}

	World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
}

void UCGSublevelVisibilitySetting::CaptureStreamingState(UWorld* World)
{
	FCGRenderStateRestorer::CaptureStreamingLevels(RenderStateSnapshot, World);
}

void UCGSublevelVisibilitySetting::RestoreStreamingState()
{
	FCGRenderStateRestorer::RestoreStreamingLevels(RenderStateSnapshot);
}

void UCGSublevelVisibilitySetting::ClearStreamingSnapshot()
{
	RenderStateSnapshot.ResetStreamingStates();
	RenderStateSnapshot.World.Reset();
}

void UCGSublevelVisibilitySetting::RefreshWorld()
{
	UWorld* World = ResolveIsolationWorld(this, CachedPipeline.Get());
	if (!World)
	{
		if (RenderStateSnapshot.World.IsValid())
		{
			RestoreStreamingState();
			RenderWorld.Reset();
			UE_LOG(LogCGRenderManager, Log,
				TEXT("[CGRenderManager] 子关卡：PIE 世界不可用，已尽可能恢复原始流送状态。"));
		}
		return;
	}

	if (World != RenderWorld.Get())
	{
		if (RenderStateSnapshot.World.IsValid())
		{
			RestoreStreamingState();
		}
		CaptureStreamingState(World);
		RenderWorld = World;

		UE_LOG(LogCGRenderManager, Log,
			TEXT("[CGRenderManager] 子关卡：作用世界 = %s，配置 %d 条。"),
			*DescribeIsolationWorld(World), LevelVisibility.Num());

		ApplyStreamingMethods(World);

		UE_LOG(LogCGRenderManager, Log,
			TEXT("[CGRenderManager] 子关卡：流送关卡 %d 条。"), World->GetStreamingLevels().Num());
	}

	ApplyToWorld(World);
}

void UCGSublevelVisibilitySetting::SetupForPipelineImpl(UMoviePipeline* InPipeline)
{
	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}
	RestoreStreamingState();
	RenderWorld.Reset();
	Super::SetupForPipelineImpl(InPipeline);
	CachedPipeline = InPipeline;
	UE_LOG(LogCGRenderManager, Log,
		TEXT("[CGRenderManager] 子关卡设置：Setup，目标世界 = %s。"),
		*DescribeIsolationWorld(ResolveIsolationWorld(this, InPipeline)));
	RefreshWorld();

	TWeakObjectPtr<UCGSublevelVisibilitySetting> WeakThis(this);
	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(TEXT("CGRenderSublevels"), 0.0f, [WeakThis](float) -> bool
	{
		UCGSublevelVisibilitySetting* Self = WeakThis.Get();
		if (!Self)
		{
			return false;
		}
		Self->RefreshWorld();
		return true;
	});
}

void UCGSublevelVisibilitySetting::TeardownForPipelineImpl(UMoviePipeline* InPipeline)
{
	Super::TeardownForPipelineImpl(InPipeline);
	UE_LOG(LogCGRenderManager, Log,
		TEXT("[CGRenderManager] 子关卡设置：Teardown，退出世界 = %s。"),
		*DescribeIsolationWorld(RenderWorld.Get()));
	if (TickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}
	RestoreStreamingState();
	ClearStreamingSnapshot();
	RenderWorld.Reset();
	CachedPipeline.Reset();
}
