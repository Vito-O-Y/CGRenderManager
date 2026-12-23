#include "SCGMainWindow.h"

#include "SCGUIIncludes.h"
#include "MoviePipelineDeferredPasses.h"

#define LOCTEXT_NAMESPACE "SCGMainWindow"

namespace
{
	FSlateFontInfo GetSubmitButtonFont()
	{
		return FCGUIStyle::Get().GetWidgetStyle<FTextBlockStyle>(FName(TEXT("CG.ButtonText"))).Font;
	}

	FName SubmitStatusBrushName(const FString& Status)
	{
		if (Status == TEXT("渲染完成"))
		{
			return FName(TEXT("CG.Pill.Success"));
		}
		if (Status == TEXT("渲染失败"))
		{
			return FName(TEXT("CG.Pill.Danger"));
		}
		if (Status == TEXT("渲染中"))
		{
			return FName(TEXT("CG.Pill.Info"));
		}
		return FName(TEXT("CG.Pill.Neutral"));
	}

	FLinearColor SubmitStatusTextColor(const FString& Status)
	{
		if (Status == TEXT("渲染完成"))
		{
			return FCGUIStyle::ColorSuccessText();
		}
		if (Status == TEXT("渲染失败"))
		{
			return FCGUIStyle::ColorDangerText();
		}
		if (Status == TEXT("渲染中"))
		{
			return FCGUIStyle::ColorInfoText();
		}
		return FCGUIStyle::ColorTextSecondary();
	}

	const TCHAR* SubmitStatusGlyph(const FString& Status)
	{
		if (Status == TEXT("渲染完成"))
		{
			return TEXT("✓");
		}
		if (Status == TEXT("渲染失败"))
		{
			return TEXT("×");
		}
		if (Status == TEXT("渲染中"))
		{
			return TEXT("●");
		}
		return TEXT("•");
	}

	/** 提交前预检项：对应同一次提交时日志里会出现的警告，定位到具体镜头 / 小队列。 */
	struct FCGSubmitPreflightIssue
	{
		FText Title;
		FString Detail;
		FText Action;
		int32 ShotIndex = INDEX_NONE;
		int32 QueueIndex = INDEX_NONE;
		bool bOpenRenderSettings = false;
	};
}

FString SCGMainWindow::ResolveBaseOutputDir() const
{
	FString Base = RenderSettings.Output.OutputRoot;
	if (Base.IsEmpty())
	{
		Base = FPaths::Combine(FPaths::ProjectDir(), TEXT("Render"));
	}
	else if (FPaths::IsRelative(Base))
	{
		Base = FPaths::Combine(FPaths::ProjectDir(), Base);
	}
	return Base;
}

TSharedRef<SWidget> SCGMainWindow::MakeSubmitPage()
{
	const FSlateFontInfo ButtonFont = GetSubmitButtonFont();

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakePageHeader(
				LOCTEXT("RenderQueueTitle", "提交渲染"),
				LOCTEXT("SubmitPageSubtitle", "检查任务状态，确认后提交到 MRQ；已完成项不会重复执行"))
		]
		+ SVerticalBox::Slot().FillHeight(1.0f).Padding(0.0f, 14.0f, 0.0f, 0.0f)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
			.Padding(FMargin(14.0f, 12.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(LOCTEXT("SubmitListTitle", "任务清单 / 执行状态"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
						.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(SBorder)
						.BorderImage(FCGUIStyle::Get().GetBrush("CG.Pill.Neutral"))
						.Padding(FMargin(8.0f, 2.0f))
						[
							SAssignNew(SubmitCountText, STextBlock)
							.Text(LOCTEXT("SubmitCountInitial", "共 0 项"))
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
							.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SNew(SSpacer)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(SButton)
						.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Primary"))
						.ToolTipText(LOCTEXT("SubmitQueueTip", "清空 MRQ 队列、按勾选项生成 Job 并开始渲染；渲染进行中不可用"))
						.IsEnabled_Lambda([this]() { return !IsRenderInProgress(); })
						.OnClicked(this, &SCGMainWindow::OnGenerateMRQJobs)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text(LOCTEXT("SubmitQueue", "提交队列"))
								.Font(ButtonFont)
								.ColorAndOpacity(FSlateColor(FLinearColor::White))
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
							[
								SNew(SBox).HeightOverride(19.0f)
								[
									SNew(SBorder)
									.BorderImage(FCGUIStyle::Get().GetBrush("CG.Submit.Keycap"))
									.Padding(FMargin(5.0f, 0.0f))
									.HAlign(HAlign_Center)
									.VAlign(VAlign_Center)
									[
										SNew(STextBlock)
										.Text(FText::FromString(TEXT("F12")))
										.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.SmallBold"))
										.ColorAndOpacity(FLinearColor(FColor(242, 248, 255)))
									]
								]
							]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(SButton)
						.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Primary"))
						.ToolTipText(LOCTEXT("RetryFailedTip", "只保留失败的 Job 重新渲染；渲染进行中不可用"))
						.IsEnabled_Lambda([this]() { return !IsRenderInProgress(); })
						.OnClicked(this, &SCGMainWindow::OnRetryFailedJobs)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 4.0f, 0.0f)
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("↻")))
								.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
								.ColorAndOpacity(FSlateColor(FLinearColor::White))
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text(LOCTEXT("RetryFailed", "重试失败"))
								.Font(ButtonFont)
								.ColorAndOpacity(FSlateColor(FLinearColor::White))
							]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(SButton)
						.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Primary"))
						.OnClicked(this, &SCGMainWindow::OnOpenMovieRenderQueue)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text(LOCTEXT("OpenMovieRenderQueue", "打开 MRQ 队列"))
								.Font(ButtonFont)
								.ColorAndOpacity(FSlateColor(FLinearColor::White))
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(5.0f, 0.0f, 0.0f, 0.0f)
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("↗")))
								.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
								.ColorAndOpacity(FSlateColor(FLinearColor::White))
							]
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SAssignNew(SubmitPreflightBox, SVerticalBox)
				]
				+ SVerticalBox::Slot().FillHeight(1.0f)
				[
					SNew(SBorder)
					.BorderImage(FCGUIStyle::Get().GetBrush("CG.Submit.ListPanel"))
					.Padding(FMargin(8.0f))
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot()
						[ SAssignNew(SubmitList, SVerticalBox) ]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(2.0f, 8.0f, 2.0f, 0.0f)
				[
					SAssignNew(SubmitRetryScope, SHorizontalBox)
					.Visibility(EVisibility::Collapsed)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(14.0f).HeightOverride(14.0f)
						[
							SNew(SBorder)
							.BorderImage(FCGUIStyle::Get().GetBrush("CG.Submit.InfoBadge"))
							.Padding(FMargin(0.0f))
							.HAlign(HAlign_Center)
							.VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("i")))
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
								.ColorAndOpacity(FCGUIStyle::ColorInfoText())
							]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("SubmitRetryScopeLabel", "重试范围："))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
						.ColorAndOpacity(FLinearColor(FColor(142, 156, 175)))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SAssignNew(SubmitRetryFailedText, STextBlock)
						.Text(FText::GetEmpty())
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
						.ColorAndOpacity(FLinearColor(FColor(183, 197, 215)))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SAssignNew(SubmitRetryDoneText, STextBlock)
						.Text(FText::GetEmpty())
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
						.ColorAndOpacity(FLinearColor(FColor(183, 197, 215)))
					]
				]
			]
		];
}

