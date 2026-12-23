#include "SCGMainWindow.h"

#include "SCGUIIncludes.h"
#include "CGLightRenameObject.h"
#include "CGUIState.h"
#include "LightRename/CGLightRenameCustomization.h"

#define LOCTEXT_NAMESPACE "SCGMainWindow"

namespace
{
	/** 扫描结果卡里的计数胶囊（卡头统计 + 大 / 小文件夹计数）：与镜头管理 / 渲染参数页同款中性胶囊。 */
	TSharedRef<SWidget> MakeRenameCountBadge(const FText& Text)
	{
		return SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Pill.Neutral"))
			.Padding(FMargin(8.0f, 2.0f))
			[
				SNew(STextBlock)
				.Text(Text)
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
				.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
			];
	}

	/** 嵌套子卡（小文件夹）的折叠区：CG.SubCard.Inset 底 + Body 字号标题，展开状态按 key 记住。 */
	TSharedRef<SWidget> MakeRenameNestedExpandable(TSharedRef<SWidget> HeaderContent, TSharedRef<SWidget> Body, const FString& StateKey)
	{
		return SNew(SExpandableArea)
			.Style(&FAppStyle::Get().GetWidgetStyle<FExpandableAreaStyle>(FName(TEXT("ExpandableArea"))))
			.InitiallyCollapsed(!CGUIState::IsLightingAreaExpanded(StateKey, true))
			.OnAreaExpansionChanged_Lambda([StateKey](bool bExpanded) { CGUIState::SetLightingAreaExpanded(StateKey, bExpanded); })
			.AreaTitleFont(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.HeaderPadding(FMargin(5.0f, 2.0f))
			.Padding(FMargin(6.0f, 0.0f, 6.0f, 4.0f))
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.SubCard.Inset"))
			.HeaderContent()
			[ HeaderContent ]
			.BodyContent()
			[ Body ];
	}

	/** 大 / 小文件夹勾选框的三态：全选 Checked、全不选 Unchecked、部分勾选 Undetermined。SmallFolder 为空表示整个大文件夹。 */
	ECheckBoxState GetRenameFolderCheckState(const TArray<UCGLightRenameObject::FCGLightRenameItem>& Items, const FString& BigFolder, const FString& SmallFolder)
	{
		int32 TotalCount = 0;
		int32 SelectedCount = 0;
		for (const UCGLightRenameObject::FCGLightRenameItem& Item : Items)
		{
			if (Item.BigFolder != BigFolder)
			{
				continue;
			}
			if (!SmallFolder.IsEmpty() && Item.SmallFolder != SmallFolder)
			{
				continue;
			}

			++TotalCount;
			if (Item.bSelected)
			{
				++SelectedCount;
			}
		}

		if (SelectedCount == 0)
		{
			return ECheckBoxState::Unchecked;
		}
		return (SelectedCount == TotalCount) ? ECheckBoxState::Checked : ECheckBoxState::Undetermined;
	}

	/** 把大文件夹（或其中一个小文件夹）下的全部 Actor 设为勾选 / 取消勾选。 */
	void SetRenameFolderSelected(TArray<UCGLightRenameObject::FCGLightRenameItem>& Items, const FString& BigFolder, const FString& SmallFolder, bool bSelected)
	{
		for (UCGLightRenameObject::FCGLightRenameItem& Item : Items)
		{
			if (Item.BigFolder != BigFolder)
			{
				continue;
			}
			if (!SmallFolder.IsEmpty() && Item.SmallFolder != SmallFolder)
			{
				continue;
			}
			Item.bSelected = bSelected;
		}
	}
}

TSharedRef<SWidget> SCGMainWindow::MakeLightRenamePage()
{
	const TSharedRef<SWidget> RulesCard = SNew(SBorder)
		.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
		.Padding(FMargin(14.0f, 12.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
			[
				SNew(STextBlock).Text(LOCTEXT("RenameRulesTitle", "命名规则"))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
				.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				FCGLightRenameCustomization::MakeWidget(LightRenameObject)
			]
		];

	const TSharedRef<SWidget> ResultsCard = SNew(SBorder)
		.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
		.Padding(FMargin(14.0f, 12.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(LOCTEXT("RenameResultsTitle", "扫描结果"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
						.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(SBorder)
						.BorderImage(FCGUIStyle::Get().GetBrush("CG.Pill.Neutral"))
						.Padding(FMargin(8.0f, 2.0f))
						.Visibility_Lambda([this]()
						{
							return (LightRenameObject && LightRenameObject->Items.Num() > 0) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
						})
						[
							SNew(STextBlock)
							.Text_Lambda([this]()
							{
								if (!LightRenameObject || LightRenameObject->Items.Num() == 0)
								{
									return FText::GetEmpty();
								}
								TSet<FString> FolderPairs;
								FolderPairs.Reserve(LightRenameObject->Items.Num());
								int32 SelectedCount = 0;
								for (const UCGLightRenameObject::FCGLightRenameItem& Item : LightRenameObject->Items)
								{
									FolderPairs.Add(Item.BigFolder + TEXT("/") + Item.SmallFolder);
									if (Item.bSelected)
									{
										++SelectedCount;
									}
								}
								return FText::FromString(FString::Printf(TEXT("共 %d 个文件夹  /  %d 个 Actor  /  已选 %d"), FolderPairs.Num(), LightRenameObject->Items.Num(), SelectedCount));
							})
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
							.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SNew(SSpacer).Size(FVector2D(8.0f, 1.0f))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SButton).TextStyle(&FCGUIStyle::Get().GetWidgetStyle<FTextBlockStyle>(FName(TEXT("CG.ButtonText"))))
						.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Primary"))
						.Text(LOCTEXT("ScanLightsButton", "扫描场景灯光"))
						.OnClicked(this, &SCGMainWindow::OnScanLightsClicked)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(SButton).TextStyle(&FCGUIStyle::Get().GetWidgetStyle<FTextBlockStyle>(FName(TEXT("CG.ButtonText"))))
						.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Primary"))
						.IsEnabled_Lambda([this]()
						{
							if (!LightRenameObject || LightRenameObject->Items.Num() == 0)
							{
								return false;
							}
							for (const UCGLightRenameObject::FCGLightRenameItem& Item : LightRenameObject->Items)
							{
								if (Item.bSelected)
								{
									return true;
								}
							}
							return false;
						})
						.ToolTipText_Lambda([this]()
						{
							if (!LightRenameObject || LightRenameObject->Items.Num() == 0)
							{
								return LOCTEXT("RenameLightsTipNeedScan", "还没有扫描结果，请先扫描场景灯光");
							}
							for (const UCGLightRenameObject::FCGLightRenameItem& Item : LightRenameObject->Items)
							{
								if (Item.bSelected)
								{
									return FText::GetEmpty();
								}
							}
							return LOCTEXT("RenameLightsTipNeedSelect", "还没有勾选任何 Actor");
						})
						.Text(LOCTEXT("RenameLightsButton", "一键改名"))
						.OnClicked(this, &SCGMainWindow::OnRenameLightsClicked)
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 0.0f)
				[
					SNew(SHorizontalBox)
					.Visibility_Lambda([this]()
					{
						return bLightRenameHasLastResult ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
					})
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 5.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("RenameLastResultTick", "✓"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
						.ColorAndOpacity(FCGUIStyle::ColorSuccessText())
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							if (!bLightRenameHasLastResult)
							{
								return FText::GetEmpty();
							}
							return FText::FromString(FString::Printf(
								TEXT("上次改名：已改名 %d 个 · 跳过 %d 个（已一致）· 未勾选 %d 个"),
								LightRenameLastRenamedCount, LightRenameLastSkippedCount, LightRenameLastUnselectedCount));
						})
						.ToolTipText(LOCTEXT("RenameLastResultTip", "「跳过」包括：Actor 已失效、命名组合为空、名字剥掉前缀后为空、名字已与命名组合一致。"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
						.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
					]
				]
			]
			+ SVerticalBox::Slot().FillHeight(1.0f)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[ SAssignNew(LightRenameListBox, SVerticalBox) ]
			]
		];

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Top)
			[
				MakePageHeader(
					LOCTEXT("LightRenameTitle", "灯光改名"),
					LOCTEXT("LightRenameSubtitle", "按场景灯光文件夹结构批量整理 Actor 名称"))
			]
		]
		+ SVerticalBox::Slot().FillHeight(1.0f).Padding(0.0f, 14.0f, 0.0f, 0.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				RulesCard
			]
			+ SVerticalBox::Slot().FillHeight(1.0f)
			[
				ResultsCard
			]
		];
}

