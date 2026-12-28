#include "Pipeline/CGPreflight.h"

#include "CGTemplateUtils.h"
#include "Pipeline/CGConfigAssembler.h"

namespace
{
	const TCHAR* TemplateLabel(ECGQueueTemplate Template)
	{
		switch (Template)
		{
		case ECGQueueTemplate::Lumen:
			return TEXT("Lumen");
		case ECGQueueTemplate::PathTracing:
			return TEXT("路径追踪");
		case ECGQueueTemplate::AOV:
			return TEXT("AOV");
		case ECGQueueTemplate::ID:
			return TEXT("ID");
		default:
			return TEXT("未知模板");
		}
	}

	FString ShotLabel(const FCGRenderManagerShot& Shot)
	{
		return Shot.ShotNumber.IsEmpty() ? FString(TEXT("未命名镜头")) : Shot.ShotNumber;
	}

	FString QueueLabel(const FCGSmallQueue& Queue)
	{
		return Queue.QueueName.IsEmpty() ? FString(TEXT("未命名小队列")) : Queue.QueueName;
	}

	void AddIssue(FCGPreflightReport& Report, ECGPreflightSeverity Severity, ECGPreflightAction Action,
		const TCHAR* IssueName, const FString& Detail, int32 ShotIndex = INDEX_NONE, int32 QueueIndex = INDEX_NONE)
	{
		FCGPreflightIssue Issue;
		Issue.Severity = Severity;
		Issue.Action = Action;
		Issue.IssueName = IssueName;
		Issue.Detail = Detail;
		Issue.ShotIndex = ShotIndex;
		Issue.QueueIndex = QueueIndex;
		Report.Issues.Add(MoveTemp(Issue));
	}
}

int32 FCGPreflightReport::GetWarningCount() const
{
	int32 Count = 0;
	for (const FCGPreflightIssue& Issue : Issues)
	{
		if (Issue.Severity == ECGPreflightSeverity::Warning)
		{
			++Count;
		}
	}
	return Count;
}

int32 FCGPreflightReport::GetInfoCount() const
{
	int32 Count = 0;
	for (const FCGPreflightIssue& Issue : Issues)
	{
		if (Issue.Severity == ECGPreflightSeverity::Info)
		{
			++Count;
		}
	}
	return Count;
}

