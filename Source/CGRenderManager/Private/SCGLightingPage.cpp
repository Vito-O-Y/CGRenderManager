#include "SCGMainWindow.h"

#include "SCGUIIncludes.h"

#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Input/DragAndDrop.h"
#include "Input/CursorReply.h"
#include "InputCoreTypes.h"
#include "Widgets/SOverlay.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GeometryCacheComponent.h"
#include "GroomComponent.h"

#define LOCTEXT_NAMESPACE "SCGMainWindow"

// ---- 小队列拖动排序 ----
// 拖动只在本页生效：按住手柄拖起，拖到目标行的上半区插到它前面、下半区插到它后面。
// 反馈：手柄悬停/按下变色 + 抓取光标、源行变暗、迷你预览卡跟随光标、目标行上下沿显示插入线并轻微高亮。

DECLARE_DELEGATE_TwoParams(FOnCGQueueDropped, int32 /*FromIndex*/, int32 /*InsertIndex*/);

class SCGQueueDropArea;

class FCGQueueDragDropOp : public FDragDropOperation
{
public:
	DRAG_DROP_OPERATOR_TYPE(FCGQueueDragDropOp, FDragDropOperation)

	int32 SourceIndex = INDEX_NONE;
	int32 DisplayNumber = 0;
	FString QueueName;
	FString TemplateName;
	TWeakPtr<SCGQueueDropArea> SourceArea;

	virtual TSharedPtr<SWidget> GetDefaultDecorator() const override
	{
		return SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.DragPreview"))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(7.0f, 5.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 6.0f, 0.0f)
				[
					SNew(SBorder)
					.BorderImage(FCGUIStyle::Get().GetBrush("CG.DragPreview.Badge"))
					.BorderBackgroundColor(FLinearColor::White)
					.Padding(FMargin(5.0f, 1.0f))
					[
						SNew(STextBlock)
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.TinyBold"))
						.Text(FText::AsNumber(DisplayNumber))
						.ColorAndOpacity(FLinearColor::White)
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 8.0f, 0.0f)
				[
					SNew(STextBlock)
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
					.Text(FText::FromString(QueueName.IsEmpty() ? FString(TEXT("未命名小队列")) : QueueName))
					.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
					.Text(FText::FromString(TemplateName))
					.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
				]
			];
	}

	virtual void OnDrop(bool bDropWasHandled, const FPointerEvent& MouseEvent) override;

	void DimSourceRow(const TSharedPtr<SCGQueueDropArea>& Area);
	void RestoreSourceRow() const;
};

