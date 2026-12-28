#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

class UCGOutputSettingsObject;
class SWidget;

/** 「输出」细节面板的自定义布局。 */
class FCGOutputSettingsCustomization : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();
	/** Dark Studio 原生 Slate 输出面板；直接绑定现有设置对象，不依赖 DetailsView。 */
	static TSharedRef<SWidget> MakeWidget(UCGOutputSettingsObject* SettingsObject);

	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;
};
