#include "SCGMainWindow.h"

#include "SCGUIIncludes.h"
#include "CGLightRenameObject.h"

#include "Framework/Application/SlateApplication.h"
#include "Interfaces/IPluginManager.h"

#define LOCTEXT_NAMESPACE "SCGMainWindow"

// CGRenderManagerStyle 已移至 CGRenderManagerStyle.h。

SCGMainWindow::SCGMainWindow()
{
}

SCGMainWindow::~SCGMainWindow()
{
	if (SubmitTickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(SubmitTickerHandle);
		SubmitTickerHandle.Reset();
	}

	if (SubmitKeyDownHandle.IsValid())
	{
		FSlateApplication::Get().OnApplicationPreInputKeyDownListener().Remove(SubmitKeyDownHandle);
		SubmitKeyDownHandle.Reset();
	}

	if (OutputSettingsObject)
	{
		OutputSettingsObject->OnChanged = nullptr;
		OutputSettingsObject->RemoveFromRoot();
		OutputSettingsObject = nullptr;
	}

	if (TemplatesObject)
	{
		TemplatesObject->OnChanged = nullptr;
		TemplatesObject->RemoveFromRoot();
		TemplatesObject = nullptr;
	}

	if (SceneEmissiveObject)
	{
		SceneEmissiveObject->OnChanged = nullptr;
		SceneEmissiveObject->RemoveFromRoot();
		SceneEmissiveObject = nullptr;
	}

	if (LightRenameObject)
	{
		LightRenameObject->RemoveFromRoot();
		LightRenameObject = nullptr;
	}
}


void SCGMainWindow::CreateDetailViews()
{
	// 创建「输出」细节面板的数据对象，并用 IDetailsView 呈现。
	OutputSettingsObject = NewObject<UCGOutputSettingsObject>(GetTransientPackage());
	OutputSettingsObject->AddToRoot();
	SyncOutputObjectFromSettings();
	OutputSettingsObject->OnChanged = [this]()
	{
		SyncSettingsFromOutputObject();
		SaveSettings();
	};

	FPropertyEditorModule& PropertyEditorModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	FDetailsViewArgs DetailsViewArgs;
	DetailsViewArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	DetailsViewArgs.bAllowSearch = false;
	DetailsViewArgs.bHideSelectionTip = true;
	DetailsViewArgs.bShowOptions = false;
	DetailsViewArgs.bShowModifiedPropertiesOption = false;
	DetailsViewArgs.bShowKeyablePropertiesOption = false;
	DetailsViewArgs.bShowAnimatedPropertiesOption = false;
	OutputDetailsView = PropertyEditorModule.CreateDetailView(DetailsViewArgs);
	OutputDetailsView->SetObject(OutputSettingsObject);
	OutputDetailsView->OnFinishedChangingProperties().AddRaw(this, &SCGMainWindow::OnOutputSettingsChanged);

	// 创建「配置模板」细节面板的数据对象，并用 IDetailsView 呈现。
	TemplatesObject = NewObject<UCGConfigTemplatesObject>(GetTransientPackage());
	TemplatesObject->AddToRoot();
	SyncTemplatesObjectFromSettings();

	FDetailsViewArgs TemplatesViewArgs;
	TemplatesViewArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	TemplatesViewArgs.bAllowSearch = false;
	TemplatesViewArgs.bHideSelectionTip = true;
	TemplatesViewArgs.bShowOptions = false;
	TemplatesViewArgs.bShowModifiedPropertiesOption = false;
	TemplatesViewArgs.bShowKeyablePropertiesOption = false;
	TemplatesViewArgs.bShowAnimatedPropertiesOption = false;
	TemplatesDetailsView = PropertyEditorModule.CreateDetailView(TemplatesViewArgs);
	TemplatesDetailsView->SetObject(TemplatesObject);
	TemplatesDetailsView->OnFinishedChangingProperties().AddRaw(this, &SCGMainWindow::OnTemplateSettingsChanged);

	// 「场景 / 其他设置」细节面板
	SceneEmissiveObject = NewObject<UCGSceneEmissiveObject>(GetTransientPackage());
	SceneEmissiveObject->AddToRoot();

	FDetailsViewArgs SceneEmissiveViewArgs;
	SceneEmissiveViewArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	SceneEmissiveViewArgs.bAllowSearch = false;
	SceneEmissiveViewArgs.bHideSelectionTip = true;
	SceneEmissiveViewArgs.bShowOptions = false;
	SceneEmissiveViewArgs.bShowModifiedPropertiesOption = false;
	SceneEmissiveViewArgs.bShowKeyablePropertiesOption = false;
	SceneEmissiveViewArgs.bShowAnimatedPropertiesOption = false;
	SceneEmissiveDetailsView = PropertyEditorModule.CreateDetailView(SceneEmissiveViewArgs);
	SceneEmissiveDetailsView->SetObject(SceneEmissiveObject);
	SceneEmissiveDetailsView->OnFinishedChangingProperties().AddRaw(this, &SCGMainWindow::OnSceneEmissiveChanged);

	// 「灯光改名」的命名组合细节面板（当前仅界面，勾选状态不落盘、不影响任何行为）。
	LightRenameObject = NewObject<UCGLightRenameObject>(GetTransientPackage());
	LightRenameObject->AddToRoot();

	FDetailsViewArgs LightRenameViewArgs;
	LightRenameViewArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	LightRenameViewArgs.bAllowSearch = false;
	LightRenameViewArgs.bHideSelectionTip = true;
	LightRenameViewArgs.bShowOptions = false;
	LightRenameViewArgs.bShowModifiedPropertiesOption = false;
	LightRenameViewArgs.bShowKeyablePropertiesOption = false;
	LightRenameViewArgs.bShowAnimatedPropertiesOption = false;
	LightRenameDetailsView = PropertyEditorModule.CreateDetailView(LightRenameViewArgs);
	LightRenameDetailsView->SetObject(LightRenameObject);
}

