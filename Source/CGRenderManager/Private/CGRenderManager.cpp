#include "CGRenderManager.h"

#include "CGEditorHelpers.h"
#include "CGUIStyle.h"

#include "SCGMainWindow.h"

#include "CGConfigTemplatesObject.h"
#include "CGLightRenameObject.h"
#include "CGOutputSettingsObject.h"
#include "CGSceneEmissiveObject.h"
#include "ConfigTemplates/CGConfigTemplatesCustomization.h"
#include "LightRename/CGLightRenameCustomization.h"
#include "OutputSettings/CGOutputSettingsCustomization.h"
#include "SceneEmissive/CGSceneEmissiveCustomization.h"

#include "Framework/Docking/TabManager.h"
#include "PropertyEditorDelegates.h"
#include "PropertyEditorModule.h"
#include "Styling/AppStyle.h"
#include "Styling/SlateStyle.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY(LogCGRenderManager);

#define LOCTEXT_NAMESPACE "FCGRenderManagerModule"

const FName FCGRenderManagerModule::CGRenderManagerTabName(TEXT("CGRenderManager_MainTab"));

namespace
{
	/**
	 * 主工具栏的 CG 入口按钮（2.3.13 · 方案 C）。
	 * 暗底描边胶囊：30 高、圆角 5、左 10 / 右 12 内边距、20px 四层光片 + 7px 间隙 + Body 11 白字。
	 * 悬停时描边亮成 Accent、按下更深；插件面板是当前前台标签页时换成 AccentSoft 底 + Accent 描边
	 * （与侧边栏当前导航项的选中态同款）。点击仍是打开面板（FCGRenderManagerModule::PluginButtonClicked）。
	 * 样式全部来自插件自己的 CGUIStyle 命名空间，不碰编辑器主题与其他工具栏按钮。
	 */
	class SCGToolbarButton : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCGToolbarButton) {}
			SLATE_EVENT(FSimpleDelegate, OnClicked)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			OnClicked = InArgs._OnClicked;
			SetCanTick(true);

			ChildSlot
			[
				SAssignNew(Button, SButton)
				.ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Toolbar"))
				.ContentPadding(FMargin(0.0f))
				.ToolTipText(LOCTEXT("ToolbarButtonTooltip", "打开 CG影视渲染分层管理工具"))
				.OnClicked(this, &SCGToolbarButton::HandleClicked)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SNew(SImage)
						.Image(FCGUIStyle::Get().GetBrush("CG.Icon.Toolbar"))
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(FMargin(7.0f, 0.0f, 0.0f, 0.0f))
					[
						SNew(STextBlock)
						.Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
						.ColorAndOpacity(FSlateColor(FCGUIStyle::ColorTextPrimary()))
						.Text(LOCTEXT("ToolbarButtonLabel", "CG Render Manager"))
					]
				]
			];

			// 构造时同步一次：Widget 可能在面板已打开时被重建，不能让「打开态」停留到下一次状态切换。
			RefreshOpenState();
		}

		virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override
		{
			RefreshOpenState();
		}

	private:
		FReply HandleClicked()
		{
			OnClicked.ExecuteIfBound();
			return FReply::Handled();
		}

		void RefreshOpenState()
		{
			const TSharedPtr<SDockTab> Tab = FGlobalTabmanager::Get()->FindExistingLiveTab(
				FTabId(FCGRenderManagerModule::CGRenderManagerTabName));
			const bool bOpen = Tab.IsValid() && Tab->IsForeground();
			if (!Button.IsValid() || bOpen == bLastOpen)
			{
				return;
			}

			bLastOpen = bOpen;
			Button->SetButtonStyle(bOpen
				? &FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Toolbar.Open")
				: &FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>("CG.Button.Toolbar"));
		}

	private:
		TSharedPtr<SButton> Button;
		FSimpleDelegate OnClicked;
		/** 初值 false = 默认（关闭）样式；Construct 里第一次 RefreshOpenState 会把打开态同步成 Open 样式。 */
		bool bLastOpen = false;
	};
}

