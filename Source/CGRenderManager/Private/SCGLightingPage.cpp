#include "SCGMainWindow.h"

#include "SCGUIIncludes.h"

#include "Framework/Application/SlateApplication.h"
#include "Input/DragAndDrop.h"
#include "InputCoreTypes.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GeometryCacheComponent.h"
#include "GroomComponent.h"

#define LOCTEXT_NAMESPACE "SCGMainWindow"

// ---- 小队列拖动排序 ----
// 拖动只在本页生效：按下拖动手柄开始拖，拖到目标行的上半区插到它前面、下半区插到它后面。

DECLARE_DELEGATE_TwoParams(FOnCGQueueDropped, int32 /*FromIndex*/, int32 /*InsertIndex*/);

class FCGQueueDragDropOp : public FDragDropOperation
{
public:
	DRAG_DROP_OPERATOR_TYPE(FCGQueueDragDropOp, FDragDropOperation)

	int32 SourceIndex = INDEX_NONE;

	virtual TSharedPtr<SWidget> GetDefaultDecorator() const override
	{
		return SNew(SBorder)
			.BorderImage(FAppStyle::Get().GetBrush("ToolPanel.GroupBorder"))
			.Padding(FMargin(8.0f, 3.0f))
			[
				SNew(STextBlock).Text(LOCTEXT("QueueDragPreview", "移动小队列"))
			];
	}
};

class SCGQueueDropArea : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCGQueueDropArea) {}
		SLATE_ARGUMENT(int32, RowIndex)
		SLATE_ATTRIBUTE(bool, IsSelected)
		SLATE_EVENT(FOnCGQueueDropped, OnDropped)
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		RowIndex = InArgs._RowIndex;
		IsSelected = InArgs._IsSelected;
		OnDropped = InArgs._OnDropped;

		ChildSlot
		[
			SAssignNew(RowBorder, SBorder)
			.BorderImage(FAppStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(this, &SCGQueueDropArea::GetRowColor)
			.Padding(FMargin(4.0f))
			[
				InArgs._Content.Widget
			]
		];
	}

	virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override
	{
		const TSharedPtr<FCGQueueDragDropOp> Op = DragDropEvent.GetOperationAs<FCGQueueDragDropOp>();
		if (!Op.IsValid())
		{
			return FReply::Unhandled();
		}

		SetDragOver(false);

		const FVector2D LocalPos = MyGeometry.AbsoluteToLocal(DragDropEvent.GetScreenSpacePosition());
		const bool bInsertAfter = LocalPos.Y > MyGeometry.GetLocalSize().Y * 0.5f;
		int32 InsertIndex = RowIndex + (bInsertAfter ? 1 : 0);
		if (Op->SourceIndex < InsertIndex)
		{
			--InsertIndex;
		}

		if (Op->SourceIndex != InsertIndex)
		{
			OnDropped.ExecuteIfBound(Op->SourceIndex, InsertIndex);
		}
		return FReply::Handled();
	}

	virtual void OnDragEnter(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override
	{
		SetDragOver(DragDropEvent.GetOperationAs<FCGQueueDragDropOp>().IsValid());
	}

	virtual void OnDragLeave(const FDragDropEvent& DragDropEvent) override
	{
		SetDragOver(false);
	}

private:
	void SetDragOver(bool bNew)
	{
		if (bDragOver == bNew)
		{
			return;
		}
		bDragOver = bNew;
		if (RowBorder.IsValid())
		{
			RowBorder->Invalidate(EInvalidateWidgetReason::Paint);
		}
	}

	FSlateColor GetRowColor() const
	{
		if (bDragOver)
		{
			return FSlateColor(FLinearColor(0.20f, 0.44f, 0.70f, 1.0f));
		}
		return FSlateColor(IsSelected.Get(false) ? FLinearColor(0.10f, 0.26f, 0.44f, 1.0f) : FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	}

	int32 RowIndex = 0;
	TAttribute<bool> IsSelected;
	FOnCGQueueDropped OnDropped;
	TSharedPtr<SBorder> RowBorder;
	bool bDragOver = false;
};

class SCGQueueDragHandle : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCGQueueDragHandle) {}
		SLATE_ARGUMENT(int32, SourceIndex)
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		SourceIndex = InArgs._SourceIndex;
		ChildSlot
		[
			InArgs._Content.Widget
		];
	}

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
		{
			return FReply::Unhandled();
		}
		return FReply::Handled().DetectDrag(SharedThis(this), EKeys::LeftMouseButton);
	}

	virtual FReply OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (MouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
		{
			const TSharedRef<FCGQueueDragDropOp> Op = MakeShared<FCGQueueDragDropOp>();
			Op->SourceIndex = SourceIndex;
			return FReply::Handled().BeginDragDrop(Op);
		}
		return FReply::Unhandled();
	}

