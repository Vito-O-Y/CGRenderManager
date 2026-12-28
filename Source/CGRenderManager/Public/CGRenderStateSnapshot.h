#pragma once

#include "CoreMinimal.h"
#include "CGRenderStateSnapshot.generated.h"

class AActor;
class ULevelStreaming;
class UMaterialParameterCollection;
class UPrimitiveComponent;
class UWorld;

/** Original actor visibility captured before the isolation setting mutates it. */
USTRUCT()
struct CGRENDERMANAGER_API FCGActorVisibilitySnapshot
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> Actor;

	UPROPERTY(Transient)
	bool bWasHidden = false;
};

/** Original primitive component render flags captured before character isolation. */
USTRUCT()
struct CGRENDERMANAGER_API FCGComponentVisibilitySnapshot
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TWeakObjectPtr<UPrimitiveComponent> Component;

	UPROPERTY(Transient)
	bool bWasVisible = true;

	UPROPERTY(Transient)
	bool bCastShadow = true;

	UPROPERTY(Transient)
	bool bCastHiddenShadow = false;

	UPROPERTY(Transient)
	bool bHoldout = false;
};

/** Original streaming object and load/visibility flags. The strong reference keeps replaced objects alive. */
USTRUCT()
struct CGRENDERMANAGER_API FCGStreamingLevelSnapshot
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<ULevelStreaming> StreamingLevel = nullptr;

	UPROPERTY(Transient)
	bool bShouldBeLoaded = false;

	UPROPERTY(Transient)
	bool bShouldBeVisible = false;
};

/** Original runtime MPC scalar value. */
USTRUCT()
struct CGRENDERMANAGER_API FCGMPCScalarSnapshot
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	FName ParameterName;

	UPROPERTY(Transient)
	float Value = 0.0f;
};

/** Per-setting snapshot container. Each MRQ setting owns its own snapshot to avoid ordering dependencies. */
USTRUCT()
struct CGRENDERMANAGER_API FCGRenderStateSnapshot
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TWeakObjectPtr<UWorld> World;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialParameterCollection> Collection = nullptr;

	UPROPERTY(Transient)
	TArray<FCGActorVisibilitySnapshot> Actors;

	UPROPERTY(Transient)
	TArray<FCGComponentVisibilitySnapshot> Components;

	UPROPERTY(Transient)
	TArray<FCGStreamingLevelSnapshot> StreamingLevels;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ULevelStreaming>> CreatedStreamingLevels;

	UPROPERTY(Transient)
	TArray<FCGMPCScalarSnapshot> MPCScalars;

	void ResetActorStates() { Actors.Reset(); }
	void ResetComponentStates() { Components.Reset(); }
	void ResetStreamingStates()
	{
		StreamingLevels.Reset();
		CreatedStreamingLevels.Reset();
	}
	void ResetMPCStates()
	{
		MPCScalars.Reset();
		Collection = nullptr;
	}
	void ResetAll()
	{
		ResetActorStates();
		ResetComponentStates();
		ResetStreamingStates();
		ResetMPCStates();
		World.Reset();
	}
};