void FCGRenderManagerModule::StartupModule()
{
	UE_LOG(LogCGRenderManager, Display, TEXT("[CGRenderManager] Module Startup"));

	// 注册插件局部 Slate 主题；不修改 UE 全局 AppStyle。
	FCGUIStyle::Initialize();

	if (FPropertyEditorModule* PropertyEditorModule = FModuleManager::GetModulePtr<FPropertyEditorModule>("PropertyEditor"))
	{
		PropertyEditorModule->RegisterCustomClassLayout(
			UCGOutputSettingsObject::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FCGOutputSettingsCustomization::MakeInstance));

		PropertyEditorModule->RegisterCustomClassLayout(
			UCGConfigTemplatesObject::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FCGConfigTemplatesCustomization::MakeInstance));

		PropertyEditorModule->RegisterCustomClassLayout(
			UCGSceneEmissiveObject::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FCGSceneEmissiveCustomization::MakeInstance));

		PropertyEditorModule->RegisterCustomClassLayout(
			UCGLightRenameObject::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FCGLightRenameCustomization::MakeInstance));
	}

	// 使用普通 Tab Spawner（非 Nomad Tab），这样不会出现在「窗口」菜单中；
	// 仍然可以通过主工具栏按钮 / TryInvokeTab 打开。
	FGlobalTabmanager::Get()->RegisterTabSpawner(
		CGRenderManagerTabName,
		FOnSpawnTab::CreateLambda([](const FSpawnTabArgs& Args)
		{
			return SNew(SDockTab)
				.TabRole(ETabRole::NomadTab)
				.Label(LOCTEXT("MainTabTitle", "CG Render Manager"))
				[
					SNew(SCGMainWindow)
				];
		}))
		.SetDisplayName(LOCTEXT("MainTabDisplayName", "CG Render Manager"))
		.SetTooltipText(LOCTEXT("MainTabTooltip", "打开 CG影视渲染分层管理工具"))
		.SetIcon(FSlateIcon(FCGUIStyle::StyleName, "CG.Icon.Tab"));

	StartupCallbackHandle = UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FCGRenderManagerModule::RegisterMenus));
}

void FCGRenderManagerModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(StartupCallbackHandle);

	if (FPropertyEditorModule* PropertyEditorModule = FModuleManager::GetModulePtr<FPropertyEditorModule>("PropertyEditor"))
	{
		PropertyEditorModule->UnregisterCustomClassLayout(UCGOutputSettingsObject::StaticClass()->GetFName());
		PropertyEditorModule->UnregisterCustomClassLayout(UCGConfigTemplatesObject::StaticClass()->GetFName());
		PropertyEditorModule->UnregisterCustomClassLayout(UCGSceneEmissiveObject::StaticClass()->GetFName());
		PropertyEditorModule->UnregisterCustomClassLayout(UCGLightRenameObject::StaticClass()->GetFName());
	}

	if (UToolMenus* ToolMenus = UToolMenus::TryGet())
	{
		ToolMenus->UnregisterOwner(this);
	}

	FGlobalTabmanager::Get()->UnregisterTabSpawner(CGRenderManagerTabName);
	FCGUIStyle::Shutdown();
}

void FCGRenderManagerModule::RegisterMenus()
{
	UE_LOG(LogCGRenderManager, Display, TEXT("[CGRenderManager] RegisterMenus callback fired"));

	FToolMenuOwnerScoped OwnerScoped(this);

	// UE5.5 Level Editor 主工具栏中的 Play 工具区域。
	UToolMenu* ToolbarMenu = UToolMenus::Get()->ExtendMenu(
		"LevelEditor.LevelEditorToolBar.PlayToolBar");

	if (!ToolbarMenu)
	{
		UE_LOG(LogCGRenderManager, Error, TEXT("[CGRenderManager] Could not extend PlayToolBar"));
		return;
	}

	FToolMenuSection& Section = ToolbarMenu->FindOrAddSection("CGRenderManager");
	// 2.3.13 · 方案 C：用自绘按钮替代引擎原生 SlimToolBar 按钮（位置、文本、提示、点击行为都不变）。
	Section.AddEntry(FToolMenuEntry::InitWidget(
		"CGRenderManager_Open",
		SNew(SCGToolbarButton)
			.OnClicked(FSimpleDelegate::CreateRaw(this, &FCGRenderManagerModule::PluginButtonClicked)),
		LOCTEXT("ToolbarButtonLabel", "CG Render Manager"),
		false,
		true,
		true,
		LOCTEXT("ToolbarButtonTooltip", "打开 CG影视渲染分层管理工具")
	));

	UE_LOG(LogCGRenderManager, Display, TEXT("[CGRenderManager] Toolbar button registered"));
}

void FCGRenderManagerModule::PluginButtonClicked()
{
	FGlobalTabmanager::Get()->TryInvokeTab(CGRenderManagerTabName);
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FCGRenderManagerModule, CGRenderManager)
