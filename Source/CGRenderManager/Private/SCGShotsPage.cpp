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
				LOCTEXT("ShotsDesc", "数据保存在当前项目的 Config/CGRenderManager文件夹中。"))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0, 18, 0, 12)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
			[
				SNew(SButton)
				.OnClicked_Lambda([this]()
				{
					FSlateApplication::Get().ClearKeyboardFocus(EFocusCause::Cleared);
					AddShot();
					return FReply::Handled();
				})
				[
					SNew(STextBlock).Text(LOCTEXT("AddShotButton", "+ 新增镜头"))
				]
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton)
				.OnClicked_Lambda([this]()
				{
					LoadShots();
					RebuildShotList();
					return FReply::Handled();
				})
				[
					SNew(STextBlock).Text(LOCTEXT("ReloadShotsButton", "重新加载"))
				]
			]
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::Get().GetBrush("ToolPanel.GroupBorder"))
			.Padding(12.0f)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					SAssignNew(ShotListBox, SVerticalBox)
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
		.Padding(8.0f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("NoShotsText", "当前还没有镜头。点击“新增镜头”创建第一条记录。"))
			.ColorAndOpacity(CGRenderManagerStyle::MutedText)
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


TSharedRef<SWidget> SCGMainWindow::MakeShotHeaderRow(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Shot->ShotNumber))
			.Font(FAppStyle::Get().GetFontStyle("Heading.Small"))
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(8.0f, 0.0f).VAlign(VAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)
			[
				SNew(SButton)
				.Text(LOCTEXT("FrameModeDefault", "默认模式"))
				.ButtonColorAndOpacity_Lambda([Shot]() { return Shot->FrameMode == ECGFrameMode::Default ? FSlateColor(FLinearColor(0.16f, 0.38f, 0.32f, 1.0f)) : FSlateColor(FLinearColor::White); })
				.OnClicked_Lambda([this, Shot]() { Shot->FrameMode = ECGFrameMode::Default; SaveShots(); RebuildShotList(); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)
			[
				SNew(SButton)
				.Text(LOCTEXT("FrameModeRange", "起始帧/结束帧"))
				.ButtonColorAndOpacity_Lambda([Shot]() { return Shot->FrameMode == ECGFrameMode::CustomRange ? FSlateColor(FLinearColor(0.16f, 0.38f, 0.32f, 1.0f)) : FSlateColor(FLinearColor::White); })
				.OnClicked_Lambda([this, Shot]() { Shot->FrameMode = ECGFrameMode::CustomRange; SaveShots(); RebuildShotList(); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton)
				.Text(LOCTEXT("FrameModeKeyframe", "关键帧"))
				.ButtonColorAndOpacity_Lambda([Shot]() { return Shot->FrameMode == ECGFrameMode::Keyframe ? FSlateColor(FLinearColor(0.16f, 0.38f, 0.32f, 1.0f)) : FSlateColor(FLinearColor::White); })
				.OnClicked_Lambda([this, Shot]() { Shot->FrameMode = ECGFrameMode::Keyframe; SaveShots(); RebuildShotList(); return FReply::Handled(); })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SButton)
			.OnClicked_Lambda([this, Shot]()
			{
				DeleteShot(Shot);
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Text(LOCTEXT("DeleteShotButton", "删除"))
			]
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeShotNumberField(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
		[
			SNew(STextBlock).Text(LOCTEXT("ShotNumberLabel", "镜头编号"))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SEditableTextBox)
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
				Shot->ShotNumber = NewNumber;
				SaveShots();
				RebuildShotList();
			})
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeShotFrameField(const TSharedPtr<FCGRenderManagerShot>& Shot, bool bStartFrame)
{
	const FText Label = bStartFrame ? LOCTEXT("StartFrameLabel", "起始帧") : LOCTEXT("EndFrameLabel", "结束帧");
	const FText ValueText = bStartFrame ? FText::AsNumber(Shot->StartFrame) : FText::AsNumber(Shot->EndFrame);

	return SNew(SBox)
		.IsEnabled(Shot->FrameMode == ECGFrameMode::CustomRange)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
			[
				SNew(STextBlock).Text(Label)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SEditableTextBox)
				.Text(ValueText)
				.OnTextCommitted_Lambda([this, Shot, bStartFrame](const FText& Text, ETextCommit::Type)
				{
					int32 Value = 0;
					if (!TryParseFrameNumber(Text.ToString(), Value))
					{
						return;
					}
					if (bStartFrame)
					{
						if (Value > Shot->EndFrame)
						{
							UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 起始帧不能大于结束帧。"));
							return;
						}
						Shot->StartFrame = Value;
					}
					else
					{
						if (Value < Shot->StartFrame)
						{
							UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 结束帧不能小于起始帧。"));
							return;
						}
						Shot->EndFrame = Value;
					}
					SaveShots();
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
				SNew(STextBlock).Text(LOCTEXT("KeyframesLabel", "关键帧"))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SEditableTextBox)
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
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 8, 0)
		[
			MakeShotNumberField(Shot)
		]
		+ SHorizontalBox::Slot().FillWidth(0.7f).Padding(0, 0, 8, 0)
		[
			MakeShotFrameField(Shot, true)
		]
		+ SHorizontalBox::Slot().FillWidth(0.7f).Padding(0, 0, 8, 0)
		[
			MakeShotFrameField(Shot, false)
		]
		+ SHorizontalBox::Slot().FillWidth(1.5f)
		[
			MakeShotKeyframeField(Shot)
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeShotRow(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::Get().GetBrush("ToolPanel.DarkGroupBorder"))
		.Padding(10.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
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