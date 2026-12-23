#include "SCGMainWindow.h"

#include "SCGUIIncludes.h"

#include "Framework/Application/SlateApplication.h"

#define LOCTEXT_NAMESPACE "SCGMainWindow"

namespace
{
	/** 关键帧模式下关键帧为空或不是单个整数时，卡片底行的「生效范围」会变成琥珀色告警。 */
	bool IsShotRangeTipWarning(const FCGRenderManagerShot& Shot)
	{
		int32 Keyframe = 0;
		return Shot.FrameMode == ECGFrameMode::Keyframe && !TryParseFrameNumber(Shot.Keyframes, Keyframe);
	}

	FText GetShotRangePrefixText(const FCGRenderManagerShot& Shot)
	{
		return IsShotRangeTipWarning(Shot) ? FText::GetEmpty() : LOCTEXT("ShotRangePrefix", "生效范围：");
	}

	FText GetShotRangeStrongText(const FCGRenderManagerShot& Shot)
	{
		if (Shot.FrameMode == ECGFrameMode::CustomRange)
		{
			const int32 FirstFrame = FMath::Min(Shot.StartFrame, Shot.EndFrame);
			const int32 LastFrame = FMath::Max(Shot.StartFrame, Shot.EndFrame);
			return FText::Format(LOCTEXT("ShotRangeCustomStrong", "将渲染 {0} → {1} 帧"), FText::AsNumber(FirstFrame), FText::AsNumber(LastFrame));
		}
		if (Shot.FrameMode == ECGFrameMode::Keyframe)
		{
			int32 Keyframe = 0;
			if (TryParseFrameNumber(Shot.Keyframes, Keyframe))
			{
				return FText::Format(LOCTEXT("ShotRangeKeyframeStrong", "只渲染第 {0} 帧"), FText::AsNumber(Keyframe));
			}
			return Shot.Keyframes.TrimStartAndEnd().IsEmpty()
				? LOCTEXT("ShotRangeKeyframeEmptyStrong", "关键帧为空")
				: LOCTEXT("ShotRangeKeyframeInvalidStrong", "关键帧无效");
		}
		return LOCTEXT("ShotRangeDefaultStrong", "使用 Sequencer 自身的播放区间");
	}

	FText GetShotRangeSuffixText(const FCGRenderManagerShot& Shot)
	{
		if (Shot.FrameMode == ECGFrameMode::CustomRange)
		{
			return LOCTEXT("ShotRangeCustomSuffix", "（结束帧按 +1 处理）");
		}
		if (Shot.FrameMode == ECGFrameMode::Keyframe)
		{
			int32 Keyframe = 0;
			if (TryParseFrameNumber(Shot.Keyframes, Keyframe))
			{
				return LOCTEXT("ShotRangeKeyframeSuffix", "（起帧 = 关键帧，止帧 = 关键帧 + 1）");
			}
			return LOCTEXT("ShotRangeKeyframeWarnSuffix", "：生成 Job 时将回退为默认模式，并写入 Output Log 警告");
		}
		return FText::GetEmpty();
	}

	const FLinearColor& GetShotRangeTipColor(const FCGRenderManagerShot& Shot, bool bStrong)
	{
		if (IsShotRangeTipWarning(Shot))
		{
			// 告警行：琥珀色。样稿里的常规蓝灰提示不适用于这里，整行统一成同一色相。
			static const FLinearColor WarnText(FColor(232, 189, 124));
			static const FLinearColor WarnStrong(FColor(240, 205, 147));
			return bStrong ? WarnStrong : WarnText;
		}
		return bStrong ? FCGUIStyle::ColorTipStrong() : FCGUIStyle::ColorTipText();
	}
}

