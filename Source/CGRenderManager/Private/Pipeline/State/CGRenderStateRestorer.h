#pragma once

#include "CoreMinimal.h"
#include "CGRenderStateSnapshot.h"

class AActor;
class ULevelStreaming;
class UMaterialParameterCollection;
class UPrimitiveComponent;
class UWorld;

/** Shared capture/restore primitives used by the four MRQ isolation settings. */
class FCGRenderStateRestorer
{
public:
	static void CaptureActor(FCGRenderStateSnapshot& Snapshot, AActor* Actor);
	static int32 RestoreActors(FCGRenderStateSnapshot& Snapshot);

	static void CaptureComponent(FCGRenderStateSnapshot& Snapshot, UPrimitiveComponent* Component);
	static int32 RestoreComponents(FCGRenderStateSnapshot& Snapshot);

	static void CaptureStreamingLevels(FCGRenderStateSnapshot& Snapshot, UWorld* World);
	static void TrackCreatedStreamingLevel(FCGRenderStateSnapshot& Snapshot, ULevelStreaming* StreamingLevel);
	static int32 RestoreStreamingLevels(FCGRenderStateSnapshot& Snapshot);

	static void CaptureMPCScalar(FCGRenderStateSnapshot& Snapshot, UWorld* World,
		UMaterialParameterCollection* Collection, FName ParameterName);
	static int32 RestoreMPCScalars(FCGRenderStateSnapshot& Snapshot);
};
