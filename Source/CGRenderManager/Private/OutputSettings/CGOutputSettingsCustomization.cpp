#include "OutputSettings/CGOutputSettingsCustomization.h"

#include "CGOutputSettingsObject.h"
#include "CGUIStyle.h"

#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"

#include "Misc/Paths.h"
#include "Templates/Function.h"

#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	using FOutputObjPtr = TWeakObjectPtr<UCGOutputSettingsObject>;

	FString ResolveOutputRoot(const UCGOutputSettingsObject* Obj)
	{
		if (!Obj)
		{
			return FString();
		}
		if (Obj->OutputRoot.IsEmpty())
		{
			return FPaths::Combine(FPaths::ProjectDir(), TEXT("Render"));
		}
		if (FPaths::IsRelative(Obj->OutputRoot))
		{
			return FPaths::Combine(FPaths::ProjectDir(), Obj->OutputRoot);
		}
		return Obj->OutputRoot;
	}

	FString BuildFolderPreview(const UCGOutputSettingsObject* Obj)
	{
		if (!Obj)
		{
			return FString();
		}

		TArray<FString> Parts;
		if (Obj->bFolderShotNumber) { Parts.Add(TEXT("镜头号")); }
		if (Obj->bFolderQueueName) { Parts.Add(TEXT("小队列名称")); }
		if (Obj->bFolderBigFolder) { Parts.Add(TEXT("大文件夹")); }
		if (Obj->bFolderSmallFolder) { Parts.Add(TEXT("小文件夹")); }

		FString Result = ResolveOutputRoot(Obj);
		for (const FString& Part : Parts)
		{
			Result = FPaths::Combine(Result, Part);
		}
		return Result + TEXT("/");
	}

	FString BuildFilePreview(const UCGOutputSettingsObject* Obj)
	{
		if (!Obj)
		{
			return FString();
		}

		TArray<FString> Parts;
		for (const FString& Key : Obj->NameOrder)
		{
			if (Key == TEXT("ShotNumber") && Obj->bNameShotNumber) { Parts.Add(TEXT("镜头号")); }
			else if (Key == TEXT("QueueName") && Obj->bNameQueueName) { Parts.Add(TEXT("小队列名称")); }
			else if (Key == TEXT("BigFolder") && Obj->bNameBigFolder) { Parts.Add(TEXT("大文件夹")); }
			else if (Key == TEXT("SmallFolder") && Obj->bNameSmallFolder) { Parts.Add(TEXT("小文件夹")); }
			else if (Key == TEXT("Custom1") && Obj->bCustomName1 && !Obj->CustomName1.IsEmpty()) { Parts.Add(Obj->CustomName1); }
			else if (Key == TEXT("Custom2") && Obj->bCustomName2 && !Obj->CustomName2.IsEmpty()) { Parts.Add(Obj->CustomName2); }
		}

		const FString Separator = Obj->Separator.IsEmpty() ? FString(TEXT("_")) : Obj->Separator;
		const FString Base = Parts.Num() > 0 ? FString::Join(Parts, *Separator) : FString(TEXT("镜头号"));
		const FString Format = Obj->bFormatEXR ? TEXT("EXR") : TEXT("PNG");
		return Base + TEXT(".####.") + Format;
	}

	TSharedRef<SWidget> MakeGroupBorder(TSharedRef<SWidget> Content)
	{
		return SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
			.Padding(FMargin(10.0f))
			[
				Content
			];
	}

	// ---- 控件工厂 ----

	TSharedRef<SWidget> MakeCheck(FOutputObjPtr WeakObj, const FText& Label, bool UCGOutputSettingsObject::* Member)
	{
		return SNew(SCheckBox)
			.IsChecked_Lambda([WeakObj, Member]()
			{
				const UCGOutputSettingsObject* Obj = WeakObj.Get();
				return (Obj && (Obj->*Member)) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
			})
			.OnCheckStateChanged_Lambda([WeakObj, Member](ECheckBoxState State)
			{
				if (UCGOutputSettingsObject* Obj = WeakObj.Get())
				{
					Obj->*Member = (State == ECheckBoxState::Checked);
					Obj->NotifyChanged();
				}
			})
			[
				SNew(STextBlock).Text(Label).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body")).ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
			];
	}

	TSharedRef<SWidget> MakeNameCheck(FOutputObjPtr WeakObj, const FText& Label, bool UCGOutputSettingsObject::* Member, const FString& Key)
	{
		return SNew(SCheckBox)
			.IsChecked_Lambda([WeakObj, Member]()
			{
				const UCGOutputSettingsObject* Obj = WeakObj.Get();
				return (Obj && (Obj->*Member)) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
			})
			.OnCheckStateChanged_Lambda([WeakObj, Member, Key](ECheckBoxState State)
			{
				if (UCGOutputSettingsObject* Obj = WeakObj.Get())
				{
					Obj->SetNameToggle(Obj->*Member, Key, State == ECheckBoxState::Checked);
				}
			})
			[
				SNew(STextBlock).Text(Label).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body")).ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
			];
	}

	TSharedRef<SWidget> MakeFormatCheck(FOutputObjPtr WeakObj, const FText& Label, bool bEXR)
	{
		return SNew(SCheckBox)
			.IsChecked_Lambda([WeakObj, bEXR]()
			{
				const UCGOutputSettingsObject* Obj = WeakObj.Get();
				const bool bOn = Obj && (bEXR ? Obj->bFormatEXR : Obj->bFormatPNG);
				return bOn ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
			})
			.OnCheckStateChanged_Lambda([WeakObj, bEXR](ECheckBoxState)
			{
				if (UCGOutputSettingsObject* Obj = WeakObj.Get())
				{
					Obj->bFormatEXR = bEXR;
					Obj->bFormatPNG = !bEXR;
					Obj->NotifyChanged();
				}
			})
			[
				SNew(STextBlock).Text(Label).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body")).ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
			];
	}

	TSharedRef<SWidget> MakeSeparatorField(FOutputObjPtr WeakObj)
	{
		return SNew(SBox)
			.WidthOverride(64.0f)
			[
				SNew(SEditableTextBox)
				.Style(&FCGUIStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(FName(TEXT("CG.Input.Text"))))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
				.Text(FText::FromString(WeakObj.Get() ? WeakObj.Get()->Separator : FString()))
				.OnTextCommitted_Lambda([WeakObj](const FText& Text, ETextCommit::Type)
				{
					if (UCGOutputSettingsObject* Obj = WeakObj.Get())
					{
						const FString NewSeparator = Text.ToString();
						Obj->Separator = NewSeparator.IsEmpty() ? FString(TEXT("_")) : NewSeparator;
						Obj->NotifyChanged();
					}
				})
			];
	}

	TSharedRef<SWidget> MakeCustomTextField(FOutputObjPtr WeakObj, FString UCGOutputSettingsObject::* TextMember, bool UCGOutputSettingsObject::* EnabledMember)
	{
		return SNew(SBox)
			.WidthOverride(140.0f)
			[
				SNew(SEditableTextBox)
				.Style(&FCGUIStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(FName(TEXT("CG.Input.Text"))))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
				.Text(FText::FromString(WeakObj.Get() ? (WeakObj.Get()->*TextMember) : FString()))
				.IsEnabled_Lambda([WeakObj, EnabledMember]()
				{
					const UCGOutputSettingsObject* Obj = WeakObj.Get();
					return Obj && (Obj->*EnabledMember);
				})
				.OnTextCommitted_Lambda([WeakObj, TextMember](const FText& Text, ETextCommit::Type)
				{
					if (UCGOutputSettingsObject* Obj = WeakObj.Get())
					{
						Obj->*TextMember = Text.ToString().TrimStartAndEnd();
						Obj->NotifyChanged();
					}
				})
			];
	}

	TSharedRef<SWidget> MakePreviewText(TFunction<FString()> Builder)
	{
		return SNew(STextBlock)
			.Text_Lambda([Builder]() { return FText::FromString(FString::Printf(TEXT("示例：%s"), *Builder())); })
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
			.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
			.AutoWrapText(true);
	}

	// ---- 行构建 ----

	void HideDefaultProperties(IDetailLayoutBuilder& DetailBuilder)
	{
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, OutputRoot)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, bFormatEXR)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, bFormatPNG)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, bHalfResolution)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, Separator)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, bNameShotNumber)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, bNameQueueName)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, bNameBigFolder)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, bNameSmallFolder)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, bCustomName1)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, CustomName1)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, bCustomName2)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, CustomName2)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, bFolderShotNumber)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, bFolderQueueName)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, bFolderBigFolder)));
		DetailBuilder.HideProperty(DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(UCGOutputSettingsObject, bFolderSmallFolder)));
	}

	void AddOutputPathRow(IDetailCategoryBuilder& Output, FOutputObjPtr WeakObj)
	{
		Output.AddCustomRow(NSLOCTEXT("CGOutputSettings", "OutputPathFilter", "输出路径"))
		.NameContent()
		[
			SNew(STextBlock)
			.Text(NSLOCTEXT("CGOutputSettings", "OutputPathLabel", "输出路径"))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
		]
		.ValueContent()
		[
			SNew(SEditableTextBox)
			.Style(&FCGUIStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(FName(TEXT("CG.Input.Text"))))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.Text(FText::FromString(WeakObj.Get() ? WeakObj.Get()->OutputRoot : FString()))
			.HintText(NSLOCTEXT("CGOutputSettings", "OutputPathHint", "默认：项目目录/Render"))
			.OnTextCommitted_Lambda([WeakObj](const FText& Text, ETextCommit::Type)
			{
				if (UCGOutputSettingsObject* Obj = WeakObj.Get())
				{
					Obj->OutputRoot = Text.ToString().TrimStartAndEnd();
					Obj->NotifyChanged();
				}
			})
		];
	}

	void AddFormatRow(IDetailCategoryBuilder& Output, FOutputObjPtr WeakObj)
	{
		Output.AddCustomRow(NSLOCTEXT("CGOutputSettings", "FormatFilter", "输出格式"))
		.NameContent()
		[
			SNew(STextBlock)
			.Text(NSLOCTEXT("CGOutputSettings", "FormatLabel", "输出格式（AOV默认是EXR格式）"))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
		]
		.ValueContent()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 24, 0)
			[ MakeFormatCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "FormatEXR", "EXR"), true) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[ MakeFormatCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "FormatPNG", "PNG"), false) ]
		];
	}

	void AddSizeRow(IDetailCategoryBuilder& Output, FOutputObjPtr WeakObj)
	{
		Output.AddCustomRow(NSLOCTEXT("CGOutputSettings", "SizeFilter", "输出尺寸"))
		.NameContent()
		[
			SNew(STextBlock)
			.Text(NSLOCTEXT("CGOutputSettings", "SizeLabel", "输出尺寸"))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
		]
		.ValueContent()
		[
			MakeCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "SizeHalf", "半尺寸"), &UCGOutputSettingsObject::bHalfResolution)
		];
	}

	void AddNamingRow(IDetailCategoryBuilder& Output, FOutputObjPtr WeakObj)
	{
		Output.AddCustomRow(NSLOCTEXT("CGOutputSettings", "NameFilter", "文件名组合"))
		.NameContent()
		[
			SNew(STextBlock)
			.Text(NSLOCTEXT("CGOutputSettings", "NameLabel", "文件名组合"))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
		]
		.ValueContent()
		[
			MakeGroupBorder(
				SNew(SVerticalBox)

				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)
					[ SNew(STextBlock).Text(NSLOCTEXT("CGOutputSettings", "SeparatorLabel", "分隔符")).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body")).ColorAndOpacity(FCGUIStyle::ColorTextPrimary()) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[ MakeSeparatorField(WeakObj) ]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 18, 0)
					[ MakeNameCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "NameShot", "镜头号"), &UCGOutputSettingsObject::bNameShotNumber, TEXT("ShotNumber")) ]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 18, 0)
					[ MakeNameCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "NameQueue", "小队列名称"), &UCGOutputSettingsObject::bNameQueueName, TEXT("QueueName")) ]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 18, 0)
					[ MakeNameCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "NameBig", "大文件夹"), &UCGOutputSettingsObject::bNameBigFolder, TEXT("BigFolder")) ]
					+ SHorizontalBox::Slot().AutoWidth()
					[ MakeNameCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "NameSmall", "小文件夹"), &UCGOutputSettingsObject::bNameSmallFolder, TEXT("SmallFolder")) ]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 0)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
					[ MakeNameCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "NameCustom1", "自定义1"), &UCGOutputSettingsObject::bCustomName1, TEXT("Custom1")) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 28, 0)
					[ MakeCustomTextField(WeakObj, &UCGOutputSettingsObject::CustomName1, &UCGOutputSettingsObject::bCustomName1) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
					[ MakeNameCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "NameCustom2", "自定义2"), &UCGOutputSettingsObject::bCustomName2, TEXT("Custom2")) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[ MakeCustomTextField(WeakObj, &UCGOutputSettingsObject::CustomName2, &UCGOutputSettingsObject::bCustomName2) ]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 0)
				[
					MakePreviewText([WeakObj]() { return BuildFilePreview(WeakObj.Get()); })
				]
			)
		];
	}

	void AddFolderRow(IDetailCategoryBuilder& Output, FOutputObjPtr WeakObj)
	{
		Output.AddCustomRow(NSLOCTEXT("CGOutputSettings", "FolderFilter", "文件夹层级组合"))
		.NameContent()
		[
			SNew(STextBlock)
			.Text(NSLOCTEXT("CGOutputSettings", "FolderLabel", "文件夹层级组合"))
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
		]
		.ValueContent()
		[
			MakeGroupBorder(
				SNew(SVerticalBox)

				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 18, 0)
					[ MakeCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "FolderShot", "镜头号"), &UCGOutputSettingsObject::bFolderShotNumber) ]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 18, 0)
					[ MakeCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "FolderQueue", "小队列名称"), &UCGOutputSettingsObject::bFolderQueueName) ]
					+ SHorizontalBox::Slot().AutoWidth()
					[ MakeCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "FolderSmall", "小文件夹"), &UCGOutputSettingsObject::bFolderSmallFolder) ]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)
				[
					MakePreviewText([WeakObj]() { return BuildFolderPreview(WeakObj.Get()); })
				]
			)
		];
	}
}

