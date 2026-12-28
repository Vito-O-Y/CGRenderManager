#pragma once
#include "CoreMinimal.h"
#include "CGRenderSettingsData.h"
#include "CGShotData.h"
#include "CGLightingData.h"
class UMoviePipelinePrimaryConfig;

/** MRQ 配置组装服务。所有输入显式传入，不依赖 Slate 窗口或共享模板实例。 */
class FCGConfigAssembler
{
public:
 static UMoviePipelinePrimaryConfig* MakeJobTemplateConfig(const FCGRenderSettings& Settings, ECGQueueTemplate Template);
 static void ApplyObjectIdTypeSetting(UMoviePipelinePrimaryConfig* Config, ECGAOVIdType IdType);
 static void ApplyIsolationSettings(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder);
 static void ApplyOutputSettings(UMoviePipelinePrimaryConfig* Config, const FCGRenderSettings& Settings, const TSharedPtr<FCGRenderManagerShot>& Shot, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder);
 static void ApplyEmissiveSetting(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder);
 static bool ApplyFogHoldoutSetting(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue, const FCGLightFolderState& LightFolder);
 static void ApplyAccumulatorAlpha(UMoviePipelinePrimaryConfig* Config, const FCGSmallQueue& SmallQueue, bool bFogHoldoutActive = false);
 static FString ResolveBaseOutputDir(const FCGRenderSettings& Settings);
};
