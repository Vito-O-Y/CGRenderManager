#include "LightRename/CGLightRenameCustomization.h"

#include "CGLightRenameObject.h"
#include "CGUIStyle.h"

#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"

#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CGLightRename"

namespace
{
	using FLightRenameObjectPtr = TWeakObjectPtr<UCGLightRenameObject>;

	/**
	 * 勾选框 + 右侧文字（复选框与文字样式对齐渲染参数 → 全局输出设置 → 文件名组合）。
	 * 切换时同步维护 SegmentOrder：勾上追加到末尾，取消则移除 —— 拼接顺序即勾选顺序。
	 */
	TSharedRef<SWidget> MakeSegmentCheck(FLightRenameObjectPtr WeakObject, const FText& Label, const FString& Key, bool UCGLightRenameObject::* Member)
	{
		return SNew(SCheckBox)
			.Style(&FCGUIStyle::Get().GetWidgetStyle<FCheckBoxStyle>(FName(TEXT("CG.CheckBox"))))
			.IsChecked_Lambda([WeakObject, Member]()
			{
				const UCGLightRenameObject* Object = WeakObject.Get();
				return (Object && (Object->*Member)) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
			})
			.OnCheckStateChanged_Lambda([WeakObject, Member, Key](ECheckBoxState State)
			{
				if (UCGLightRenameObject* Object = WeakObject.Get())
				{
					Object->SetSegmentToggle(Object->*Member, Key, State == ECheckBoxState::Checked);
				}
			})
			[
				SNew(STextBlock)
				.Text(Label)
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
				.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
			];
	}

	/** 自定义内容输入框（CG.Input.Text 样式）：只有勾选「自定义」时可编辑，输入时实时同步到示例。 */
	TSharedRef<SWidget> MakeSegmentTextField(FLightRenameObjectPtr WeakObject)
	{
		return SNew(SBox)
			.WidthOverride(120.0f)
			[
				SNew(SEditableTextBox)
				.Style(&FCGUIStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(FName(TEXT("CG.Input.Text"))))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
				.Text_Lambda([WeakObject]()
				{
					const UCGLightRenameObject* Object = WeakObject.Get();
					return FText::FromString(Object ? Object->CustomText : FString());
				})
				.IsEnabled_Lambda([WeakObject]()
				{
					const UCGLightRenameObject* Object = WeakObject.Get();
					return Object != nullptr && Object->bUseCustom;
				})
				.OnTextChanged_Lambda([WeakObject](const FText& Text)
				{
					// 逐字写入，保证示例行跟随输入实时变化。
					if (UCGLightRenameObject* Object = WeakObject.Get())
					{
						Object->CustomText = Text.ToString();
					}
				})
				.OnTextCommitted_Lambda([WeakObject](const FText& Text, ETextCommit::Type)
				{
					if (UCGLightRenameObject* Object = WeakObject.Get())
					{
						Object->CustomText = Text.ToString().TrimStartAndEnd();
					}
				})
			];
	}

	/** 示例行（Small / Muted 字体，缩进对齐到右列控件下方）：跟随勾选、顺序与自定义内容实时变化。 */
	TSharedRef<SWidget> MakeSegmentPreview(FLightRenameObjectPtr WeakObject)
	{
		return SNew(STextBlock)
			.Text_Lambda([WeakObject]()
			{
				const UCGLightRenameObject* Object = WeakObject.Get();
				if (!Object)
				{
					return FText::GetEmpty();
				}

				return FText::FromString(FString::Printf(TEXT("示例：%s"), *Object->BuildExampleText()));
			})
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
			.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
			.AutoWrapText(true);
	}
}

TSharedRef<IDetailCustomization> FCGLightRenameCustomization::MakeInstance()
{
	return MakeShared<FCGLightRenameCustomization>();
}

TSharedRef<SWidget> FCGLightRenameCustomization::MakeWidget(UCGLightRenameObject* RenameObject)
{
	const FLightRenameObjectPtr WeakObject(RenameObject);

	// 与「渲染参数 → 全局输出设置 → 文件名组合」一致：
	// 左列标签固定宽度，右列控件从同一条竖线开始；勾选按钮横向排布（可换行），「示例：」落在右列下方。
	const float LabelWidth = 84.0f;

	auto MakeRowLabel = [](const FText& Text)
	{
		return SNew(STextBlock)
			.Text(Text)
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.ColorAndOpacity(FCGUIStyle::ColorTextSecondary());
	};

	// 命名组合：勾选按钮横向排布（可换行），下方缩进对齐的「示例：」
	auto NamingColumn = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SWrapBox)
			.UseAllottedSize(true)
			+ SWrapBox::Slot().Padding(0.0f, 0.0f, 12.0f, 5.0f)
			[ MakeSegmentCheck(WeakObject, LOCTEXT("BigFolder", "大文件夹"), TEXT("BigFolder"), &UCGLightRenameObject::bUseBigFolder) ]
			+ SWrapBox::Slot().Padding(0.0f, 0.0f, 12.0f, 5.0f)
			[ MakeSegmentCheck(WeakObject, LOCTEXT("SmallFolder", "小文件夹"), TEXT("SmallFolder"), &UCGLightRenameObject::bUseSmallFolder) ]
			+ SWrapBox::Slot().Padding(0.0f, 0.0f, 0.0f, 8.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 8.0f, 0.0f)
				[ MakeSegmentCheck(WeakObject, LOCTEXT("Custom", "自定义"), TEXT("Custom"), &UCGLightRenameObject::bUseCustom) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ MakeSegmentTextField(WeakObject) ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSegmentPreview(WeakObject)
		];

	// 每行套一张深色子卡片（CG.SubCard），与外层 CG.Card 形成层级。
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.SubCard"))
			.Padding(FMargin(10.0f, 8.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0.0f, 2.0f, 14.0f, 0.0f)
				[
					SNew(SBox)
					.WidthOverride(LabelWidth)
					[ MakeRowLabel(LOCTEXT("NamingRowLabel", "命名组合")) ]
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Top)
				[ NamingColumn ]
			]
		];
}

void FCGLightRenameCustomization::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	// 兼容旧 DetailsView 调用路径；灯光改名页面已改为直接使用 MakeWidget。
	TArray<TWeakObjectPtr<UObject>> Objects;
	DetailBuilder.GetObjectsBeingCustomized(Objects);

	FLightRenameObjectPtr WeakObject;
	if (Objects.Num() > 0)
	{
		WeakObject = Cast<UCGLightRenameObject>(Objects[0].Get());
	}

	// 四个开关由下面的自定义行接管，隐藏原生行避免重复显示。
	DetailBuilder.HideProperty(GET_MEMBER_NAME_CHECKED(UCGLightRenameObject, bUseBigFolder));
	DetailBuilder.HideProperty(GET_MEMBER_NAME_CHECKED(UCGLightRenameObject, bUseSmallFolder));
	DetailBuilder.HideProperty(GET_MEMBER_NAME_CHECKED(UCGLightRenameObject, bUseCustom));
	DetailBuilder.HideProperty(GET_MEMBER_NAME_CHECKED(UCGLightRenameObject, CustomText));

	IDetailCategoryBuilder& Naming = DetailBuilder.EditCategory(
		"Naming",
		LOCTEXT("NamingCategory", "命名组合"),
		ECategoryPriority::Important);

	Naming.AddCustomRow(LOCTEXT("CombinationFilter", "命名组合"))
		.WholeRowContent()
		[ MakeWidget(WeakObject.Get()) ];
}

#undef LOCTEXT_NAMESPACE
