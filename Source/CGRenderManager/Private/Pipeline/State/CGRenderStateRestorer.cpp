#include "CGRenderStateRestorer.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/LevelStreaming.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"

void FCGRenderStateRestorer::CaptureActor(FCGRenderStateSnapshot& Snapshot, AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return;
	}
	const bool bAlreadyCaptured = Snapshot.Actors.ContainsByPredicate(
		[Actor](const FCGActorVisibilitySnapshot& State) { return State.Actor.Get() == Actor; });
	if (!bAlreadyCaptured)
	{
		FCGActorVisibilitySnapshot State;
		State.Actor = Actor;
		State.bWasHidden = Actor->IsHidden();
		Snapshot.Actors.Add(State);
		if (!Snapshot.World.IsValid())
		{
			Snapshot.World = Actor->GetWorld();
		}
	}
}

int32 FCGRenderStateRestorer::RestoreActors(FCGRenderStateSnapshot& Snapshot)
{
	int32 Restored = 0;
	for (const FCGActorVisibilitySnapshot& State : Snapshot.Actors)
	{
		if (AActor* Actor = State.Actor.Get())
		{
			UWorld* World = Actor->GetWorld();
			if (World && !World->bIsTearingDown)
			{
				Actor->SetActorHiddenInGame(State.bWasHidden);
				++Restored;
			}
		}
	}
	Snapshot.ResetActorStates();
	return Restored;
}

void FCGRenderStateRestorer::CaptureComponent(FCGRenderStateSnapshot& Snapshot, UPrimitiveComponent* Component)
{
	if (!IsValid(Component))
	{
		return;
	}
	const bool bAlreadyCaptured = Snapshot.Components.ContainsByPredicate(
		[Component](const FCGComponentVisibilitySnapshot& State) { return State.Component.Get() == Component; });
	if (!bAlreadyCaptured)
	{
		FCGComponentVisibilitySnapshot State;
		State.Component = Component;
		State.bWasVisible = Component->GetVisibleFlag();
		State.bCastShadow = Component->CastShadow;
		State.bCastHiddenShadow = Component->bCastHiddenShadow;
		State.bHoldout = Component->bHoldout;
		Snapshot.Components.Add(State);
		if (!Snapshot.World.IsValid())
		{
			Snapshot.World = Component->GetWorld();
		}
	}
}

int32 FCGRenderStateRestorer::RestoreComponents(FCGRenderStateSnapshot& Snapshot)
{
	int32 Restored = 0;
	for (const FCGComponentVisibilitySnapshot& State : Snapshot.Components)
	{
		if (UPrimitiveComponent* Component = State.Component.Get())
		{
			UWorld* World = Component->GetWorld();
			if (World && !World->bIsTearingDown)
			{
				Component->SetVisibility(State.bWasVisible, false);
				Component->SetCastShadow(State.bCastShadow);
				Component->SetCastHiddenShadow(State.bCastHiddenShadow);
				Component->SetHoldout(State.bHoldout);
				Component->MarkRenderStateDirty();
				++Restored;
			}
		}
	}
	Snapshot.ResetComponentStates();
	return Restored;
}

void FCGRenderStateRestorer::CaptureStreamingLevels(FCGRenderStateSnapshot& Snapshot, UWorld* World)
{
	Snapshot.ResetStreamingStates();
	Snapshot.World = World;
	if (!World || !World->IsPlayInEditor())
	{
		return;
	}
	for (ULevelStreaming* Level : World->GetStreamingLevels())
	{
		if (!Level)
		{
			continue;
		}
		FCGStreamingLevelSnapshot State;
		State.StreamingLevel = Level;
		State.bShouldBeLoaded = Level->ShouldBeLoaded();
		State.bShouldBeVisible = Level->GetShouldBeVisibleFlag();
		Snapshot.StreamingLevels.Add(State);
	}
}