private:
	int32 SourceIndex = 0;
};

FText SCGMainWindow::GetLightingContextShotText()
{
	const FCGSmallQueue* Queue = GetSelectedQueue();
	if (!Queue)
	{
		return LOCTEXT("LightingContextNoQueue", "未选择小队列");
	}
	const FString ShotNumber = (Shots.IsValidIndex(LightingShotIndex) && Shots[LightingShotIndex].IsValid()) ? Shots[LightingShotIndex]->ShotNumber : FString();
	const FString QueueName = Queue->QueueName.IsEmpty() ? FString(TEXT("未命名小队列")) : Queue->QueueName;
	return FText::FromString(FString::Printf(TEXT("%s · %s"), *ShotNumber, *QueueName));
}

FText SCGMainWindow::GetLightingContextTemplateText()
{
	const FCGSmallQueue* Queue = GetSelectedQueue();
	return FText::FromString(Queue ? GetQueueTemplateDisplayName(Queue->Template) : FString(TEXT("—")));
}

FText SCGMainWindow::GetLightingSceneSummaryText()
{
	const FCGSmallQueue* Queue = GetSelectedQueue();
	if (!Queue)
	{
		return LOCTEXT("LightingSceneNoQueue", "请选择小队列");
	}
	const FString LevelName = Queue->Level.IsNull() ? FString(TEXT("未设置")) : Queue->Level.ToSoftObjectPath().GetAssetName();
	const FString SequenceName = Queue->Sequence.IsNull() ? FString(TEXT("未设置")) : Queue->Sequence.ToSoftObjectPath().GetAssetName();
	if (IsSeparateDataTemplate(Queue->Template))
	{
		return FText::FromString(FString::Printf(TEXT("关卡 %s · 定序器 %s"), *LevelName, *SequenceName));
	}
	return FText::FromString(FString::Printf(TEXT("关卡 %s · 定序器 %s · 自发光通道 %d"), *LevelName, *SequenceName, Queue->EmissiveChannels.Num()));
}

