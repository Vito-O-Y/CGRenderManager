#include "SCGMainWindow.h"

#include "SCGUIIncludes.h"
#include "CGLightRenameObject.h"

#define LOCTEXT_NAMESPACE "SCGMainWindow"

TSharedRef<SWidget> SCGMainWindow::MakeLightRenamePage()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakePageHeader(
				LOCTEXT("LightRenameTitle", "灯光改名"),
				LOCTEXT("LightRenameSubtitle", "按场景灯光文件夹结构批量整理 Actor 名称"))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 12)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
			.Padding(FMargin(14.0f, 10.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(LOCTEXT("RenameWorkflowTitle", "批量命名工作流"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
						.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
					[
						SNew(STextBlock).Text(LOCTEXT("RenameWorkflowHint", "先扫描 _Light 文件夹，再设置命名组合并执行一键改名。"))
						.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8, 0, 0, 0)
				[
					SNew(SButton)
				.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Secondary"))
				.Text(LOCTEXT("ScanLightsButton", "扫描场景灯光"))
				.OnClicked(this, &SCGMainWindow::OnScanLightsClicked)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8, 0, 0, 0)
			[
				SNew(SButton)
				.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Primary"))
				.Text(LOCTEXT("RenameLightsButton", "一键改名"))
				.OnClicked(this, &SCGMainWindow::OnRenameLightsClicked)
			]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
			.Padding(FMargin(14.0f, 12.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
				[
					SNew(STextBlock).Text(LOCTEXT("RenameRulesTitle", "命名规则"))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
					.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel"))
				.Padding(FMargin(8.0f))
				[ LightRenameDetailsView.ToSharedRef() ]
				]
			]
		]
		+ SVerticalBox::Slot().FillHeight(1.0f)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
			.Padding(FMargin(14.0f, 12.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(LOCTEXT("RenameResultsTitle", "扫描结果"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
						.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(LOCTEXT("RenameResultsHint", "按大文件夹 / 小文件夹分组"))
						.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
					]
				]
				+ SVerticalBox::Slot().FillHeight(1.0f)
				[
					SNew(SBorder)
					.BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel"))
					.Padding(FMargin(8.0f))
					[
						SNew(SScrollBox)
					+ SScrollBox::Slot()
					[ SAssignNew(LightRenameListBox, SVerticalBox) ]
					]
				]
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

	for (const UCGLightRenameObject::FCGLightRenameItem& Item : LightRenameObject->Items)
	{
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
		TEXT("[CGRenderManager] 灯光改名：已改名 %d 个，跳过 %d 个（Actor 失效 / 无前缀 / 名字已与命名组合一致）。"),
		RenamedCount, SkippedCount);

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
				.Font(MakeCJKFont(20))
				.ColorAndOpacity(CGRenderManagerStyle::MutedText)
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
				.Font(MakeCJKFont(20))
				.ColorAndOpacity(CGRenderManagerStyle::MutedText)
			];
		}
		return;
	}

	// 按 大文件夹 → 小文件夹 → ActorLabel 分组。
	TMap<FString, TMap<FString, TArray<FString>>> Tree;
	for (const UCGLightRenameObject::FCGLightRenameItem& Item : *Items)
	{
		// 显示 Actor 当前的名字（改名后列表跟着变）；Actor 已失效时退回扫描时的名字。
		FString DisplayLabel = Item.OriginalLabel;
		if (const AActor* Actor = Cast<AActor>(Item.ActorPtr.Get()))
		{
			DisplayLabel = Actor->GetActorLabel();
		}

		Tree.FindOrAdd(Item.BigFolder).FindOrAdd(Item.SmallFolder).Add(DisplayLabel);
	}

	int32 SmallFolderCount = 0;
	for (const TPair<FString, TMap<FString, TArray<FString>>>& BigPair : Tree)
	{
		SmallFolderCount += BigPair.Value.Num();
	}

	LightRenameListBox->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
	[
		SNew(STextBlock)
		.Text(FText::FromString(FString::Printf(TEXT("共  %d 个文件夹  /  %d 个 Actor"), SmallFolderCount, Items->Num())))
		.ColorAndOpacity(CGRenderManagerStyle::MutedText)
	];

	TArray<FString> BigFolders;
	Tree.GetKeys(BigFolders);
	BigFolders.Sort();

	for (const FString& BigFolder : BigFolders)
	{
		const TMap<FString, TArray<FString>>& SmallMap = Tree.FindChecked(BigFolder);

		TSharedRef<SVerticalBox> BigBody = SNew(SVerticalBox);

		TArray<FString> SmallFolders;
		SmallMap.GetKeys(SmallFolders);
		SmallFolders.Sort();

		for (const FString& SmallFolder : SmallFolders)
		{
			const TArray<FString>* Labels = SmallMap.Find(SmallFolder);
			if (!Labels)
			{
				continue;
			}

			TArray<FString> SortedLabels = *Labels;
			SortedLabels.Sort();

			TSharedRef<SVerticalBox> SmallBody = SNew(SVerticalBox);
			for (const FString& Label : SortedLabels)
			{
				SmallBody->AddSlot().AutoHeight().Padding(30.0f, 1.0f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Label))
					.ColorAndOpacity(CGRenderManagerStyle::MutedText)
				];
			}

			BigBody->AddSlot().AutoHeight().Padding(8.0f, 1.0f)
			[
				SNew(SExpandableArea)
				.InitiallyCollapsed(false)
				.AreaTitle(FText::FromString(SmallFolder))
				.AreaTitleFont(MakeCJKFont(11))
				.HeaderPadding(FMargin(4.0f, 1.0f))
				.Padding(FMargin(2.0f))
				.BorderImage(FAppStyle::Get().GetBrush("ToolPanel.GroupBorder"))
				.BodyContent()
				[ SmallBody ]
			];
		}

		LightRenameListBox->AddSlot().AutoHeight().Padding(0, 2.0f)
		[
			SNew(SExpandableArea)
			.InitiallyCollapsed(false)
			.AreaTitle(FText::FromString(BigFolder))
			.AreaTitleFont(MakeCJKFont(13, FName(TEXT("Bold"))))
			.HeaderPadding(FMargin(6.0f, 2.0f))
			.Padding(FMargin(4.0f))
			.BorderImage(FAppStyle::Get().GetBrush("ToolPanel.GroupBorder"))
			.BodyContent()
			[ BigBody ]
		];
	}
}

#undef LOCTEXT_NAMESPACE
