#include "LightRename/CGLightRenameCustomization.h"

#include "CGLightRenameObject.h"

#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"

#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CGLightRename"

namespace
{
	using FLightRenameObjectPtr = TWeakObjectPtr<UCGLightRenameObject>;

	/**
	 * 勾选框 + 右侧文字，用于把多个开关排在同一行。
	 * 切换时同步维护 SegmentOrder：勾上追加到末尾，取消则移除 —— 拼接顺序即勾选顺序。
	 */
	TSharedRef<SWidget> MakeInlineCheck(FLightRenameObjectPtr WeakObject, const FText& Label, const FString& Key, bool UCGLightRenameObject::* Member)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(SCheckBox)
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
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(4.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(Label)
				.Font(IDetailLayoutBuilder::GetDetailFont())
			];
	}

	/** 自定义内容输入框：只有勾选「自定义」时可编辑，输入时实时同步到示例。 */
	TSharedRef<SWidget> MakeCustomTextField(FLightRenameObjectPtr WeakObject)
	{
		return SNew(SBox)
			.WidthOverride(160.0f)
			[
				SNew(SEditableTextBox)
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

	/** 示例行：跟随勾选、顺序与自定义内容实时变化。 */
	TSharedRef<SWidget> MakeExampleRow(FLightRenameObjectPtr WeakObject)
	{
		return SNew(STextBlock)
			.Font(IDetailLayoutBuilder::GetDetailFont())
			.AutoWrapText(true)
			.ColorAndOpacity(FSlateColor(FLinearColor(0.55f, 0.55f, 0.55f, 1.0f)))
			.Text_Lambda([WeakObject]()
			{
				const UCGLightRenameObject* Object = WeakObject.Get();
				if (!Object)
				{
					return FText::GetEmpty();
				}

				return FText::FromString(FString::Printf(TEXT("示例：%s"), *Object->BuildExampleText()));
			});
	}
}

TSharedRef<IDetailCustomization> FCGLightRenameCustomization::MakeInstance()
{
	return MakeShared<FCGLightRenameCustomization>();
}

void FCGLightRenameCustomization::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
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

	// 一行排开：☑ 大文件夹  ☑ 小文件夹  ☐ 自定义 [输入框]
	Naming.AddCustomRow(LOCTEXT("CombinationFilter", "命名组合"))
		.WholeRowContent()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(0.0f, 2.0f)
			[ MakeInlineCheck(WeakObject, LOCTEXT("BigFolder", "大文件夹"), TEXT("BigFolder"), &UCGLightRenameObject::bUseBigFolder) ]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(20.0f, 2.0f)
			[ MakeInlineCheck(WeakObject, LOCTEXT("SmallFolder", "小文件夹"), TEXT("SmallFolder"), &UCGLightRenameObject::bUseSmallFolder) ]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(20.0f, 2.0f)
			[ MakeInlineCheck(WeakObject, LOCTEXT("Custom", "自定义"), TEXT("Custom"), &UCGLightRenameObject::bUseCustom) ]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(6.0f, 0.0f)
			.VAlign(VAlign_Center)
			[ MakeCustomTextField(WeakObject) ]
		];

	Naming.AddCustomRow(LOCTEXT("ExampleFilter", "示例"))
		.WholeRowContent()
		[ MakeExampleRow(WeakObject) ];
}

#undef LOCTEXT_NAMESPACE