TSharedRef<SWidget> FCGOutputSettingsCustomization::MakeWidget(UCGOutputSettingsObject* SettingsObject)
{
	const FOutputObjPtr WeakObj(SettingsObject);
	auto MakeLabel = [](const FText& Text)
	{
		return SNew(STextBlock)
			.Text(Text)
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
			.ColorAndOpacity(FCGUIStyle::ColorTextSecondary());
	};
	auto MakeSubTitle = [](const FText& Text)
	{
		return SNew(STextBlock)
			.Text(Text)
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
			.ColorAndOpacity(FCGUIStyle::ColorTextPrimary());
	};
	auto MakeDivider = []() -> TSharedRef<SWidget>
	{
		return SNew(SBox)
			.HeightOverride(1.0f)
			[
				SNew(SBorder).BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
			];
	};

	return SNew(SVerticalBox)
		// 01 / 输出目录
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 7.0f)
		[
			MakeSubTitle(NSLOCTEXT("CGOutputSettings", "DSOutputPathTitle", "01  /  输出目录"))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f)
			[
				SNew(SEditableTextBox)
				.Style(&FCGUIStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(FName(TEXT("CG.Input.Text"))))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
				.Text_Lambda([WeakObj]() { return FText::FromString(WeakObj.IsValid() ? WeakObj->OutputRoot : FString()); })
				.HintText(NSLOCTEXT("CGOutputSettings", "OutputPathHint", "留空时默认使用项目目录 / Render"))
				.OnTextCommitted_Lambda([WeakObj](const FText& Text, ETextCommit::Type)
				{
					if (UCGOutputSettingsObject* Obj = WeakObj.Get())
					{
						Obj->OutputRoot = Text.ToString().TrimStartAndEnd();
						Obj->NotifyChanged();
					}
				})
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
		[
			MakeDivider()
		]
		// 02 / 输出格式与尺寸
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
		[
			MakeSubTitle(NSLOCTEXT("CGOutputSettings", "DSOutputFormatTitle", "02  /  输出格式与尺寸"))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 22.0f, 0.0f)
			[ MakeFormatCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "FormatEXR", "EXR"), true) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 28.0f, 0.0f)
			[ MakeFormatCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "FormatPNG", "PNG"), false) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 12.0f, 0.0f)
			[ MakeLabel(NSLOCTEXT("CGOutputSettings", "SizeInlineLabel", "输出尺寸")) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[ MakeCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "SizeHalf", "半尺寸"), &UCGOutputSettingsObject::bHalfResolution) ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
		[
			MakeDivider()
		]
		// 03 / 文件名组合
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
		[
			MakeSubTitle(NSLOCTEXT("CGOutputSettings", "DSNamingTitle", "03  /  文件名组合"))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f)
		[
			MakeGroupBorder(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 10.0f, 0.0f)
					[ MakeLabel(NSLOCTEXT("CGOutputSettings", "SeparatorLabel", "分隔符")) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[ MakeSeparatorField(WeakObj) ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 12.0f, 0.0f, 0.0f)
				[
					SNew(SWrapBox)
					+ SWrapBox::Slot().Padding(0.0f, 0.0f, 18.0f, 8.0f)[ MakeNameCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "NameShot", "镜头号"), &UCGOutputSettingsObject::bNameShotNumber, TEXT("ShotNumber")) ]
					+ SWrapBox::Slot().Padding(0.0f, 0.0f, 18.0f, 8.0f)[ MakeNameCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "NameQueue", "小队列名称"), &UCGOutputSettingsObject::bNameQueueName, TEXT("QueueName")) ]
					+ SWrapBox::Slot().Padding(0.0f, 0.0f, 18.0f, 8.0f)[ MakeNameCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "NameBig", "大文件夹"), &UCGOutputSettingsObject::bNameBigFolder, TEXT("BigFolder")) ]
					+ SWrapBox::Slot().Padding(0.0f, 0.0f, 0.0f, 8.0f)[ MakeNameCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "NameSmall", "小文件夹"), &UCGOutputSettingsObject::bNameSmallFolder, TEXT("SmallFolder")) ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 0.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 8.0f, 0.0f)[ MakeNameCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "NameCustom1", "自定义1"), &UCGOutputSettingsObject::bCustomName1, TEXT("Custom1")) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 24.0f, 0.0f)[ MakeCustomTextField(WeakObj, &UCGOutputSettingsObject::CustomName1, &UCGOutputSettingsObject::bCustomName1) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 8.0f, 0.0f)[ MakeNameCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "NameCustom2", "自定义2"), &UCGOutputSettingsObject::bCustomName2, TEXT("Custom2")) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ MakeCustomTextField(WeakObj, &UCGOutputSettingsObject::CustomName2, &UCGOutputSettingsObject::bCustomName2) ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 12.0f, 0.0f, 0.0f)
				[ MakePreviewText([WeakObj]() { return BuildFilePreview(WeakObj.Get()); }) ]
			)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
		[
			MakeDivider()
		]
		// 04 / 文件夹层级
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
		[
			MakeSubTitle(NSLOCTEXT("CGOutputSettings", "DSFolderTitle", "04  /  文件夹层级"))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeGroupBorder(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SWrapBox)
					+ SWrapBox::Slot().Padding(0.0f, 0.0f, 18.0f, 8.0f)[ MakeCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "FolderShot", "镜头号"), &UCGOutputSettingsObject::bFolderShotNumber) ]
					+ SWrapBox::Slot().Padding(0.0f, 0.0f, 18.0f, 8.0f)[ MakeCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "FolderQueue", "小队列名称"), &UCGOutputSettingsObject::bFolderQueueName) ]
					+ SWrapBox::Slot().Padding(0.0f, 0.0f, 18.0f, 8.0f)[ MakeCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "FolderBig", "大文件夹"), &UCGOutputSettingsObject::bFolderBigFolder) ]
					+ SWrapBox::Slot().Padding(0.0f, 0.0f, 0.0f, 8.0f)[ MakeCheck(WeakObj, NSLOCTEXT("CGOutputSettings", "FolderSmall", "小文件夹"), &UCGOutputSettingsObject::bFolderSmallFolder) ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 0.0f)
				[ MakePreviewText([WeakObj]() { return BuildFolderPreview(WeakObj.Get()); }) ]
			)
		];
}

TSharedRef<IDetailCustomization> FCGOutputSettingsCustomization::MakeInstance()
{
	return MakeShared<FCGOutputSettingsCustomization>();
}

void FCGOutputSettingsCustomization::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	// 兼容旧 DetailsView 调用路径；渲染参数页面已改为直接使用 MakeWidget。
	TArray<TWeakObjectPtr<UObject>> Objects;
	DetailBuilder.GetObjectsBeingCustomized(Objects);
	const FOutputObjPtr WeakObj = Objects.Num() > 0
		? FOutputObjPtr(Cast<UCGOutputSettingsObject>(Objects[0].Get()))
		: nullptr;
	HideDefaultProperties(DetailBuilder);
	IDetailCategoryBuilder& Output = DetailBuilder.EditCategory(
		"Output",
		NSLOCTEXT("CGOutputSettings", "OutputCategory", "输出"),
		ECategoryPriority::Important);
	AddOutputPathRow(Output, WeakObj);
	AddFormatRow(Output, WeakObj);
	AddSizeRow(Output, WeakObj);
	AddNamingRow(Output, WeakObj);
	AddFolderRow(Output, WeakObj);
}
