#include "SCGMainWindow.h"
#include "CGLog.h"

#include "SCGUIIncludes.h"
#include "CGUIStyle.h"
#include "CGLightRenameObject.h"

#include "Framework/Application/SlateApplication.h"
#include "Interfaces/IPluginManager.h"
#include "Interfaces/IMainFrameModule.h"
#include "Misc/MessageDialog.h"
#include "Modules/ModuleManager.h"
#include "Widgets/Images/SImage.h"

#define LOCTEXT_NAMESPACE "SCGMainWindow"

// CGRenderManagerStyle 已移至 CGRenderManagerStyle.h。

SCGMainWindow::SCGMainWindow()
{
}

SCGMainWindow::~SCGMainWindow()
{
	if (EditorShutdownHandle.IsValid())
	{
		FEditorDelegates::OnShutdownPostPackagesSaved.Remove(EditorShutdownHandle);
		EditorShutdownHandle.Reset();
	}

	if (UpdateInstaller.IsValid())
	{
		UpdateInstaller->Cancel();
		UpdateInstaller.Reset();
	}

	if (UpdateChecker.IsValid())
	{
		UpdateChecker->Cancel();
		UpdateChecker.Reset();
	}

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


namespace
{
	/** 插件内所有 IDetailsView 共用同一套显示选项，集中一处避免四处复制。 */
	FDetailsViewArgs MakePluginDetailsViewArgs()
	{
		FDetailsViewArgs Args;
		Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
		Args.bAllowSearch = false;
		Args.bHideSelectionTip = true;
		Args.bShowOptions = false;
		Args.bShowModifiedPropertiesOption = false;
		Args.bShowKeyablePropertiesOption = false;
		Args.bShowAnimatedPropertiesOption = false;
		return Args;
	}
}

void SCGMainWindow::CreateDetailViews()
{
	// 渲染参数页的数据对象由 Dark Studio Slate 控件直接呈现；不再创建输出/模板 DetailsView。
	OutputSettingsObject = NewObject<UCGOutputSettingsObject>(GetTransientPackage());
	OutputSettingsObject->AddToRoot();
	SyncOutputObjectFromSettings();
	OutputSettingsObject->OnChanged = [this]()
	{
		SyncSettingsFromOutputObject();
		SaveSettings();
	};

	TemplatesObject = NewObject<UCGConfigTemplatesObject>(GetTransientPackage());
	TemplatesObject->AddToRoot();
	SyncTemplatesObjectFromSettings();
	TemplatesObject->OnChanged = [this]()
	{
		SyncSettingsFromTemplatesObject();
		SaveSettings();
	};

	FPropertyEditorModule& PropertyEditorModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");

	// 「场景 / 其他设置」细节面板
	SceneEmissiveObject = NewObject<UCGSceneEmissiveObject>(GetTransientPackage());
	SceneEmissiveObject->AddToRoot();
	SceneEmissiveDetailsView = PropertyEditorModule.CreateDetailView(MakePluginDetailsViewArgs());
	SceneEmissiveDetailsView->SetObject(SceneEmissiveObject);
	SceneEmissiveDetailsView->OnFinishedChangingProperties().AddRaw(this, &SCGMainWindow::OnSceneEmissiveChanged);

	// 「灯光改名」的命名组合由 Dark Studio Slate 控件直接呈现；不再创建 DetailsView。
	LightRenameObject = NewObject<UCGLightRenameObject>(GetTransientPackage());
	LightRenameObject->AddToRoot();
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
	const FSlateFontInfo BrandFont = FCGUIStyle::Get().GetFontStyle("CG.Font.Brand");

	return SNew(SBox)
		.WidthOverride(236.0f)
		[
			SNew(SBorder)
			.BorderImage(FCGUIStyle::Get().GetBrush("CG.Sidebar"))
			.Padding(FMargin(14.0f, 20.0f, 14.0f, 14.0f))
			[
				SNew(SVerticalBox)

				// Brand block
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(4.0f, 2.0f, 4.0f, 26.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0.0f, 0.0f, 11.0f, 0.0f)
					[
						SNew(SBox)
						.WidthOverride(36.0f)
						.HeightOverride(36.0f)
						[
							SNew(SImage)
							.Image(FCGUIStyle::Get().GetBrush("CG.BrandMark"))
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text(LOCTEXT("BrandTitle", "渲染分层管理器"))
							.Font(BrandFont)
							.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f, 0.0f, 0.0f)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("CG RENDER WORKSPACE")))
							.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
							.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
						]
					]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f)
				[
					MakeNavigationButton(LOCTEXT("NavShots", "镜头管理"), EPage::Shots)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f)
				[
					MakeNavigationButton(LOCTEXT("NavSettings", "渲染参数"), EPage::RenderSettings)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f)
				[
					MakeNavigationButton(LOCTEXT("NavLightRename", "灯光改名"), EPage::LightRename)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f)
				[
					MakeNavigationButton(LOCTEXT("NavLayers", "灯光拆解"), EPage::Layers)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f)
				[
					MakeNavigationButton(LOCTEXT("NavSubmit", "提交渲染"), EPage::Submit)
				]

				+ SVerticalBox::Slot().FillHeight(1.0f)
				[
					SNew(SSpacer)
				]

				// 侧边栏底部统一「重新加载」：重新读取三块数据（镜头 / 渲染设置 / 灯光拆解）并刷新界面。
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(4.0f, 0.0f, 4.0f, 0.0f)
				[
					SNew(SButton)
					.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Secondary"))))
					.TextStyle(&FCGUIStyle::Get().GetWidgetStyle<FTextBlockStyle>(FName(TEXT("CG.ButtonText"))))
					.HAlign(HAlign_Center)
					.Text(LOCTEXT("SidebarReload", "重新加载"))
					.ToolTipText(LOCTEXT("SidebarReloadTip", "重新读取镜头数据、渲染设置与灯光拆解数据并刷新界面"))
					.OnClicked_Lambda([this]()
					{
						LoadShots();
						RebuildShotList();
						LoadSettings();
						SyncOutputObjectFromSettings();
						SyncTemplatesObjectFromSettings();
						RebuildRenderSettings();
						LoadLighting();
						RebuildLightingShotList();
						RebuildLightingQueueList();
						return FReply::Handled();
					})
				]

				// 更新操作位：检查更新 / 下载并安装更新 / 下载中… / 重启并安装共用同一个按钮，按钮位置保持固定。
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(4.0f, 8.0f, 4.0f, 0.0f)
				[
					SNew(SButton)
					.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Secondary"))))
					.TextStyle(&FCGUIStyle::Get().GetWidgetStyle<FTextBlockStyle>(FName(TEXT("CG.ButtonText"))))
					.HAlign(HAlign_Center)
					.Text_Lambda([this]()
					{
						return GetUpdateActionText();
					})
					.IsEnabled_Lambda([this]()
					{
						return IsUpdateActionEnabled();
					})
					.ToolTipText_Lambda([this]()
					{
						return GetUpdateActionTooltip();
					})
					.OnClicked(this, &SCGMainWindow::OnUpdateActionClicked)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(4.0f, 6.0f, 4.0f, 0.0f)
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{
						return GetUpdateStatusText();
					})
					.Visibility_Lambda([this]()
					{
						return GetUpdateStatusVisibility();
					})
					.ColorAndOpacity_Lambda([this]()
					{
						return GetUpdateStatusColor();
					})
					.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
					.Justification(ETextJustify::Center)
					.AutoWrapText(true)
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(7.0f, 12.0f, 7.0f, 3.0f)
				[
					SNew(SVerticalBox)
					// 2.3.14：三行统一居中，顺序按确认稿：Vito_O → 基于 → CG RENDER MANAGER · V版本。
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(LOCTEXT("BrandAuthorLine", "Vito_O"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
						.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
						.Justification(ETextJustify::Center)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("BrandEngineLine", "基于：UnrealEngine 5.6.1"))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
						.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
						.Justification(ETextJustify::Center)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text(FText::FromString(FString::Printf(TEXT("CG RENDER MANAGER · V%s"), *GetPluginVersionString())))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
						.ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
						.Justification(ETextJustify::Center)
					]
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
	TemplateOptions.Add(MakeShared<FString>(TEXT("ID")));

	CreateDetailViews();

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FCGUIStyle::Get().GetBrush("CG.Canvas"))
		.Padding(0.0f)
		[
			SNew(SHorizontalBox)

			// 左侧品牌导航栏
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				MakeSidebar()
			]

			// 主工作区
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(10.0f, 10.0f, 10.0f, 10.0f)
			[
				SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel"))
				.Padding(FMargin(26.0f, 24.0f))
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
	EditorShutdownHandle = FEditorDelegates::OnShutdownPostPackagesSaved.AddLambda([this]()
	{
		OnEditorShutdownPostPackagesSaved();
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
	// 预检结果跨页面保留：离开提交页时不收起，下一次点提交 / 重试时再重新计算并刷新。
	// 镜头管理页的「待删除确认」只是界面状态：切走页面就放弃，不把确认条带到别的页再带回来。
	if (PendingDeleteShot.IsValid())
	{
		PendingDeleteShot.Reset();
		RebuildShotList();
	}
	ActivePage = NewPage;
	if (PageSwitcher.IsValid())
	{
		PageSwitcher->SetActiveWidgetIndex(static_cast<int32>(ActivePage));
	}
	// 进入提交渲染页时重算一次任务清单（其它页面修改过的勾选/命名会即时反映）。
	if (ActivePage == EPage::Submit)
	{
		RebuildSubmitList();
	}
}

FReply SCGMainWindow::OnCheckForUpdatesClicked()
{
	if ((UpdateChecker.IsValid() && UpdateChecker->IsChecking())
		|| (UpdateInstaller.IsValid() && UpdateInstaller->IsBusy()))
	{
		return FReply::Handled();
	}

	if (!UpdateChecker.IsValid())
	{
		UpdateChecker = MakeShared<FCGUpdateChecker>();
	}

	UpdateCheckStatus = ECGUpdateCheckStatus::Checking;
	UpdateLatestVersion.Reset();
	UpdateEngineVersion.Reset();
	UpdateDownloadAssetName.Reset();
	UpdateDownloadUrl.Reset();
	UpdateDownloadSha256.Reset();
	UpdateDownloadSize = 0;
	UpdateErrorText.Reset();
	if (UpdateInstaller.IsValid())
	{
		UpdateInstaller->Cancel();
	}
	UpdateInstallStatus = ECGUpdateInstallStatus::Idle;
	UpdateInstallMessage.Reset();
	UpdateStageRootDir.Reset();
	UpdateStageDir.Reset();
	UpdateManifestPath.Reset();
	UpdateBackupRoot.Reset();
	UpdateRuntimeHelperPath.Reset();
	bUpdateInstallArmed = false;

	UpdateChecker->Start(GetPluginVersionString(), [this](const FCGUpdateCheckResult& Result)
	{
		UpdateCheckStatus = Result.Status;
		UpdateLatestVersion = Result.LatestVersion;
		UpdateEngineVersion = Result.EngineVersion;
		UpdateDownloadAssetName = Result.DownloadAssetName;
		UpdateDownloadUrl = Result.DownloadUrl;
		UpdateDownloadSha256 = Result.DownloadSha256;
		UpdateDownloadSize = Result.DownloadSize;
		UpdateErrorText = Result.ErrorMessage;
	});

	return FReply::Handled();
}

FReply SCGMainWindow::OnDownloadUpdateClicked()
{
	if (UpdateInstallStatus == ECGUpdateInstallStatus::Ready)
	{
		ConfirmAndRestartForUpdate();
		return FReply::Handled();
	}

	if ((UpdateInstaller.IsValid() && UpdateInstaller->IsBusy())
		|| UpdateCheckStatus != ECGUpdateCheckStatus::UpdateAvailable
		|| UpdateDownloadUrl.IsEmpty())
	{
		return FReply::Handled();
	}

	if (CanAutoInstallUpdate())
	{
		StartUpdateDownload();
	}
	else if (UpdateDownloadUrl.StartsWith(TEXT("https://github.com/Vito-O-Y/CGRenderManager/releases/download/")))
	{
		// 旧版本发布包没有自动更新器或 SHA256 信息时，保留浏览器下载回退。
		FPlatformProcess::LaunchURL(*UpdateDownloadUrl, nullptr, nullptr);
	}
	return FReply::Handled();
}

FReply SCGMainWindow::OnUpdateActionClicked()
{
	if (!IsUpdateActionEnabled())
	{
		return FReply::Handled();
	}

	// 有可下载的新版本时，同一个按钮承担下载 / 重试 / 重启安装；其余状态回到检查更新。
	if (UpdateCheckStatus == ECGUpdateCheckStatus::UpdateAvailable && !UpdateDownloadUrl.IsEmpty())
	{
		return OnDownloadUpdateClicked();
	}

	return OnCheckForUpdatesClicked();
}

bool SCGMainWindow::CanAutoInstallUpdate() const
{
	return UpdateCheckStatus == ECGUpdateCheckStatus::UpdateAvailable
		&& !UpdateDownloadUrl.IsEmpty()
		&& !UpdateDownloadSha256.IsEmpty()
		&& UpdateDownloadSize > 0
		&& FCGUpdateInstaller::IsUpdaterAvailable(FCGUpdateInstaller::GetPluginBaseDir());
}

bool SCGMainWindow::IsUpdateInstallReady() const
{
	return UpdateInstallStatus == ECGUpdateInstallStatus::Ready;
}

void SCGMainWindow::StartUpdateDownload()
{
	if (!CanAutoInstallUpdate())
	{
		return;
	}

	if (!UpdateInstaller.IsValid())
	{
		UpdateInstaller = MakeShared<FCGUpdateInstaller>();
	}

	FCGUpdateCheckResult Update;
	Update.Status = UpdateCheckStatus;
	Update.CurrentVersion = GetPluginVersionString();
	Update.LatestVersion = UpdateLatestVersion;
	Update.EngineVersion = UpdateEngineVersion;
	Update.DownloadAssetName = UpdateDownloadAssetName;
	Update.DownloadUrl = UpdateDownloadUrl;
	Update.DownloadSha256 = UpdateDownloadSha256;
	Update.DownloadSize = UpdateDownloadSize;
	Update.ErrorMessage = UpdateErrorText;

	UpdateInstallStatus = ECGUpdateInstallStatus::Downloading;
	UpdateInstallMessage.Reset();
	UpdateStageRootDir.Reset();
	UpdateStageDir.Reset();
	UpdateManifestPath.Reset();
	UpdateBackupRoot.Reset();
	UpdateRuntimeHelperPath.Reset();

	UpdateInstaller->Start(Update, FCGUpdateInstaller::GetPluginBaseDir(), [this](const FCGUpdateInstallResult& Result)
	{
		UpdateInstallStatus = Result.Status;
		UpdateInstallMessage = Result.ErrorMessage;
		UpdateStageRootDir = Result.StageRootDir;
		UpdateStageDir = Result.StageDir;
		UpdateManifestPath = Result.ManifestPath;
		UpdateBackupRoot = Result.BackupRoot;
		UpdateRuntimeHelperPath = Result.RuntimeHelperPath;
	});
}

void SCGMainWindow::ConfirmAndRestartForUpdate()
{
	if (UpdateInstallStatus != ECGUpdateInstallStatus::Ready
		|| UpdateManifestPath.IsEmpty()
		|| UpdateRuntimeHelperPath.IsEmpty()
		|| UpdateStageDir.IsEmpty())
	{
		return;
	}

	const FText Title = LOCTEXT("ConfirmInstallUpdateTitle", "安装预编译更新");
	const FText Message = FText::Format(
		LOCTEXT("ConfirmInstallUpdateMessage", "预编译更新包 v{0} 已下载并通过校验。\n\n继续会关闭编辑器并用预编译版本替换当前插件目录；旧插件会备份到 Saved/CGRenderManager/Update/Backups，更新完成后自动重启编辑器。\n\n请先保存当前工程。是否继续？"),
		FText::FromString(UpdateLatestVersion));
	const EAppReturnType::Type Answer = FMessageDialog::Open(EAppMsgType::YesNo, EAppReturnType::No, Message, Title);
	if (Answer != EAppReturnType::Yes)
	{
		return;
	}

	if (!CanAutoInstallUpdate()
		|| !FPaths::FileExists(UpdateRuntimeHelperPath)
		|| !FPaths::FileExists(UpdateManifestPath)
		|| !FPaths::DirectoryExists(UpdateStageDir))
	{
		UpdateInstallStatus = ECGUpdateInstallStatus::Failed;
		UpdateInstallMessage = TEXT("自动更新器或已校验的更新暂存文件不可用，请重新检查更新后再试");
		return;
	}

	bUpdateInstallArmed = true;
	UpdateInstallMessage.Reset();
	FModuleManager::LoadModuleChecked<IMainFrameModule>(TEXT("MainFrame")).RequestCloseEditor();
	if (bUpdateInstallArmed)
	{
		// RequestCloseEditor 没有返回值；保存提示被取消或关闭被暂时阻止时，不会触发 OnShutdownPostPackagesSaved。
		bUpdateInstallArmed = false;
		UpdateInstallMessage = TEXT("重启已取消或暂缓，更新尚未安装；可再次点击「重启并安装」");
	}
}

void SCGMainWindow::OnEditorShutdownPostPackagesSaved()
{
	if (!bUpdateInstallArmed)
	{
		return;
	}
	bUpdateInstallArmed = false;

	int32 ProcessId = 0;
	FString Error;
	if (!FCGUpdateInstaller::LaunchUpdater(UpdateRuntimeHelperPath, UpdateManifestPath, ProcessId, Error))
	{
		UpdateInstallStatus = ECGUpdateInstallStatus::Failed;
		UpdateInstallMessage = FString::Printf(TEXT("编辑器关闭阶段无法启动自动更新器：%s"), *Error);
		UE_LOG(LogCGRenderManager, Error, TEXT("[更新安装] 启动自动更新器失败：%s"), *Error);
	}
	else
	{
		UE_LOG(LogCGRenderManager, Log, TEXT("[更新安装] 已启动自动更新器，PID=%d；等待编辑器退出后安装 v%s"), ProcessId, *UpdateLatestVersion);
	}
}

FText SCGMainWindow::GetUpdateStatusText() const
{
	if (UpdateInstallStatus == ECGUpdateInstallStatus::Failed)
	{
		return FText::Format(LOCTEXT("UpdateInstallFailed", "自动更新失败：{0}"), FText::FromString(UpdateInstallMessage));
	}
	if (UpdateInstallStatus == ECGUpdateInstallStatus::Downloading || UpdateInstallStatus == ECGUpdateInstallStatus::Staging)
	{
		return FText::Format(LOCTEXT("UpdateInstallBusy", "正在下载并校验 v{0} 的预编译包…"), FText::FromString(UpdateLatestVersion));
	}
	if (UpdateInstallStatus == ECGUpdateInstallStatus::Ready)
	{
		if (!UpdateInstallMessage.IsEmpty())
		{
			return FText::FromString(UpdateInstallMessage);
		}
		return FText::Format(LOCTEXT("UpdateInstallReady", "更新 v{0} 已下载并校验，点击「重启并安装」"), FText::FromString(UpdateLatestVersion));
	}

	switch (UpdateCheckStatus)
	{
	case ECGUpdateCheckStatus::Checking:
		return LOCTEXT("UpdateStatusChecking", "正在检查更新…");
	case ECGUpdateCheckStatus::UpToDate:
	case ECGUpdateCheckStatus::Ahead:
		return FText::Format(LOCTEXT("UpdateStatusUpToDate", "已是最新版本（v{0}）"), FText::FromString(GetPluginVersionString()));
	case ECGUpdateCheckStatus::UpdateAvailable:
		if (!UpdateErrorText.IsEmpty())
		{
			return FText::Format(LOCTEXT("UpdateStatusAvailableNoPackage", "发现新版本 v{0}：{1}"), FText::FromString(UpdateLatestVersion), FText::FromString(UpdateErrorText));
		}
		return FText::Format(LOCTEXT("UpdateStatusAvailable", "发现新版本 v{0}"), FText::FromString(UpdateLatestVersion));
	case ECGUpdateCheckStatus::Failed:
		return FText::Format(LOCTEXT("UpdateStatusFailed", "检查失败：{0}"), FText::FromString(UpdateErrorText));
	case ECGUpdateCheckStatus::Idle:
	default:
		return FText::GetEmpty();
	}
}

EVisibility SCGMainWindow::GetUpdateStatusVisibility() const
{
	return UpdateCheckStatus == ECGUpdateCheckStatus::Idle && UpdateInstallStatus == ECGUpdateInstallStatus::Idle
		? EVisibility::Collapsed
		: EVisibility::Visible;
}

FLinearColor SCGMainWindow::GetUpdateStatusColor() const
{
	if (UpdateInstallStatus == ECGUpdateInstallStatus::Failed)
	{
		return FCGUIStyle::ColorDangerText();
	}
	if (UpdateInstallStatus == ECGUpdateInstallStatus::Downloading || UpdateInstallStatus == ECGUpdateInstallStatus::Staging)
	{
		return FCGUIStyle::ColorInfoText();
	}
	if (UpdateInstallStatus == ECGUpdateInstallStatus::Ready)
	{
		return UpdateInstallMessage.IsEmpty()
			? FCGUIStyle::ColorSuccessText()
			: FCGUIStyle::ColorPreflightWarningTitle();
	}

	switch (UpdateCheckStatus)
	{
	case ECGUpdateCheckStatus::UpToDate:
	case ECGUpdateCheckStatus::Ahead:
		return FCGUIStyle::ColorSuccessText();
	case ECGUpdateCheckStatus::UpdateAvailable:
		return FCGUIStyle::ColorPreflightWarningTitle();
	case ECGUpdateCheckStatus::Failed:
		return FCGUIStyle::ColorDangerText();
	case ECGUpdateCheckStatus::Checking:
		return FCGUIStyle::ColorInfoText();
	case ECGUpdateCheckStatus::Idle:
	default:
		return FCGUIStyle::ColorTextMuted();
	}
}

FText SCGMainWindow::GetUpdateActionText() const
{
	if (UpdateCheckStatus == ECGUpdateCheckStatus::Checking
		|| (UpdateChecker.IsValid() && UpdateChecker->IsChecking()))
	{
		return LOCTEXT("SidebarCheckingUpdate", "检查中…");
	}

	if (UpdateCheckStatus == ECGUpdateCheckStatus::UpdateAvailable && !UpdateDownloadUrl.IsEmpty())
	{
		switch (UpdateInstallStatus)
		{
		case ECGUpdateInstallStatus::Downloading:
			return LOCTEXT("UpdateDownloading", "下载中…");
		case ECGUpdateInstallStatus::Staging:
			return LOCTEXT("UpdateStaging", "校验中…");
		case ECGUpdateInstallStatus::Ready:
			return LOCTEXT("UpdateRestartAndInstall", "重启并安装");
		case ECGUpdateInstallStatus::Failed:
			return CanAutoInstallUpdate()
				? LOCTEXT("UpdateRetryDownload", "重试下载")
				: LOCTEXT("UpdateOpenBrowser", "打开浏览器下载");
		case ECGUpdateInstallStatus::Idle:
		default:
			break;
		}
		return CanAutoInstallUpdate()
			? LOCTEXT("UpdateDownloadAndInstall", "下载并安装更新")
			: LOCTEXT("UpdateOpenBrowser", "打开浏览器下载");
	}

	return LOCTEXT("SidebarCheckUpdate", "检查更新");
}

bool SCGMainWindow::IsUpdateActionEnabled() const
{
	const bool bChecking = UpdateCheckStatus == ECGUpdateCheckStatus::Checking
		|| (UpdateChecker.IsValid() && UpdateChecker->IsChecking());
	const bool bInstalling = UpdateInstallStatus == ECGUpdateInstallStatus::Downloading
		|| UpdateInstallStatus == ECGUpdateInstallStatus::Staging
		|| (UpdateInstaller.IsValid() && UpdateInstaller->IsBusy());
	return !bChecking && !bInstalling;
}

FText SCGMainWindow::GetUpdateActionTooltip() const
{
	if (UpdateCheckStatus == ECGUpdateCheckStatus::Checking
		|| (UpdateChecker.IsValid() && UpdateChecker->IsChecking()))
	{
		return LOCTEXT("UpdateCheckActionTip", "正在联网读取 GitHub 最新 Release 标签，并与当前插件版本比较…");
	}

	if (UpdateCheckStatus == ECGUpdateCheckStatus::UpdateAvailable && !UpdateDownloadUrl.IsEmpty())
	{
		if (UpdateInstallStatus == ECGUpdateInstallStatus::Ready)
		{
			return LOCTEXT("DownloadUpdateTipReady", "新版本已下载并校验完成；点击后关闭编辑器并自动替换插件目录，随后重启编辑器");
		}
		if (UpdateInstallStatus == ECGUpdateInstallStatus::Downloading || UpdateInstallStatus == ECGUpdateInstallStatus::Staging)
		{
			return LOCTEXT("DownloadUpdateTipBusy", "正在下载并校验适用于当前 UE 版本的预编译包，请稍候");
		}
		if (UpdateInstallStatus == ECGUpdateInstallStatus::Failed && CanAutoInstallUpdate())
		{
			return LOCTEXT("DownloadUpdateTipRetry", "上次自动下载或校验失败；点击重试，若仍失败可重新检查更新后再试");
		}
		if (!CanAutoInstallUpdate())
		{
			if (!UpdateEngineVersion.IsEmpty() && !UpdateDownloadAssetName.IsEmpty())
			{
				return FText::Format(
					LOCTEXT("DownloadUpdateTipFallbackWithEngine", "当前缺少自动更新器或校验信息，将用默认浏览器下载适用于 UE {0} 的预编译包：{1}"),
					FText::FromString(UpdateEngineVersion),
					FText::FromString(UpdateDownloadAssetName));
			}
			return LOCTEXT("DownloadUpdateTipFallback", "当前缺少自动更新器或校验信息，将用默认浏览器下载匹配当前 UE 版本的预编译包");
		}
		if (!UpdateEngineVersion.IsEmpty() && !UpdateDownloadAssetName.IsEmpty())
		{
			return FText::Format(
				LOCTEXT("DownloadUpdateTipWithEngine", "自动下载并校验适用于 UE {0} 的预编译包：{1}；完成后可重启编辑器自动安装"),
				FText::FromString(UpdateEngineVersion),
				FText::FromString(UpdateDownloadAssetName));
		}
		return LOCTEXT("DownloadUpdateTip", "自动下载并校验匹配当前 UE 版本的预编译包，完成后可重启编辑器自动安装");
	}

	return LOCTEXT("SidebarCheckUpdateTip", "联网读取 GitHub 最新 Release 标签，与当前插件版本比较；有更新时匹配当前 UE 版本的 Precompiled 预编译包");
}

TSharedRef<SWidget> SCGMainWindow::MakeNavigationButton(const FText& Label, EPage Page)
{
	return SNew(SBox)
		.WidthOverride(200.0f)
		[
			SNew(SButton)
			.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(TEXT("CG.Button.Nav"))))
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Center)
			.OnClicked_Lambda([this, Page]()
			{
				SetActivePage(Page);
				return FReply::Handled();
			})
			[
				SNew(SBorder)
				.BorderImage(FCGUIStyle::Get().GetBrush("CG.Nav.Background"))
				.BorderBackgroundColor(TAttribute<FSlateColor>::CreateLambda([this, Page]()
				{
					return FSlateColor(ActivePage == Page
						? FCGUIStyle::ColorAccentSoft()
						: FLinearColor::Transparent);
				}))
				.Padding(FMargin(10.0f, 0.0f))
				[
					SNew(SBox)
					.MinDesiredHeight(42.0f)
					[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0.0f, 0.0f, 11.0f, 0.0f)
					[
						SNew(SBox)
						.WidthOverride(3.0f)
						.HeightOverride(18.0f)
						[
							SNew(SBorder)
							.BorderImage(FAppStyle::Get().GetBrush("WhiteBrush"))
							.BorderBackgroundColor(FCGUIStyle::ColorAccent())
							.Visibility_Lambda([this, Page]()
							{
								return ActivePage == Page ? EVisibility::Visible : EVisibility::Hidden;
							})
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(Label)
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
						.ColorAndOpacity_Lambda([this, Page]()
						{
							return ActivePage == Page
								? FCGUIStyle::ColorTextPrimary()
								: FCGUIStyle::ColorTextSecondary();
						})
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("›")))
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Chevron"))
						.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
					]
					]
				]
			]
		];
}

TSharedRef<SWidget> SCGMainWindow::MakePageHeader(const FText& Title, const FText& Description)
{
	// UI 2.2：所有业务页共用同一页头结构。左侧细蓝色标记建立视觉锚点，
	// 标题与说明保持独立层级；不在此处引入任何页面业务状态。
	TSharedRef<SVerticalBox> HeaderContent = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0, 0, 0, 6)
		[
			SNew(STextBlock)
			.Text(Title)
			.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.PageTitle"))
			.ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
		];

	// 说明文字为空时不占用空间（例如灯光拆解 / 提交渲染）。
	if (!Description.IsEmpty())
	{
		HeaderContent->AddSlot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
				.Text(Description)
				.ColorAndOpacity(FCGUIStyle::ColorTextMuted())
				.AutoWrapText(true)
			];
	}

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Fill)
		.Padding(0.0f, 1.0f, 12.0f, 1.0f)
		[
			SNew(SBox)
			.WidthOverride(3.0f)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FCGUIStyle::ColorAccent())
			]
		]
		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		.VAlign(VAlign_Center)
		[
			HeaderContent
		];
}

#undef LOCTEXT_NAMESPACE