FReply SCGMainWindow::OnScanLightsClicked()
{
	if (!LightRenameObject)
	{
		return FReply::Handled();
	}

	LightRenameObject->Items.Reset();
	// 重新扫描后清空上次改名回显（只清界面统计，不改动任何数据）。
	bLightRenameHasLastResult = false;
	LightRenameLastRenamedCount = 0;
	LightRenameLastSkippedCount = 0;
	LightRenameLastUnselectedCount = 0;
	// 记录「已扫描」状态：0 结果时用于区分「从未扫描」与「扫描到但没有 _Light 大文件夹」。
	bLightRenameScanned = true;

	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World)
	{
		RebuildLightRenameList();
		return FReply::Handled();
	}

	int32 SkippedCount = 0;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor)
		{
			continue;
		}

		const FString FolderPath = Actor->GetFolderPath().ToString();
		if (FolderPath.IsEmpty() || !IsLightFolderPath(FolderPath))
		{
			continue;
		}

		// 只收 xxx_Light 下子文件夹里的 Actor；直接躺在 _Light 根下（没有子文件夹）的跳过。
		TArray<TPair<FString, FString>> Layers;
		GetLightFolderLayers(FolderPath, Layers);
		if (Layers.Num() == 0)
		{
			++SkippedCount;
			continue;
		}

		const TPair<FString, FString>& Layer = Layers.Last();

		UCGLightRenameObject::FCGLightRenameItem Item;
		Item.ActorPtr = Actor;
		// 严格记录扫描瞬间的原始 ActorLabel（不做任何前缀剥离），作为命名组合的末段。
		Item.OriginalLabel = Actor->GetActorLabel();
		Item.BigFolder = Layer.Key;
		Item.SmallFolder = Layer.Value;
		LightRenameObject->Items.Add(Item);
	}

	// 稳定顺序：大文件夹 → 小文件夹 → 原物件名称。
	LightRenameObject->Items.Sort([](const UCGLightRenameObject::FCGLightRenameItem& A, const UCGLightRenameObject::FCGLightRenameItem& B)
	{
		if (A.BigFolder != B.BigFolder) { return A.BigFolder < B.BigFolder; }
		if (A.SmallFolder != B.SmallFolder) { return A.SmallFolder < B.SmallFolder; }
		return A.OriginalLabel < B.OriginalLabel;
	});

	TSet<FString> BigFolderSet;
	for (const UCGLightRenameObject::FCGLightRenameItem& Item : LightRenameObject->Items)
	{
		BigFolderSet.Add(Item.BigFolder);
	}

	UE_LOG(LogCGRenderManager, Display,
		TEXT("[CGRenderManager] 灯光改名扫描：%d 个 Actor（%d 个大文件夹）；跳过 %d 个（_Light 下没有子文件夹）。"),
		LightRenameObject->Items.Num(), BigFolderSet.Num(), SkippedCount);

	RebuildLightRenameList();
	return FReply::Handled();
}

