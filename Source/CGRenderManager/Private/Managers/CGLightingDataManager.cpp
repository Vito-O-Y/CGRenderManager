#include "Managers/CGLightingDataManager.h"

#include "CGLightingStore.h"
#include "CGLightingUtils.h"

bool FCGLightingDataManager::Load(TMap<FString, TArray<FCGSmallQueue>>& InOutQueuesByShot)
{
	const bool bLoaded = FCGLightingStore::Load(InOutQueuesByShot);
	for (TPair<FString, TArray<FCGSmallQueue>>& Pair : InOutQueuesByShot)
	{
		for (FCGSmallQueue& Queue : Pair.Value)
		{
			EnsureSpecialLightFolders(Queue.LightFolders, Queue.EmissiveChannels);
		}
	}
	return bLoaded;
}

bool FCGLightingDataManager::Save(const TMap<FString, TArray<FCGSmallQueue>>& QueuesByShot)
{
	return FCGLightingStore::Save(QueuesByShot);
}

void FCGLightingDataManager::RemoveShotQueues(TMap<FString, TArray<FCGSmallQueue>>& InOutQueuesByShot, const FString& ShotNumber)
{
	InOutQueuesByShot.Remove(ShotNumber);
}

int32 FCGLightingDataManager::AddQueue(TMap<FString, TArray<FCGSmallQueue>>& InOutQueuesByShot, const FString& ShotNumber)
{
	TArray<FCGSmallQueue>& Queues = InOutQueuesByShot.FindOrAdd(ShotNumber);
	FCGSmallQueue NewQueue;
	NewQueue.QueueName = FString();
	EnsureSpecialLightFolders(NewQueue.LightFolders, NewQueue.EmissiveChannels);
	return Queues.Add(MoveTemp(NewQueue));
}

bool FCGLightingDataManager::RemoveQueue(TMap<FString, TArray<FCGSmallQueue>>& InOutQueuesByShot, const FString& ShotNumber, int32 QueueIndex, int32& OutSelectedIndex)
{
	OutSelectedIndex = INDEX_NONE;
	TArray<FCGSmallQueue>* Queues = InOutQueuesByShot.Find(ShotNumber);
	if (!Queues || !Queues->IsValidIndex(QueueIndex))
	{
		return false;
	}
	Queues->RemoveAt(QueueIndex);
	OutSelectedIndex = Queues->Num() > 0 ? FMath::Min(QueueIndex, Queues->Num() - 1) : INDEX_NONE;
	return true;
}

bool FCGLightingDataManager::CopyQueue(TMap<FString, TArray<FCGSmallQueue>>& InOutQueuesByShot, const FString& ShotNumber, int32 QueueIndex, int32& OutSelectedIndex)
{
	OutSelectedIndex = INDEX_NONE;
	TArray<FCGSmallQueue>* Queues = InOutQueuesByShot.Find(ShotNumber);
	if (!Queues || !Queues->IsValidIndex(QueueIndex))
	{
		return false;
	}
	const FCGSmallQueue Copied = (*Queues)[QueueIndex];
	OutSelectedIndex = Queues->Insert(Copied, QueueIndex + 1);
	return true;
}

int32 FCGLightingDataManager::MoveQueue(TMap<FString, TArray<FCGSmallQueue>>& InOutQueuesByShot, const FString& ShotNumber, int32 FromIndex, int32 ToIndex)
{
	TArray<FCGSmallQueue>* Queues = InOutQueuesByShot.Find(ShotNumber);
	if (!Queues || !Queues->IsValidIndex(FromIndex) || FromIndex == ToIndex)
	{
		return INDEX_NONE;
	}
	FCGSmallQueue Moved = (*Queues)[FromIndex];
	Queues->RemoveAt(FromIndex);
	ToIndex = FMath::Clamp(ToIndex, 0, Queues->Num());
	Queues->Insert(MoveTemp(Moved), ToIndex);
	return ToIndex;
}