void FCGRenderStateRestorer::TrackCreatedStreamingLevel(FCGRenderStateSnapshot& Snapshot, ULevelStreaming* StreamingLevel)
{
	if (!IsValid(StreamingLevel))
	{
		return;
	}
	const bool bAlreadyTracked = Snapshot.CreatedStreamingLevels.ContainsByPredicate(
		[StreamingLevel](const TObjectPtr<ULevelStreaming>& Existing) { return Existing.Get() == StreamingLevel; });
	if (!bAlreadyTracked)
	{
		Snapshot.CreatedStreamingLevels.Add(StreamingLevel);
	}
}

int32 FCGRenderStateRestorer::RestoreStreamingLevels(FCGRenderStateSnapshot& Snapshot)
{
	UWorld* World = Snapshot.World.Get();
	if (!World || World->bIsTearingDown)
	{
		Snapshot.ResetStreamingStates();
		Snapshot.World.Reset();
		return 0;
	}

	// First request unload of plugin-created replacement/fallback levels, then flush before removing them.
	bool bNeedsFlush = false;
	for (const TObjectPtr<ULevelStreaming>& CreatedObject : Snapshot.CreatedStreamingLevels)
	{
		ULevelStreaming* Created = CreatedObject.Get();
		if (Created && World->GetStreamingLevels().Contains(Created))
		{
			Created->SetShouldBeVisible(false);
			Created->SetShouldBeLoaded(false);
			bNeedsFlush = true;
		}
	}
	if (bNeedsFlush)
	{
		World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
	}
	for (const TObjectPtr<ULevelStreaming>& CreatedObject : Snapshot.CreatedStreamingLevels)
	{
		ULevelStreaming* Created = CreatedObject.Get();
		if (Created && World->GetStreamingLevels().Contains(Created))
		{
			World->RemoveStreamingLevel(Created);
		}
	}

	int32 Restored = 0;
	for (const FCGStreamingLevelSnapshot& State : Snapshot.StreamingLevels)
	{
		ULevelStreaming* Original = State.StreamingLevel.Get();
		if (!Original)
		{
			continue;
		}
		if (!World->GetStreamingLevels().Contains(Original))
		{
			World->AddStreamingLevel(Original);
		}
		Original->SetShouldBeLoaded(State.bShouldBeLoaded);
		Original->SetShouldBeVisible(State.bShouldBeVisible);
		++Restored;
	}
	World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
	Snapshot.ResetStreamingStates();
	Snapshot.World.Reset();
	return Restored;
}

void FCGRenderStateRestorer::CaptureMPCScalar(FCGRenderStateSnapshot& Snapshot, UWorld* World,
	UMaterialParameterCollection* Collection, FName ParameterName)
{
	if (!World || !Collection || ParameterName.IsNone())
	{
		return;
	}
	const bool bAlreadyCaptured = Snapshot.MPCScalars.ContainsByPredicate(
		[ParameterName](const FCGMPCScalarSnapshot& State) { return State.ParameterName == ParameterName; });
	if (!bAlreadyCaptured)
	{
		FCGMPCScalarSnapshot State;
		State.ParameterName = ParameterName;
		State.Value = UKismetMaterialLibrary::GetScalarParameterValue(World, Collection, ParameterName);
		Snapshot.MPCScalars.Add(State);
		Snapshot.World = World;
		Snapshot.Collection = Collection;
	}
}

int32 FCGRenderStateRestorer::RestoreMPCScalars(FCGRenderStateSnapshot& Snapshot)
{
	UWorld* World = Snapshot.World.Get();
	UMaterialParameterCollection* Collection = Snapshot.Collection.Get();
	int32 Restored = 0;
	if (World && Collection && !World->bIsTearingDown)
	{
		for (const FCGMPCScalarSnapshot& State : Snapshot.MPCScalars)
		{
			UKismetMaterialLibrary::SetScalarParameterValue(World, Collection, State.ParameterName, State.Value);
			++Restored;
		}
	}
	Snapshot.ResetMPCStates();
	Snapshot.World.Reset();
	return Restored;
}