FReply SCGMainWindow::OnRenameLightsClicked()
{
	if (!LightRenameObject)
	{
		return FReply::Handled();
	}

	if (LightRenameObject->Items.Num() == 0)
	{
		UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 灯光改名：还没有扫描结果，请先点「扫描场景灯光」。"));
		return FReply::Handled();
	}

	int32 RenamedCount = 0;
	int32 SkippedCount = 0;
	int32 UnselectedCount = 0;

	bool bHasSelected = false;
	for (const UCGLightRenameObject::FCGLightRenameItem& Item : LightRenameObject->Items)
	{
		if (Item.bSelected)
		{
			bHasSelected = true;
			break;
		}
	}
	if (!bHasSelected)
	{
		UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 灯光改名：还没有勾选任何 Actor，请先在扫描结果里勾选要改名的 Actor。"));
		return FReply::Handled();
	}

	for (const UCGLightRenameObject::FCGLightRenameItem& Item : LightRenameObject->Items)
	{
		// 一键改名只处理勾选了的 Actor；没勾选的保持原名不动。
		if (!Item.bSelected)
		{
			++UnselectedCount;
			continue;
		}

		AActor* Actor = Cast<AActor>(Item.ActorPtr.Get());
		if (!Actor)
		{
			++SkippedCount;
			continue;
		}

		// 新前缀按勾选顺序拼（大/小/自定义）。
		const FString Head = LightRenameObject->BuildRenamedHead(Item.BigFolder, Item.SmallFolder);
		if (Head.IsEmpty())
		{
			// 三个段都没勾，没有可加的前缀，保持原名。
			++SkippedCount;
			continue;
		}

		// 「旧前缀」由 大文件夹_ / 小文件夹_（以及启用时的 自定义_）逐段组成。
		// 名字只要以其中任一段开头，就认为带前缀，逐层剥掉后换上新前缀。
		TArray<FString> OldPrefixes;
		if (!Item.BigFolder.IsEmpty())
		{
			OldPrefixes.Add(Item.BigFolder + TEXT("_"));
		}
		if (!Item.SmallFolder.IsEmpty())
		{
			OldPrefixes.Add(Item.SmallFolder + TEXT("_"));
		}
		if (LightRenameObject->bUseCustom && !LightRenameObject->CustomText.IsEmpty())
		{
			OldPrefixes.Add(LightRenameObject->CustomText + TEXT("_"));
		}

		const FString CurrentLabel = Actor->GetActorLabel();

		FString BaseLabel = CurrentLabel;
		TSet<int32> StrippedPrefixIndices;
		for (int32 Guard = 0; Guard < OldPrefixes.Num(); ++Guard)
		{
			bool bStrippedThisRound = false;
			for (int32 PrefixIndex = 0; PrefixIndex < OldPrefixes.Num(); ++PrefixIndex)
			{
				if (StrippedPrefixIndices.Contains(PrefixIndex))
				{
					continue;
				}

				const FString& Prefix = OldPrefixes[PrefixIndex];
				if (BaseLabel.Len() > Prefix.Len() && BaseLabel.StartsWith(Prefix, ESearchCase::IgnoreCase))
				{
					BaseLabel = BaseLabel.Mid(Prefix.Len());
					StrippedPrefixIndices.Add(PrefixIndex);
					bStrippedThisRound = true;
					break;
				}
			}

			if (!bStrippedThisRound)
			{
				break;
			}
		}

		if (BaseLabel.IsEmpty())
		{
			// 名字被剥空了（例如名字正好等于前缀），不动。
			++SkippedCount;
			continue;
		}

		const FString TargetLabel = Head + TEXT("_") + BaseLabel;

		// 与命名组合对比：一致就跳过，不一致才替换前缀。
		if (CurrentLabel.Equals(TargetLabel, ESearchCase::IgnoreCase))
		{
			++SkippedCount;
			continue;
		}

		Actor->SetActorLabel(TargetLabel);
		++RenamedCount;
	}

	UE_LOG(LogCGRenderManager, Display,
		TEXT("[CGRenderManager] 灯光改名：已改名 %d 个，未勾选 %d 个，跳过 %d 个（Actor 失效 / 无前缀 / 名字已与命名组合一致）。"),
		RenamedCount, UnselectedCount, SkippedCount);

	// 回显到扫描结果卡头下方：只放页面内存（不写盘），重新扫描时清空。
	bLightRenameHasLastResult = true;
	LightRenameLastRenamedCount = RenamedCount;
	LightRenameLastSkippedCount = SkippedCount;
	LightRenameLastUnselectedCount = UnselectedCount;

	RebuildLightRenameList();
	return FReply::Handled();
}