class SCGQueueDropArea : public SCompoundWidget
{
public:
	enum class EDropPlace : uint8 { None, Above, Below };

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
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SAssignNew(RowBorder, SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
				.BorderBackgroundColor(this, &SCGQueueDropArea::GetRowColor)
				.Padding(FMargin(3.0f))
				[
					InArgs._Content.Widget
				]
			]
			+ SOverlay::Slot().VAlign(VAlign_Top)
			[
				SAssignNew(TopIndicator, SBox)
				.HeightOverride(5.0f)
				.Visibility(EVisibility::Collapsed)
				[
					SNew(SBorder)
					.BorderImage(FCGUIStyle::Get().GetBrush("CG.DropIndicator"))
					.BorderBackgroundColor(FLinearColor::White)
					.Padding(FMargin(0.0f))
				]
			]
			+ SOverlay::Slot().VAlign(VAlign_Bottom)
			[
				SAssignNew(BottomIndicator, SBox)
				.HeightOverride(5.0f)
				.Visibility(EVisibility::Collapsed)
				[
					SNew(SBorder)
					.BorderImage(FCGUIStyle::Get().GetBrush("CG.DropIndicator"))
					.BorderBackgroundColor(FLinearColor::White)
					.Padding(FMargin(0.0f))
				]
			]
			+ SOverlay::Slot()
			[
				SAssignNew(TargetOverlay, SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.DropTarget"))
				.BorderBackgroundColor(FLinearColor::White)
				.Visibility(EVisibility::Collapsed)
				.Padding(FMargin(0.0f))
			]
		];
	}

	virtual FReply OnDragOver(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override
	{
		const TSharedPtr<FCGQueueDragDropOp> Op = DragDropEvent.GetOperationAs<FCGQueueDragDropOp>();
		if (!Op.IsValid())
		{
			SetDropPlace(EDropPlace::None);
			return FReply::Unhandled();
		}
		// 拖动在同一条目内从上半区移到下半区时不会再触发 OnDragEnter，必须在 OnDragOver 里持续更新插入位置。
		SetDropPlace(ComputeDropPlace(MyGeometry, DragDropEvent));
		return FReply::Handled();
	}

	virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override
	{
		const TSharedPtr<FCGQueueDragDropOp> Op = DragDropEvent.GetOperationAs<FCGQueueDragDropOp>();
		if (!Op.IsValid())
		{
			SetDropPlace(EDropPlace::None);
			return FReply::Unhandled();
		}

		const EDropPlace Place = ComputeDropPlace(MyGeometry, DragDropEvent);
		SetDropPlace(EDropPlace::None);
		Op->RestoreSourceRow();

		int32 InsertIndex = RowIndex + (Place == EDropPlace::Below ? 1 : 0);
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
		const TSharedPtr<FCGQueueDragDropOp> Op = DragDropEvent.GetOperationAs<FCGQueueDragDropOp>();
		SetDropPlace(Op.IsValid() ? ComputeDropPlace(MyGeometry, DragDropEvent) : EDropPlace::None);
	}

	virtual void OnDragLeave(const FDragDropEvent& DragDropEvent) override
	{
		SetDropPlace(EDropPlace::None);
	}

private:
	EDropPlace ComputeDropPlace(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) const
	{
		const FVector2D LocalPos = MyGeometry.AbsoluteToLocal(DragDropEvent.GetScreenSpacePosition());
		return LocalPos.Y > MyGeometry.GetLocalSize().Y * 0.5f ? EDropPlace::Below : EDropPlace::Above;
	}

	void SetDropPlace(EDropPlace NewPlace)
	{
		if (DropPlace == NewPlace)
		{
			return;
		}
		DropPlace = NewPlace;
		TopIndicator->SetVisibility(NewPlace == EDropPlace::Above ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
		BottomIndicator->SetVisibility(NewPlace == EDropPlace::Below ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
		TargetOverlay->SetVisibility(NewPlace == EDropPlace::None ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
		if (RowBorder.IsValid())
		{
			RowBorder->Invalidate(EInvalidateWidgetReason::Paint);
		}
	}

	FSlateColor GetRowColor() const
	{
		return FSlateColor(IsSelected.Get(false) ? FCGUIStyle::ColorAccentSoft() : FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	}

	int32 RowIndex = 0;
	TAttribute<bool> IsSelected;
	FOnCGQueueDropped OnDropped;
	TSharedPtr<SBorder> RowBorder;
	TSharedPtr<SBox> TopIndicator;
	TSharedPtr<SBox> BottomIndicator;
	TSharedPtr<SBorder> TargetOverlay;
	EDropPlace DropPlace = EDropPlace::None;
};

void FCGQueueDragDropOp::DimSourceRow(const TSharedPtr<SCGQueueDropArea>& Area)
{
	SourceArea = Area;
	if (Area.IsValid())
	{
		Area->SetRenderOpacity(0.45f);
	}
}

void FCGQueueDragDropOp::RestoreSourceRow() const
{
	const TSharedPtr<SCGQueueDropArea> Area = SourceArea.Pin();
	if (Area.IsValid())
	{
		Area->SetRenderOpacity(1.0f);
	}
}

void FCGQueueDragDropOp::OnDrop(bool bDropWasHandled, const FPointerEvent& MouseEvent)
{
	// 拖到空白处、拖出窗口或被 Esc 取消时 Slate 也会回调这里，确保源行透明度一定恢复。
	RestoreSourceRow();
	FDragDropOperation::OnDrop(bDropWasHandled, MouseEvent);
}

class SCGQueueDragHandle : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCGQueueDragHandle) {}
		SLATE_ARGUMENT(int32, SourceIndex)
		SLATE_ARGUMENT(int32, DisplayNumber)
		SLATE_ARGUMENT(FString, QueueName)
		SLATE_ARGUMENT(FString, TemplateName)
		/** 未勾选「启用」的行：手柄字形压灰（悬停 / 按下仍会提亮，可正常拖动）。 */
		SLATE_ARGUMENT(bool, bDimmed)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		SourceIndex = InArgs._SourceIndex;
		DisplayNumber = InArgs._DisplayNumber;
		QueueName = InArgs._QueueName;
		TemplateName = InArgs._TemplateName;
		bDimmed = InArgs._bDimmed;

		ChildSlot
		[
			SAssignNew(HandleBorder, SBorder)
			.BorderImage(this, &SCGQueueDragHandle::GetHandleBrush)
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(3.0f, 2.0f))
			[
				SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
					.Text(LOCTEXT("QueueDragHandle", "≡"))
					.ToolTipText(LOCTEXT("QueueDragHandleTip", "按住拖动调整小队列顺序：拖到目标行的上半区插到它前面，下半区插到它后面。"))
					.ColorAndOpacity(this, &SCGQueueDragHandle::GetGlyphColor)
				]
			]
		];
	}

	void SetDropArea(const TSharedPtr<SCGQueueDropArea>& InArea)
	{
		DropArea = InArea;
	}

	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		bHovered = true;
		Invalidate(EInvalidateWidgetReason::Paint);
	}

	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override
	{
		bHovered = false;
		bPressed = false;
		Invalidate(EInvalidateWidgetReason::Paint);
	}

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
		{
			return FReply::Unhandled();
		}
		bPressed = true;
		Invalidate(EInvalidateWidgetReason::Paint);
		return FReply::Handled().DetectDrag(SharedThis(this), EKeys::LeftMouseButton);
	}

	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (bPressed)
		{
			bPressed = false;
			Invalidate(EInvalidateWidgetReason::Paint);
		}
		return FReply::Unhandled();
	}

	virtual FCursorReply OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const override
	{
		return FCursorReply::Cursor(bPressed ? EMouseCursor::GrabHandClosed : EMouseCursor::GrabHand);
	}

	virtual FReply OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (!MouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
		{
			return FReply::Unhandled();
		}

		const TSharedRef<FCGQueueDragDropOp> Op = MakeShared<FCGQueueDragDropOp>();
		Op->SourceIndex = SourceIndex;
		Op->DisplayNumber = DisplayNumber;
		Op->QueueName = QueueName;
		Op->TemplateName = TemplateName;
		Op->DimSourceRow(DropArea.Pin());
		Op->SetCursorOverride(TOptional<EMouseCursor::Type>(EMouseCursor::GrabHandClosed));

		bPressed = false;
		Invalidate(EInvalidateWidgetReason::Paint);
		return FReply::Handled().BeginDragDrop(Op);
	}

