#include "SCGMainWindow.h"

#include "SCGUIIncludes.h"

#include "Framework/Application/SlateApplication.h"
#include "PropertyCustomizationHelpers.h"
#include "OutputSettings/CGOutputSettingsCustomization.h"

#define LOCTEXT_NAMESPACE "SCGMainWindow"

namespace
{
	using FTemplateAssetMember = TSoftObjectPtr<UMoviePipelinePrimaryConfig> UCGConfigTemplatesObject::*;

	TSharedRef<SWidget> MakeDarkStudioTemplateCard(
		UCGConfigTemplatesObject* TemplatesObject,
		const FText& Title,
		const FText& Description,
		FTemplateAssetMember Member)
	{
		const TWeakObjectPtr<UCGConfigTemplatesObject> WeakTemplates(TemplatesObject);
		return SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
			.Padding(FMargin(12.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text(Title)
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
					.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f, 0.0f, 9.0f)
				[
					SNew(STextBlock)
					.Text(Description)
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
					.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SObjectPropertyEntryBox)
					.AllowedClass(UMoviePipelinePrimaryConfig::StaticClass())
					.DisplayBrowse(true)
					.DisplayUseSelected(true)
					.AllowClear(true)
					.ObjectPath_Lambda([WeakTemplates, Member]()
					{
						const UCGConfigTemplatesObject* Obj = WeakTemplates.Get();
						return Obj ? (Obj->*Member).ToString() : FString();
					})
					.OnObjectChanged_Lambda([WeakTemplates, Member](const FAssetData& AssetData)
					{
						if (UCGConfigTemplatesObject* Obj = WeakTemplates.Get())
						{
						Obj->*Member = AssetData.IsValid()
							? TSoftObjectPtr<UMoviePipelinePrimaryConfig>(AssetData.GetSoftObjectPath())
							: TSoftObjectPtr<UMoviePipelinePrimaryConfig>();
						Obj->NotifyChanged();
					}
					})
				]
			];
	}
}

