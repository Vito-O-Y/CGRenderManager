#pragma once

#include "Modules/ModuleManager.h"

class FCGRenderManagerModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenus();
	void PluginButtonClicked();

private:
	FDelegateHandle StartupCallbackHandle;
	static const FName CGRenderManagerTabName;
};
