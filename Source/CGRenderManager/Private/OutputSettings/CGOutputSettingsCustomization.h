#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

/** 「输出」细节面板的自定义布局。 */
class FCGOutputSettingsCustomization : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();

	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;
};