void SCGMainWindow::RebuildLightRenameList()
{
	if (!LightRenameListBox.IsValid())
	{
		return;
	}

	LightRenameListBox->ClearChildren();

	const TArray<UCGLightRenameObject::FCGLightRenameItem>* Items =
		LightRenameObject ? &LightRenameObject->Items : nullptr;

	if (!Items || Items->Num() == 0)
	{
		if (!bLightRenameScanned)
		{
			// 从未扫描：大号占位「无」。
			LightRenameListBox->AddSlot()
			.AutoHeight()
			.HAlign(HAlign_Center)
			.Padding(0.0f, 40.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("EmptyPlaceholder", "无"))
				.Font(MakeCJKFont(19))
				.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
			];
		}
		else
		{
			// 扫描过，但没有 *_Light 大文件夹。
			LightRenameListBox->AddSlot()
			.AutoHeight()
			.HAlign(HAlign_Center)
			.Padding(0.0f, 40.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("NoLightFolderFound", "未扫描到_Light文件夹"))
				.Font(MakeCJKFont(19))
				.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
			];
		}
		return;
	}

	// 按 大文件夹 → 小文件夹 → ActorLabel 分组；值存 Items 下标，勾选框按 Index 读写 bSelected。
	TMap<FString, TMap<FString, TArray<int32>>> Tree;
	for (int32 Index = 0; Index < Items->Num(); ++Index)
	{
		const UCGLightRenameObject::FCGLightRenameItem& Item = (*Items)[Index];
		Tree.FindOrAdd(Item.BigFolder).FindOrAdd(Item.SmallFolder).Add(Index);
	}

	// 显示 Actor 当前的名字（改名后列表跟着变）；Actor 已失效时退回扫描时的名字。
	auto GetDisplayLabel = [Items](int32 Index) -> FString
	{
		if (!Items->IsValidIndex(Index))
		{
			return FString();
		}
		const UCGLightRenameObject::FCGLightRenameItem& Item = (*Items)[Index];
		if (const AActor* Actor = Cast<AActor>(Item.ActorPtr.Get()))
		{
			return Actor->GetActorLabel();
		}
		return Item.OriginalLabel;
	};

	TArray<FString> BigFolders;
	Tree.GetKeys(BigFolders);
	BigFolders.Sort();

	for (const FString& BigFolder : BigFolders)
	{
		const TMap<FString, TArray<int32>>& SmallMap = Tree.FindChecked(BigFolder);

		TArray<FString> SmallFolders;
		SmallMap.GetKeys(SmallFolders);
		SmallFolders.Sort();

		int32 BigActorCount = 0;
		TSharedRef<SVerticalBox> BigBody = SNew(SVerticalBox);

		for (const FString& SmallFolder : SmallFolders)
		{
			const TArray<int32>* Indices = SmallMap.Find(SmallFolder);
			if (!Indices)
			{
				continue;
			}

			TArray<int32> SortedIndices = *Indices;
			SortedIndices.Sort([&GetDisplayLabel](const int32& A, const int32& B)
			{
				return GetDisplayLabel(A) < GetDisplayLabel(B);
			});
			BigActorCount += SortedIndices.Num();

			TSharedRef<SVerticalBox> SmallBody = SNew(SVerticalBox);
			for (const int32 ItemIndex : SortedIndices)
			{
				// Actor 行比小文件夹行再往右缩进一段，看得出它是「小文件夹里的条目」。
				SmallBody->AddSlot().AutoHeight().Padding(26.0f, 1.0f, 0.0f, 1.0f)
				[
					SNew(SBorder)
					.BorderImage(FCGUIStyle::Get().GetBrush("CG.ActorRow"))
					.Padding(FMargin(10.0f, 4.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 8.0f, 0.0f)
						[
							SNew(SCheckBox)
							.Style(&FCGUIStyle::Get().GetWidgetStyle<FCheckBoxStyle>(FName(TEXT("CG.CheckBox"))))
							.IsChecked_Lambda([this, ItemIndex]()
							{
								return (LightRenameObject && LightRenameObject->Items.IsValidIndex(ItemIndex) && LightRenameObject->Items[ItemIndex].bSelected)
									? ECheckBoxState::Checked
									: ECheckBoxState::Unchecked;
							})
							.OnCheckStateChanged_Lambda([this, ItemIndex](ECheckBoxState NewState)
							{
								if (LightRenameObject && LightRenameObject->Items.IsValidIndex(ItemIndex))
								{
									LightRenameObject->Items[ItemIndex].bSelected = (NewState == ECheckBoxState::Checked);
								}
							})
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(FText::FromString(GetDisplayLabel(ItemIndex)))
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
							.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
						]
					]
				];
			}

			const TSharedRef<SWidget> SmallHeader = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 6.0f, 0.0f)
				[
					SNew(SCheckBox)
					.Style(&FCGUIStyle::Get().GetWidgetStyle<FCheckBoxStyle>(FName(TEXT("CG.CheckBox"))))
					.IsChecked_Lambda([this, BigFolder, SmallFolder]()
					{
						return LightRenameObject ? GetRenameFolderCheckState(LightRenameObject->Items, BigFolder, SmallFolder) : ECheckBoxState::Unchecked;
					})
					.OnCheckStateChanged_Lambda([this, BigFolder, SmallFolder](ECheckBoxState NewState)
					{
						if (LightRenameObject)
						{
							SetRenameFolderSelected(LightRenameObject->Items, BigFolder, SmallFolder, NewState == ECheckBoxState::Checked);
						}
					})
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(SmallFolder))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
					.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
				[
					MakeRenameCountBadge(FText::FromString(FString::Printf(TEXT("%d 个 Actor"), SortedIndices.Num())))
				];

			BigBody->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
			[
				MakeRenameNestedExpandable(SmallHeader, SmallBody, FString::Printf(TEXT("LightRename.Small.%s/%s"), *BigFolder, *SmallFolder))
			];
		}

		const TSharedRef<SWidget> BigHeader = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 6.0f, 0.0f)
			[
				SNew(SCheckBox)
				.Style(&FCGUIStyle::Get().GetWidgetStyle<FCheckBoxStyle>(FName(TEXT("CG.CheckBox"))))
				.IsChecked_Lambda([this, BigFolder]()
				{
					return LightRenameObject ? GetRenameFolderCheckState(LightRenameObject->Items, BigFolder, FString()) : ECheckBoxState::Unchecked;
				})
				.OnCheckStateChanged_Lambda([this, BigFolder](ECheckBoxState NewState)
				{
					if (LightRenameObject)
					{
						SetRenameFolderSelected(LightRenameObject->Items, BigFolder, FString(), NewState == ECheckBoxState::Checked);
					}
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(BigFolder))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
				.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
			[
				MakeRenameCountBadge(FText::FromString(FString::Printf(TEXT("%d 个子文件夹 · %d 个 Actor"), SmallFolders.Num(), BigActorCount)))
			];

		LightRenameListBox->AddSlot().AutoHeight().Padding(0, 2.0f)
		[
			MakeLightingExpandable(BigHeader, BigBody, FString::Printf(TEXT("LightRename.Big.%s"), *BigFolder))
		];
	}
}

#undef LOCTEXT_NAMESPACE
