#pragma once

#include "CoreMinimal.h"
#include "CGLightingData.h"
#include "CGRenderSettingsData.h"
#include "CGShotData.h"

/** 预检级别：Warning 阻断提交，Info 只提示并继续提交。 */
enum class ECGPreflightSeverity : uint8
{
	Warning,
	Info
};

/** 「去处理 ›」的落点。 */
enum class ECGPreflightAction : uint8
{
	RenderSettings,
	OutputSettings,
	LightingShots,
	LightingQueues,
	LightingLayers
};

struct FCGPreflightIssue
{
	ECGPreflightSeverity Severity = ECGPreflightSeverity::Warning;
	ECGPreflightAction Action = ECGPreflightAction::RenderSettings;
	FString IssueName;
	FString Detail;
	int32 ShotIndex = INDEX_NONE;
	int32 QueueIndex = INDEX_NONE;
};

struct FCGPreflightReport
{
	TArray<FCGPreflightIssue> Issues;

	int32 GetWarningCount() const;
	int32 GetInfoCount() const;
	bool HasWarnings() const { return GetWarningCount() > 0; }
};

class FCGRenderPreflight
{
public:
	/** 只检查当前任务，不修改 Shots / LightingQueues / RenderSettings，也不触碰 MRQ 队列。 */
	static FCGPreflightReport Run(
		const TArray<TSharedPtr<FCGRenderManagerShot>>& Shots,
		const TMap<FString, TArray<FCGSmallQueue>>& LightingQueues,
		const FCGRenderSettings& Settings);
};