void SCGMainWindow::RefreshSubmitStatuses()
{
	for (const FCGQueueJobRow& Row : SubmitJobRows)
	{
		FCGSubmitJobWidgets* Widgets = SubmitJobWidgets.Find(Row.Name);
		if (!Widgets)
		{
			continue;
		}

		const bool bFailed = Row.Status == TEXT("渲染失败");
		const FLinearColor StatusColor = SubmitStatusTextColor(Row.Status);

		if (Widgets->StatusText.IsValid())
		{
			Widgets->StatusText->SetText(FText::FromString(Row.Status));
			Widgets->StatusText->SetColorAndOpacity(FSlateColor(StatusColor));
		}
		if (Widgets->StatusIcon.IsValid())
		{
			Widgets->StatusIcon->SetText(FText::FromString(SubmitStatusGlyph(Row.Status)));
			Widgets->StatusIcon->SetColorAndOpacity(FSlateColor(StatusColor));
		}
		if (Widgets->StatusBadge.IsValid())
		{
			Widgets->StatusBadge->SetBorderImage(FCGUIStyle::Get().GetBrush(SubmitStatusBrushName(Row.Status)));
		}
		if (Widgets->RowBorder.IsValid())
		{
			Widgets->RowBorder->SetBorderImage(FCGUIStyle::Get().GetBrush(bFailed ? FName(TEXT("CG.Submit.FailRow")) : FName(TEXT("CG.Submit.Row"))));
		}
		if (Widgets->FailStrip.IsValid())
		{
			Widgets->FailStrip->SetBorderImage(FCGUIStyle::Get().GetBrush(bFailed ? FName(TEXT("CG.Submit.FailStrip")) : FName(TEXT("CG.Transparent"))));
		}
	}

	if (SubmitCountText.IsValid())
	{
		SubmitCountText->SetText(FText::FromString(FString::Printf(TEXT("共 %d 项"), SubmitJobRows.Num())));
	}

	for (TPair<FString, FCGSubmitShotSummaryWidgets>& Pair : SubmitShotSummaries)
	{
		int32 DoneCount = 0;
		int32 FailedCount = 0;
		for (const FCGQueueJobRow& Row : SubmitJobRows)
		{
			if (Row.ShotNumber != Pair.Key)
			{
				continue;
			}
			if (Row.Status == TEXT("渲染完成"))
			{
				++DoneCount;
			}
			else if (Row.Status == TEXT("渲染失败"))
			{
				++FailedCount;
			}
		}

		if (Pair.Value.DoneText.IsValid())
		{
			Pair.Value.DoneText->SetText(FText::FromString(FString::Printf(TEXT("%d 完成"), DoneCount)));
			Pair.Value.DoneText->SetVisibility(DoneCount > 0 ? EVisibility::Visible : EVisibility::Collapsed);
		}
		if (Pair.Value.SeparatorText.IsValid())
		{
			Pair.Value.SeparatorText->SetVisibility(DoneCount > 0 && FailedCount > 0 ? EVisibility::Visible : EVisibility::Collapsed);
		}
		if (Pair.Value.FailedText.IsValid())
		{
			Pair.Value.FailedText->SetText(FText::FromString(FString::Printf(TEXT("%d 失败"), FailedCount)));
			Pair.Value.FailedText->SetVisibility(FailedCount > 0 ? EVisibility::Visible : EVisibility::Collapsed);
		}
	}

	int32 TotalFailed = 0;
	int32 TotalDone = 0;
	for (const FCGQueueJobRow& Row : SubmitJobRows)
	{
		if (Row.Status == TEXT("渲染失败"))
		{
			++TotalFailed;
		}
		else if (Row.Status == TEXT("渲染完成"))
		{
			++TotalDone;
		}
	}

	if (SubmitRetryScope.IsValid())
	{
		SubmitRetryScope->SetVisibility(TotalFailed > 0 ? EVisibility::Visible : EVisibility::Collapsed);
	}
	if (SubmitRetryFailedText.IsValid())
	{
		SubmitRetryFailedText->SetText(FText::FromString(FString::Printf(TEXT("只重跑 %d 个失败 Job，"), TotalFailed)));
	}
	if (SubmitRetryDoneText.IsValid())
	{
		SubmitRetryDoneText->SetText(FText::FromString(FString::Printf(TEXT("已完成的 %d 项不会重跑"), TotalDone)));
	}
}

void SCGMainWindow::BindJobCallbacks(UMoviePipelinePIEExecutor* Executor)
{
	if (!Executor)
	{
		return;
	}

	TWeakPtr<SWidget> WeakSelf = SharedThis(this);

	Executor->OnIndividualJobStarted().AddLambda([WeakSelf](UMoviePipelineExecutorJob* Job)
	{
		TSharedPtr<SCGMainWindow> Self = StaticCastSharedPtr<SCGMainWindow>(WeakSelf.Pin());
		if (!Self.IsValid() || !Job)
		{
			return;
		}
		for (FCGQueueJobRow& Row : Self->SubmitJobRows)
		{
			if (Row.Name == Job->JobName)
			{
				Row.Status = TEXT("渲染中");
				Row.Color = FLinearColor(0.3f, 0.6f, 1.0f, 1.0f);
			}
		}
		Self->RefreshSubmitStatuses();
	});

	Executor->OnIndividualJobWorkFinished().AddLambda([WeakSelf](FMoviePipelineOutputData Data)
	{
		TSharedPtr<SCGMainWindow> Self = StaticCastSharedPtr<SCGMainWindow>(WeakSelf.Pin());
		if (!Self.IsValid() || !Data.Job)
		{
			return;
		}
		for (FCGQueueJobRow& Row : Self->SubmitJobRows)
		{
			if (Row.Name == Data.Job->JobName)
			{
				Row.Status = Data.bSuccess ? TEXT("渲染完成") : TEXT("渲染失败");
				Row.Color = Data.bSuccess
					? FLinearColor(0.35f, 0.85f, 0.35f, 1.0f)
					: FLinearColor(0.95f, 0.3f, 0.3f, 1.0f);
			}
		}
		Self->RefreshSubmitStatuses();
	});

	// 整体结束（含 ESC 取消）：未完成的 Job 统一标记失败。
	Executor->OnExecutorFinished().AddLambda([WeakSelf](UMoviePipelineExecutorBase*, bool bSuccess)
	{
		TSharedPtr<SCGMainWindow> Self = StaticCastSharedPtr<SCGMainWindow>(WeakSelf.Pin());
		if (!Self.IsValid())
		{
			return;
		}

		if (!bSuccess)
		{
			for (FCGQueueJobRow& Row : Self->SubmitJobRows)
			{
				if (Row.Status != TEXT("渲染完成"))
				{
					Row.Status = TEXT("渲染失败");
					Row.Color = FLinearColor(0.95f, 0.3f, 0.3f, 1.0f);
				}
			}
		}

		Self->RefreshSubmitStatuses();
	});
}

