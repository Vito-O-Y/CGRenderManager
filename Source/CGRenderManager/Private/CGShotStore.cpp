#include "CGShotStore.h"
#include "CGEditorHelpers.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

FString FCGShotStore::GetShotDataPath()
{
	return FPaths::Combine(FPaths::ProjectConfigDir(), TEXT("CGRenderManager"), TEXT("ShotData.json"));
}

bool FCGShotStore::LoadShots(TArray<TSharedPtr<FCGRenderManagerShot>>& OutShots)
{
	OutShots.Reset();

	const FString FilePath = GetShotDataPath();
	FString JsonText;
	if (!FFileHelper::LoadFileToString(JsonText, *FilePath))
	{
		// 文件不存在属于首次使用，不视为错误。
		return false;
	}

	TSharedPtr<FJsonObject> RootObject;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, RootObject) || !RootObject.IsValid())
	{
		UE_LOG(LogCGRenderManager, Error, TEXT("[CGRenderManager] 无法解析镜头数据: %s"), *FilePath);
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* ShotArray = nullptr;
	if (!RootObject->TryGetArrayField(TEXT("shots"), ShotArray) || !ShotArray)
	{
		return false;
	}

	int32 SchemaVersion = 1;
	RootObject->TryGetNumberField(TEXT("schemaVersion"), SchemaVersion);
	if (SchemaVersion > 2)
	{
		UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 镜头数据版本 %d 高于当前支持的 2，按兼容模式读取。"), SchemaVersion);
	}

	for (const TSharedPtr<FJsonValue>& Value : *ShotArray)
	{
		const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
		if (!Object.IsValid())
		{
			continue;
		}

		TSharedPtr<FCGRenderManagerShot> Shot = MakeShared<FCGRenderManagerShot>();
		Shot->ShotNumber = Object->GetStringField(TEXT("shotNumber"));
		Shot->StartFrame = static_cast<int32>(Object->GetNumberField(TEXT("startFrame")));
		Shot->EndFrame = static_cast<int32>(Object->GetNumberField(TEXT("endFrame")));
		Object->TryGetStringField(TEXT("keyframes"), Shot->Keyframes);
		Object->TryGetBoolField(TEXT("useKeyframes"), Shot->bUseKeyframes);
		int32 FrameModeValue = Shot->bUseKeyframes ? 2 : 0;
		Object->TryGetNumberField(TEXT("frameMode"), FrameModeValue);
		Shot->FrameMode = static_cast<ECGFrameMode>(FMath::Clamp(FrameModeValue, 0, 2));
		Shot->bEnabled = true;
		Object->TryGetBoolField(TEXT("enabled"), Shot->bEnabled);

		// 兼容旧版本自动生成的 SH### 编号。
		if (Shot->ShotNumber.StartsWith(TEXT("SH"), ESearchCase::IgnoreCase))
		{
			const FString NumericSuffix = Shot->ShotNumber.Mid(2);
			bool bDigitsOnly = !NumericSuffix.IsEmpty();
			for (const TCHAR Character : NumericSuffix)
			{
				if (!FChar::IsDigit(Character))
				{
					bDigitsOnly = false;
					break;
				}
			}
			if (bDigitsOnly)
			{
				Shot->ShotNumber = TEXT("Shot") + NumericSuffix;
			}
		}

		if (!Shot->ShotNumber.IsEmpty())
		{
			// 数据校验：起止帧顺序、编号去空白。
			Shot->ShotNumber.TrimStartAndEndInline();
			if (Shot->StartFrame > Shot->EndFrame)
			{
				Swap(Shot->StartFrame, Shot->EndFrame);
			}
			OutShots.Add(Shot);
		}
	}

	return true;
}

bool FCGShotStore::SaveShots(const TArray<TSharedPtr<FCGRenderManagerShot>>& Shots)
{
	TSharedRef<FJsonObject> RootObject = MakeShared<FJsonObject>();
	TArray<TSharedPtr<FJsonValue>> ShotArray;

	for (const TSharedPtr<FCGRenderManagerShot>& Shot : Shots)
	{
		if (!Shot.IsValid())
		{
			continue;
		}

		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("shotNumber"), Shot->ShotNumber);
		Object->SetNumberField(TEXT("startFrame"), Shot->StartFrame);
		Object->SetNumberField(TEXT("endFrame"), Shot->EndFrame);
		Object->SetStringField(TEXT("keyframes"), Shot->Keyframes);
		Object->SetBoolField(TEXT("useKeyframes"), Shot->bUseKeyframes);
		Object->SetNumberField(TEXT("frameMode"), static_cast<int32>(Shot->FrameMode));
		Object->SetBoolField(TEXT("enabled"), Shot->bEnabled);
		ShotArray.Add(MakeShared<FJsonValueObject>(Object.ToSharedPtr()));
	}

	RootObject->SetArrayField(TEXT("shots"), ShotArray);
	RootObject->SetNumberField(TEXT("schemaVersion"), 2);

	FString JsonText;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonText);
	if (!FJsonSerializer::Serialize(RootObject, Writer))
	{
		UE_LOG(LogCGRenderManager, Error, TEXT("[CGRenderManager] 镜头数据序列化失败。"));
		return false;
	}

	const FString FilePath = GetShotDataPath();
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), true);
	const bool bSaved = FFileHelper::SaveStringToFile(JsonText, *FilePath);
	if (!bSaved)
	{
		UE_LOG(LogCGRenderManager, Error, TEXT("[CGRenderManager] 镜头数据保存失败: %s"), *FilePath);
	}
	return bSaved;
}
