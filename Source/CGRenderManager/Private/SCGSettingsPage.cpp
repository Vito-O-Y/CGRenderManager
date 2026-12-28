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
		FTemplateAssetMember Member)
	{
		const TWeakObjectPtr<UCGConfigTemplatesObject> WeakTemplates(TemplatesObject);
		return SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.SubCard"))
			.Padding(FMargin(14.0f, 12.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 5.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(Title)
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
						.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						// 模板状态语义胶囊：已指定 = 绿底绿字实心点，未指定 = 中性底灰字空心点。
						// 三个属性都用 Lambda 现场读取模板对象，指派的资产变化后无需重建页面即可刷新。
						SNew(SBorder)
						.BorderImage_Lambda([WeakTemplates, Member]()
						{
							const UCGConfigTemplatesObject* Obj = WeakTemplates.Get();
							return Obj && !(Obj->*Member).IsNull()
								? FCGUIStyle::Get().GetBrush("CG.Pill.Success")
								: FCGUIStyle::Get().GetBrush("CG.Pill.Neutral");
						})
						.Padding(FMargin(8.0f, 2.0f))
						[
							SNew(STextBlock)
							.Text_Lambda([WeakTemplates, Member]()
							{
								const UCGConfigTemplatesObject* Obj = WeakTemplates.Get();
								return Obj && !(Obj->*Member).IsNull()
									? LOCTEXT("TemplateAssigned", "● 已指定")
									: LOCTEXT("TemplateUnassigned", "○ 未指定");
							})
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
							.ColorAndOpacity_Lambda([WeakTemplates, Member]()
							{
								const UCGConfigTemplatesObject* Obj = WeakTemplates.Get();
								return Obj && !(Obj->*Member).IsNull() ? FCGUIStyle::ColorSuccessText() : FCGUIStyle::ColorTextSecondary();
							})
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 5.0f)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("TemplateAssetLabel", "MRQ 主配置资产"))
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
				LOCTEXT("SettingsSubtitle", "从项目的 MoviePipelinePrimaryConfig 资产采集参数"))
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(0.0f, 14.0f, 0.0f, 0.0f)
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
		.BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
		.Padding(FMargin(16.0f, 14.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("TemplateSectionTitle", "渲染配置模板"))
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
				.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SGridPanel)
				.FillColumn(0, 1.0f)
				.FillColumn(1, 1.0f)
				+ SGridPanel::Slot(0, 0).Padding(0.0f, 0.0f, 6.0f, 6.0f)
				[
					MakeDarkStudioTemplateCard(TemplatesObject, LOCTEXT("LumenTemplate", "Lumen"), &UCGConfigTemplatesObject::LumenConfig)
				]
				+ SGridPanel::Slot(1, 0).Padding(6.0f, 0.0f, 0.0f, 6.0f)
				[
					MakeDarkStudioTemplateCard(TemplatesObject, LOCTEXT("PathTracingTemplate", "路径追踪"), &UCGConfigTemplatesObject::PathTracingConfig)
				]
				+ SGridPanel::Slot(0, 1).Padding(0.0f, 6.0f, 6.0f, 0.0f)
				[
					MakeDarkStudioTemplateCard(TemplatesObject, LOCTEXT("AOVTemplate", "AOV"), &UCGConfigTemplatesObject::AOVConfig)
				]
				+ SGridPanel::Slot(1, 1).Padding(6.0f, 6.0f, 0.0f, 0.0f)
				[
					MakeDarkStudioTemplateCard(TemplatesObject, LOCTEXT("IDTemplate", "ID"), &UCGConfigTemplatesObject::IDConfig)
				]
			]
		];
}

TSharedRef<SWidget> SCGMainWindow::MakeOutputSection()
{
	// MakeWidget 自身提供「全局输出设置」外层卡片，避免重复嵌套容器与标题。
	return FCGOutputSettingsCustomization::MakeWidget(OutputSettingsObject);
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