void SCGMainWindow::RebuildSubmitList()
{
	if (!SubmitList.IsValid())
	{
		return;
	}

	SubmitList->ClearChildren();
	SubmitJobWidgets.Reset();
	SubmitShotSummaries.Reset();
	if (SubmitPreflightBox.IsValid())
	{
		SubmitPreflightBox->ClearChildren();
	}

	const FString BaseDir = ResolveBaseOutputDir();

	// 提交前预检：汇总 OnGenerateMRQJobs 里会写进日志的几类警告，定位到具体镜头 / 小队列。
	TArray<FCGSubmitPreflightIssue> Issues;
	for (int32 ShotIndex = 0; ShotIndex < Shots.Num(); ++ShotIndex)
	{
		const TSharedPtr<FCGRenderManagerShot>& Shot = Shots[ShotIndex];
		if (!Shot.IsValid() || !Shot->bEnabled)
		{
			continue;
		}

		const TArray<FCGSmallQueue>* Queues = LightingQueues.Find(Shot->ShotNumber);
		if (!Queues)
		{
			continue;
		}

		for (int32 QueueIndex = 0; QueueIndex < Queues->Num(); ++QueueIndex)
		{
			const FCGSmallQueue& SmallQueue = (*Queues)[QueueIndex];
			if (!SmallQueue.bEnabled)
			{
				continue;
			}

			const bool bAOVQueue = IsAOVTemplate(SmallQueue.Template);
			const bool bIDQueue = IsIDTemplate(SmallQueue.Template);
			const FString QueueLabel = SmallQueue.QueueName.IsEmpty() ? FString(TEXT("未命名")) : SmallQueue.QueueName;

			if (bAOVQueue && SmallQueue.AOVSublevels.Num() == 0 && SmallQueue.AOVActors.Num() == 0
				&& (SmallQueue.Sublevels.Num() > 0 || SmallQueue.Actors.Num() > 0))
			{
				FCGSubmitPreflightIssue Issue;
				Issue.Title = LOCTEXT("SubmitPreflightAOVTitle", "AOV 数据未设置");
				Issue.Detail = FString::Printf(TEXT("%s · %s 没有独立子关卡 / 角色数据"), *Shot->ShotNumber, *QueueLabel);
				Issue.Action = LOCTEXT("SubmitPreflightFixAction", "去处理");
				Issue.ShotIndex = ShotIndex;
				Issue.QueueIndex = QueueIndex;
				Issues.Add(MoveTemp(Issue));
			}
			if (bIDQueue && SmallQueue.IDSublevels.Num() == 0 && SmallQueue.IDActors.Num() == 0
				&& (SmallQueue.Sublevels.Num() > 0 || SmallQueue.Actors.Num() > 0))
			{
				FCGSubmitPreflightIssue Issue;
				Issue.Title = LOCTEXT("SubmitPreflightIDTitle", "ID 数据未设置");
				Issue.Detail = FString::Printf(TEXT("%s · %s 没有独立子关卡 / 角色数据"), *Shot->ShotNumber, *QueueLabel);
				Issue.Action = LOCTEXT("SubmitPreflightFixAction", "去处理");
				Issue.ShotIndex = ShotIndex;
				Issue.QueueIndex = QueueIndex;
				Issues.Add(MoveTemp(Issue));
			}

			const TArray<FCGLightFolderState>& QueueLightFolders = bAOVQueue ? SmallQueue.AOVLightFolders : (bIDQueue ? SmallQueue.IDLightFolders : SmallQueue.LightFolders);
			int32 EnabledLayerCount = 0;
			for (const FCGLightFolderState& Layer : QueueLightFolders)
			{
				if (Layer.bEnabled && Layer.ActorCount != 0)
				{
					++EnabledLayerCount;
				}
			}
			if (EnabledLayerCount > 1 && !RenderSettings.Output.Naming.bNameSmallFolder && !RenderSettings.Output.Naming.bFolderSmallFolder)
			{
				FCGSubmitPreflightIssue Issue;
				Issue.Title = LOCTEXT("SubmitPreflightCollisionTitle", "同名文件覆盖风险");
				Issue.Detail = FString::Printf(TEXT("%s · %d 个灯光层可能写入同一路径"), *Shot->ShotNumber, EnabledLayerCount);
				Issue.Action = LOCTEXT("SubmitPreflightViewAction", "查看");
				Issue.bOpenRenderSettings = true;
				Issues.Add(MoveTemp(Issue));
			}
		}
	}

	if (SubmitPreflightBox.IsValid())
	{
		if (Issues.Num() > 0)
		{
			TSharedRef<SVerticalBox> IssueRows = SNew(SVerticalBox);
			for (const FCGSubmitPreflightIssue& Issue : Issues)
			{
				IssueRows->AddSlot().AutoHeight().Padding(0.0f, 3.0f, 0.0f, 0.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(3.0f).HeightOverride(3.0f)
						[
							SNew(SBorder)
							.BorderImage(FCGUIStyle::Get().GetBrush("CG.Submit.PreflightBullet"))
							.Padding(FMargin(0.0f))
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text(Issue.Title)
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.SmallBold"))
						.ColorAndOpacity(FLinearColor(FColor(239, 214, 170)))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text(FText::FromString(Issue.Detail))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
						.ColorAndOpacity(FLinearColor(FColor(155, 167, 181)))
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SNew(SSpacer)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(SButton)
						.ButtonStyle(FAppStyle::Get(), "SimpleButton")
						.ContentPadding(FMargin(0.0f))
						.OnClicked_Lambda([this, Issue]()
						{
							if (Issue.bOpenRenderSettings)
							{
								SetActivePage(EPage::RenderSettings);
							}
							else
							{
								SetActivePage(EPage::Layers);
								SelectLightingShot(Issue.ShotIndex);
								SelectLightingQueue(Issue.QueueIndex);
							}
							return FReply::Handled();
						})
						[
							SNew(STextBlock)
							.Text(FText::Format(LOCTEXT("SubmitPreflightActionFmt", "{0} ›"), Issue.Action))
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
							.ColorAndOpacity(FCGUIStyle::ColorInfoText())
						]
					]
				];
			}

			SubmitPreflightBox->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 9.0f)
			[
				SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.Submit.Preflight"))
				.Padding(FMargin(0.0f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SBox).WidthOverride(3.0f)
						[
							SNew(SBorder)
							.BorderImage(FCGUIStyle::Get().GetBrush("CG.Submit.PreflightStrip"))
							.Padding(FMargin(0.0f))
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SNew(SBorder)
						.BorderImage(FCGUIStyle::Get().GetBrush("CG.Transparent"))
						.Padding(FMargin(12.0f, 7.0f, 11.0f, 7.0f))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
								[
									SNew(SBox).WidthOverride(16.0f).HeightOverride(16.0f)
									[
										SNew(SBorder)
										.BorderImage(FCGUIStyle::Get().GetBrush("CG.Submit.PreflightIcon"))
										.Padding(FMargin(0.0f))
										.HAlign(HAlign_Center)
										.VAlign(VAlign_Center)
										[
											SNew(STextBlock)
											.Text(FText::FromString(TEXT("!")))
											.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
											.ColorAndOpacity(FLinearColor(FColor(27, 20, 8)))
										]
									]
								]
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(7.0f, 0.0f, 0.0f, 0.0f)
								[
									SNew(STextBlock)
									.Text(FText::Format(LOCTEXT("SubmitPreflightTitle", "提交前检查 · {0} 项需确认"), FText::AsNumber(Issues.Num())))
									.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.SmallBold"))
									.ColorAndOpacity(FCGUIStyle::ColorWarningText())
								]
								+ SHorizontalBox::Slot().FillWidth(1.0f)
								[
									SNew(SSpacer)
								]
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
								[
									SNew(STextBlock)
									.Text(LOCTEXT("SubmitPreflightScope", "仅影响重新生成队列"))
									.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
									.ColorAndOpacity(FCGUIStyle::ColorWarningMuted())
								]
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 1.0f, 0.0f, 0.0f)
							[
								IssueRows
							]
						]
					]
				]
			];
			SubmitPreflightBox->SetVisibility(EVisibility::Visible);
		}
		else
		{
			SubmitPreflightBox->SetVisibility(EVisibility::Collapsed);
		}
	}

	bool bAddedAnyGroup = false;
	for (const TSharedPtr<FCGRenderManagerShot>& Shot : Shots)
	{
		if (!Shot.IsValid())
		{
			continue;
		}

		int32 ShotJobCount = 0;
		for (const FCGQueueJobRow& Row : SubmitJobRows)
		{
			if (Row.ShotNumber == Shot->ShotNumber)
			{
				++ShotJobCount;
			}
		}
		if (ShotJobCount == 0)
		{
			// 任务清单按 Job 分组：当前没有 Job 的镜头不占位，避免把空镜头堆在上面。
			continue;
		}

		const FString ShotDir = FPaths::Combine(BaseDir, Shot->ShotNumber);
		const FMargin GroupPadding = bAddedAnyGroup ? FMargin(0.0f, 7.0f, 0.0f, 0.0f) : FMargin(0.0f);
		bAddedAnyGroup = true;

		TSharedPtr<STextBlock> DoneText;
		TSharedPtr<STextBlock> SeparatorText;
		TSharedPtr<STextBlock> FailedText;

		TSharedRef<SVerticalBox> GroupBox = SNew(SVerticalBox);
		GroupBox->AddSlot().AutoHeight()
		[
			SNew(SBox).HeightOverride(38.0f)
			[
				SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.Transparent"))
				.Padding(FMargin(11.0f, 0.0f, 11.0f, 0.0f))
				.VAlign(VAlign_Center)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(Shot->ShotNumber))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
						.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text(FText::FromString(FString::Printf(TEXT("%d 个小队列"), ShotJobCount)))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
						.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(9.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SAssignNew(DoneText, STextBlock)
							.Text(FText::GetEmpty())
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
							.ColorAndOpacity(FCGUIStyle::ColorSuccessText())
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(5.0f, 0.0f, 5.0f, 0.0f)
						[
							SAssignNew(SeparatorText, STextBlock)
							.Text(FText::FromString(TEXT("·")))
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
							.ColorAndOpacity(FLinearColor(FColor(85, 98, 116)))
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SAssignNew(FailedText, STextBlock)
							.Text(FText::GetEmpty())
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
							.ColorAndOpacity(FCGUIStyle::ColorDangerText())
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SNew(SSpacer)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SButton)
						.ButtonStyle(FAppStyle::Get(), "SimpleButton")
						.ContentPadding(FMargin(0.0f))
						.OnClicked_Lambda([ShotDir]()
						{
							const FString FullDir = FPaths::ConvertRelativePathToFull(ShotDir);
							IFileManager::Get().MakeDirectory(*FullDir, true);
							FPlatformProcess::ExploreFolder(*FullDir);
							return FReply::Handled();
						})
						[
							SNew(STextBlock)
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
							.Text(FText::FromString(ShotDir))
							.ColorAndOpacity(FSlateColor(FCGUIStyle::ColorLink()))
						]
					]
				]
			]
		];
		for (const FCGQueueJobRow& Row : SubmitJobRows)
		{
			// 精确按镜头编号分组：前缀匹配会让 Shot001 命中 Shot0010 的 Job。
			if (Row.ShotNumber != Shot->ShotNumber)
			{
				continue;
			}

			TSharedPtr<STextBlock> StatusText;
			TSharedPtr<STextBlock> StatusIcon;
			TSharedPtr<SBorder> StatusBadge;
			TSharedPtr<SBorder> RowBorder;
			TSharedPtr<SBorder> FailStrip;

			GroupBox->AddSlot().AutoHeight()
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					// 分隔线从任务文字的缩进位置开始，强化「镜头标题 -> 任务行」的嵌套层级。
					SNew(SBorder)
					.BorderImage(FCGUIStyle::Get().GetBrush("CG.Transparent"))
					.Padding(FMargin(25.0f, 0.0f, 11.0f, 0.0f))
					[
						SNew(SBox).HeightOverride(1.0f)
						[
							SNew(SBorder)
							.BorderImage(FCGUIStyle::Get().GetBrush("CG.Submit.RowDivider"))
							.Padding(FMargin(0.0f))
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).HeightOverride(34.0f)
					[
						// 任务行左右各缩进 11px，行内文字再缩进 14px（文字起点 25px，组头文字 11px），从左侧看出层级。
						SNew(SBorder)
						.BorderImage(FCGUIStyle::Get().GetBrush("CG.Transparent"))
						.Padding(FMargin(11.0f, 0.0f, 11.0f, 0.0f))
						[
							SAssignNew(RowBorder, SBorder)
							.BorderImage(FCGUIStyle::Get().GetBrush("CG.Submit.Row"))
							.Padding(FMargin(0.0f))
							[
								SNew(SOverlay)
								+ SOverlay::Slot()
								[
									SNew(SBorder)
									.BorderImage(FCGUIStyle::Get().GetBrush("CG.Transparent"))
									.Padding(FMargin(14.0f, 0.0f, 11.0f, 0.0f))
									.VAlign(VAlign_Center)
									[
										SNew(SHorizontalBox)
										+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(0.0f, 0.0f, 8.0f, 0.0f)
										[
											SNew(STextBlock)
											.Text(FText::FromString(Row.LayerName))
											.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
											.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
										]
										+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
										[
											SNew(SBox).WidthOverride(88.0f).HeightOverride(22.0f)
											[
												SAssignNew(StatusBadge, SBorder)
												.BorderImage(FCGUIStyle::Get().GetBrush("CG.Pill.Neutral"))
												.Padding(FMargin(0.0f))
												.HAlign(HAlign_Center)
												.VAlign(VAlign_Center)
												[
													SNew(SHorizontalBox)
													+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 4.0f, 0.0f)
													[
														SAssignNew(StatusIcon, STextBlock)
														.Text(FText::FromString(TEXT("•")))
														.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.SmallBold"))
														.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
													]
													+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
													[
														SAssignNew(StatusText, STextBlock)
														.Text(FText::FromString(Row.Status))
														.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.SmallBold"))
														.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
													]
												]
											]
										]
									]
								]
								+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center)
								[
									SAssignNew(FailStrip, SBorder)
									.BorderImage(FCGUIStyle::Get().GetBrush("CG.Transparent"))
									.Padding(FMargin(0.0f))
									[
										SNew(SBox).WidthOverride(2.0f).HeightOverride(14.0f)
									]
								]
							]
						]
					]
				]
			];

			FCGSubmitJobWidgets Widgets;
			Widgets.StatusText = StatusText;
			Widgets.StatusIcon = StatusIcon;
			Widgets.StatusBadge = StatusBadge;
			Widgets.RowBorder = RowBorder;
			Widgets.FailStrip = FailStrip;
			SubmitJobWidgets.Add(Row.Name, Widgets);
		}

		SubmitList->AddSlot().AutoHeight().Padding(GroupPadding)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Submit.ShotGroup"))
			.Padding(FMargin(0.0f))
			[
				GroupBox
			]
		];

		FCGSubmitShotSummaryWidgets SummaryWidgets;
		SummaryWidgets.DoneText = DoneText;
		SummaryWidgets.SeparatorText = SeparatorText;
		SummaryWidgets.FailedText = FailedText;
		SubmitShotSummaries.Add(Shot->ShotNumber, SummaryWidgets);
	}

	if (!bAddedAnyGroup)
	{
		SubmitList->AddSlot().AutoHeight().Padding(12.0f, 14.0f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("SubmitEmptyHint", "暂无任务。点击「提交队列」按当前勾选项生成 Job 并开始渲染。"))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
			.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
		];
	}

	RefreshSubmitStatuses();
}

