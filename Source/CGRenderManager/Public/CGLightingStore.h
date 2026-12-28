#pragma once

#include "CoreMinimal.h"
#include "CGLightingData.h"

/**
 * 灯光拆解数据持久化。
 * 路径：<Project>/Config/CGRenderManager/LightingData.json
 * 结构：{ "shots": [ { "shotNumber": "...", "queues": [ ... ] } ] }
 */
class FCGLightingStore
{
public:
	static FString GetPath();

	static bool Load(TMap<FString, TArray<FCGSmallQueue>>& OutQueuesByShot);

	static bool Save(const TMap<FString, TArray<FCGSmallQueue>>& QueuesByShot);
};