TSharedRef<SWidget> SCGMainWindow::MakeShotsPage()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Top)
			[
				MakePageHeader(
					LOCTEXT("ShotsTitle", "镜头管理"),
					LOCTEXT("ShotsDesc", "统一管理镜头编号与帧范围，设置将保存在当前项目Config中。"))
			]
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(0.0f, 14.0f, 0.0f, 0.0f)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel"))
			.Padding(FMargin(16.0f, 14.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("ShotListHeading", "镜头列表"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
						.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
					[
						// 计数徽标用提交渲染页同款中性胶囊（中性灰字），整页唯一的蓝色主按钮只剩「+  新增镜头」。
						SNew(SBorder)
						.BorderImage(FCGUIStyle::Get().GetBrush("CG.Pill.Neutral"))
						.Padding(FMargin(8.0f, 2.0f))
						[
							SNew(STextBlock)
							.Text_Lambda([this]() { return FText::Format(LOCTEXT("ShotCountBadge", "共 {0} 个镜头"), FText::AsNumber(Shots.Num())); })
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
							.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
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
							.ColorAndOpacity(FSlateColor::UseForeground())
						]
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
	PendingDeleteShot.Reset();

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
	PendingDeleteShot.Reset();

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

	// 「待删除镜像头」已经被删掉（或镜头数组已重建）时，清掉过期的待确认状态。
	if (const TSharedPtr<FCGRenderManagerShot> PendingShot = PendingDeleteShot.Pin())
	{
		if (!Shots.Contains(PendingShot))
		{
			PendingDeleteShot.Reset();
		}
	}
	else
	{
		PendingDeleteShot.Reset();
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
	// 三段分段控件：选中态（AccentSoft 底 + Accent 描边 + 白字）与未选中态用两套 FButtonStyle，
	// 文字前景色交给按钮样式（UseForeground），悬停/按下/禁用态由 SButton 自动切换。
	const bool bSelected = Shot.IsValid() && Shot->FrameMode == Mode;
	const FName ButtonStyleName = bSelected ? FName(TEXT("CG.Button.Segment.Selected")) : FName(TEXT("CG.Button.Segment"));
	return SNew(SButton)
		.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(ButtonStyleName))
		.OnClicked_Lambda([this, Shot, Mode]()
		{
			if (Shot.IsValid() && Shot->FrameMode != Mode)
			{
				Shot->FrameMode = Mode;
				PendingDeleteShot.Reset();
				SaveShots();
				RebuildShotList();
			}
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text(Label)
			.Font(FCGUIStyle::Get().GetFontStyle(bSelected ? "CG.Font.BodyBold" : "CG.Font.Body"))
			.ColorAndOpacity(FSlateColor::UseForeground())
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeShotModeSegment(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 8.0f, 0.0f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("ShotFrameModeLabel", "帧范围模式："))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
			.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			// 深色槽 + 内边距 2 + 按钮间距 2：选中态不再是实心亮蓝，而是 AccentSoft 底 + Accent 描边。
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Segment"))
			.Padding(FMargin(2.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[ MakeShotFrameModeButton(Shot, ECGFrameMode::Default, LOCTEXT("FrameModeDefault", "默认")) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(2.0f, 0.0f, 0.0f, 0.0f)
				[ MakeShotFrameModeButton(Shot, ECGFrameMode::CustomRange, LOCTEXT("FrameModeCustom", "自定义帧")) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(2.0f, 0.0f, 0.0f, 0.0f)
				[ MakeShotFrameModeButton(Shot, ECGFrameMode::Keyframe, LOCTEXT("FrameModeKeyframe", "关键帧")) ]
			]
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeShotRangeTip(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	// 圆形「!」徽标（普通：蓝灰描边；告警：琥珀描边）+ 前缀 / 加粗取值 / 后缀三段文字。
	// 文本与颜色都走 Lambda，切换模式或改关键帧后 RebuildShotList 会立刻反映新的「生效范围」。
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 6.0f, 0.0f)
		[
			SNew(SBox).WidthOverride(14.0f).HeightOverride(14.0f)
			[
				SNew(SBorder)
				.BorderImage_Lambda([Shot]()
				{
					const bool bWarn = Shot.IsValid() && IsShotRangeTipWarning(*Shot);
					return FCGUIStyle::Get().GetBrush(bWarn ? FName(TEXT("CG.TipBadge.Warn")) : FName(TEXT("CG.TipBadge")));
				})
				.Padding(FMargin(0.0f))
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("ShotRangeTipIcon", "!"))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.TinyBold"))
					.ColorAndOpacity_Lambda([Shot]()
					{
						return Shot.IsValid() && IsShotRangeTipWarning(*Shot)
							? FLinearColor(FColor(240, 205, 147))
							: FLinearColor(FColor(145, 177, 212));
					})
				]
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text_Lambda([Shot]() { return Shot.IsValid() ? GetShotRangePrefixText(*Shot) : FText::GetEmpty(); })
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
			.ColorAndOpacity_Lambda([Shot]() { return Shot.IsValid() ? GetShotRangeTipColor(*Shot, false) : FCGUIStyle::ColorTipText(); })
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text_Lambda([Shot]() { return Shot.IsValid() ? GetShotRangeStrongText(*Shot) : FText::GetEmpty(); })
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.SmallBold"))
			.ColorAndOpacity_Lambda([Shot]() { return Shot.IsValid() ? GetShotRangeTipColor(*Shot, true) : FCGUIStyle::ColorTipStrong(); })
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text_Lambda([Shot]() { return Shot.IsValid() ? GetShotRangeSuffixText(*Shot) : FText::GetEmpty(); })
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
			.ColorAndOpacity_Lambda([Shot]() { return Shot.IsValid() ? GetShotRangeTipColor(*Shot, false) : FCGUIStyle::ColorTipText(); })
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeShotFooterRow(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
		[
			MakeShotRangeTip(Shot)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.0f, 0.0f, 0.0f, 0.0f)
		[
			// 删除从卡头移到卡底最右：深色底 + 描边 + 危险红字的小按钮；点击不立即删除，先原地换成确认条。
			SNew(SButton)
			.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.ShotDelete"))))
			.ToolTipText(LOCTEXT("DeleteShotTooltip", "删除此镜头及其关联的灯光拆解队列"))
			.OnClicked_Lambda([this, Shot]()
			{
				PendingDeleteShot = Shot;
				RebuildShotList();
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(LOCTEXT("DeleteShotButton", "删除"))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.SmallBold"))
				.ColorAndOpacity(FSlateColor::UseForeground())
			]
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeShotDeleteConfirmRow(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	return SNew(SBorder)
		.BorderImage(FCGUIStyle::Get().GetBrush("CG.InlineConfirm"))
		.Padding(FMargin(8.0f, 6.0f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 6.0f, 0.0f)
			[
				SNew(SBox).WidthOverride(16.0f).HeightOverride(16.0f)
				[
					SNew(SBorder)
					.BorderImage(FCGUIStyle::Get().GetBrush("CG.DeleteBadge"))
					.Padding(FMargin(0.0f))
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("DeleteConfirmIcon", "!"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.TinyBold"))
						.ColorAndOpacity(FCGUIStyle::ColorDangerText())
					]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 10.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(FText::Format(LOCTEXT("DeleteShotConfirmTitleFormat", "删除 {0}？"), FText::FromString(Shot->ShotNumber)))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.BodyBold"))
				.ColorAndOpacity(FLinearColor(FColor(232, 238, 245)))
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(0.0f, 0.0f, 10.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("DeleteShotConfirmNote", "同时移除它在灯光拆解里的小队列"))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
				.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 6.0f, 0.0f)
			[
				SNew(SButton)
				.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.InlineCancel"))))
				.OnClicked_Lambda([this]()
				{
					PendingDeleteShot.Reset();
					RebuildShotList();
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(LOCTEXT("DeleteShotCancel", "取消"))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.SmallBold"))
					.ColorAndOpacity(FSlateColor::UseForeground())
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SButton)
				.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.InlineDanger"))))
				.OnClicked_Lambda([this, Shot]()
				{
					PendingDeleteShot.Reset();
					DeleteShot(Shot);
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(LOCTEXT("DeleteShotConfirm", "确认删除"))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.SmallBold"))
					.ColorAndOpacity(FSlateColor::UseForeground())
				]
			]
		];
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
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.BodyBold"))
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
				// 不生效的字段标签一起压暗，字段的值仍保留（切回对应模式后恢复可编辑）。
				SNew(STextBlock).Text(Label).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small")).ColorAndOpacity_Lambda([Shot]() -> FLinearColor
				{
					return Shot.IsValid() && Shot->FrameMode == ECGFrameMode::CustomRange
						? FCGUIStyle::ColorTextSecondary()
						: FCGUIStyle::ColorTextMuted();
				})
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
				SNew(STextBlock).Text(LOCTEXT("KeyframesLabel", "关键帧")).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small")).ColorAndOpacity_Lambda([Shot]() -> FLinearColor
				{
					return Shot.IsValid() && Shot->FrameMode == ECGFrameMode::Keyframe
						? FCGUIStyle::ColorTextSecondary()
						: FCGUIStyle::ColorTextMuted();
				})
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
						RebuildShotList();
						return;
					}

					// 关键帧只接受单个整数；非法输入不丢弃：原样存起来，让卡片底行的告警与提交页的回退警告都能看到。
					int32 FrameNumber = 0;
					if (!TryParseFrameNumber(Input, FrameNumber))
					{
						Shot->Keyframes = Input;
						UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 关键帧必须是单个整数: %s"), *Input);
						SaveShots();
						RebuildShotList();
						return;
					}

					Shot->Keyframes = FString::FromInt(FrameNumber);
					SaveShots();
					RebuildShotList();
				})
			]
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeShotFieldsRow(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	// 首行进一层 SubCard：镜头编号（118 宽，加粗）→ 起始帧 / 结束帧 / 关键帧（三等分）→ 帧范围模式分段控件。
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 12.0f, 0.0f)
		[
			SNew(SBox).WidthOverride(118.0f)
			[
				MakeShotNumberField(Shot)
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 12.0f, 0.0f)
		[
			MakeShotFrameField(Shot, true)
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 12.0f, 0.0f)
		[
			MakeShotFrameField(Shot, false)
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 16.0f, 0.0f)
		[
			MakeShotKeyframeField(Shot)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 0.0f, 2.0f)
		[
			MakeShotModeSegment(Shot)
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeShotRow(const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	const bool bConfirmDelete = Shot.IsValid() && PendingDeleteShot.Pin() == Shot;

	return SNew(SBorder)
		.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
		.Padding(FMargin(14.0f, 10.0f, 14.0f, 11.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.SubCard"))
				.Padding(FMargin(12.0f, 9.0f))
				[
					MakeShotFieldsRow(Shot)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 9.0f, 0.0f, 0.0f)
			[
				// 底行：左边「生效范围」提示，右边「删除」；点删除后整行原地换成确认条。
				bConfirmDelete ? MakeShotDeleteConfirmRow(Shot) : MakeShotFooterRow(Shot)
			]
		];
}



#undef LOCTEXT_NAMESPACE