UMoviePipelinePrimaryConfig* SCGMainWindow::MakeJobTemplateConfig(ECGQueueTemplate Template)
{
	const int32 TemplateIndex = static_cast<int32>(Template);
	if (!RenderSettings.Templates.IsValidIndex(TemplateIndex))
	{
		return nullptr;
	}

	const FString& ConfigPath = RenderSettings.Templates[TemplateIndex].SourceConfigPath;
	if (ConfigPath.IsEmpty())
	{
		return nullptr;
	}

	return Cast<UMoviePipelinePrimaryConfig>(FSoftObjectPath(ConfigPath).TryLoad());
}

void SCGMainWindow::ApplyObjectIdTypeSetting(UMoviePipelinePrimaryConfig* Config, ECGAOVIdType IdType)
{
	if (!Config)
	{
		return;
	}

	const FString ObjectIdClassPath = TEXT("/Script/MoviePipelineMaskRenderPass.MoviePipelineObjectIdRenderPass");
	if (UClass* ObjectIdClass = FindObject<UClass>(nullptr, *ObjectIdClassPath))
	{
		if (UMoviePipelineSetting* ObjectIdPass = Config->FindOrAddSettingByClass(ObjectIdClass))
		{
			SetEnumPropertyByName(ObjectIdPass, TEXT("IdType"), AOVIdTypeToString(IdType));
		}
	}
}

