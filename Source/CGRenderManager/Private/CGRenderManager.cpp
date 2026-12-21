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
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

DEFINE_LOG_CATEGORY(LogCGRenderManager);

#define LOCTEXT_NAMESPACE "FCGRenderManagerModule"

const FName FCGRenderManagerModule::CGRenderManagerTabName(TEXT("CGRenderManager_MainTab"));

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
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Cinematics"));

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
	Section.AddEntry(FToolMenuEntry::InitToolBarButton(
		"CGRenderManager_Open",
		FUIAction(FExecuteAction::CreateRaw(this, &FCGRenderManagerModule::PluginButtonClicked)),
		LOCTEXT("ToolbarButtonLabel", "CG Render Manager"),
		LOCTEXT("ToolbarButtonTooltip", "打开 CG影视渲染分层管理工具"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Cinematics")
	));

	UE_LOG(LogCGRenderManager, Display, TEXT("[CGRenderManager] Toolbar button registered"));
}

void FCGRenderManagerModule::PluginButtonClicked()
{
	FGlobalTabmanager::Get()->TryInvokeTab(CGRenderManagerTabName);
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FCGRenderManagerModule, CGRenderManager)
