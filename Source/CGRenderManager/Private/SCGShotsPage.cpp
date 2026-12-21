#include "SCGMainWindow.h"

#include "SCGUIIncludes.h"

#include "Framework/Application/SlateApplication.h"

#define LOCTEXT_NAMESPACE "SCGMainWindow"

TSharedRef<SWidget> SCGMainWindow::MakeShotsPage()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			MakePageHeader(
				LOCTEXT("ShotsTitle", "镜头管理"),
				LOCTEXT("ShotsDesc", "统一管理镜头编号与帧范围，设置将保存在当前项目中。"))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 16.0f, 0.0f, 12.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
				.Padding(FMargin(14.0f, 9.0f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 10.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("ShotCountLabel", "镜头总数"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
						.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this]() { return FText::AsNumber(Shots.Num()); })
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Title"))
						.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
					]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Secondary"))))
				.OnClicked_Lambda([this]()
				{
					LoadShots();
					RebuildShotList();
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(LOCTEXT("ReloadShotsButton", "重新加载"))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
					.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Primary"))))
				.OnClicked_Lambda([this]()
				{
					FSlateApplication::Get().ClearKeyboardFocus(EFocusCause::Cleared);
					AddShot();
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(LOCTEXT("AddShotButton", "+  新增镜头"))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
					.ColorAndOpacity(FLinearColor::White)
				]
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 0.0f, 0.0f, 10.0f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("ShotWorkflowHint", "工作流  /  新建镜头 → 设置帧范围或关键帧 → 在灯光拆解与提交渲染中使用"))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
			.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel"))
			.Padding(FMargin(14.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(2.0f, 0.0f, 0.0f, 12.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("ShotListHeading", "镜头列表"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
						.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("ShotListColumnHint", "编号        帧设置模式        参数"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
						.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
					]
				]
				+ SVerticalBox::Slot().FillHeight(1.0f)
				[
					SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					SAssignNew(ShotListBox, SVerticalBox)
				]
				]
			]
		];
}

void SCGMainWindow::LoadShots()
{
	FCGShotStore::LoadShots(Shots);
}

bool SCGMainWindow::SaveShots()
{
	return FCGShotStore::SaveShots(Shots);
}

void SCGMainWindow::AddShot()
{
	int32 Suffix = 1;
	FString Candidate;
	bool bExists = true;
	while (bExists)
	{
		Candidate = FString::Printf(TEXT("Shot%03d"), Suffix++);
		bExists = Shots.ContainsByPredicate([&Candidate](const TSharedPtr<FCGRenderManagerShot>& Existing)
		{
			return Existing.IsValid() && Existing->ShotNumber.Equals(Candidate, ESearchCase::IgnoreCase);
		});
	}

	TSharedPtr<FCGRenderManagerShot> NewShot = MakeShared<FCGRenderManagerShot>();
	NewShot->ShotNumber = Candidate;
	NewShot->StartFrame = 0;
	NewShot->EndFrame = 100;
	NewShot->Keyframes = TEXT("");
	Shots.Add(NewShot);

	SaveShots();
	RebuildShotList();
}

void SCGMainWindow::DeleteShot(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	if (!Shot.IsValid())
	{
		return;
	}

	// 记录删除后应保持选中的镜头：优先沿用当前选中项，其次退到相邻项。
	FString NextShotNumber;
	if (Shots.IsValidIndex(LightingShotIndex) && Shots[LightingShotIndex] == Shot)
	{
		const int32 NextIndex = Shots.IsValidIndex(LightingShotIndex + 1) ? LightingShotIndex + 1 : LightingShotIndex - 1;
		if (Shots.IsValidIndex(NextIndex) && Shots[NextIndex].IsValid())
		{
			NextShotNumber = Shots[NextIndex]->ShotNumber;
		}
	}
	else if (Shots.IsValidIndex(LightingShotIndex) && Shots[LightingShotIndex].IsValid())
	{
		NextShotNumber = Shots[LightingShotIndex]->ShotNumber;
	}

	// 同步清理该镜头的小队列，避免 LightingData.json 里残留孤立数据（重新建同名镜头会“复活”旧队列）。
	LightingQueues.Remove(Shot->ShotNumber);
	Shots.Remove(Shot);
	SaveShots();
	SaveLighting();

	// 删除后下标整体前移，按镜头编号重新定位选中项。
	LightingShotIndex = INDEX_NONE;
	LightingQueueIndex = INDEX_NONE;
	if (!NextShotNumber.IsEmpty())
	{
		for (int32 Index = 0; Index < Shots.Num(); ++Index)
		{
			if (Shots[Index].IsValid() && Shots[Index]->ShotNumber == NextShotNumber)
			{
				LightingShotIndex = Index;
				break;
			}
		}
	}

	RebuildShotList();
}

void SCGMainWindow::RebuildShotList()
{
	if (!ShotListBox.IsValid())
	{
		return;
	}

	if (!Shots.IsValidIndex(LightingShotIndex))
	{
		LightingShotIndex = -1;
		LightingQueueIndex = -1;
	}

	ShotListBox->ClearChildren();

	if (Shots.IsEmpty())
	{
		ShotListBox->AddSlot()
		.AutoHeight()
		.Padding(4.0f)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
			.Padding(FMargin(20.0f, 24.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("NoShotsTitle", "还没有镜头"))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
					.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 7.0f, 0.0f, 0.0f).HAlign(HAlign_Center)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("NoShotsText", "点击右上角“新增镜头”，创建第一条镜头记录。"))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
					.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
				]
			]
		];
		RebuildLightingShotList();
		RebuildLightingQueueList();
		return;
	}

	for (const TSharedPtr<FCGRenderManagerShot>& Shot : Shots)
	{
		ShotListBox->AddSlot()
		.AutoHeight()
		.Padding(0, 0, 0, 8)
		[
			MakeShotRow(Shot)
		];
	}

	// 镜头变化后同步灯光拆解页的镜头 / 小队列列表。
	RebuildLightingShotList();
	RebuildLightingQueueList();
}