private:
	const FSlateBrush* GetHandleBrush() const
	{
		if (bPressed)
		{
			return FCGUIStyle::Get().GetBrush("CG.DragHandle.Pressed");
		}
		if (bHovered)
		{
			return FCGUIStyle::Get().GetBrush("CG.DragHandle.Hover");
		}
		return FCGUIStyle::Get().GetBrush("CG.DragHandle");
	}

	FSlateColor GetGlyphColor() const
	{
		if (bPressed)
		{
			return FSlateColor(FLinearColor::White);
		}
		if (bHovered)
		{
			return FSlateColor(FCGUIStyle::ColorTextPrimary());
		}
		if (bDimmed)
		{
			FLinearColor DimmedColor = FCGUIStyle::ColorTextMuted();
			DimmedColor.A = 0.62f;
			return FSlateColor(DimmedColor);
		}
		return FSlateColor(FCGUIStyle::ColorTextMuted());
	}

	int32 SourceIndex = 0;
	int32 DisplayNumber = 0;
	FString QueueName;
	FString TemplateName;
	TSharedPtr<SBorder> HandleBorder;
	TWeakPtr<SCGQueueDropArea> DropArea;
	bool bHovered = false;
	bool bPressed = false;
	bool bDimmed = false;
};

namespace
{
	/** 页面三列标题旁的计数胶囊：中性灰底 + 灰字（与镜头管理页 / 渲染参数页同款）。 */
	TSharedRef<SWidget> MakeLightingHeaderCountPill(const TAttribute<FText>& Text)
	{
		return SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Pill.Neutral"))
			.Padding(FMargin(8.0f, 1.0f))
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(Text)
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
				.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
			];
	}
}