TSharedRef<SWidget> SCGMainWindow::MakeLightingPage()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			MakePageHeader(
				LOCTEXT("LayersTitle", "灯光拆解"),
				LOCTEXT("LightingShortcutHint", "快捷键 F12：提交队列"))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0, 8, 0, 8)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
			[ SNew(SButton).Text(LOCTEXT("ReloadLighting", "重新加载")).OnClicked_Lambda([this]() { LoadLighting(); RebuildLightingShotList(); RebuildLightingQueueList(); return FReply::Handled(); }) ]
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
			[
				SNew(SBox).WidthOverride(120.0f)
				[
					SNew(SBorder).BorderImage(FAppStyle::Get().GetBrush("ToolPanel.GroupBorder")).Padding(6.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
						[ SNew(STextBlock).Text(LOCTEXT("ShotCol", "镜头")).ColorAndOpacity(CGRenderManagerStyle::MutedText) ]
						+ SVerticalBox::Slot().FillHeight(1.0f)
						[
							SNew(SScrollBox)
							+ SScrollBox::Slot()
							[ SAssignNew(LightingShotList, SVerticalBox) ]
						]
					]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
			[
				SNew(SBox).WidthOverride(470.0f)
				[
					SNew(SBorder).BorderImage(FAppStyle::Get().GetBrush("ToolPanel.GroupBorder")).Padding(6.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
							[ SNew(STextBlock).Text(LOCTEXT("QueueCol", "小队列")).ColorAndOpacity(CGRenderManagerStyle::MutedText) ]
							+ SHorizontalBox::Slot().AutoWidth()
							[ SNew(SButton).Text(LOCTEXT("AddVariant", "+ 添加小队列")).OnClicked(this, &SCGMainWindow::OnAddLightingQueueClicked) ]
						]
						+ SVerticalBox::Slot().FillHeight(1.0f)
						[
							SNew(SScrollBox)
							+ SScrollBox::Slot()
							[ SAssignNew(LightingQueueList, SVerticalBox) ]
						]
					]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f)
			[
				SNew(SBorder).BorderImage(FAppStyle::Get().GetBrush("ToolPanel.GroupBorder")).Padding(6.0f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("LightingDetailTitle", "灯光拆解"))
							.Font(MakeCJKFont(15, FName(TEXT("Bold"))))
							.ColorAndOpacity(FSlateColor(CGRenderManagerStyle::PageTitle))
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[ SNew(SButton).Text(LOCTEXT("ScanLighting", "扫描关卡/定序器")).OnClicked(this, &SCGMainWindow::OnScanLightingClicked) ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
					[
						// 上下文条：当前在配哪个镜头、哪个小队列、什么模板，不用回头找左栏。
						SNew(SBorder)
						.BorderImage(&CGRenderManagerStyle::LightingContextBrush())
						.Padding(FMargin(10.0f, 6.0f))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text(LOCTEXT("LightingContextShotLabel", "当前小队列"))
								.Font(MakeCJKFont(9))
								.ColorAndOpacity(FSlateColor(CGRenderManagerStyle::ContextLabel))
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
							[
								SNew(STextBlock)
								.Text_Lambda([this]() { return GetLightingContextShotText(); })
								.Font(MakeCJKFont(10, FName(TEXT("Bold"))))
								.ColorAndOpacity(FSlateColor(CGRenderManagerStyle::ContextValue))
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.0f, 0.0f, 0.0f, 0.0f)
							[
								SNew(STextBlock)
								.Text(LOCTEXT("LightingContextTemplateLabel", "模板"))
								.Font(MakeCJKFont(9))
								.ColorAndOpacity(FSlateColor(CGRenderManagerStyle::ContextLabel))
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
							[
								// 模板徽标：小号青色胶囊，和示意图一致，换模板一眼可见。
								SNew(SBorder)
								.BorderImage(&CGRenderManagerStyle::LightingTemplateBadgeBrush())
								.Padding(FMargin(9.0f, 1.0f, 9.0f, 2.0f))
								.VAlign(VAlign_Center)
								[
									SNew(STextBlock)
									.Text_Lambda([this]() { return GetLightingContextTemplateText(); })
									.Font(MakeCJKFont(9))
									.ColorAndOpacity(FSlateColor(CGRenderManagerStyle::TemplateBadgeText))
								]
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
					[
						// 场景与自发光：默认折叠，标题行保留一行摘要（关卡 · 定序器 · 通道数）。
						MakeLightingAreaWithHeader(
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[ MakeLightingAreaTitle(LOCTEXT("SceneEmissiveAreaTitle", "场景与自发光")) ]
							+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(10.0f, 0.0f, 0.0f, 0.0f)
							[
								SNew(STextBlock)
								.Text_Lambda([this]() { return GetLightingSceneSummaryText(); })
								.Font(MakeCJKFont(9))
								.ColorAndOpacity(FSlateColor(CGRenderManagerStyle::CardSummary))
							],
							SceneEmissiveDetailsView.ToSharedRef(),
							TEXT("Lighting.Scene"),
							false)
					]
					+ SVerticalBox::Slot().FillHeight(1.0f)
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot()
						[ SAssignNew(LightingDetailRoot, SVerticalBox) ]
					]
				]
			]
		];
}

void SCGMainWindow::LoadLighting()
{
	FCGLightingStore::Load(LightingQueues);

	for (TPair<FString, TArray<FCGSmallQueue>>& Pair : LightingQueues)
	{
		for (FCGSmallQueue& Queue : Pair.Value)
		{
			EnsureSpecialLightFolders(Queue.LightFolders, Queue.EmissiveChannels);
		}
	}
}

bool SCGMainWindow::SaveLighting()
{
	return FCGLightingStore::Save(LightingQueues);
}

void SCGMainWindow::RebuildLightingShotList()
{
	if (!LightingShotList.IsValid())
	{
		return;
	}

	LightingShotList->ClearChildren();

	for (int32 Index = 0; Index < Shots.Num(); ++Index)
	{
		if (!Shots[Index].IsValid())
		{
			continue;
		}

		const FString ShotNumber = Shots[Index]->ShotNumber;
		LightingShotList->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 4, 0)
			[
				SNew(SCheckBox)
				.IsChecked_Lambda([this, Index]()
				{
					return (Shots.IsValidIndex(Index) && Shots[Index].IsValid() && Shots[Index]->bEnabled) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
				})
				.OnCheckStateChanged_Lambda([this, Index](ECheckBoxState State)
				{
					if (Shots.IsValidIndex(Index) && Shots[Index].IsValid())
					{
						Shots[Index]->bEnabled = (State == ECheckBoxState::Checked);
						SaveShots();
						RebuildLightingShotList();
					}
				})
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f)
			[
				SNew(SButton)
				.ButtonColorAndOpacity(Index == LightingShotIndex ? FLinearColor(0.12f, 0.30f, 0.48f, 1.0f) : FLinearColor(1.0f, 1.0f, 1.0f, 1.0f))
				.OnClicked_Lambda([this, Index]()
				{
					SelectLightingShot(Index);
					return FReply::Handled();
				})
				[
					SNew(STextBlock).Text(FText::FromString(ShotNumber))
				]
			]
		];
	}
}