namespace
{
	/** 版本号取自插件描述文件（.uplugin 的 VersionName），避免 UI 里再维护一份。 */
	FString GetPluginVersionString()
	{
		if (const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("CGRenderManager")))
		{
			const FString& VersionName = Plugin->GetDescriptor().VersionName;
			if (!VersionName.IsEmpty())
			{
				return VersionName;
			}
		}
		return FString(TEXT("?"));
	}

	/** 键盘焦点是否落在文本输入控件上：F12 这类全局快捷键在此期间应忽略，避免编辑数值时误提交。 */
	bool IsTextEntryFocused()
	{
		const TSharedPtr<SWidget> FocusedWidget = FSlateApplication::Get().GetKeyboardFocusedWidget();
		if (!FocusedWidget.IsValid())
		{
			return false;
		}

		const FName WidgetType = FocusedWidget->GetType();
		return WidgetType == FName(TEXT("SEditableText"))
			|| WidgetType == FName(TEXT("SMultiLineEditableText"));
	}
}

TSharedRef<SWidget> SCGMainWindow::MakeSidebar()
{
	FSlateFontInfo BrandTitleFont = FAppStyle::Get().GetFontStyle("NormalFont");
	BrandTitleFont.Size = 18;

	return SNew(SBox)
		.WidthOverride(236.0f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(CGRenderManagerStyle::SidebarColor)
			.Padding(FMargin(12.0f, 18.0f))
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(8.0f, 4.0f, 8.0f, 20.0f)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("BrandTitle", "渲染分层管理器"))
					.Font(BrandTitleFont)
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0, 3)
				[
					MakeNavigationButton(LOCTEXT("NavShots", "镜头管理"), EPage::Shots)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 3)
				[
					MakeNavigationButton(LOCTEXT("NavSettings", "渲染参数"), EPage::RenderSettings)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 3)
				[
					MakeNavigationButton(LOCTEXT("NavLightRename", "灯光改名"), EPage::LightRename)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 3)
				[
					MakeNavigationButton(LOCTEXT("NavLayers", "灯光拆解"), EPage::Layers)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 3)
				[
					MakeNavigationButton(LOCTEXT("NavSubmit", "提交渲染"), EPage::Submit)
				]
				+ SVerticalBox::Slot()
				.FillHeight(1.0f)
				[
					SNew(SSpacer)
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(8.0f, 12.0f, 8.0f, 2.0f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("Vito0_O  |  V%s版本"), *GetPluginVersionString())))
					.ColorAndOpacity(CGRenderManagerStyle::MutedText)
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			]
		];
}

