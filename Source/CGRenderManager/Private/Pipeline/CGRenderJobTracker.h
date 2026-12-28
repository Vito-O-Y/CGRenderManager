#pragma once
#include "CoreMinimal.h"
#include "Pipeline/CGJobBuilder.h"

/** 纯数据状态追踪：不持有 Slate 控件，也不依赖主窗口。 */
class FCGRenderJobTracker
{
public:
 static void MarkStarted(TArray<FCGQueueJobRow>& Rows, const FString& JobName);
 static void MarkFinished(TArray<FCGQueueJobRow>& Rows, const FString& JobName, bool bSuccess);
 static void MarkExecutorFinished(TArray<FCGQueueJobRow>& Rows, bool bSuccess);
 static TSet<FString> CollectFailedNames(const TArray<FCGQueueJobRow>& Rows);
 static void PrepareFailedRowsForRetry(TArray<FCGQueueJobRow>& Rows);
};
