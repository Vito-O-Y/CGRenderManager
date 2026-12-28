#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

class UCGLightRenameObject;
class SWidget;

/**
 * 「灯光改名」命名组合的细节面板定制：
 * 把 Naming 类别显示为「命名组合」，并在末尾追加一行命名示例。
 */
class FCGLightRenameCustomization : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();
	/** Dark Studio 原生 Slate 的「命名组合」面板；直接绑定现有对象，排布对齐渲染参数 → 全局输出设置的「文件名组合」。 */
	static TSharedRef<SWidget> MakeWidget(UCGLightRenameObject* RenameObject);

	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;
};