void SCGMainWindow::ApplyIsolationSettings(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder)
{
	if (!Config)
	{
		return;
	}

	const bool bAOVQueue = IsAOVTemplate(SmallQueue.Template);
	const bool bIDQueue = IsIDTemplate(SmallQueue.Template);
	const bool bSeparateData = bAOVQueue || bIDQueue;

	// 子关卡可见性。
	if (UCGSublevelVisibilitySetting* SublevelSetting = Cast<UCGSublevelVisibilitySetting>(Config->FindOrAddSettingByClass(UCGSublevelVisibilitySetting::StaticClass())))
	{
		SublevelSetting->LevelVisibility.Reset();
		// AOV / ID 与 Lumen/路径追踪各自独立：只读自己模板的数据，不回退。
		// 回退会让独立面板里没扫到的开关静默套用别的模板配置，与「独立数据」的约定矛盾。
		const TArray<FCGSublevelState>& States = bAOVQueue ? SmallQueue.AOVSublevels : (bIDQueue ? SmallQueue.IDSublevels : SmallQueue.Sublevels);
		for (const FCGSublevelState& State : States)
		{
			// 优先用完整包路径作为键：渲染世界里没有这条流送时，子关卡设置可以按它兜底加载。
			const FString Key = State.SublevelPath.IsEmpty() ? State.SublevelName : State.SublevelPath;
			SublevelSetting->LevelVisibility.Add(Key, State.bEnabled);
		}
	}

	// 文件夹隔离：AOV / ID 不做灯光隔离；Color 用子文件夹勾选；EmissiveAll 与自发光通道层去掉全部灯光。
	UCGFolderIsolationSetting* FolderSetting = bSeparateData
		? nullptr
		: Cast<UCGFolderIsolationSetting>(Config->FindOrAddSettingByClass(UCGFolderIsolationSetting::StaticClass()));
	if (FolderSetting != nullptr)
	{
		FolderSetting->CandidateFolders.Reset();
		FolderSetting->TargetFolders.Reset();
		FolderSetting->LightNameRules.Reset();
		for (const FCGLightNameRule& Rule : SmallQueue.LightNameRules)
		{
			const FString Keyword = Rule.NamePrefix.TrimStartAndEnd();
			const FString WantedLayer = Rule.LayerName.TrimStartAndEnd();
			if (Keyword.IsEmpty() || WantedLayer.IsEmpty() || IsReservedLightLayerName(WantedLayer, SmallQueue.EmissiveChannels))
			{
				continue;
			}
			// 层名归并到已有普通层名的大小写写法（与扫描建层的归并规则一致）。
			FString LayerName = WantedLayer;
			for (const FCGLightFolderState& Folder : SmallQueue.LightFolders)
			{
				if (Folder.Kind == ECGLightLayerKind::Normal && Folder.ActorCount != 0 && Folder.FolderName.Equals(WantedLayer, ESearchCase::IgnoreCase))
				{
					LayerName = Folder.FolderName;
					break;
				}
			}
			FCGLightNameRule CleanRule;
			CleanRule.NamePrefix = Keyword;
			CleanRule.LayerName = LayerName;
			FolderSetting->LightNameRules.Add(CleanRule);
		}
		for (const FCGLightFolderState& Folder : SmallQueue.LightFolders)
		{
			// 空子文件夹（扫描到 0 个 Actor）不参与隔离。
			if (Folder.ActorCount != 0)
			{
				FolderSetting->CandidateFolders.Add(Folder.FolderName);
			}
		}

		if (LightFolder.Kind == ECGLightLayerKind::ColorAll)
		{
			FolderSetting->Mode = ECGFolderIsolationMode::Normal;
			for (const FCGLightSubfolderState& Child : LightFolder.Children)
			{
				if (Child.bEnabled && Child.ActorCount != 0)
				{
					FolderSetting->TargetFolders.Add(Child.FolderName);
				}
			}
		}
		else if (LightFolder.Kind == ECGLightLayerKind::EmissiveNone || LightFolder.Kind == ECGLightLayerKind::EmissiveChannel)
		{
			FolderSetting->Mode = ECGFolderIsolationMode::EmissiveNone;
		}
		else if (LightFolder.ActorCount != 0)
		{
			FolderSetting->Mode = ECGFolderIsolationMode::Normal;
			FolderSetting->TargetFolders.Add(LightFolder.FolderName);
		}
		else
		{
			// 空层：没有可渲染的 Actor，不做隔离（保留默认行为）。
			FolderSetting->Mode = ECGFolderIsolationMode::Normal;
		}
	}

	// 角色可见性。
	if (UCGCharacterVisibilitySetting* CharSetting = Cast<UCGCharacterVisibilitySetting>(Config->FindOrAddSettingByClass(UCGCharacterVisibilitySetting::StaticClass())))
	{
		CharSetting->ActorModes.Reset();
		const TArray<FCGActorState>& ActorStates = bAOVQueue ? SmallQueue.AOVActors : (bIDQueue ? SmallQueue.IDActors : SmallQueue.Actors);
		for (const FCGActorState& ActorState : ActorStates)
		{
			int32 Mode = 0;
			switch (ActorState.Visibility)
			{
			case ECGActorVisibility::ShadowOnly: Mode = 1; break;
			case ECGActorVisibility::Hidden:     Mode = 2; break;
			case ECGActorVisibility::Holdout:    Mode = 3; break;
			default:                             Mode = 0; break;
			}
			CharSetting->ActorModes.Add(ActorState.ActorName, Mode);
		}
	}

	// 诊断日志：把本次 Job 实际写入的隔离数据打出来，便于在其它机器上确认设置是否真的生效。
	const TCHAR* TemplateLabel = bAOVQueue ? TEXT("AOV") : (bIDQueue ? TEXT("ID") : TEXT("普通"));
	const int32 SublevelCount = (bAOVQueue ? SmallQueue.AOVSublevels : (bIDQueue ? SmallQueue.IDSublevels : SmallQueue.Sublevels)).Num();
	const int32 CharCount = (bAOVQueue ? SmallQueue.AOVActors : (bIDQueue ? SmallQueue.IDActors : SmallQueue.Actors)).Num();
	if (FolderSetting != nullptr)
	{
		UE_LOG(LogCGRenderManager, Log,
			TEXT("[CGRenderManager] 隔离配置：%s / %s，模式 %d，目标 [%s]，名字归类规则 %d 条，子关卡 %d，角色 %d。"),
			*SmallQueue.QueueName, *LightFolder.FolderName, static_cast<int32>(FolderSetting->Mode),
			*FString::Join(FolderSetting->TargetFolders, TEXT(",")), FolderSetting->LightNameRules.Num(), SublevelCount, CharCount);
	}
	else
	{
		UE_LOG(LogCGRenderManager, Log,
			TEXT("[CGRenderManager] 隔离配置：%s / %s（%s 队列不做文件夹隔离），子关卡 %d，角色 %d。"),
			*SmallQueue.QueueName, *LightFolder.FolderName, TemplateLabel, SublevelCount, CharCount);
	}
}