void SCGMainWindow::Construct(const FArguments& InArgs)
{
	LoadShots();
	LoadSettings();
	LoadLighting();

	TemplateOptions.Add(MakeShared<FString>(TEXT("Lumen")));
	TemplateOptions.Add(MakeShared<FString>(TEXT("路径追踪")));
	TemplateOptions.Add(MakeShared<FString>(TEXT("AOV")));

	CreateDetailViews();

	ChildSlot
	[
		SNew(SHorizontalBox)

		// 左侧导航
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			MakeSidebar()
		]

		// 主内容区
		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::Get().GetBrush("ToolPanel.DarkGroupBorder"))
			.Padding(24.0f)
			[
				SAssignNew(PageSwitcher, SWidgetSwitcher)
				+ SWidgetSwitcher::Slot()
				[
					MakeShotsPage()
				]
				+ SWidgetSwitcher::Slot()
				[
					MakeRenderSettingsPage()
				]
				+ SWidgetSwitcher::Slot()
				[
					MakeLightRenamePage()
				]
				+ SWidgetSwitcher::Slot()
				[
					MakeLightingPage()
				]
				+ SWidgetSwitcher::Slot()
				[
					MakeSubmitPage()
				]
			]
		]
	];

	RebuildShotList();
	RebuildRenderSettings();
	RebuildLightRenameList();
	RebuildLightingShotList();
	RebuildLightingQueueList();
	RebuildSubmitList();
	SetActivePage(EPage::Shots);

	SubmitTickerHandle = FTSTicker::GetCoreTicker().AddTicker(TEXT("CGRenderSubmitRefresh"), 0.5f, [this](float) -> bool
	{
		if (ActivePage == EPage::Submit)
		{
			RefreshSubmitStatuses();
		}
		return true;
	});

	// F12 快捷键：在「渲染队列」与「灯光拆解」两页都可用（两页都是提交 Job 的工作面）。
	// 注意这是全局 pre-input 钩子（无焦点也会触发），所以必须自己挡掉危险情况。
	SubmitKeyDownHandle = FSlateApplication::Get().OnApplicationPreInputKeyDownListener().AddLambda([this](const FKeyEvent& KeyEvent)
	{
		// 仅当面板处于激活状态（不是后台标签页）时响应 F12。
		const bool bShortcutPage = (ActivePage == EPage::Submit || ActivePage == EPage::Layers);
		if (!bShortcutPage || KeyEvent.GetKey() != EKeys::F12 || GetVisibility() != EVisibility::Visible)
		{
			return;
		}

		// 渲染进行中：提交会先 DeleteAllJobs，等于打断当前渲染，直接忽略。
		if (IsRenderInProgress())
		{
			UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 渲染进行中，已忽略 F12 提交（避免打断当前队列）。"));
			return;
		}

		// 焦点在文本输入框时不响应。
		if (IsTextEntryFocused())
		{
			return;
		}

		OnGenerateMRQJobs();
	});
}


void SCGMainWindow::SetActivePage(EPage NewPage)
{
	ActivePage = NewPage;
	if (PageSwitcher.IsValid())
	{
		PageSwitcher->SetActiveWidgetIndex(static_cast<int32>(ActivePage));
	}
}

TSharedRef<SWidget> SCGMainWindow::MakeNavigationButton(const FText& Label, EPage Page)
{
	FSlateFontInfo NavigationFont = FAppStyle::Get().GetFontStyle("NormalFont");
	NavigationFont.Size = 12;

	const FLinearColor ButtonTint =
		Page == EPage::Shots          ? FLinearColor(0.12f, 0.30f, 0.48f, 1.0f) :
		Page == EPage::RenderSettings ? FLinearColor(0.16f, 0.38f, 0.32f, 1.0f) :
		Page == EPage::LightRename    ? FLinearColor(0.34f, 0.24f, 0.46f, 1.0f) :
		Page == EPage::Layers         ? FLinearColor(0.42f, 0.29f, 0.12f, 1.0f) :
		                                FLinearColor(0.38f, 0.20f, 0.34f, 1.0f);

	return SNew(SBox)
		.WidthOverride(200.0f)
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "Button")
			.ButtonColorAndOpacity(ButtonTint)
			.HAlign(HAlign_Center)
			.OnClicked_Lambda([this, Page]()
			{
				SetActivePage(Page);
				return FReply::Handled();
			})
			[
				SNew(SBox)
				.MinDesiredHeight(42.0f)
				.Padding(FMargin(8.0f, 10.0f))
				[
					SNew(STextBlock)
					.Text(Label)
					.Font(NavigationFont)
					.Justification(ETextJustify::Center)
				]
			]
		];
}

TSharedRef<SWidget> SCGMainWindow::MakePageHeader(const FText& Title, const FText& Description)
{
	TSharedRef<SVerticalBox> Header = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0, 0, 0, 8)
		[
			SNew(STextBlock)
			.Text(Title)
			.Font(MakeCJKFont(22, FName(TEXT("Bold"))))
		];

	// 说明文字为空时不占用任何空间（灯光拆解 / 提交渲染不需要说明）。
	if (!Description.IsEmpty())
	{
		Header->AddSlot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(Description)
				.ColorAndOpacity(CGRenderManagerStyle::MutedText)
				.AutoWrapText(true)
			];
	}

	return Header;
}

#undef LOCTEXT_NAMESPACE