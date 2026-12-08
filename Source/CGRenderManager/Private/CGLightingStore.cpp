#include "CGLightingStore.h"
#include "CGEditorHelpers.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "JsonObjectConverter.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

FString FCGLightingStore::GetPath()
{
	return FPaths::Combine(FPaths::ProjectConfigDir(), TEXT("CGRenderManager"), TEXT("LightingData.json"));
}

bool FCGLightingStore::Load(TMap<FString, TArray<FCGSmallQueue>>& OutQueuesByShot)
{
	OutQueuesByShot.Reset();

	const FString FilePath = GetPath();
	FString JsonText;
	if (!FFileHelper::LoadFileToString(JsonText, *FilePath))
	{
		return false;
	}

	TSharedPtr<FJsonObject> RootObject;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, RootObject) || !RootObject.IsValid())
	{
		UE_LOG(LogCGRenderManager, Error, TEXT("[CGRenderManager] 无法解析灯光拆解数据: %s"), *FilePath);
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* ShotArray = nullptr;
	if (!RootObject->TryGetArrayField(TEXT("shots"), ShotArray) || !ShotArray)
	{
		return false;
	}

	for (const TSharedPtr<FJsonValue>& ShotValue : *ShotArray)
	{
		const TSharedPtr<FJsonObject> ShotObject = ShotValue.IsValid() ? ShotValue->AsObject() : nullptr;
		if (!ShotObject.IsValid())
		{
			continue;
		}

		const FString ShotNumber = ShotObject->GetStringField(TEXT("shotNumber"));
		if (ShotNumber.IsEmpty())
		{
			continue;
		}

		TArray<FCGSmallQueue> Queues;
		const TArray<TSharedPtr<FJsonValue>>* QueueArray = nullptr;
		if (ShotObject->TryGetArrayField(TEXT("queues"), QueueArray) && QueueArray)
		{
			for (const TSharedPtr<FJsonValue>& QueueValue : *QueueArray)
			{
				const TSharedPtr<FJsonObject> QueueObject = QueueValue.IsValid() ? QueueValue->AsObject() : nullptr;
				if (!QueueObject.IsValid())
				{
					continue;
				}

				FCGSmallQueue Queue;
				FJsonObjectConverter::JsonObjectToUStruct(QueueObject.ToSharedRef(), FCGSmallQueue::StaticStruct(), &Queue);
				Queues.Add(Queue);
			}
		}

		OutQueuesByShot.Add(ShotNumber, Queues);
	}

	return true;
}

bool FCGLightingStore::Save(const TMap<FString, TArray<FCGSmallQueue>>& QueuesByShot)
{
	TSharedRef<FJsonObject> RootObject = MakeShared<FJsonObject>();
	TArray<TSharedPtr<FJsonValue>> ShotArray;

	for (const TPair<FString, TArray<FCGSmallQueue>>& Pair : QueuesByShot)
	{
		TSharedRef<FJsonObject> ShotObject = MakeShared<FJsonObject>();
		ShotObject->SetStringField(TEXT("shotNumber"), Pair.Key);

		TArray<TSharedPtr<FJsonValue>> QueueArray;
		for (const FCGSmallQueue& Queue : Pair.Value)
		{
			TSharedRef<FJsonObject> QueueObject = MakeShared<FJsonObject>();
			FJsonObjectConverter::UStructToJsonObject(FCGSmallQueue::StaticStruct(), &Queue, QueueObject);
			QueueArray.Add(MakeShared<FJsonValueObject>(QueueObject));
		}
		ShotObject->SetArrayField(TEXT("queues"), QueueArray);

		ShotArray.Add(MakeShared<FJsonValueObject>(ShotObject));
	}

	RootObject->SetArrayField(TEXT("shots"), ShotArray);

	FString JsonText;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonText);
	RootObject->SetNumberField(TEXT("schemaVersion"), 2);
	if (!FJsonSerializer::Serialize(RootObject, Writer))
	{
		UE_LOG(LogCGRenderManager, Error, TEXT("[CGRenderManager] 灯光拆解数据序列化失败。"));
		return false;
	}

	const FString FilePath = GetPath();
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), true);
	const bool bSaved = FFileHelper::SaveStringToFile(JsonText, *FilePath);
	if (!bSaved)
	{
		UE_LOG(LogCGRenderManager, Error, TEXT("[CGRenderManager] 灯光拆解数据保存失败: %s"), *FilePath);
	}
	return bSaved;
}
