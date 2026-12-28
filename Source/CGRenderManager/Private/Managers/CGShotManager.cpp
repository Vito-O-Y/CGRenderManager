#include "Managers/CGShotManager.h"

#include "CGShotStore.h"

bool FCGShotManager::Load(TArray<TSharedPtr<FCGRenderManagerShot>>& InOutShots)
{
	return FCGShotStore::LoadShots(InOutShots);
}

bool FCGShotManager::Save(const TArray<TSharedPtr<FCGRenderManagerShot>>& Shots)
{
	return FCGShotStore::SaveShots(Shots);
}

TSharedPtr<FCGRenderManagerShot> FCGShotManager::CreateShot(TArray<TSharedPtr<FCGRenderManagerShot>>& InOutShots)
{
	int32 Suffix = 1;
	FString Candidate;
	bool bExists = true;
	while (bExists)
	{
		Candidate = FString::Printf(TEXT("Shot%03d"), Suffix++);
		bExists = InOutShots.ContainsByPredicate([&Candidate](const TSharedPtr<FCGRenderManagerShot>& Existing)
		{
			return Existing.IsValid() && Existing->ShotNumber.Equals(Candidate, ESearchCase::IgnoreCase);
		});
	}

	TSharedPtr<FCGRenderManagerShot> NewShot = MakeShared<FCGRenderManagerShot>();
	NewShot->ShotNumber = Candidate;
	NewShot->StartFrame = 0;
	NewShot->EndFrame = 100;
	NewShot->Keyframes = TEXT("");
	InOutShots.Add(NewShot);
	return NewShot;
}

bool FCGShotManager::RemoveShot(TArray<TSharedPtr<FCGRenderManagerShot>>& InOutShots, const TSharedPtr<FCGRenderManagerShot>& Shot)
{
	return Shot.IsValid() && InOutShots.Remove(Shot) > 0;
}
