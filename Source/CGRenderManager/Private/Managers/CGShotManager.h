#pragma once

#include "CoreMinimal.h"
#include "CGShotData.h"

/**
 * 镜头领域操作层。
 * 负责镜头集合的加载、保存、新建与移除；不依赖 Slate，也不负责页面刷新。
 */
class FCGShotManager final
{
public:
	static bool Load(TArray<TSharedPtr<FCGRenderManagerShot>>& InOutShots);
	static bool Save(const TArray<TSharedPtr<FCGRenderManagerShot>>& Shots);
	static TSharedPtr<FCGRenderManagerShot> CreateShot(TArray<TSharedPtr<FCGRenderManagerShot>>& InOutShots);
	static bool RemoveShot(TArray<TSharedPtr<FCGRenderManagerShot>>& InOutShots, const TSharedPtr<FCGRenderManagerShot>& Shot);
};
