#pragma once

#include "CoreMinimal.h"

/**
 * 镜头数据。
 * 与 V0.2.1 参考实现保持一致：纯 C++ 结构体，由 FCGShotStore 直接做 JSON 序列化。
 * bUseKeyframes 为 true 时使用 Keyframes 列表，否则使用 StartFrame/EndFrame 区间。
 */
/** 帧段模式。 */
enum class ECGFrameMode : uint8
{
	/** 默认：不修改 Job 输出帧，跟随 Sequencer 帧段。 */
	Default = 0,
	/** 自定义起始帧/结束帧。 */
	CustomRange = 1,
	/** 自定义关键帧：起帧=关键帧，止帧=关键帧+1。 */
	Keyframe = 2,
};

struct FCGRenderManagerShot
{
	FString ShotNumber;
	int32 StartFrame = 0;
	int32 EndFrame = 100;
	FString Keyframes;
	bool bUseKeyframes = false;
	/** 帧段模式（默认 / 自定义起止帧 / 自定义关键帧）。 */
	ECGFrameMode FrameMode = ECGFrameMode::Default;
	/** 镜头级渲染开关，优先级高于小队列开关；关闭后该镜头下所有小队列都不渲染。 */
	bool bEnabled = true;
};
