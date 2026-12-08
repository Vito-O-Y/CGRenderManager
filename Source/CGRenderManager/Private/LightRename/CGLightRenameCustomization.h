#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

/**
 * 「灯光改名」命名组合的细节面板定制：
 * 把 Naming 类别显示为「命名组合」，并在末尾追加一行命名示例。
 */
class FCGLightRenameCustomization : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();

	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;
};
