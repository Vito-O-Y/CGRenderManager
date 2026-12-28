#include "SCGMainWindow.h"
#include "CGLog.h"
#include "CGFrameUtils.h"
#include "CGLightingUtils.h"
#include "CGTemplateUtils.h"
#include "CGMRQConfigUtils.h"
#include "Pipeline/CGConfigAssembler.h"
#include "Pipeline/CGPreflight.h"
#include "Pipeline/CGRenderExecutor.h"
#include "Pipeline/CGRenderJobTracker.h"

#include "SCGUIIncludes.h"
#include "MoviePipelineDeferredPasses.h"
#include "Widgets/SOverlay.h"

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
					SAssignNew(SubmitPreflightBox, SBorder)
					.BorderImage(FCGUIStyle::Get().GetBrush("CG.Submit.Preflight"))
					.Padding(FMargin(0.0f))
					.Visibility(EVisibility::Collapsed)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth()
						[
							SNew(SBox).WidthOverride(3.0f)
							[
								SAssignNew(SubmitPreflightStrip, SBorder)
								.BorderImage(FCGUIStyle::Get().GetBrush("CG.Submit.PreflightStrip"))
								.Padding(FMargin(0.0f))
							]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[
							SAssignNew(SubmitPreflightList, SVerticalBox)
						]
					]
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

void SCGMainWindow::ClearSubmitPreflight()
{
	if (SubmitPreflightList.IsValid())
	{
		SubmitPreflightList->ClearChildren();
	}
	if (SubmitPreflightBox.IsValid())
	{
		SubmitPreflightBox->SetVisibility(EVisibility::Collapsed);
	}
}

void SCGMainWindow::UpdateSubmitPreflight(const FCGPreflightReport& Report)
{
	if (!SubmitPreflightBox.IsValid() || !SubmitPreflightList.IsValid())
	{
		return;
	}
	ClearSubmitPreflight();
	if (Report.Issues.Num() == 0)
	{
		return;
	}

	SubmitPreflightBox->SetVisibility(EVisibility::Visible);
	const int32 WarningCount = Report.GetWarningCount();
	const int32 InfoCount = Report.GetInfoCount();
	const bool bHasWarnings = WarningCount > 0;
	SubmitPreflightBox->SetBorderImage(FCGUIStyle::Get().GetBrush(
		bHasWarnings ? FName(TEXT("CG.Submit.PreflightWarning")) : FName(TEXT("CG.Submit.Preflight"))));
	if (SubmitPreflightStrip.IsValid())
	{
		SubmitPreflightStrip->SetBorderImage(FCGUIStyle::Get().GetBrush(
			bHasWarnings ? FName(TEXT("CG.Submit.PreflightWarningStrip")) : FName(TEXT("CG.Submit.PreflightStrip"))));
	}
	const FString Title = WarningCount > 0 && InfoCount > 0
		? FString::Printf(TEXT("提交前检查 · %d 项警告，%d 项提示"), WarningCount, InfoCount)
		: (WarningCount > 0
			? FString::Printf(TEXT("提交前检查 · %d 项警告"), WarningCount)
			: FString::Printf(TEXT("提交前检查 · %d 项提示"), InfoCount));
	const FString Scope = WarningCount > 0
		? FString(TEXT("已暂停 · 不会创建 Job"))
		: FString(TEXT("仍会继续创建并渲染 Job"));

	SubmitPreflightList->AddSlot().AutoHeight().Padding(10.0f, 8.0f, 10.0f, 4.0f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(16.0f).HeightOverride(16.0f)
			[
				SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush(bHasWarnings
					? FName(TEXT("CG.Submit.PreflightWarningIcon"))
					: FName(TEXT("CG.Submit.PreflightIcon"))))
				.Padding(FMargin(0.0f))
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("!")))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
					.ColorAndOpacity(FCGUIStyle::ColorCanvas())
				]
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(7.0f, 0.0f, 0.0f, 0.0f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Title))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.BodyBold"))
			.ColorAndOpacity(bHasWarnings ? FCGUIStyle::ColorPreflightWarningTitle() : FCGUIStyle::ColorPreflightTitle())
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SNew(SSpacer)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Scope))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
			.ColorAndOpacity(bHasWarnings ? FCGUIStyle::ColorPreflightWarningMuted() : FCGUIStyle::ColorPreflightMuted())
		]
	];

	for (int32 Index = 0; Index < Report.Issues.Num(); ++Index)
	{
		const FCGPreflightIssue& Issue = Report.Issues[Index];
		const float BottomPadding = Index == Report.Issues.Num() - 1 ? 8.0f : 2.0f;
		const bool bIsWarning = Issue.Severity == ECGPreflightSeverity::Warning;
		const FName BulletBrushName(bIsWarning
			? TEXT("CG.Submit.PreflightWarningBullet")
			: TEXT("CG.Submit.PreflightBullet"));
		const FName LinkStyleName(bIsWarning
			? TEXT("CG.Button.PreflightWarningLink")
			: TEXT("CG.Button.PreflightLink"));
		SubmitPreflightList->AddSlot().AutoHeight().Padding(10.0f, 0.0f, 10.0f, BottomPadding)
		[
			SNew(SBox).MinDesiredHeight(21.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(3.0f).HeightOverride(3.0f)
					[
						SNew(SBorder)
						.BorderImage(FCGUIStyle::Get().GetBrush(BulletBrushName))
						.Padding(FMargin(0.0f))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(7.0f, 0.0f, 0.0f, 0.0f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Issue.IssueName))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.BodyBold"))
					.ColorAndOpacity(bIsWarning ? FCGUIStyle::ColorPreflightWarningTitle() : FCGUIStyle::ColorPreflightTitle())
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(7.0f, 0.0f, 0.0f, 0.0f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Issue.Detail))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
					.ColorAndOpacity(FCGUIStyle::ColorPreflightDetail())
					.AutoWrapText(true)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
				[
					SNew(SButton)
					.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(LinkStyleName))
					.OnClicked_Lambda([this, Issue]()
					{
						NavigateFromPreflightIssue(Issue);
						return FReply::Handled();
					})
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("去处理 ›")))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
						.ColorAndOpacity(FCGUIStyle::ColorPreflightAction())
					]
				]
			]
		];
	}
}