void SCGMainWindow::ApplyOutputSettings(UMoviePipelinePrimaryConfig* Config, const TSharedPtr<FCGRenderManagerShot>& Shot, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder)
{
	if (!Config || !Shot.IsValid())
	{
		return;
	}

	const bool bAOVQueue = IsAOVTemplate(SmallQueue.Template);

	const FCGGlobalOutputSettings& Output = RenderSettings.Output;
	FString BaseDir = ResolveBaseOutputDir();

	if (Output.Naming.bFolderShotNumber)
	{
		BaseDir = FPaths::Combine(BaseDir, Shot->ShotNumber);
	}
	if (Output.Naming.bFolderQueueName && !SmallQueue.QueueName.IsEmpty())
	{
		BaseDir = FPaths::Combine(BaseDir, SmallQueue.QueueName);
	}

	// 文件夹层级组合：小文件夹（灯光层）→ 输出目录追加灯光层。
	// AOV：Aov_All 不加灯光层；Characters / Scene 加灯光层。
	bool bAppendLightFolder = Output.Naming.bFolderSmallFolder && !LightFolder.FolderName.IsEmpty();
	if (bAOVQueue)
	{
		const bool bAllAOV = IsAOVQueueName(SmallQueue.QueueName);
		bAppendLightFolder = bAppendLightFolder && !bAllAOV;
	}
	if (bAppendLightFolder)
	{
		BaseDir = FPaths::Combine(BaseDir, LightFolder.FolderName);
	}

	// 文件名组合：按 NameOrder 依次取「已勾选」的段，空值直接跳过，避免出现连续分隔符。
	// 「小文件夹」不再强制追加 —— 是否出现完全由开关决定。
	TArray<FString> NameParts;
	for (const FString& Key : Output.Naming.NameOrder)
	{
		FString Part;
		if (Key == TEXT("ShotNumber") && Output.Naming.bNameShotNumber)
		{
			Part = Shot->ShotNumber;
		}
		else if (Key == TEXT("QueueName") && Output.Naming.bNameQueueName)
		{
			Part = SmallQueue.QueueName;
		}
		else if (Key == TEXT("BigFolder") && Output.Naming.bNameBigFolder)
		{
			// 灯光层所属的 _Light 大文件夹；固定层（Color / Emissive / AOV）没有大文件夹，自动跳过。
			Part = LightFolder.ParentFolder;
			if (Part.IsEmpty() && LightFolder.Kind == ECGLightLayerKind::Normal)
			{
				// 旧版 LightingData.json 没有记录大文件夹，提示重新扫描一次即可补上。
				UE_LOG(LogCGRenderManager, Warning,
					TEXT("[CGRenderManager] 镜头 %s 的灯光层 \"%s\" 没有记录大文件夹，文件名中的「大文件夹」段会被跳过。请在灯光拆解页重新「扫描关卡/定序器」。"),
					*Shot->ShotNumber, *LightFolder.FolderName);
			}
		}
		else if (Key == TEXT("SmallFolder") && Output.Naming.bNameSmallFolder)
		{
			Part = LightFolder.FolderName;
		}
		else if (Key == TEXT("Custom1") && Output.Naming.bCustomName1)
		{
			Part = Output.Naming.CustomName1;
		}
		else if (Key == TEXT("Custom2") && Output.Naming.bCustomName2)
		{
			Part = Output.Naming.CustomName2;
		}

		if (!Part.IsEmpty())
		{
			NameParts.Add(Part);
		}
	}

	// 所有段统一用同一个分隔符拼接（原来灯光层那一段固定写死 "_"）。
	const FString Separator = Output.Naming.Separator.IsEmpty() ? FString(TEXT("_")) : Output.Naming.Separator;
	const FString FileNameBase = NameParts.Num() > 0 ? FString::Join(NameParts, *Separator) : FString(TEXT("Shot"));
	const FString FileName = FileNameBase + TEXT(".{frame_number}");

	if (UMoviePipelineOutputSetting* OutputSetting = Cast<UMoviePipelineOutputSetting>(Config->FindOrAddSettingByClass(UMoviePipelineOutputSetting::StaticClass())))
	{
		OutputSetting->OutputDirectory.Path = BaseDir;
		OutputSetting->FileNameFormat = FileName;

		// 帧段三模式：默认 / 自定义起止帧 / 自定义关键帧。
		// MRQ 的输出帧设置默认就是「不覆盖」，直接渲染序列自身的播放区间（bUseCustomPlaybackRange 默认 false）；
		// 所以「默认模式」只表示不写覆盖，不能把模板里勾过/残留的自定义区间带进新 Job。
		switch (Shot->FrameMode)
		{
		case ECGFrameMode::CustomRange:
			{
				// 起止帧顺序兜底（UI 已校验，这里防手改 JSON 造成的空区间）。
				const int32 StartFrame = FMath::Min(Shot->StartFrame, Shot->EndFrame);
				const int32 EndFrame = FMath::Max(Shot->StartFrame, Shot->EndFrame);

				OutputSetting->bUseCustomPlaybackRange = true;
				OutputSetting->CustomStartFrame = StartFrame;
				// MRQ 的播放区间是左闭右开 [Start, End)，结束帧 +1 才能包含 EndFrame 本身。
				OutputSetting->CustomEndFrame = EndFrame + 1;
			}
			break;
		case ECGFrameMode::Keyframe:
			{
				int32 Keyframe = 0;
				if (!TryParseFrameNumber(Shot->Keyframes, Keyframe))
				{
					// 关键帧为空或非法：退回跟随 Sequencer，避免静默渲染第 0 帧。
					if (!Shot->Keyframes.TrimStartAndEnd().IsEmpty())
					{
						UE_LOG(LogCGRenderManager, Warning,
							TEXT("[CGRenderManager] 镜头 %s 的关键帧 \"%s\" 无效，改为跟随 Sequencer 帧段。"),
							*Shot->ShotNumber, *Shot->Keyframes);
					}
					OutputSetting->bUseCustomPlaybackRange = false;
					break;
				}

				OutputSetting->bUseCustomPlaybackRange = true;
				OutputSetting->CustomStartFrame = Keyframe;
				OutputSetting->CustomEndFrame = Keyframe + 1;
			}
			break;
		default:
			// 默认模式：不写覆盖，渲染序列自身的播放区间。
			OutputSetting->bUseCustomPlaybackRange = false;
			break;
		}

		// 输出尺寸：勾选「半尺寸」时把主配置（MoviePipelinePrimaryConfig）里的输出分辨率 X/Y 各除以 2。
		if (Output.bHalfResolution)
		{
			const FIntPoint SourceResolution = OutputSetting->OutputResolution;
			if (SourceResolution.X <= 0 || SourceResolution.Y <= 0)
			{
				UE_LOG(LogCGRenderManager, Warning,
					TEXT("[CGRenderManager] 镜头 %s 的输出分辨率无效（%dx%d），已跳过「半尺寸」。"),
					*Shot->ShotNumber, SourceResolution.X, SourceResolution.Y);
			}
			else
			{
				OutputSetting->OutputResolution = FIntPoint(
					FMath::Max(1, SourceResolution.X / 2),
					FMath::Max(1, SourceResolution.Y / 2));

				UE_LOG(LogCGRenderManager, Log,
					TEXT("[CGRenderManager] 镜头 %s / 小队列 \"%s\" / 灯光层 \"%s\"：输出尺寸按半尺寸 %dx%d → %dx%d。"),
					*Shot->ShotNumber, *SmallQueue.QueueName, *LightFolder.FolderName,
					SourceResolution.X, SourceResolution.Y,
					OutputSetting->OutputResolution.X, OutputSetting->OutputResolution.Y);
			}
		}
	}

	const TCHAR* OutputClassPath = Output.bFormatEXR
		? TEXT("/Script/MovieRenderPipelineRenderPasses.MoviePipelineImageSequenceOutput_EXR")
		: TEXT("/Script/MovieRenderPipelineRenderPasses.MoviePipelineImageSequenceOutput_PNG");

	const TCHAR* OtherOutputClassPath = Output.bFormatEXR
		? TEXT("/Script/MovieRenderPipelineRenderPasses.MoviePipelineImageSequenceOutput_PNG")
		: TEXT("/Script/MovieRenderPipelineRenderPasses.MoviePipelineImageSequenceOutput_EXR");

	if (UClass* OutputClass = FindObject<UClass>(nullptr, OutputClassPath))
	{
		Config->FindOrAddSettingByClass(OutputClass);
	}

	if (UClass* OtherOutputClass = FindObject<UClass>(nullptr, OtherOutputClassPath))
	{
		if (UMoviePipelineSetting* OtherSetting = Config->FindSettingByClass(OtherOutputClass, true))
		{
			Config->RemoveSetting(OtherSetting);
		}
	}
}

