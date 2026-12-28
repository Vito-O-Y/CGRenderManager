#pragma once

#include "CoreMinimal.h"
#include "CGLightingData.h"
#include "CGRenderSettingsData.h"

class UWorld;
class ULevelSequence;

/**
 * 关卡、灯光文件夹和 Sequencer 角色扫描器。
 * 只处理输入场景与队列数据，不依赖 Slate 或 SCGMainWindow。
 */
class FCGLightingScanner final
{
public:
	struct FScanResult
	{
		ULevelSequence* Sequence = nullptr;
		UWorld* ContextWorld = nullptr;
		TArray<FCGActorState> Actors;
		int32 BindingCount = 0;
		int32 SkippedCameras = 0;
		int32 SkippedDeactivated = 0;
		TArray<FString> UnresolvedBindingNames;
	};

	static void ScanSublevelsAndFolders(UWorld* SceneWorld, FCGSmallQueue& Queue, ECGQueueTemplate Template, bool bAutoCreateNameRules);
	static FScanResult ScanActors(ULevelSequence* Sequence, UWorld* ContextWorld);
	static void SyncActorStates(FCGSmallQueue& Queue, ECGQueueTemplate Template, const TArray<FCGActorState>& ScannedActors);

private:
	static void CollectBoundActors(FScanResult& Context);
};
