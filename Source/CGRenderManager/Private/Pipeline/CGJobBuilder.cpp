#include "Pipeline/CGJobBuilder.h"
#include "Pipeline/CGConfigAssembler.h"
#include "CGLog.h"
#include "CGTemplateUtils.h"
#include "MoviePipelineQueue.h"
// UMoviePipelineExecutorJob is declared by MoviePipelineQueue.h in UE 5.5+.
#include "MoviePipelinePrimaryConfig.h"

int32 FCGJobBuilder::BuildJobs(const TArray<TSharedPtr<FCGRenderManagerShot>>& Shots,
 const TMap<FString, TArray<FCGSmallQueue>>& LightingQueues,
 const FCGRenderSettings& Settings, UMoviePipelineQueue* Queue,
 TArray<FCGQueueJobRow>& OutRows)
{
 if (!Queue) return 0;
	Queue->DeleteAllJobs();
	OutRows.Reset();

	int32 JobCount = 0;
	for (const TSharedPtr<FCGRenderManagerShot>& Shot : Shots)
	{
		if (!Shot.IsValid() || !Shot->bEnabled)
		{
			continue;
		}

		const TArray<FCGSmallQueue>* Queues = LightingQueues.Find(Shot->ShotNumber);
		if (!Queues)
		{
			continue;
		}

		for (const FCGSmallQueue& SmallQueue : *Queues)
		{
			if (!SmallQueue.bEnabled)
			{
				continue;
			}

			const bool bAOVQueue = IsAOVTemplate(SmallQueue.Template);
			const bool bIDQueue = IsIDTemplate(SmallQueue.Template);

			// AOV / ID 使用各自的隔离数据，不回退 Lumen/路径追踪或普通灯光层的开关。
			const TArray<FCGLightFolderState>& QueueLightFolders = bAOVQueue ? SmallQueue.AOVLightFolders : (bIDQueue ? SmallQueue.IDLightFolders : SmallQueue.LightFolders);

			for (const FCGLightFolderState& LightFolder : QueueLightFolders)
			{
				// 未勾选或空文件夹（扫描到 0 个 Actor）不渲染。
				if (!LightFolder.bEnabled || LightFolder.ActorCount == 0)
				{
					continue;
				}

				UMoviePipelineExecutorJob* Job = Queue->AllocateNewJob(UMoviePipelineExecutorJob::StaticClass());
				if (!Job)
				{
					continue;
				}

				Job->JobName = FString::Printf(TEXT("%s_%s_%s"), *Shot->ShotNumber, *SmallQueue.QueueName, *LightFolder.FolderName);
				Job->UserData = bAOVQueue ? FString() : LightFolder.FolderName;
				Job->Sequence = SmallQueue.Sequence.ToSoftObjectPath();
				Job->Map = SmallQueue.Level.ToSoftObjectPath();

				UMoviePipelinePrimaryConfig* TemplateConfig = FCGConfigAssembler::MakeJobTemplateConfig(Settings, SmallQueue.Template);
				if (!TemplateConfig)
				{
					// 模板未配置：回收该 Job，避免队列里留下无法渲染的空配置条目。
					Queue->DeleteJob(Job);
					continue;
				}
				Job->SetConfiguration(TemplateConfig);

				UMoviePipelinePrimaryConfig* Config = Job->GetConfiguration();
				if (!Config)
				{
					// 配置复制失败：同样回收，不让残 Job 进入渲染队列。
					Queue->DeleteJob(Job);
					continue;
				}

				if (bAOVQueue)
				{
					FCGConfigAssembler::ApplyObjectIdTypeSetting(Config, SmallQueue.AOVIdType);
				}
				else if (bIDQueue)
				{
					FCGConfigAssembler::ApplyObjectIdTypeSetting(Config, SmallQueue.IDIdType);
				}
				FCGConfigAssembler::ApplyIsolationSettings(Config, SmallQueue, LightFolder);
				FCGConfigAssembler::ApplyEmissiveSetting(Config, SmallQueue, LightFolder);
				const bool bFogHoldoutActive = FCGConfigAssembler::ApplyFogHoldoutSetting(Config, SmallQueue, LightFolder);
				FCGConfigAssembler::ApplyAccumulatorAlpha(Config, SmallQueue, bFogHoldoutActive);
				FCGConfigAssembler::ApplyOutputSettings(Config, Settings, Shot, SmallQueue, LightFolder);

				// Job 归属在生成时就记录下来，避免后续按名字前缀反推（Shot001 会串到 Shot0010）。
				FCGQueueJobRow Row;
				Row.Name = Job->JobName;
				Row.ShotNumber = Shot->ShotNumber;
				Row.LayerName = FString::Printf(TEXT("%s_%s"), *SmallQueue.QueueName, *LightFolder.FolderName);
				OutRows.Add(Row);

				++JobCount;
			}
		}
	}

 return JobCount;
}