TSharedRef<SWidget> SCGMainWindow::MakeShotFrameModeButton(const TSharedPtr<FCGRenderManagerShot>& Shot, ECGFrameMode Mode, const FText& Label)
{
	return SNew(SButton)
		.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Secondary"))))
		.ButtonColorAndOpacity_Lambda([Shot, Mode]()
		{
			return Shot.IsValid() && Shot->FrameMode == Mode
				? FSlateColor(FCGUIStyle::ColorAccent())
				: FSlateColor(FCGUIStyle::ColorCard());
		})
		.OnClicked_Lambda([this, Shot, Mode]()
		{
			if (Shot.IsValid())
			{
				Shot->FrameMode = Mode;
				SaveShots();
				RebuildShotList();
			}
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text(Label)
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
			.ColorAndOpacity(Shot.IsValid() && Shot->FrameMode == Mode ? FLinearColor::White : FCGUIStyle::ColorTextSecondary())
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeShotHeaderRow(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 12.0f, 0.0f)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Badge.Info"))
			.BorderBackgroundColor(FLinearColor(0.10f, 0.20f, 0.32f, 1.0f))
			.Padding(FMargin(10.0f, 5.0f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Shot->ShotNumber))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
				.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("ShotFrameModeLabel", "帧设置模式"))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
			.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 10.0f, 0.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 5.0f, 0.0f)
			[ MakeShotFrameModeButton(Shot, ECGFrameMode::Default, LOCTEXT("FrameModeDefault", "默认")) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 5.0f, 0.0f)
			[ MakeShotFrameModeButton(Shot, ECGFrameMode::CustomRange, LOCTEXT("FrameModeRange", "帧范围")) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[ MakeShotFrameModeButton(Shot, ECGFrameMode::Keyframe, LOCTEXT("FrameModeKeyframe", "关键帧")) ]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SButton)
			.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Quiet"))))
			.ToolTipText(LOCTEXT("DeleteShotTooltip", "删除此镜头及其关联的灯光拆解队列"))
			.OnClicked_Lambda([this, Shot]()
			{
				DeleteShot(Shot);
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(LOCTEXT("DeleteShotButton", "删除"))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
				.ColorAndOpacity(FCGUIStyle::ColorDanger())
			]
		]
	;
}