FCGPreflightReport FCGRenderPreflight::Run(
	const TArray<TSharedPtr<FCGRenderManagerShot>>& Shots,
	const TMap<FString, TArray<FCGSmallQueue>>& LightingQueues,
	const FCGRenderSettings& Settings)
{
	FCGPreflightReport Report;
	TArray<FCGPreflightIssue> TemplateIssues;
	TArray<FCGPreflightIssue> QueueIssues;
	TArray<FCGPreflightIssue> LayerIssues;
	int32 EnabledShotCount = 0;

	for (int32 ShotIndex = 0; ShotIndex < Shots.Num(); ++ShotIndex)
	{
		const TSharedPtr<FCGRenderManagerShot>& Shot = Shots[ShotIndex];
		if (!Shot.IsValid() || !Shot->bEnabled)
		{
			continue;
		}
		++EnabledShotCount;

		const TArray<FCGSmallQueue>* Queues = LightingQueues.Find(Shot->ShotNumber);
		bool bHasEnabledQueue = false;

		for (int32 QueueIndex = 0; Queues && QueueIndex < Queues->Num(); ++QueueIndex)
		{
			const FCGSmallQueue& Queue = (*Queues)[QueueIndex];
			if (!Queue.bEnabled)
			{
				continue;
			}
			bHasEnabledQueue = true;

			// 渲染预设：按 Job 生成时相同的加载方式判断，避免“路径有值但资产已失效”被漏掉。
			const int32 TemplateIndex = static_cast<int32>(Queue.Template);
			const bool bHasTemplateEntry = Settings.Templates.IsValidIndex(TemplateIndex);
			const bool bSpecified = bHasTemplateEntry && !Settings.Templates[TemplateIndex].SourceConfigPath.IsEmpty();
			const bool bLoadable = bSpecified
				&& FCGConfigAssembler::MakeJobTemplateConfig(Settings, Queue.Template) != nullptr;
			if (!bLoadable)
			{
				FCGPreflightIssue& Issue = TemplateIssues.AddDefaulted_GetRef();
				Issue.Severity = ECGPreflightSeverity::Warning;
				Issue.Action = ECGPreflightAction::RenderSettings;
				Issue.IssueName = TEXT("小队列内渲染预设缺少");
				Issue.Detail = FString::Printf(TEXT("%s · %s：%s 主配置资产%s"),
					*ShotLabel(*Shot), *QueueLabel(Queue), TemplateLabel(Queue.Template),
					bSpecified ? TEXT("无法加载") : TEXT("未指定"));
				Issue.ShotIndex = ShotIndex;
				Issue.QueueIndex = QueueIndex;
			}

			// 灯光层：与 CGJobBuilder 相同，使用模板对应的独立数据，且仅启用且包含 Actor 的层可渲染。
			const bool bAOVQueue = IsAOVTemplate(Queue.Template);
			const bool bIDQueue = IsIDTemplate(Queue.Template);
			const TArray<FCGLightFolderState>& LightFolders = bAOVQueue
				? Queue.AOVLightFolders
				: (bIDQueue ? Queue.IDLightFolders : Queue.LightFolders);
			bool bHasRenderableLayer = false;
			for (const FCGLightFolderState& LightFolder : LightFolders)
			{
				if (LightFolder.bEnabled && LightFolder.ActorCount != 0)
				{
					bHasRenderableLayer = true;
					break;
				}
			}
			if (!bHasRenderableLayer)
			{
				FCGPreflightIssue& Issue = LayerIssues.AddDefaulted_GetRef();
				Issue.Severity = ECGPreflightSeverity::Warning;
				Issue.Action = ECGPreflightAction::LightingLayers;
				Issue.IssueName = TEXT("缺少可渲染灯光层");
				Issue.Detail = FString::Printf(TEXT("%s · %s：没有可渲染的灯光层（需勾选且包含 Actor）"),
					*ShotLabel(*Shot), *QueueLabel(Queue));
				Issue.ShotIndex = ShotIndex;
				Issue.QueueIndex = QueueIndex;
			}
		}

		if (!bHasEnabledQueue)
		{
			FCGPreflightIssue& Issue = QueueIssues.AddDefaulted_GetRef();
			Issue.Severity = ECGPreflightSeverity::Warning;
			Issue.Action = ECGPreflightAction::LightingQueues;
			Issue.IssueName = TEXT("缺少可渲染小队列");
			Issue.Detail = FString::Printf(TEXT("%s：没有勾选任何小队列"), *ShotLabel(*Shot));
			Issue.ShotIndex = ShotIndex;
		}
	}

	// 先列预设，再列镜头 / 小队列 / 灯光层范围问题，与预检项的说明顺序一致。
	Report.Issues.Append(MoveTemp(TemplateIssues));
	if (EnabledShotCount == 0)
	{
		AddIssue(Report, ECGPreflightSeverity::Warning, ECGPreflightAction::LightingShots,
			TEXT("缺少可渲染镜头"), TEXT("当前没有勾选任何镜头"));
	}
	Report.Issues.Append(MoveTemp(QueueIssues));
	Report.Issues.Append(MoveTemp(LayerIssues));

	if (Settings.Output.bHalfResolution)
	{
		AddIssue(Report, ECGPreflightSeverity::Info, ECGPreflightAction::OutputSettings,
			TEXT("当前为半尺寸"), TEXT("输出设置已勾选半尺寸，渲染分辨率将减半"));
	}

	return Report;
}