TSharedRef<SWidget> SCGMainWindow::MakeRenderSettingsPage()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			MakePageHeader(
				LOCTEXT("SettingsTitle", "渲染参数"),
				LOCTEXT("SettingsDesc", "管理渲染配置模板与全局输出规则；每个 MRQ Job 可独立选择配置。"))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 14.0f, 0.0f, 12.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0.0f, 0.0f, 8.0f, 0.0f)
			[
				SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
				.Padding(FMargin(14.0f, 10.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(LOCTEXT("TemplateSummaryTitle", "配置模板"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
						.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("TemplateSummaryDesc", "Lumen  /  Path Tracing  /  AOV  /  ID"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
						.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
					]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(8.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
				.Padding(FMargin(14.0f, 10.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(LOCTEXT("OutputSummaryTitle", "输出规则"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
						.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("OutputSummaryDesc", "输出格式  /  文件命名  /  文件夹层级"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
						.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
					]
				]
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 0.0f, 0.0f, 10.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("SettingsWorkspaceHint", "WORKSPACE  /  配置模板与输出设置"))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
				.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SButton)
				.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Secondary"))))
				.OnClicked_Lambda([this]()
				{
					LoadSettings();
					SyncOutputObjectFromSettings();
					SyncTemplatesObjectFromSettings();
					RebuildRenderSettings();
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(LOCTEXT("ReloadSettingsButton", "重新加载设置"))
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
					.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
				]
			]
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SAssignNew(RenderSettingsRoot, SVerticalBox)
			]
		];
}

void SCGMainWindow::RebuildRenderSettings()
{
	if (!RenderSettingsRoot.IsValid())
	{
		return;
	}

	RenderSettingsRoot->ClearChildren();

	RenderSettingsRoot->AddSlot()
	.AutoHeight()
	.Padding(0, 0, 0, 12)
	[
		MakeConfigTemplatesSection()
	];

	RenderSettingsRoot->AddSlot()
	.AutoHeight()
	[
		MakeOutputSection()
	];
}

TSharedRef<SWidget> SCGMainWindow::MakeConfigTemplatesSection()
{
	return SNew(SBorder)
		.BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel"))
		.Padding(FMargin(16.0f, 14.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 5.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("TemplateSectionTitle", "渲染配置模板"))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
				.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("TemplateSectionDesc", "指定项目中已有的 MoviePipelinePrimaryConfig 资产。插件读取并应用模板，不直接修改源资产。"))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
				.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
				.AutoWrapText(true)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SGridPanel)
				.FillColumn(0, 1.0f)
				.FillColumn(1, 1.0f)
				+ SGridPanel::Slot(0, 0).Padding(0.0f, 0.0f, 6.0f, 6.0f)
				[
					MakeDarkStudioTemplateCard(TemplatesObject, LOCTEXT("LumenTemplate", "LUMEN"), LOCTEXT("LumenTemplateDesc", "实时全局光照配置"), &UCGConfigTemplatesObject::LumenConfig)
				]
				+ SGridPanel::Slot(1, 0).Padding(6.0f, 0.0f, 0.0f, 6.0f)
				[
					MakeDarkStudioTemplateCard(TemplatesObject, LOCTEXT("PathTracingTemplate", "PATH TRACING"), LOCTEXT("PathTracingTemplateDesc", "路径追踪渲染配置"), &UCGConfigTemplatesObject::PathTracingConfig)
				]
				+ SGridPanel::Slot(0, 1).Padding(0.0f, 6.0f, 6.0f, 0.0f)
				[
					MakeDarkStudioTemplateCard(TemplatesObject, LOCTEXT("AOVTemplate", "AOV"), LOCTEXT("AOVTemplateDesc", "多通道渲染配置"), &UCGConfigTemplatesObject::AOVConfig)
				]
				+ SGridPanel::Slot(1, 1).Padding(6.0f, 6.0f, 0.0f, 0.0f)
				[
					MakeDarkStudioTemplateCard(TemplatesObject, LOCTEXT("IDTemplate", "ID"), LOCTEXT("IDTemplateDesc", "对象标识通道配置"), &UCGConfigTemplatesObject::IDConfig)
				]
			]
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeOutputSection()
{
	return SNew(SBorder)
		.BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel"))
		.Padding(FMargin(16.0f, 14.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 5.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("OutputSectionTitle", "全局输出设置"))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
				.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("OutputSectionDesc", "统一控制渲染文件的保存位置、格式、命名规则与目录结构。"))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
				.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
				.AutoWrapText(true)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				FCGOutputSettingsCustomization::MakeWidget(OutputSettingsObject)
			]
		];
}

void SCGMainWindow::OnOutputSettingsChanged(const FPropertyChangedEvent&)
{
	SyncSettingsFromOutputObject();
	SaveSettings();
}

void SCGMainWindow::OnTemplateSettingsChanged(const FPropertyChangedEvent&)
{
	SyncSettingsFromTemplatesObject();
	SaveSettings();
}

void SCGMainWindow::SyncTemplatesObjectFromSettings()
{
	if (!TemplatesObject)
	{
		return;
	}

	auto MakeSoft = [](const FString& Path) -> TSoftObjectPtr<UMoviePipelinePrimaryConfig>
	{
		return Path.IsEmpty()
			? TSoftObjectPtr<UMoviePipelinePrimaryConfig>()
			: TSoftObjectPtr<UMoviePipelinePrimaryConfig>(FSoftObjectPath(Path));
	};

	for (const FCGRenderTemplate& Template : RenderSettings.Templates)
	{
		switch (Template.Type)
		{
		case ECGRenderTemplateType::Lumen:
			TemplatesObject->LumenConfig = MakeSoft(Template.SourceConfigPath);
			break;
		case ECGRenderTemplateType::PathTracing:
			TemplatesObject->PathTracingConfig = MakeSoft(Template.SourceConfigPath);
			break;
		case ECGRenderTemplateType::AOV:
			TemplatesObject->AOVConfig = MakeSoft(Template.SourceConfigPath);
			break;
		case ECGRenderTemplateType::ID:
			TemplatesObject->IDConfig = MakeSoft(Template.SourceConfigPath);
			break;
		default:
			break;
		}
	}
}

void SCGMainWindow::SyncSettingsFromTemplatesObject()
{
	if (!TemplatesObject)
	{
		return;
	}

	auto GetSoft = [](const TSoftObjectPtr<UMoviePipelinePrimaryConfig>& Ptr) -> FString
	{
		return Ptr.IsNull() ? FString() : Ptr.ToString();
	};

	for (FCGRenderTemplate& Template : RenderSettings.Templates)
	{
		switch (Template.Type)
		{
		case ECGRenderTemplateType::Lumen:
			Template.SourceConfigPath = GetSoft(TemplatesObject->LumenConfig);
			break;
		case ECGRenderTemplateType::PathTracing:
			Template.SourceConfigPath = GetSoft(TemplatesObject->PathTracingConfig);
			break;
		case ECGRenderTemplateType::AOV:
			Template.SourceConfigPath = GetSoft(TemplatesObject->AOVConfig);
			break;
		case ECGRenderTemplateType::ID:
			Template.SourceConfigPath = GetSoft(TemplatesObject->IDConfig);
			break;
		default:
			break;
		}
	}
}

void SCGMainWindow::SyncOutputObjectFromSettings()
{
	if (!OutputSettingsObject)
	{
		return;
	}

	const FCGGlobalOutputSettings& Source = RenderSettings.Output;
	OutputSettingsObject->OutputRoot = Source.OutputRoot;
	OutputSettingsObject->bFormatEXR = Source.bFormatEXR;
	OutputSettingsObject->bFormatPNG = Source.bFormatPNG;
	OutputSettingsObject->bHalfResolution = Source.bHalfResolution;
	OutputSettingsObject->Separator = Source.Naming.Separator;
	OutputSettingsObject->bNameShotNumber = Source.Naming.bNameShotNumber;
	OutputSettingsObject->bNameQueueName = Source.Naming.bNameQueueName;
	OutputSettingsObject->bNameBigFolder = Source.Naming.bNameBigFolder;
	OutputSettingsObject->bNameSmallFolder = Source.Naming.bNameSmallFolder;
	OutputSettingsObject->bCustomName1 = Source.Naming.bCustomName1;
	OutputSettingsObject->CustomName1 = Source.Naming.CustomName1;
	OutputSettingsObject->bCustomName2 = Source.Naming.bCustomName2;
	OutputSettingsObject->CustomName2 = Source.Naming.CustomName2;
	OutputSettingsObject->NameOrder = Source.Naming.NameOrder;
	OutputSettingsObject->bFolderShotNumber = Source.Naming.bFolderShotNumber;
	OutputSettingsObject->bFolderQueueName = Source.Naming.bFolderQueueName;
	OutputSettingsObject->bFolderBigFolder = Source.Naming.bFolderBigFolder;
	OutputSettingsObject->bFolderSmallFolder = Source.Naming.bFolderSmallFolder;
}

void SCGMainWindow::SyncSettingsFromOutputObject()
{
	if (!OutputSettingsObject)
	{
		return;
	}

	FCGGlobalOutputSettings& Target = RenderSettings.Output;
	Target.OutputRoot = OutputSettingsObject->OutputRoot;
	Target.bFormatEXR = OutputSettingsObject->bFormatEXR;
	Target.bFormatPNG = OutputSettingsObject->bFormatPNG;
	Target.bHalfResolution = OutputSettingsObject->bHalfResolution;
	Target.Naming.Separator = OutputSettingsObject->Separator;
	Target.Naming.bNameShotNumber = OutputSettingsObject->bNameShotNumber;
	Target.Naming.bNameQueueName = OutputSettingsObject->bNameQueueName;
	Target.Naming.bNameBigFolder = OutputSettingsObject->bNameBigFolder;
	Target.Naming.bNameSmallFolder = OutputSettingsObject->bNameSmallFolder;
	Target.Naming.bCustomName1 = OutputSettingsObject->bCustomName1;
	Target.Naming.CustomName1 = OutputSettingsObject->CustomName1;
	Target.Naming.bCustomName2 = OutputSettingsObject->bCustomName2;
	Target.Naming.CustomName2 = OutputSettingsObject->CustomName2;
	Target.Naming.NameOrder = OutputSettingsObject->NameOrder;
	Target.Naming.bFolderShotNumber = OutputSettingsObject->bFolderShotNumber;
	Target.Naming.bFolderQueueName = OutputSettingsObject->bFolderQueueName;
	Target.Naming.bFolderBigFolder = OutputSettingsObject->bFolderBigFolder;
	Target.Naming.bFolderSmallFolder = OutputSettingsObject->bFolderSmallFolder;
}

void SCGMainWindow::LoadSettings()
{
	FCGRenderSettingsStore::Load(RenderSettings);
}

bool SCGMainWindow::SaveSettings()
{
	return FCGRenderSettingsStore::Save(RenderSettings);
}


#undef LOCTEXT_NAMESPACE
