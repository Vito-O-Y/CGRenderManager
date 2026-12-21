#include "SCGMainWindow.h"

#include "SCGUIIncludes.h"

#include "Framework/Application/SlateApplication.h"

#define LOCTEXT_NAMESPACE "SCGMainWindow"

TSharedRef<SWidget> SCGMainWindow::MakeRenderSettingsPage()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			MakePageHeader(
				LOCTEXT("SettingsTitle", "渲染参数"),
				LOCTEXT("SettingsDesc", "从项目的 MoviePipelinePrimaryConfig 资产采集参数"))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0, 12, 0, 8)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton)
				.ButtonStyle(&CGRenderManagerStyle::SecondaryButtonStyle())
				.OnClicked_Lambda([this]()
				{
					LoadSettings();
					SyncOutputObjectFromSettings();
					RebuildRenderSettings();
					if (OutputDetailsView.IsValid())
					{
						OutputDetailsView->ForceRefresh();
					}
					return FReply::Handled();
				})
				[
					SNew(STextBlock).Text(LOCTEXT("ReloadSettingsButton", "重新加载"))
				]
			]
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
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
	return CGRenderManagerStyle::MakeCard(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0, 0, 0, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("ConfigTemplatesTitle", "配置模板"))
				.Font(MakeCJKFont(12, FName(TEXT("Bold"))))
				.ColorAndOpacity(CGRenderManagerStyle::CardTitle)
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(8.0f, 0.0f, 0.0f, 0.0f).VAlign(VAlign_Center)
			[
				CGRenderManagerStyle::MakeTagPill(LOCTEXT("ConfigTemplatesTag", "4 个资产"))
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(10.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("ConfigTemplatesSummary", "Lumen / 路径追踪 / AOV / ID 各选一个 MoviePipelinePrimaryConfig"))
				.Font(MakeCJKFont(8))
				.ColorAndOpacity(CGRenderManagerStyle::CardSummary)
				.AutoWrapText(true)
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0, 6.0f, 0, 0)
		[
			TemplatesDetailsView.ToSharedRef()
		]);
}

TSharedRef<SWidget> SCGMainWindow::MakeOutputSection()
{
	return CGRenderManagerStyle::MakeCard(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0, 0, 0, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("OutputSettingsTitle", "输出设置"))
				.Font(MakeCJKFont(12, FName(TEXT("Bold"))))
				.ColorAndOpacity(CGRenderManagerStyle::CardTitle)
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(8.0f, 0.0f, 0.0f, 0.0f).VAlign(VAlign_Center)
			[
				CGRenderManagerStyle::MakeTagPill(LOCTEXT("OutputSettingsTag", "全局"))
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(10.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("OutputSettingsSummary", "输出路径 · EXR / PNG · 输出尺寸 · 文件名组合 · 文件夹层级组合"))
				.Font(MakeCJKFont(8))
				.ColorAndOpacity(CGRenderManagerStyle::CardSummary)
				.AutoWrapText(true)
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0, 6.0f, 0, 0)
		[
			OutputDetailsView.ToSharedRef()
		]);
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