void SCGMainWindow::RebuildLightingQueueList()
{
	if (!LightingQueueList.IsValid())
	{
		return;
	}

	LightingQueueList->ClearChildren();

	TArray<FCGSmallQueue>* Queues = nullptr;
	const FString ShotNumber = (Shots.IsValidIndex(LightingShotIndex) && Shots[LightingShotIndex].IsValid()) ? Shots[LightingShotIndex]->ShotNumber : FString();
	if (!ShotNumber.IsEmpty())
	{
		Queues = LightingQueues.Find(ShotNumber);
	}

	if (!Queues || Queues->Num() == 0)
	{
		LightingQueueList->AddSlot().AutoHeight().Padding(4.0f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("NoQueues", "当前镜头还没有小队列。点击“+ 添加变体”创建。"))
			.ColorAndOpacity(CGRenderManagerStyle::MutedText)
		];
		LightingQueueIndex = -1;
		RebuildLightingDetail();
		return;
	}

	if (!Queues->IsValidIndex(LightingQueueIndex))
	{
		LightingQueueIndex = 0;
	}

	for (int32 Index = 0; Index < Queues->Num(); ++Index)
	{
		const FCGSmallQueue& Queue = (*Queues)[Index];
		LightingQueueList->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(SCGQueueDropArea)
			.RowIndex(Index)
			.IsSelected(Index == LightingQueueIndex)
			.OnDropped(FOnCGQueueDropped::CreateLambda([this](int32 FromIndex, int32 InsertIndex) { MoveLightingQueue(FromIndex, InsertIndex); }))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 2, 0).VAlign(VAlign_Center)
				[ SNew(SCGQueueDragHandle).SourceIndex(Index)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("QueueDragHandle", "≡"))
						.ToolTipText(LOCTEXT("QueueDragHandleTip", "按住拖动调整小队列顺序：拖到目标行的上半区插到它前面，下半区插到它后面。"))
					] ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0).VAlign(VAlign_Center)
				[ SNew(SButton).Text(FText::AsNumber(Index + 1)).OnClicked_Lambda([this, Index]() { SelectLightingQueue(Index); return FReply::Handled(); }) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0).VAlign(VAlign_Center)
				[ SNew(SCheckBox)
					.IsChecked_Lambda([this, ShotNumber, Index]() { const TArray<FCGSmallQueue>* Q = LightingQueues.Find(ShotNumber); return (Q && Q->IsValidIndex(Index) && (*Q)[Index].bEnabled) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
					.OnCheckStateChanged_Lambda([this, ShotNumber, Index](ECheckBoxState State) { TArray<FCGSmallQueue>* Q = LightingQueues.Find(ShotNumber); if (Q && Q->IsValidIndex(Index)) { (*Q)[Index].bEnabled = (State == ECheckBoxState::Checked); SaveLighting(); } }) ]
				+ SHorizontalBox::Slot().FillWidth(0.6f).Padding(0, 0, 4, 0)
				[ SNew(SEditableTextBox).Text(FText::FromString(Queue.QueueName)).HintText(LOCTEXT("QueueNameHint", "小队列名称"))
					.OnTextCommitted_Lambda([this, ShotNumber, Index](const FText& Text, ETextCommit::Type) { TArray<FCGSmallQueue>* Q = LightingQueues.Find(ShotNumber); if (Q && Q->IsValidIndex(Index)) { (*Q)[Index].QueueName = Text.ToString().TrimStartAndEnd(); SaveLighting(); RebuildLightingQueueList(); } }) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 4, 0)
				[ SNew(SComboButton)
					.HasDownArrow(true)
					.ContentPadding(FMargin(2.0f, 0.0f))
					.OnGetMenuContent_Lambda([this, ShotNumber, Index]()
					{
						FMenuBuilder MenuBuilder(true, nullptr);
						const TCHAR* Presets[] = { TEXT("Scene"), TEXT("Characters"), TEXT("Prop"), TEXT("Aov_All"), TEXT("FX") };
						for (const TCHAR* Preset : Presets)
						{
							const FString PresetString(Preset);
							MenuBuilder.AddMenuEntry(
								FText::FromString(PresetString),
								FText::GetEmpty(),
								FSlateIcon(),
								FUIAction(FExecuteAction::CreateLambda([this, ShotNumber, Index, PresetString]()
								{
									ApplyQueueNamePreset(ShotNumber, Index, PresetString);
								})));
						}
						return MenuBuilder.MakeWidget();
					})
				]
				+ SHorizontalBox::Slot().FillWidth(0.4f).Padding(0, 0, 4, 0)
				[ SNew(SComboBox<TSharedPtr<FString>>)
					.OptionsSource(&TemplateOptions)
					.OnGenerateWidget_Lambda([](TSharedPtr<FString> Item) { return SNew(STextBlock).Text(FText::FromString(Item.IsValid() ? *Item : FString())); })
					.OnSelectionChanged_Lambda([this, ShotNumber, Index](TSharedPtr<FString> Item, ESelectInfo::Type)
					{
						TArray<FCGSmallQueue>* Q = LightingQueues.Find(ShotNumber);
						if (Q && Q->IsValidIndex(Index) && Item.IsValid())
						{
							const FString& Name = *Item;
							(*Q)[Index].Template = Name == TEXT("路径追踪") ? ECGQueueTemplate::PathTracing : Name == TEXT("AOV") ? ECGQueueTemplate::AOV : Name == TEXT("ID") ? ECGQueueTemplate::ID : ECGQueueTemplate::Lumen;
							SaveLighting();

							// 模板决定右侧详情面板的类别（自发光 / AOV 设置）和灯光层数据源，
							// 必须立即重建；否则要切到别的小队列再切回来才刷新。
							// 只重建右侧面板，不重建列表本身，避免销毁正在响应的下拉框。
							if (Index == LightingQueueIndex)
							{
								RebuildLightingDetail();
							}
						}
					})
					[ SNew(STextBlock).Text_Lambda([this, ShotNumber, Index]() { const TArray<FCGSmallQueue>* Q = LightingQueues.Find(ShotNumber); const ECGQueueTemplate T = (Q && Q->IsValidIndex(Index)) ? (*Q)[Index].Template : ECGQueueTemplate::Lumen; return FText::FromString(GetQueueTemplateDisplayName(T)); }) ] ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 4, 0)
				[ SNew(SButton).Text(LOCTEXT("CopyQueue", "复制")).ToolTipText(LOCTEXT("CopyQueueTip", "复制当前小队列的全部设置，紧跟在它后面生成一条新的小队列。"))
					.OnClicked_Lambda([this, Index]() { return OnCopyLightingQueueClicked(Index); }) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ SNew(SButton).Text(LOCTEXT("DeleteQueue", "删除")).OnClicked_Lambda([this, Index]() { LightingQueueIndex = Index; return OnRemoveLightingQueueClicked(); }) ]
			]
		];
	}

	RebuildLightingDetail();
}

