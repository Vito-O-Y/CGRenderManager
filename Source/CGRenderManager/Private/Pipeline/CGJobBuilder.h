#pragma once
#include "CoreMinimal.h"
#include "CGShotData.h"
#include "CGRenderSettingsData.h"
#include "CGLightingData.h"

class UMoviePipelineQueue;

struct FCGQueueJobRow
{
 FString Name;
 FString ShotNumber;
 FString LayerName;
 FString Status = TEXT("排队中");
 FLinearColor Color = FLinearColor(0.55f, 0.55f, 0.55f, 1.0f);
};

/** 将镜头/小队列/灯光层展开为原生 MRQ Jobs。 */
class FCGJobBuilder
{
public:
 static int32 BuildJobs(const TArray<TSharedPtr<FCGRenderManagerShot>>& Shots,
  const TMap<FString, TArray<FCGSmallQueue>>& LightingQueues,
  const FCGRenderSettings& Settings, UMoviePipelineQueue* Queue,
  TArray<FCGQueueJobRow>& OutRows);
};
