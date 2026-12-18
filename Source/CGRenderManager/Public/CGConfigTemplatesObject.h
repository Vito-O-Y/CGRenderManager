#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "CGConfigTemplatesObject.generated.h"

class UMoviePipelinePrimaryConfig;

/**
 * 「配置模板」细节面板的数据对象。
 * 四个 TSoftObjectPtr 属性即四个 MoviePipelinePrimaryConfig 资产选择器。
 */
UCLASS()
class CGRENDERMANAGER_API UCGConfigTemplatesObject : public UObject
{
	GENERATED_BODY()

public:
	/** 自定义细节行修改后通知面板保存。 */
	TFunction<void()> OnChanged;

	void NotifyChanged()
	{
		if (OnChanged)
		{
			OnChanged();
		}
	}

	UPROPERTY(EditAnywhere, Category = "Templates", meta = (DisplayName = "Lumen"))
	TSoftObjectPtr<UMoviePipelinePrimaryConfig> LumenConfig;

	UPROPERTY(EditAnywhere, Category = "Templates", meta = (DisplayName = "路径追踪"))
	TSoftObjectPtr<UMoviePipelinePrimaryConfig> PathTracingConfig;

	UPROPERTY(EditAnywhere, Category = "Templates", meta = (DisplayName = "AOV"))
	TSoftObjectPtr<UMoviePipelinePrimaryConfig> AOVConfig;

	UPROPERTY(EditAnywhere, Category = "Templates", meta = (DisplayName = "ID"))
	TSoftObjectPtr<UMoviePipelinePrimaryConfig> IDConfig;
};
