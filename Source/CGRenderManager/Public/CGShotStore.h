#pragma once

#include "CoreMinimal.h"
#include "CGShotData.h"

/**
 * 镜头数据的项目级 JSON 持久化。
 * 路径：<Project>/Config/CGRenderManager/ShotData.json（随项目版本控制，不写入全局用户目录）。
 */
class FCGShotStore
{
public:
	/** 返回镜头数据文件路径。 */
	static FString GetShotDataPath();

	/** 从 JSON 加载镜头；文件不存在时返回 false（视为首次使用，不算错误）。 */
	static bool LoadShots(TArray<TSharedPtr<FCGRenderManagerShot>>& OutShots);

	/** 将镜头写入 JSON，并自动创建目录。 */
	static bool SaveShots(const TArray<TSharedPtr<FCGRenderManagerShot>>& Shots);
};