TSharedRef<SWidget> SCGMainWindow::MakeShotNumberField(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
		[
			SNew(STextBlock).Text(LOCTEXT("ShotNumberLabel", "镜头编号")).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small")).ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SEditableTextBox)
			.Style(&FCGUIStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(FName(TEXT("CG.Input.Text"))))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.Text(FText::FromString(Shot->ShotNumber))
			.OnTextCommitted_Lambda([this, Shot](const FText& Text, ETextCommit::Type)
			{
				const FString NewNumber = Text.ToString().TrimStartAndEnd();
				if (NewNumber.IsEmpty())
				{
					return;
				}
				const bool bDuplicate = Shots.ContainsByPredicate([&](const TSharedPtr<FCGRenderManagerShot>& Other)
				{
					return Other.IsValid() && Other != Shot && Other->ShotNumber.Equals(NewNumber, ESearchCase::IgnoreCase);
				});
				if (bDuplicate)
				{
					UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 镜头编号重复: %s"), *NewNumber);
					return;
				}

				// 改号时同步迁移灯光拆解数据，避免旧编号下的队列变成孤立数据（改回旧号时「复活」）。
				const FString OldNumber = Shot->ShotNumber;
				if (!NewNumber.Equals(OldNumber, ESearchCase::CaseSensitive))
				{
					if (TArray<FCGSmallQueue>* OldQueues = LightingQueues.Find(OldNumber))
					{
						TArray<FCGSmallQueue> MigratedQueues = *OldQueues;
						LightingQueues.Remove(OldNumber);
						TArray<FCGSmallQueue>& TargetQueues = LightingQueues.FindOrAdd(NewNumber);
						TargetQueues.Append(MigratedQueues);
						UE_LOG(LogCGRenderManager, Log, TEXT("[CGRenderManager] 镜头改号 %s → %s，已迁移 %d 条灯光拆解队列。"), *OldNumber, *NewNumber, MigratedQueues.Num());
						SaveLighting();
					}
				}

				Shot->ShotNumber = NewNumber;
				SaveShots();
				RebuildShotList();
			})
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeShotFrameField(const TSharedPtr<FCGRenderManagerShot>& Shot, bool bStartFrame)
{
	const FText Label = bStartFrame ? LOCTEXT("StartFrameLabel", "起始帧") : LOCTEXT("EndFrameLabel", "结束帧");

	// 文本框指针用二层 shared 持有：构造时先捕获持有者，运行期再取真实指针，
	// 这样提交回调里能把「数据里的真实值」写回界面，避免显示值与 Job 实际帧数不一致。
	TSharedPtr<TSharedPtr<SEditableTextBox>> FrameBoxHolder = MakeShareable(new TSharedPtr<SEditableTextBox>());

	return SNew(SBox)
		.IsEnabled(Shot->FrameMode == ECGFrameMode::CustomRange)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
			[
				SNew(STextBlock).Text(Label).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small")).ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SAssignNew(*FrameBoxHolder, SEditableTextBox)
				.Style(&FCGUIStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(FName(TEXT("CG.Input.Text"))))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
				.Text(FText::AsNumber(bStartFrame ? Shot->StartFrame : Shot->EndFrame))
				.OnTextCommitted_Lambda([this, Shot, bStartFrame, FrameBoxHolder](const FText& Text, ETextCommit::Type)
				{
					int32 Value = 0;
					if (!TryParseFrameNumber(Text.ToString(), Value))
					{
						// 非法输入：把界面恢复为数据里的值。
						if (FrameBoxHolder.IsValid() && FrameBoxHolder->IsValid())
						{
							(*FrameBoxHolder)->SetText(FText::AsNumber(bStartFrame ? Shot->StartFrame : Shot->EndFrame));
						}
						return;
					}

					// 不拦截「起始帧 > 结束帧」：允许先填其中一边，提交 Job 时统一用 Min/Max 归一；
					// 拦截会让本次输入被静默丢弃（典型：先填起始帧 141，结束帧还是默认的 100）。
					if (bStartFrame)
					{
						Shot->StartFrame = Value;
					}
					else
					{
						Shot->EndFrame = Value;
					}
					SaveShots();

					// 回写一次，顺带去掉前导零等格式差异。
					if (FrameBoxHolder.IsValid() && FrameBoxHolder->IsValid())
					{
						(*FrameBoxHolder)->SetText(FText::AsNumber(Value));
					}
				})
			]
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeShotKeyframeField(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	return SNew(SBox)
		.IsEnabled(Shot->FrameMode == ECGFrameMode::Keyframe)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
			[
				SNew(STextBlock).Text(LOCTEXT("KeyframesLabel", "关键帧")).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small")).ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SEditableTextBox)
				.Style(&FCGUIStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(FName(TEXT("CG.Input.Text"))))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
				.Text(FText::FromString(Shot->Keyframes))
				.HintText(LOCTEXT("KeyframesHint", "请输入整数"))
				.OnTextCommitted_Lambda([this, Shot](const FText& Text, ETextCommit::Type)
				{
					const FString Input = Text.ToString().TrimStartAndEnd();
					if (Input.IsEmpty())
					{
						Shot->Keyframes.Empty();
						SaveShots();
						return;
					}

					// 关键帧只接受单个整数。
					int32 FrameNumber = 0;
					if (!TryParseFrameNumber(Input, FrameNumber))
					{
						UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 关键帧必须是单个整数: %s"), *Input);
						return;
					}

					Shot->Keyframes = FString::FromInt(FrameNumber);
					SaveShots();
				})
			]
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeShotFieldsRow(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0.0f, 0.0f, 10.0f, 0.0f)
		[
			MakeShotNumberField(Shot)
		]
		+ SHorizontalBox::Slot().FillWidth(0.75f).Padding(0.0f, 0.0f, 10.0f, 0.0f)
		[
			MakeShotFrameField(Shot, true)
		]
		+ SHorizontalBox::Slot().FillWidth(0.75f).Padding(0.0f, 0.0f, 10.0f, 0.0f)
		[
			MakeShotFrameField(Shot, false)
		]
		+ SHorizontalBox::Slot().FillWidth(1.4f)
		[
			MakeShotKeyframeField(Shot)
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeShotRow(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	return SNew(SBorder)
		.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
		.Padding(FMargin(14.0f, 12.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				MakeShotHeaderRow(Shot)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				MakeShotFieldsRow(Shot)
			]
		];
}



#undef LOCTEXT_NAMESPACE