void SCGMainWindow::ApplyEmissiveSetting(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder)
{
	if (!Config || SmallQueue.MaterialCollection.IsNull())
	{
		return;
	}

	// AOV / ID 渲染不判定自发光：不写材质参数集，直接跳过。
	if (IsSeparateDataTemplate(SmallQueue.Template))
	{
		return;
	}

	// 自发光通道表：旧数据（队列里还没有通道表）回退到单个 "Emissive" 标量，保持旧行为。
	TArray<FString> ChannelNames = SmallQueue.EmissiveChannels;
	if (ChannelNames.Num() == 0)
	{
		ChannelNames.Add(TEXT("Emissive"));
	}

	TArray<FCGEmissiveOverride> Overrides;
	auto BuildUniformOverrides = [&Overrides](const TArray<FString>& InChannelNames, float InValue)
	{
		Overrides.Reset();
		for (const FString& ChannelName : InChannelNames)
		{
			FCGEmissiveOverride Override;
			Override.ParameterName = ChannelName;
			Override.Value = InValue;
			Overrides.Add(Override);
		}
	};

	switch (LightFolder.Kind)
	{
	case ECGLightLayerKind::Normal:
	case ECGLightLayerKind::ColorAll:
		// 普通灯光层 / Color 层：只有勾选「屏蔽灯光层自发光」才写（全部通道 = 0）；不勾选则不写任何参数。
		if (!SmallQueue.bHideLightLayerEmissive)
		{
			return;
		}
		BuildUniformOverrides(ChannelNames, 0.0f);
		break;
	case ECGLightLayerKind::EmissiveNone:
		// EmissiveAll：所有自发光通道都保留（=1），同时不渲染任何灯光层。
		BuildUniformOverrides(ChannelNames, 1.0f);
		break;
	case ECGLightLayerKind::EmissiveChannel:
	{
		// 自发光通道层：只保留自己这个通道（=1），其它通道全部屏蔽（=0）。
		const FString& OwnChannel = LightFolder.ParameterName.IsEmpty() ? LightFolder.FolderName : LightFolder.ParameterName;
		bool bOwnChannelFound = false;
		Overrides.Reserve(ChannelNames.Num());
		for (const FString& ChannelName : ChannelNames)
		{
			const bool bOwnChannel = ChannelName.Equals(OwnChannel, ESearchCase::IgnoreCase);
			bOwnChannelFound |= bOwnChannel;
			FCGEmissiveOverride Override;
			Override.ParameterName = ChannelName;
			Override.Value = bOwnChannel ? 1.0f : 0.0f;
			Overrides.Add(Override);
		}
		if (!bOwnChannelFound)
		{
			UE_LOG(LogCGRenderManager, Warning,
				TEXT("[CGRenderManager] 自发光通道层「%s」在材质参数集的通道表里找不到同名参数（可能已被改名/删除）：本 Job 该层的所有自发光通道都为 0，请重新扫描。"),
				*OwnChannel);
		}
		break;
	}
	default:
		return;
	}

	if (Overrides.Num() == 0)
	{
		return;
	}

	if (UCGEmissiveSetting* EmissiveSetting = Cast<UCGEmissiveSetting>(Config->FindOrAddSettingByClass(UCGEmissiveSetting::StaticClass())))
	{
		EmissiveSetting->Collection = SmallQueue.MaterialCollection;
		EmissiveSetting->Overrides = MoveTemp(Overrides);
	}
}

void SCGMainWindow::ApplyAccumulatorAlpha(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue)
{
	// 默认不勾选：不覆盖 MRQ 主设置里「渲染（延迟渲染 / 路径追踪器）→ 累加器包含透明度」。
	if (!Config || !SmallQueue.bAccumulatorIncludesAlpha)
	{
		return;
	}

	// 延迟渲染与路径追踪的 Pass 都派生自 UMoviePipelineDeferredPassBase，统一按基类查找。
	TArray<UMoviePipelineDeferredPassBase*> Passes = Config->FindSettings<UMoviePipelineDeferredPassBase>(true);
	for (UMoviePipelineDeferredPassBase* Pass : Passes)
	{
		if (Pass)
		{
			Pass->bAccumulatorIncludesAlpha = true;
		}
	}

	UE_LOG(LogCGRenderManager, Log, TEXT("[CGRenderManager] 累加器包含透明度：已勾选，覆盖 %d 个 Pass 为 True。"), Passes.Num());
}

bool SCGMainWindow::IsRenderInProgress() const
{
	const UMoviePipelineQueueSubsystem* QueueSubsystem = GEditor ? GEditor->GetEditorSubsystem<UMoviePipelineQueueSubsystem>() : nullptr;
	if (!QueueSubsystem)
	{
		return false;
	}

	// 执行器存在即表示队列还在跑（含 finalize/收尾阶段）；此时 DeleteAllJobs 会直接打断它。
	return QueueSubsystem->GetActiveExecutor() != nullptr;
}

