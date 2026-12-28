#pragma once

#include "CoreMinimal.h"
#include "CGLightingData.h"

/**
 * 灯光拆解数据领域管理器。
 * 负责按镜头组织小队列及其持久化；不依赖 Slate，不负责控件选择和刷新。
 */
class FCGLightingDataManager final
{
public:
	static bool Load(TMap<FString, TArray<FCGSmallQueue>>& InOutQueuesByShot);
	static bool Save(const TMap<FString, TArray<FCGSmallQueue>>& QueuesByShot);
	static void RemoveShotQueues(TMap<FString, TArray<FCGSmallQueue>>& InOutQueuesByShot, const FString& ShotNumber);
	static int32 AddQueue(TMap<FString, TArray<FCGSmallQueue>>& InOutQueuesByShot, const FString& ShotNumber);
	static bool RemoveQueue(TMap<FString, TArray<FCGSmallQueue>>& InOutQueuesByShot, const FString& ShotNumber, int32 QueueIndex, int32& OutSelectedIndex);
	static bool CopyQueue(TMap<FString, TArray<FCGSmallQueue>>& InOutQueuesByShot, const FString& ShotNumber, int32 QueueIndex, int32& OutSelectedIndex);
	static int32 MoveQueue(TMap<FString, TArray<FCGSmallQueue>>& InOutQueuesByShot, const FString& ShotNumber, int32 FromIndex, int32 ToIndex);
};
