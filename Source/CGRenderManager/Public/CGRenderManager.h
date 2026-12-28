#pragma once

#include "Modules/ModuleManager.h"

class FCGRenderManagerModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	// 主工具栏入口按钮用它判断插件面板是否已在前台（CGRenderManager.cpp 的 SCGToolbarButton）。
	static const FName CGRenderManagerTabName;

private:
	void RegisterMenus();
	void PluginButtonClicked();

private:
	FDelegateHandle StartupCallbackHandle;
};