void SCGMainWindow::NavigateFromPreflightIssue(const FCGPreflightIssue& Issue)
{
	switch (Issue.Action)
	{
	case ECGPreflightAction::RenderSettings:
	case ECGPreflightAction::OutputSettings:
		SetActivePage(EPage::RenderSettings);
		break;
	case ECGPreflightAction::LightingShots:
	case ECGPreflightAction::LightingQueues:
	case ECGPreflightAction::LightingLayers:
		SetActivePage(EPage::Layers);
		if (Shots.IsValidIndex(Issue.ShotIndex) && Shots[Issue.ShotIndex].IsValid())
		{
			SelectLightingShot(Issue.ShotIndex);
			if (Issue.Action == ECGPreflightAction::LightingLayers)
			{
				const TArray<FCGSmallQueue>* Queues = LightingQueues.Find(Shots[Issue.ShotIndex]->ShotNumber);
				if (Queues && Queues->IsValidIndex(Issue.QueueIndex))
				{
					SelectLightingQueue(Issue.QueueIndex);
				}
			}
		}
		break;
	default:
		break;
	}
}

bool SCGMainWindow::RunSubmitPreflight()
{
	const FCGPreflightReport Report = FCGRenderPreflight::Run(Shots, LightingQueues, RenderSettings);
	if (Report.Issues.Num() > 0 && ActivePage != EPage::Submit)
	{
		SetActivePage(EPage::Submit);
	}
	UpdateSubmitPreflight(Report);
	return Report.HasWarnings();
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
 if (!Executor) return;
 TWeakPtr<SWidget> WeakSelf = SharedThis(this);
 Executor->OnIndividualJobStarted().AddLambda([WeakSelf](UMoviePipelineExecutorJob* Job)
 {
  TSharedPtr<SCGMainWindow> Self = StaticCastSharedPtr<SCGMainWindow>(WeakSelf.Pin());
  if (!Self.IsValid() || !Job) return;
  FCGRenderJobTracker::MarkStarted(Self->SubmitJobRows, Job->JobName);
  Self->RefreshSubmitStatuses();
 });
 Executor->OnIndividualJobWorkFinished().AddLambda([WeakSelf](FMoviePipelineOutputData Data)
 {
  TSharedPtr<SCGMainWindow> Self = StaticCastSharedPtr<SCGMainWindow>(WeakSelf.Pin());
  if (!Self.IsValid() || !Data.Job) return;
  FCGRenderJobTracker::MarkFinished(Self->SubmitJobRows, Data.Job->JobName, Data.bSuccess);
  Self->RefreshSubmitStatuses();
 });
 Executor->OnExecutorFinished().AddLambda([WeakSelf](UMoviePipelineExecutorBase*, bool bSuccess)
 {
  TSharedPtr<SCGMainWindow> Self = StaticCastSharedPtr<SCGMainWindow>(WeakSelf.Pin());
  if (!Self.IsValid()) return;
  FCGRenderJobTracker::MarkExecutorFinished(Self->SubmitJobRows, bSuccess);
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

	const FString BaseDir = FCGConfigAssembler::ResolveBaseOutputDir(RenderSettings);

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













bool SCGMainWindow::IsRenderInProgress() const
{
 return FCGRenderExecutor::IsRenderInProgress();
}





FReply SCGMainWindow::OnGenerateMRQJobs()
{
 if (!GEditor) return FReply::Handled();
 if (IsRenderInProgress())
 {
  return FReply::Handled();
 }
 if (RunSubmitPreflight()) return FReply::Handled();
 UMoviePipelineQueue* Queue = FCGRenderExecutor::GetQueue();
 if (!Queue) return FReply::Handled();
 const int32 JobCount = FCGJobBuilder::BuildJobs(Shots, LightingQueues, RenderSettings, Queue, SubmitJobRows);
 RebuildSubmitList();
 if (JobCount > 0)
 {
  if (UMoviePipelinePIEExecutor* PIEExecutor = Cast<UMoviePipelinePIEExecutor>(FCGRenderExecutor::StartQueue())) BindJobCallbacks(PIEExecutor);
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
 if (!GEditor) return FReply::Handled();
 if (IsRenderInProgress())
 {
  return FReply::Handled();
 }
 const TSet<FString> FailedNames = FCGRenderJobTracker::CollectFailedNames(SubmitJobRows);
 if (FailedNames.Num() == 0) return FReply::Handled();
 if (RunSubmitPreflight()) return FReply::Handled();
 UMoviePipelineQueue* Queue = FCGRenderExecutor::GetQueue();
 if (!Queue) return FReply::Handled();
 if (!FCGRenderExecutor::RetainFailedJobs(Queue, FailedNames)) return FReply::Handled();
 FCGRenderJobTracker::PrepareFailedRowsForRetry(SubmitJobRows);
 if (UMoviePipelinePIEExecutor* PIEExecutor = Cast<UMoviePipelinePIEExecutor>(FCGRenderExecutor::StartQueue())) BindJobCallbacks(PIEExecutor);
 RebuildSubmitList();
 return FReply::Handled();
}



#undef LOCTEXT_NAMESPACE
