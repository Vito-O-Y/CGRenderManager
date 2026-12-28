#pragma once
#include "CoreMinimal.h"
class UMoviePipelineQueue;
class UMoviePipelineQueueSubsystem;
class UMoviePipelineExecutorBase;

/** 原生 MRQ 队列访问与执行服务；不依赖 Slate。 */
class FCGRenderExecutor
{
public:
 static UMoviePipelineQueueSubsystem* GetQueueSubsystem();
 static UMoviePipelineQueue* GetQueue();
 static bool IsRenderInProgress();
 static UMoviePipelineExecutorBase* StartQueue();
 static bool RetainFailedJobs(UMoviePipelineQueue* Queue, const TSet<FString>& FailedNames);
};
