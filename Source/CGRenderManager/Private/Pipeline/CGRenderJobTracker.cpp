#include "Pipeline/CGRenderJobTracker.h"

void FCGRenderJobTracker::MarkStarted(TArray<FCGQueueJobRow>& Rows, const FString& JobName)
{
 for (FCGQueueJobRow& Row : Rows) if (Row.Name == JobName) { Row.Status = TEXT("渲染中"); Row.Color = FLinearColor(0.3f, 0.6f, 1.0f, 1.0f); }
}
void FCGRenderJobTracker::MarkFinished(TArray<FCGQueueJobRow>& Rows, const FString& JobName, bool bSuccess)
{
 for (FCGQueueJobRow& Row : Rows) if (Row.Name == JobName) { Row.Status = bSuccess ? TEXT("渲染完成") : TEXT("渲染失败"); Row.Color = bSuccess ? FLinearColor(0.35f, 0.85f, 0.35f, 1.0f) : FLinearColor(0.95f, 0.3f, 0.3f, 1.0f); }
}
void FCGRenderJobTracker::MarkExecutorFinished(TArray<FCGQueueJobRow>& Rows, bool bSuccess)
{
 if (!bSuccess) for (FCGQueueJobRow& Row : Rows) if (Row.Status != TEXT("渲染完成")) { Row.Status = TEXT("渲染失败"); Row.Color = FLinearColor(0.95f, 0.3f, 0.3f, 1.0f); }
}
TSet<FString> FCGRenderJobTracker::CollectFailedNames(const TArray<FCGQueueJobRow>& Rows)
{
 TSet<FString> Names; for (const FCGQueueJobRow& Row : Rows) if (Row.Status == TEXT("渲染失败")) Names.Add(Row.Name); return Names;
}
void FCGRenderJobTracker::PrepareFailedRowsForRetry(TArray<FCGQueueJobRow>& Rows)
{
 Rows.RemoveAll([](const FCGQueueJobRow& Row) { return Row.Status != TEXT("渲染失败"); });
 for (FCGQueueJobRow& Row : Rows) { Row.Status = TEXT("排队中"); Row.Color = FLinearColor(0.55f, 0.55f, 0.55f, 1.0f); }
}
