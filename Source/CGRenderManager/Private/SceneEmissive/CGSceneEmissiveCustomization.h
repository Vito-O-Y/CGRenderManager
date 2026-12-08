#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

/** 「场景 / 自发光」细节面板的自定义布局（两个可折叠类别）。 */
class FCGSceneEmissiveCustomization : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();

	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;
};