void SCGMainWindow::SelectLightingShot(int32 ShotIndex)
{
	LightingShotIndex = ShotIndex;
	LightingQueueIndex = -1;
	LightingActorSearch.Reset();
	RebuildLightingShotList();
	RebuildLightingQueueList();
}

void SCGMainWindow::SelectLightingQueue(int32 QueueIndex)
{
	LightingQueueIndex = QueueIndex;
	LightingActorSearch.Reset();
	RebuildLightingQueueList();
}

FReply SCGMainWindow::OnAddLightingQueueClicked()
{
	if (!Shots.IsValidIndex(LightingShotIndex) || !Shots[LightingShotIndex].IsValid())
	{
		return FReply::Handled();
	}

	TArray<FCGSmallQueue>& Queues = LightingQueues.FindOrAdd(Shots[LightingShotIndex]->ShotNumber);
	FCGSmallQueue NewQueue;
	NewQueue.QueueName = FString();
	EnsureSpecialLightFolders(NewQueue.LightFolders, NewQueue.EmissiveChannels);
	Queues.Add(NewQueue);
	LightingQueueIndex = Queues.Num() - 1;
	SaveLighting();
	RebuildLightingQueueList();
	return FReply::Handled();
}

FReply SCGMainWindow::OnRemoveLightingQueueClicked()
{
	if (!Shots.IsValidIndex(LightingShotIndex) || !Shots[LightingShotIndex].IsValid())
	{
		return FReply::Handled();
	}

	TArray<FCGSmallQueue>* Queues = LightingQueues.Find(Shots[LightingShotIndex]->ShotNumber);
	if (!Queues || !Queues->IsValidIndex(LightingQueueIndex))
	{
		return FReply::Handled();
	}

	Queues->RemoveAt(LightingQueueIndex);
	LightingQueueIndex = Queues->Num() > 0 ? FMath::Min(LightingQueueIndex, Queues->Num() - 1) : -1;
	SaveLighting();
	RebuildLightingQueueList();
	return FReply::Handled();
}