FReply SCGMainWindow::OnGenerateMRQJobs(){
	if (!GEditor)
	{
		return FReply::Handled();
	}

	// 渲染进行中禁止重建队列：本函数第一件事就是 DeleteAllJobs，会打断正在运行的渲染。
	if (IsRenderInProgress())
	{
		UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 渲染进行中，忽略本次提交（避免打断当前队列）。"));
		return FReply::Handled();
	}

	UMoviePipelineQueueSubsystem* QueueSubsystem = GEditor->GetEditorSubsystem<UMoviePipelineQueueSubsystem>();
	UMoviePipelineQueue* Queue = QueueSubsystem ? QueueSubsystem->GetQueue() : nullptr;
	if (!Queue)
	{
		return FReply::Handled();
	}

	Queue->DeleteAllJobs();
	SubmitJobRows.Reset();

	int32 JobCount = 0;
	for (const TSharedPtr<FCGRenderManagerShot>& Shot : Shots)
	{
		if (!Shot.IsValid() || !Shot->bEnabled)
		{
			continue;
		}

		TArray<FCGSmallQueue>* Queues = LightingQueues.Find(Shot->ShotNumber);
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

			// AOV 使用独立数据，不再回退 Lumen/路径追踪的开关；空数据时提示重新扫描，避免静默无隔离。
			if (bAOVQueue && SmallQueue.AOVSublevels.Num() == 0 && SmallQueue.AOVActors.Num() == 0
				&& (SmallQueue.Sublevels.Num() > 0 || SmallQueue.Actors.Num() > 0))
			{
				UE_LOG(LogCGRenderManager, Warning,
					TEXT("[CGRenderManager] 镜头 %s / 小队列 \"%s\" 使用 AOV 模板，但 AOV 的子关卡与角色数据为空：本 Job 不应用子关卡/角色隔离。请切到 AOV 模板后重新「扫描关卡/定序器」。"),
					*Shot->ShotNumber, *SmallQueue.QueueName);
			}
			// ID 同样使用独立数据：空数据时提示重新扫描，避免静默无隔离。
			if (bIDQueue && SmallQueue.IDSublevels.Num() == 0 && SmallQueue.IDActors.Num() == 0
				&& (SmallQueue.Sublevels.Num() > 0 || SmallQueue.Actors.Num() > 0))
			{
				UE_LOG(LogCGRenderManager, Warning,
					TEXT("[CGRenderManager] 镜头 %s / 小队列「%s」使用 ID 模板，但 ID 的子关卡与角色数据为空：本 Job 不应用子关卡/角色隔离。请切到 ID 模板后重新「扫描关卡/定序器」。"),
					*Shot->ShotNumber, *SmallQueue.QueueName);
			}
			const TArray<FCGLightFolderState>& QueueLightFolders = bAOVQueue ? SmallQueue.AOVLightFolders : (bIDQueue ? SmallQueue.IDLightFolders : SmallQueue.LightFolders);

			// 文件名与输出目录都不含灯光层时，同一队列的多个灯光层会写到同名文件互相覆盖。
			int32 EnabledLayerCount = 0;
			for (const FCGLightFolderState& Layer : QueueLightFolders)
			{
				if (Layer.bEnabled && Layer.ActorCount != 0)
				{
					++EnabledLayerCount;
				}
			}
			if (EnabledLayerCount > 1 && !RenderSettings.Output.Naming.bNameSmallFolder && !RenderSettings.Output.Naming.bFolderSmallFolder)
			{
				UE_LOG(LogCGRenderManager, Warning,
					TEXT("[CGRenderManager] 镜头 %s / 小队列 \"%s\"：文件名与输出目录都不含灯光层，%d 个灯光层会写入同名文件并互相覆盖。请在「文件名组合」或「文件夹层级」中勾选「小文件夹」。"),
					*Shot->ShotNumber, *SmallQueue.QueueName, EnabledLayerCount);
			}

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

				UMoviePipelinePrimaryConfig* TemplateConfig = MakeJobTemplateConfig(SmallQueue.Template);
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
					ApplyObjectIdTypeSetting(Config, SmallQueue.AOVIdType);
				}
				else if (bIDQueue)
				{
					ApplyObjectIdTypeSetting(Config, SmallQueue.IDIdType);
				}
				ApplyIsolationSettings(Config, SmallQueue, LightFolder);
				ApplyEmissiveSetting(Config, SmallQueue, LightFolder);
				ApplyAccumulatorAlpha(Config, SmallQueue);
				ApplyOutputSettings(Config, Shot, SmallQueue, LightFolder);

				// Job 归属在生成时就记录下来，避免后续按名字前缀反推（Shot001 会串到 Shot0010）。
				FCGQueueJobRow Row;
				Row.Name = Job->JobName;
				Row.ShotNumber = Shot->ShotNumber;
				Row.LayerName = FString::Printf(TEXT("%s_%s"), *SmallQueue.QueueName, *LightFolder.FolderName);
				SubmitJobRows.Add(Row);

				++JobCount;
			}
		}
	}

	// 结构变化：重建一次列表，之后由 ticker 增量刷新状态。
	RebuildSubmitList();

	if (JobCount > 0)
	{
		UMoviePipelineExecutorBase* Executor = QueueSubsystem->RenderQueueWithExecutor(UMoviePipelinePIEExecutor::StaticClass());
		if (UMoviePipelinePIEExecutor* PIEExecutor = Cast<UMoviePipelinePIEExecutor>(Executor))
		{
			BindJobCallbacks(PIEExecutor);
		}
	}

	return FReply::Handled();
}


FReply SCGMainWindow::OnOpenMovieRenderQueue()
{
	FGlobalTabmanager::Get()->TryInvokeTab(FName(TEXT("MoviePipelineQueue")));
	return FReply::Handled();
}

FReply SCGMainWindow::OnRetryFailedJobs()
{
	if (!GEditor)
	{
		return FReply::Handled();
	}

	// 渲染进行中：本函数会删除队列里未失败的 Job，等于打断当前渲染。
	if (IsRenderInProgress())
	{
		UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 渲染进行中，等当前队列结束后再重试失败项。"));
		return FReply::Handled();
	}

	TSet<FString> FailedNames;
	for (const FCGQueueJobRow& Row : SubmitJobRows)
	{
		if (Row.Status == TEXT("渲染失败"))
		{
			FailedNames.Add(Row.Name);
		}
	}

	if (FailedNames.Num() == 0)
	{
		return FReply::Handled();
	}

	UMoviePipelineQueueSubsystem* QueueSubsystem = GEditor->GetEditorSubsystem<UMoviePipelineQueueSubsystem>();
	UMoviePipelineQueue* Queue = QueueSubsystem ? QueueSubsystem->GetQueue() : nullptr;
	if (!Queue)
	{
		return FReply::Handled();
	}

	// 只保留失败的 Job，重新渲染。
	TArray<UMoviePipelineExecutorJob*> Jobs = Queue->GetJobs();
	for (UMoviePipelineExecutorJob* Job : Jobs)
	{
		if (Job && !FailedNames.Contains(Job->JobName))
		{
			Queue->DeleteJob(Job);
		}
	}

	// 只保留失败行：清空已完成/已取消的条目。
	SubmitJobRows.RemoveAll([](const FCGQueueJobRow& Row)
	{
		return Row.Status != TEXT("渲染失败");
	});

	for (FCGQueueJobRow& Row : SubmitJobRows)
	{
		Row.Status = TEXT("排队中");
		Row.Color = FLinearColor(0.55f, 0.55f, 0.55f, 1.0f);
	}

	if (UMoviePipelineExecutorBase* Executor = QueueSubsystem->RenderQueueWithExecutor(UMoviePipelinePIEExecutor::StaticClass()))
	{
		if (UMoviePipelinePIEExecutor* PIEExecutor = Cast<UMoviePipelinePIEExecutor>(Executor))
		{
			BindJobCallbacks(PIEExecutor);
		}
	}

	RebuildSubmitList();
	return FReply::Handled();
}


#undef LOCTEXT_NAMESPACE
