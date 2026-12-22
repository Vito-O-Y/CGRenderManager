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
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8)).Text(LOCTEXT("QueueDragPreview", "移动小队列"))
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
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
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
		return FSlateColor(IsSelected.Get(false) ? FLinearColor(0.10f, 0.22f, 0.34f, 1.0f) : FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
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

TSharedRef<SWidget> SCGMainWindow::MakeLightingPage()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Top)
			[
				MakePageHeader(
					LOCTEXT("LayersTitle", "灯光拆解"),
					LOCTEXT("LightingShortcutHint", "组织镜头与小队列，配置灯光层、角色层及 AOV；F12 提交渲染队列"))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
			[
				SNew(SButton).TextStyle(&FCGUIStyle::Get().GetWidgetStyle<FTextBlockStyle>(FName(TEXT("CG.ButtonText"))))
				.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Secondary"))
				.Text(LOCTEXT("ReloadLighting", "重新加载"))
				.OnClicked_Lambda([this]() { LoadLighting(); RebuildLightingShotList(); RebuildLightingQueueList(); return FReply::Handled(); })
			]
		]
		+ SVerticalBox::Slot().FillHeight(1.0f).Padding(0.0f, 14.0f, 0.0f, 0.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)
			[
				SNew(SBox).WidthOverride(148.0f)
				[
					SNew(SBorder)
					.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
					.Padding(FMargin(10.0f, 10.0f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
						[
							SNew(STextBlock).Text(LOCTEXT("ShotCol", "镜头列表"))
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
							.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
						]
						+ SVerticalBox::Slot().FillHeight(1.0f)
						[
							SNew(SBorder).BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel")).Padding(FMargin(4.0f))
							[
								SNew(SScrollBox)
								+ SScrollBox::Slot()
								[ SAssignNew(LightingShotList, SVerticalBox) ]
							]
						]
					]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(0.58f).Padding(0, 0, 10, 0)
			[
				SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
				.Padding(FMargin(10.0f, 10.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(LOCTEXT("QueueCol", "小队列"))
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
							.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							SNew(SButton).TextStyle(&FCGUIStyle::Get().GetWidgetStyle<FTextBlockStyle>(FName(TEXT("CG.ButtonText"))))
							.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Primary"))
							.Text(LOCTEXT("AddVariant", "+ 添加小队列"))
							.OnClicked(this, &SCGMainWindow::OnAddLightingQueueClicked)
						]
					]
					+ SVerticalBox::Slot().FillHeight(1.0f)
					[
						SNew(SBorder).BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel")).Padding(FMargin(5.0f))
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
				SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
				.Padding(FMargin(10.0f, 10.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(LOCTEXT("LightingDetailTitle", "拆解参数"))
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
							.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							SNew(SButton).TextStyle(&FCGUIStyle::Get().GetWidgetStyle<FTextBlockStyle>(FName(TEXT("CG.ButtonText"))))
							.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Secondary"))
							.Text(LOCTEXT("ScanLighting", "扫描关卡/定序器"))
							.OnClicked(this, &SCGMainWindow::OnScanLightingClicked)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
					[
						SNew(SBorder).BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel")).Padding(FMargin(6.0f))
						[ SceneEmissiveDetailsView.ToSharedRef() ]
					]
					+ SVerticalBox::Slot().FillHeight(1.0f)
					[
						SNew(SBorder).BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel")).Padding(FMargin(6.0f))
						[
							SNew(SScrollBox)
							+ SScrollBox::Slot()
							[ SAssignNew(LightingDetailRoot, SVerticalBox) ]
						]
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
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8)).Text(FText::FromString(ShotNumber))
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
			.Text(LOCTEXT("NoQueues", "当前镜头还没有小队列。点击左侧“+ 添加小队列”创建。"))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
			.AutoWrapText(true)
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
			// 行高固定 36px：槽位上下各 2px + 行卡 32px（卡内上下 Padding 4×2 → 内容区 24px）。
			SNew(SBox)
			.HeightOverride(32.0f)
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
						SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))
						.Text(LOCTEXT("QueueDragHandle", "≡"))
						.ToolTipText(LOCTEXT("QueueDragHandleTip", "按住拖动调整小队列顺序：拖到目标行的上半区插到它前面，下半区插到它后面。"))
						.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
					] ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0).VAlign(VAlign_Center)
				[ SNew(SButton)
					.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Secondary"))))
					.ContentPadding(FMargin(8.0f, 3.0f))
					// SButton 的实际内边距 = ContentPadding + 样式 NormalPadding（CG.Button.Secondary 上下各 7px）。
					// 36px 行高里内容区只有 24px，必须把样式的 NormalPadding / PressedPadding 覆盖成 0，否则按钮文字会被行卡裁掉。
					.NormalPaddingOverride(FMargin(0.0f))
					.PressedPaddingOverride(FMargin(0.0f))
					.ToolTipText(LOCTEXT("QueueSelectTip", "设为当前编辑的小队列。"))
					.OnClicked_Lambda([this, Index]() { SelectLightingQueue(Index); return FReply::Handled(); })
					[ SNew(STextBlock).Text(FText::AsNumber(Index + 1)).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small")).ColorAndOpacity(FCGUIStyle::ColorTextSecondary()) ] ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0).VAlign(VAlign_Center)
				[ SNew(SCheckBox)
					.Style(&FCGUIStyle::Get().GetWidgetStyle<FCheckBoxStyle>(FName(TEXT("CG.CheckBox"))))
					.IsChecked_Lambda([this, ShotNumber, Index]() { const TArray<FCGSmallQueue>* Q = LightingQueues.Find(ShotNumber); return (Q && Q->IsValidIndex(Index) && (*Q)[Index].bEnabled) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
					.OnCheckStateChanged_Lambda([this, ShotNumber, Index](ECheckBoxState State) { TArray<FCGSmallQueue>* Q = LightingQueues.Find(ShotNumber); if (Q && Q->IsValidIndex(Index)) { (*Q)[Index].bEnabled = (State == ECheckBoxState::Checked); SaveLighting(); } }) ]
				+ SHorizontalBox::Slot().FillWidth(0.6f).Padding(0, 0, 4, 0)
				[ SNew(SEditableTextBox).Style(&FCGUIStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(FName(TEXT("CG.Input.Text")))).Text(FText::FromString(Queue.QueueName)).HintText(LOCTEXT("QueueNameHint", "小队列名称"))
					.Padding(FMargin(9.0f, 2.0f))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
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
					.OnGenerateWidget_Lambda([](TSharedPtr<FString> Item) { return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8)).Text(FText::FromString(Item.IsValid() ? *Item : FString())); })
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
					[ SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8)).Text_Lambda([this, ShotNumber, Index]() { const TArray<FCGSmallQueue>* Q = LightingQueues.Find(ShotNumber); const ECGQueueTemplate T = (Q && Q->IsValidIndex(Index)) ? (*Q)[Index].Template : ECGQueueTemplate::Lumen; return FText::FromString(T == ECGQueueTemplate::PathTracing ? TEXT("路径追踪") : T == ECGQueueTemplate::AOV ? TEXT("AOV") : T == ECGQueueTemplate::ID ? TEXT("ID") : TEXT("Lumen")); }) ] ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 4, 0)
				[ SNew(SButton)
					.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Secondary"))))
					.ContentPadding(FMargin(10.0f, 3.0f))
					.NormalPaddingOverride(FMargin(0.0f))
					.PressedPaddingOverride(FMargin(0.0f))
					.ToolTipText(LOCTEXT("CopyQueueTip", "复制当前小队列的全部设置，紧跟在它后面生成一条新的小队列。"))
					.OnClicked_Lambda([this, Index]() { return OnCopyLightingQueueClicked(Index); })
					[ SNew(STextBlock).Text(LOCTEXT("CopyQueue", "复制")).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small")).ColorAndOpacity(FCGUIStyle::ColorTextSecondary()) ] ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ SNew(SButton)
					.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Secondary"))))
					.ContentPadding(FMargin(10.0f, 3.0f))
					.NormalPaddingOverride(FMargin(0.0f))
					.PressedPaddingOverride(FMargin(0.0f))
					.ToolTipText(LOCTEXT("DeleteQueueTip", "删除这个小队列（连同它的隔离设置）。"))
					.OnClicked_Lambda([this, Index]() { LightingQueueIndex = Index; return OnRemoveLightingQueueClicked(); })
					[ SNew(STextBlock).Text(LOCTEXT("DeleteQueue", "删除")).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small")).ColorAndOpacity(FCGUIStyle::ColorDanger()) ] ]
				]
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
