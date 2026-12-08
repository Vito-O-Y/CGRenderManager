#pragma once

#include "CoreMinimal.h"
#include "CGRenderSettingsData.h"

/**
 * 渲染参数的 JSON 持久化。
 * 路径：<Project>/Config/CGRenderManager/RenderSettings.json
 */
class FCGRenderSettingsStore
{
public:
	static FString GetPath();

	/** 加载渲染参数；文件缺失或损坏时回退到默认三模板。 */
	static bool Load(FCGRenderSettings& OutSettings);

	static bool Save(const FCGRenderSettings& Settings);
};
