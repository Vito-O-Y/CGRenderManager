#include "Pipeline/CGRenderExecutor.h"
#include "Editor.h"
#include "MoviePipelineQueue.h"
#include "MoviePipelineQueueSubsystem.h"
// UMoviePipelineExecutorJob is declared by MoviePipelineQueue.h in UE 5.5+.
#include "MoviePipelinePIEExecutor.h"

UMoviePipelineQueueSubsystem* FCGRenderExecutor::GetQueueSubsystem()
{
 return GEditor ? GEditor->GetEditorSubsystem<UMoviePipelineQueueSubsystem>() : nullptr;
}
UMoviePipelineQueue* FCGRenderExecutor::GetQueue()
{
 UMoviePipelineQueueSubsystem* Subsystem = GetQueueSubsystem(); return Subsystem ? Subsystem->GetQueue() : nullptr;
}
bool FCGRenderExecutor::IsRenderInProgress()
{
 const UMoviePipelineQueueSubsystem* Subsystem = GetQueueSubsystem();
 // ActiveExecutor 在 finalize/收尾阶段仍保持有效，必须继续阻止队列重建。
 return Subsystem && Subsystem->GetActiveExecutor() != nullptr;
}
UMoviePipelineExecutorBase* FCGRenderExecutor::StartQueue()
{
 UMoviePipelineQueueSubsystem* Subsystem = GetQueueSubsystem();
 return Subsystem ? Subsystem->RenderQueueWithExecutor(UMoviePipelinePIEExecutor::StaticClass()) : nullptr;
}
bool FCGRenderExecutor::RetainFailedJobs(UMoviePipelineQueue* Queue, const TSet<FString>& FailedNames)
{
 if (!Queue || FailedNames.Num() == 0) return false;
 TArray<UMoviePipelineExecutorJob*> Jobs = Queue->GetJobs();
 for (UMoviePipelineExecutorJob* Job : Jobs) if (Job && !FailedNames.Contains(Job->JobName)) Queue->DeleteJob(Job);
 return true;
}