FReply SCGMainWindow::OnCopyLightingQueueClicked(int32 QueueIndex)
{
	if (!Shots.IsValidIndex(LightingShotIndex) || !Shots[LightingShotIndex].IsValid())
	{
		return FReply::Handled();
	}

	TArray<FCGSmallQueue>* Queues = LightingQueues.Find(Shots[LightingShotIndex]->ShotNumber);
	if (!Queues || !Queues->IsValidIndex(QueueIndex))
	{
		return FReply::Handled();
	}

	// 整条复制：名称、启用、模板、关卡、定序器、子关卡、灯光层、角色、AOV 数据、其他设置全部带走。
	// 名称按原样保留（同名由使用者自行区分，注意输出目录 / Job 名会重复）。
	FCGSmallQueue Copied = (*Queues)[QueueIndex];
	Queues->Insert(Copied, QueueIndex + 1);
	LightingQueueIndex = QueueIndex + 1;
	SaveLighting();
	RebuildLightingQueueList();
	return FReply::Handled();
}

void SCGMainWindow::MoveLightingQueue(int32 FromIndex, int32 ToIndex)
{
	if (!Shots.IsValidIndex(LightingShotIndex) || !Shots[LightingShotIndex].IsValid())
	{
		return;
	}

	TArray<FCGSmallQueue>* Queues = LightingQueues.Find(Shots[LightingShotIndex]->ShotNumber);
	if (!Queues || !Queues->IsValidIndex(FromIndex))
	{
		return;
	}

	if (ToIndex == FromIndex)
	{
		return;
	}

	FCGSmallQueue Moved = (*Queues)[FromIndex];
	Queues->RemoveAt(FromIndex);
	ToIndex = FMath::Clamp(ToIndex, 0, Queues->Num());
	Queues->Insert(Moved, ToIndex);
	LightingQueueIndex = ToIndex;
	SaveLighting();

	// 拖放事件正在本行控件上处理，延迟一帧再重建列表，避免在事件回调里销毁正在参与拖放的控件。
	const TWeakPtr<SWidget> WeakSelf = SharedThis(this);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakSelf](float)
	{
		if (const TSharedPtr<SWidget> StrongThis = WeakSelf.Pin())
		{
			StaticCastSharedPtr<SCGMainWindow>(StrongThis)->RebuildLightingQueueList();
		}
		return false;
	}));
}




#undef LOCTEXT_NAMESPACE