TSharedRef<SWidget> SCGMainWindow::MakeLightingPage()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakePageHeader(
				LOCTEXT("LayersTitle", "灯光拆解"),
				LOCTEXT("LightingShortcutHint", "组织镜头与小队列，配置灯光层、角色层及 AOV；F12 提交渲染队列"))
		]
		+ SVerticalBox::Slot().FillHeight(1.0f).Padding(0.0f, 10.0f, 0.0f, 0.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
			[
				SNew(SBox).WidthOverride(140.0f)
				[
					SNew(SBorder)
					.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
					.Padding(FMargin(8.0f, 8.0f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(STextBlock).Text(LOCTEXT("ShotCol", "镜头列表"))
								.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
								.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
							[
								MakeLightingHeaderCountPill(TAttribute<FText>::CreateLambda([this]()
								{
									int32 Count = 0;
									for (const TSharedPtr<FCGRenderManagerShot>& Shot : Shots)
									{
										if (Shot.IsValid())
										{
											++Count;
										}
									}
									return FText::FromString(FString::Printf(TEXT("共 %d 个"), Count));
								}))
							]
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
			+ SHorizontalBox::Slot().FillWidth(0.58f).Padding(0, 0, 8, 0)
			[
				SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
				.Padding(FMargin(8.0f, 8.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(LOCTEXT("QueueCol", "小队列"))
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
							.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
						[
							MakeLightingHeaderCountPill(TAttribute<FText>::CreateLambda([this]()
							{
								int32 Count = 0;
								if (Shots.IsValidIndex(LightingShotIndex) && Shots[LightingShotIndex].IsValid())
								{
									if (const TArray<FCGSmallQueue>* Queues = LightingQueues.Find(Shots[LightingShotIndex]->ShotNumber))
									{
										Count = Queues->Num();
									}
								}
								return FText::FromString(FString::Printf(TEXT("共 %d 条"), Count));
							}))
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[
							SNew(SSpacer)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(SButton).TextStyle(&FCGUIStyle::Get().GetWidgetStyle<FTextBlockStyle>(FName(TEXT("CG.ButtonText"))))
							.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Primary"))
							.Text(LOCTEXT("AddVariant", "+ 添加小队列"))
							.OnClicked(this, &SCGMainWindow::OnAddLightingQueueClicked)
						]
					]
					+ SVerticalBox::Slot().FillHeight(1.0f)
					[
						SNew(SBorder).BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel")).Padding(FMargin(4.0f))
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
				.Padding(FMargin(8.0f, 8.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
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
							SNew(SButton)
							.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Primary"))
							// 扫描有前提：先选中小队列，且场景里已指定关卡或定序器；不满足时按钮置灰并说明原因。
							.IsEnabled_Lambda([this]()
							{
								const FCGSmallQueue* Queue = GetSelectedQueue();
								return Queue && (!Queue->Level.IsNull() || !Queue->Sequence.IsNull());
							})
							.ToolTipText_Lambda([this]()
							{
								const FCGSmallQueue* Queue = GetSelectedQueue();
								if (!Queue)
								{
									return LOCTEXT("ScanLightingTipNoQueue", "先在中间的小队列列表点一行，选中要编辑的小队列。");
								}
								if (Queue->Level.IsNull() && Queue->Sequence.IsNull())
								{
									return LOCTEXT("ScanLightingTipNoSource", "先在下方「场景」里指定关卡或定序器，再扫描。");
								}
								return LOCTEXT("ScanLightingTipReady", "扫描当前小队列的关卡与定序器：收集子关卡、灯光层与绑定角色。");
							})
							.OnClicked(this, &SCGMainWindow::OnScanLightingClicked)
							[
								SNew(STextBlock)
								.Text(LOCTEXT("ScanLighting", "扫描关卡/定序器"))
								.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
								.ColorAndOpacity_Lambda([this]()
								{
									const FCGSmallQueue* Queue = GetSelectedQueue();
									const bool bCanScan = Queue && (!Queue->Level.IsNull() || !Queue->Sequence.IsNull());
									return FSlateColor(bCanScan ? FLinearColor::White : FLinearColor(FColor(81, 96, 113)));
								})
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
					[
						// 「正在编辑」上下文条：一眼看清正在编辑哪个小队列、什么模板、是否启用；右侧是上次扫描成功的回执。
						SNew(SBox).HeightOverride(28.0f)
						[
							SNew(SBorder)
							.BorderImage(FCGUIStyle::Get().GetBrush("CG.SubCard"))
							.Padding(FMargin(8.0f, 0.0f, 8.0f, 0.0f))
							.VAlign(VAlign_Center)
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
								[
									SNew(STextBlock)
									.Text(LOCTEXT("LightingCtxEditing", "正在编辑"))
									.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
									.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
									.Visibility_Lambda([this]() { return GetSelectedQueue() ? EVisibility::Visible : EVisibility::Collapsed; })
								]
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
								[
									SNew(STextBlock)
									.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.BodyBold"))
									.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
									.Visibility_Lambda([this]() { return GetSelectedQueue() ? EVisibility::Visible : EVisibility::Collapsed; })
									.Text_Lambda([this]()
									{
										if (Shots.IsValidIndex(LightingShotIndex) && Shots[LightingShotIndex].IsValid())
										{
											return FText::FromString(Shots[LightingShotIndex]->ShotNumber);
										}
										return FText::GetEmpty();
									})
								]
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.0f, 0.0f, 4.0f, 0.0f)
								[
									SNew(STextBlock)
									.Text(LOCTEXT("LightingCtxChevron", "›"))
									.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.SmallBold"))
									.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
									.Visibility_Lambda([this]() { return GetSelectedQueue() ? EVisibility::Visible : EVisibility::Collapsed; })
								]
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
								[
									SNew(STextBlock)
									.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.BodyBold"))
									.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
									.Visibility_Lambda([this]() { return GetSelectedQueue() ? EVisibility::Visible : EVisibility::Collapsed; })
									.Text_Lambda([this]()
									{
										const FCGSmallQueue* Queue = GetSelectedQueue();
										return Queue ? FText::FromString(Queue->QueueName.IsEmpty() ? FString(TEXT("未命名小队列")) : Queue->QueueName) : FText::GetEmpty();
									})
								]
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
								[
									SNew(SBorder)
									.BorderImage(FCGUIStyle::Get().GetBrush("CG.Pill.Neutral"))
									.Padding(FMargin(8.0f, 1.0f))
									.Visibility_Lambda([this]() { return GetSelectedQueue() ? EVisibility::Visible : EVisibility::Collapsed; })
									[
										SNew(STextBlock)
										.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
										.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
										.Text_Lambda([this]()
										{
											const FCGSmallQueue* Queue = GetSelectedQueue();
											const ECGQueueTemplate T = Queue ? Queue->Template : ECGQueueTemplate::Lumen;
											return FText::FromString(T == ECGQueueTemplate::PathTracing ? TEXT("路径追踪") : T == ECGQueueTemplate::AOV ? TEXT("AOV") : T == ECGQueueTemplate::ID ? TEXT("ID") : TEXT("Lumen"));
										})
									]
								]
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
								[
									SNew(STextBlock)
									.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.SmallBold"))
									.Visibility_Lambda([this]() { return GetSelectedQueue() ? EVisibility::Visible : EVisibility::Collapsed; })
									.Text_Lambda([this]()
									{
										const FCGSmallQueue* Queue = GetSelectedQueue();
										return (Queue && Queue->bEnabled) ? LOCTEXT("LightingCtxEnabled", "● 已启用") : LOCTEXT("LightingCtxDisabled", "○ 未启用");
									})
									.ColorAndOpacity_Lambda([this]()
									{
										const FCGSmallQueue* Queue = GetSelectedQueue();
										return (Queue && Queue->bEnabled) ? FSlateColor(FCGUIStyle::ColorSuccessText()) : FSlateColor(FCGUIStyle::ColorTextMuted());
									})
								]
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
								[
									SNew(STextBlock)
									.Text(LOCTEXT("LightingCtxNoQueue", "未选中小队列 · 在中间列表点一行即可选中"))
									.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
									.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
									.Visibility_Lambda([this]() { return GetSelectedQueue() ? EVisibility::Collapsed : EVisibility::Visible; })
								]
								+ SHorizontalBox::Slot().FillWidth(1.0f)
								[
									SNew(SSpacer)
								]
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
								[
									SNew(SHorizontalBox)
									.Visibility_Lambda([this]()
									{
										const FCGSmallQueue* Queue = GetSelectedQueue();
										return (Queue && Queue->bScanReceiptValid) ? EVisibility::Visible : EVisibility::Collapsed;
									})
									+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 4.0f, 0.0f)
									[
										SNew(STextBlock)
										.Text(LOCTEXT("LightingCtxScanTick", "✓"))
										.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.SmallBold"))
										.ColorAndOpacity(FCGUIStyle::ColorSuccessText())
									]
									+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
									[
										SNew(STextBlock)
										.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
										.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
										.Text_Lambda([this]()
										{
											const FCGSmallQueue* Queue = GetSelectedQueue();
											return Queue ? FText::FromString(FString::Printf(TEXT("已扫描：%d 子关卡 · %d 灯光层 · %d 角色"), Queue->ScanReceiptSublevels, Queue->ScanReceiptLightLayers, Queue->ScanReceiptActors)) : FText::GetEmpty();
										})
									]
								]
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
					[
						SNew(SBorder).BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel")).Padding(FMargin(5.0f))
						[ SceneEmissiveDetailsView.ToSharedRef() ]
					]
					+ SVerticalBox::Slot().FillHeight(1.0f)
					[
						SNew(SBorder).BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel")).Padding(FMargin(5.0f))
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
		const bool bSelected = (Index == LightingShotIndex);
		LightingShotList->AddSlot().AutoHeight().Padding(0, 1)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 4, 0)
			[
				SNew(SCheckBox)
				.Style(&FCGUIStyle::Get().GetWidgetStyle<FCheckBoxStyle>(FName(TEXT("CG.CheckBox"))))
				.Padding(FMargin(4.0f, 3.0f, 4.0f, 3.0f))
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
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(SBox).HeightOverride(26.0f)
				[
					SNew(SButton)
					.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(bSelected ? FName(TEXT("CG.Button.Shot.Selected")) : FName(TEXT("CG.Button.Shot"))))
					.HAlign(HAlign_Fill)
					.VAlign(VAlign_Center)
					.ContentPadding(FMargin(10.0f, 0.0f))
					.OnClicked_Lambda([this, Index]()
					{
						SelectLightingShot(Index);
						return FReply::Handled();
					})
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 7.0f, 0.0f)
						[
							SNew(SBox)
							.WidthOverride(3.0f)
							.HeightOverride(12.0f)
							.Visibility(bSelected ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
							[
								SNew(SBorder)
								.BorderImage(FCGUIStyle::Get().GetBrush("CG.ShotIndicator"))
								.Padding(FMargin(0.0f))
							]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
							.Text(FText::FromString(ShotNumber))
							.ColorAndOpacity(FSlateColor::UseForeground())
						]
					]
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
		LightingQueueList->AddSlot().AutoHeight().Padding(3.0f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("NoQueues", "当前镜头还没有小队列。点击右上角「+ 添加小队列」创建。"))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
			.AutoWrapText(true)
		];
		LightingQueueIndex = -1;
		LightingPendingDeleteQueueIndex = -1;
		RebuildLightingDetail();
		return;
	}

	if (!Queues->IsValidIndex(LightingQueueIndex))
	{
		LightingQueueIndex = 0;
	}
	if (!Queues->IsValidIndex(LightingPendingDeleteQueueIndex))
	{
		LightingPendingDeleteQueueIndex = -1;
	}

	// 模板下拉固定宽度：按「路径追踪」四个字的实测宽度定，再补上下拉框自带的两侧内边距与箭头
	// （ComboBox 默认样式：按钮左右 NormalPadding 各 8px；16px 宽箭头 + 左右各 2px DownArrowPadding）。
	float TemplateComboWidth = 80.0f;
	if (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetRenderer() != nullptr)
	{
		const FVector2D TemplateLabelSize = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(
			FText::FromString(TEXT("路径追踪")), FCGUIStyle::Get().GetFontStyle("CG.Font.Body"));
		TemplateComboWidth = FMath::CeilToFloat(static_cast<float>(TemplateLabelSize.X)) + 36.0f;
	}

	for (int32 Index = 0; Index < Queues->Num(); ++Index)
	{
		const FCGSmallQueue& Queue = (*Queues)[Index];
		const FString TemplateLabel = Queue.Template == ECGQueueTemplate::PathTracing ? FString(TEXT("路径追踪")) : Queue.Template == ECGQueueTemplate::AOV ? FString(TEXT("AOV")) : Queue.Template == ECGQueueTemplate::ID ? FString(TEXT("ID")) : FString(TEXT("Lumen"));
		const bool bQueueEnabled = Queue.bEnabled;

		// 「删除」不再一步到位：原位换成确认条，点「取消」/ 切走 / 其他队列操作都只退出确认态；点「确认删除」才走原来的删除逻辑（写盘 + 自动选相邻项）。
		if (Index == LightingPendingDeleteQueueIndex)
		{
			const FString DeleteName = Queue.QueueName.IsEmpty() ? FString(TEXT("未命名小队列")) : Queue.QueueName;
			LightingQueueList->AddSlot().AutoHeight().Padding(0, 1)
			[
				SNew(SBox).HeightOverride(32.0f)
				[
					SNew(SBorder)
					.BorderImage(FCGUIStyle::Get().GetBrush("CG.InlineConfirm"))
					.Padding(FMargin(6.0f, 0.0f, 6.0f, 0.0f))
					.VAlign(VAlign_Center)
					.ToolTipText(LOCTEXT("QueueDeleteConfirmTip", "确认删除：「确认删除」会同时清理该小队列在本镜头灯光拆解里的隔离设置，并立即写盘；「取消」不做任何修改。"))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 5.0f, 0.0f)
						[
							SNew(SBox).WidthOverride(16.0f).HeightOverride(16.0f)
							[
								SNew(SBorder)
								.BorderImage(FCGUIStyle::Get().GetBrush("CG.DeleteBadge"))
								.HAlign(HAlign_Center)
								.VAlign(VAlign_Center)
								.Padding(FMargin(0.0f))
								[
									SNew(STextBlock)
									.Text(LOCTEXT("QueueDeleteBadge", "!"))
									.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.TinyBold"))
									.ColorAndOpacity(FCGUIStyle::ColorDangerText())
								]
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(FText::FromString(FString::Printf(TEXT("删除「%s」？"), *DeleteName)))
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.BodyBold"))
							.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(6.0f, 0.0f, 6.0f, 0.0f)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("QueueDeleteNote", "连同它的隔离设置一起删除"))
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
							.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
							.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 4.0f, 0.0f)
						[
							SNew(SButton)
							.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.InlineCancel"))))
							.OnClicked_Lambda([this]()
							{
								LightingPendingDeleteQueueIndex = -1;
								RebuildLightingQueueList();
								return FReply::Handled();
							})
							[
								SNew(STextBlock)
								.Text(LOCTEXT("QueueDeleteCancel", "取消"))
								.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.SmallBold"))
								.ColorAndOpacity(FSlateColor::UseForeground())
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(SButton)
							.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.InlineDanger"))))
							.OnClicked_Lambda([this, Index]()
							{
								LightingPendingDeleteQueueIndex = -1;
								LightingQueueIndex = Index;
								return OnRemoveLightingQueueClicked();
							})
							[
								SNew(STextBlock)
								.Text(LOCTEXT("QueueDeleteConfirm", "确认删除"))
								.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.SmallBold"))
								.ColorAndOpacity(FSlateColor::UseForeground())
							]
						]
					]
				]
			];
			continue;
		}

		TSharedPtr<SCGQueueDragHandle> DragHandle;
		TSharedPtr<SCGQueueDropArea> DropArea;
		LightingQueueList->AddSlot().AutoHeight().Padding(0, 1)
		[
			// 行高固定 32px：槽位上下各 1px + 行卡 32px（卡内上下 Padding 3×2 → 内容区 26px）。
			SNew(SBox)
			.HeightOverride(32.0f)
			[
			SAssignNew(DropArea, SCGQueueDropArea)
			.RowIndex(Index)
			.IsSelected(Index == LightingQueueIndex)
			.OnDropped(FOnCGQueueDropped::CreateLambda([this](int32 FromIndex, int32 InsertIndex) { MoveLightingQueue(FromIndex, InsertIndex); }))
				[
					SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 6.0f, 0.0f)
				[
					SNew(SBox)
					.WidthOverride(3.0f)
					.HeightOverride(12.0f)
					.Visibility(Index == LightingQueueIndex ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
					[
						SNew(SBorder)
						.BorderImage(FCGUIStyle::Get().GetBrush("CG.ShotIndicator"))
						.Padding(FMargin(0.0f))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 2, 0).VAlign(VAlign_Center)
				[ SNew(SBox).WidthOverride(18.0f).HeightOverride(24.0f)
					[
						SAssignNew(DragHandle, SCGQueueDragHandle)
						.SourceIndex(Index)
						.DisplayNumber(Index + 1)
						.QueueName(Queue.QueueName)
						.TemplateName(TemplateLabel)
						.bDimmed(!bQueueEnabled)
					]
				]
			// 序号按钮：点它选中这一行小队列（整行点选已撤回，恢复为上一版的按钮选择）。
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 4.0f, 0.0f)
			[ SNew(SButton)
				.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Secondary"))))
				.ContentPadding(FMargin(8.0f, 3.0f))
				// SButton 的实际内边距 = ContentPadding + 样式 NormalPadding（CG.Button.Secondary 上下各 7px）。
				// 32px 行高里内容区只有 26px，必须把样式的 NormalPadding / PressedPadding 覆盖成 0，否则按钮文字会被行卡裁掉。
				.NormalPaddingOverride(FMargin(0.0f))
				.PressedPaddingOverride(FMargin(0.0f))
				.ToolTipText(LOCTEXT("QueueSelectTip", "设为当前编辑的小队列。"))
				.OnClicked_Lambda([this, Index]() { SelectLightingQueue(Index); return FReply::Handled(); })
				[ SNew(STextBlock).Text(FText::AsNumber(Index + 1)).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small")).ColorAndOpacity(FCGUIStyle::ColorTextSecondary()) ] ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0).VAlign(VAlign_Center)
				[ SNew(SCheckBox)
					.Style(&FCGUIStyle::Get().GetWidgetStyle<FCheckBoxStyle>(FName(TEXT("CG.CheckBox"))))
					.IsChecked_Lambda([this, ShotNumber, Index]() { const TArray<FCGSmallQueue>* Q = LightingQueues.Find(ShotNumber); return (Q && Q->IsValidIndex(Index) && (*Q)[Index].bEnabled) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
					.OnCheckStateChanged_Lambda([this, ShotNumber, Index](ECheckBoxState State) { TArray<FCGSmallQueue>* Q = LightingQueues.Find(ShotNumber); if (Q && Q->IsValidIndex(Index)) { (*Q)[Index].bEnabled = (State == ECheckBoxState::Checked); SaveLighting(); RebuildLightingQueueList(); } }) ]
				+ SHorizontalBox::Slot().FillWidth(0.6f).VAlign(VAlign_Center).Padding(0, 0, 4, 0)
				[ SNew(SBox).HeightOverride(26.0f)
					[
						SNew(SEditableTextBox).Style(&FCGUIStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(FName(TEXT("CG.Input.Text")))).Text(FText::FromString(Queue.QueueName)).HintText(LOCTEXT("QueueNameHint", "小队列名称"))
						.Padding(FMargin(9.0f, 2.0f))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
						// 未勾选「启用」的行：名称压灰（仍可编辑，方便重新启用前先改名）。
						.ForegroundColor_Lambda([bQueueEnabled]()
						{
							return bQueueEnabled ? FSlateColor(FCGUIStyle::ColorTextPrimary()) : FSlateColor(FLinearColor(FColor(103, 116, 134)));
						})
						.OnTextCommitted_Lambda([this, ShotNumber, Index](const FText& Text, ETextCommit::Type) { TArray<FCGSmallQueue>* Q = LightingQueues.Find(ShotNumber); if (Q && Q->IsValidIndex(Index)) { (*Q)[Index].QueueName = Text.ToString().TrimStartAndEnd(); SaveLighting(); RebuildLightingQueueList(); } })
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 4, 0)
				[ SNew(SBox).WidthOverride(24.0f)
					[
						SNew(SComboButton)
						.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.ComboArrow"))))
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
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 4, 0)
				[ SNew(SBox).WidthOverride(TemplateComboWidth)
					[
						SNew(SComboBox<TSharedPtr<FString>>)
						.ComboBoxStyle(&FCGUIStyle::Get().GetWidgetStyle<FComboBoxStyle>(FName(TEXT("CG.Combo.Compact"))))
						.OptionsSource(&TemplateOptions)
						.OnGenerateWidget_Lambda([](TSharedPtr<FString> Item) { return SNew(STextBlock).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body")).Text(FText::FromString(Item.IsValid() ? *Item : FString())); })
						.OnSelectionChanged_Lambda([this, ShotNumber, Index](TSharedPtr<FString> Item, ESelectInfo::Type)
						{
							TArray<FCGSmallQueue>* Q = LightingQueues.Find(ShotNumber);
							if (Q && Q->IsValidIndex(Index) && Item.IsValid())
							{
								const FString& Name = *Item;
								const ECGQueueTemplate NewTemplate = Name == TEXT("路径追踪") ? ECGQueueTemplate::PathTracing : Name == TEXT("AOV") ? ECGQueueTemplate::AOV : Name == TEXT("ID") ? ECGQueueTemplate::ID : ECGQueueTemplate::Lumen;
								if ((*Q)[Index].Template != NewTemplate)
								{
									(*Q)[Index].Template = NewTemplate;
									// 模板换了，详情读的数据源也就换了：旧的扫描回执不再代表当前视图，清掉。
									(*Q)[Index].bScanReceiptValid = false;
								}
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
						[ SNew(STextBlock)
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
							.Text_Lambda([this, ShotNumber, Index]() { const TArray<FCGSmallQueue>* Q = LightingQueues.Find(ShotNumber); const ECGQueueTemplate T = (Q && Q->IsValidIndex(Index)) ? (*Q)[Index].Template : ECGQueueTemplate::Lumen; return FText::FromString(T == ECGQueueTemplate::PathTracing ? TEXT("路径追踪") : T == ECGQueueTemplate::AOV ? TEXT("AOV") : T == ECGQueueTemplate::ID ? TEXT("ID") : TEXT("Lumen")); })
							.ColorAndOpacity_Lambda([this, ShotNumber, Index]()
							{
								const TArray<FCGSmallQueue>* Q = LightingQueues.Find(ShotNumber);
								const bool bEnabledNow = Q && Q->IsValidIndex(Index) && (*Q)[Index].bEnabled;
								return bEnabledNow ? FSlateColor(FCGUIStyle::ColorTextPrimary()) : FSlateColor(FLinearColor(FColor(103, 116, 134)));
							}) ] ]
					]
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
					.OnClicked_Lambda([this, Index]()
					{
						// 两步删除：先原地换成确认条，不写盘；「确认删除」才真正删除。
						LightingPendingDeleteQueueIndex = Index;
						RebuildLightingQueueList();
						return FReply::Handled();
					})
					[ SNew(STextBlock).Text(LOCTEXT("DeleteQueue", "删除")).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small")).ColorAndOpacity(FCGUIStyle::ColorDanger()) ] ]
				]
			]
		];
		if (DragHandle.IsValid())
		{
			DragHandle->SetDropArea(DropArea);
		}
	}

	RebuildLightingDetail();
}

void SCGMainWindow::SelectLightingShot(int32 ShotIndex)
{
	LightingShotIndex = ShotIndex;
	LightingQueueIndex = -1;
	LightingPendingDeleteQueueIndex = -1;
	LightingActorSearch.Reset();
	RebuildLightingShotList();
	RebuildLightingQueueList();
}

void SCGMainWindow::SelectLightingQueue(int32 QueueIndex)
{
	LightingQueueIndex = QueueIndex;
	LightingPendingDeleteQueueIndex = -1;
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
	LightingPendingDeleteQueueIndex = -1;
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
	LightingPendingDeleteQueueIndex = -1;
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
	LightingPendingDeleteQueueIndex = -1;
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
	LightingPendingDeleteQueueIndex = -1;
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
