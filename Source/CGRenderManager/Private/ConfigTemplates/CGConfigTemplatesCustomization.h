#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

/** 「配置模板」细节面板的自定义布局。 */
class FCGConfigTemplatesCustomization : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();

	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;
};
