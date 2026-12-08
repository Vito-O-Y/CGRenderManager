#include "CGUIState.h"

#include "CGEditorHelpers.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace
{
	/** 面板标题 -> 是否展开。只在内存里做缓存，首次访问才读文件。 */
	TMap<FString, bool> GAreaExpanded;
	bool bStateLoaded = false;

	void EnsureLoaded()
	{
		if (bStateLoaded)
		{
			return;
		}
		bStateLoaded = true;

		FString JsonText;
		if (!FFileHelper::LoadFileToString(JsonText, *CGUIState::GetPath()))
		{
			// 首次使用没有文件，全部按默认状态处理。
			return;
		}

		TSharedPtr<FJsonObject> RootObject;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
		if (!FJsonSerializer::Deserialize(Reader, RootObject) || !RootObject.IsValid())
		{
			UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] UIState.json 解析失败，面板展开状态使用默认值。"));
			return;
		}

		const TSharedPtr<FJsonObject>* AreaObject = nullptr;
		if (RootObject->TryGetObjectField(TEXT("lightingExpanded"), AreaObject) && AreaObject && AreaObject->IsValid())
		{
			for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : (*AreaObject)->Values)
			{
				if (Pair.Value.IsValid() && Pair.Value->Type == EJson::Boolean)
				{
					GAreaExpanded.Add(Pair.Key, Pair.Value->AsBool());
				}
			}
		}
	}

	void SaveAll()
	{
		TSharedRef<FJsonObject> RootObject = MakeShared<FJsonObject>();
		TSharedRef<FJsonObject> AreaObject = MakeShared<FJsonObject>();
		for (const TPair<FString, bool>& Pair : GAreaExpanded)
		{
			AreaObject->SetBoolField(Pair.Key, Pair.Value);
		}
		RootObject->SetObjectField(TEXT("lightingExpanded"), AreaObject);

		FString JsonText;
		const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonText);
		if (!FJsonSerializer::Serialize(RootObject, Writer))
		{
			UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] UIState.json 序列化失败。"));
			return;
		}

		const FString FilePath = CGUIState::GetPath();
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), true);
		if (!FFileHelper::SaveStringToFile(JsonText, *FilePath))
		{
			UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] UIState.json 保存失败: %s"), *FilePath);
		}
	}
}

bool CGUIState::IsLightingAreaExpanded(const FString& AreaKey, bool bDefaultExpanded)
{
	EnsureLoaded();
	if (const bool* bFound = GAreaExpanded.Find(AreaKey))
	{
		return *bFound;
	}
	return bDefaultExpanded;
}

void CGUIState::SetLightingAreaExpanded(const FString& AreaKey, bool bExpanded)
{
	EnsureLoaded();
	if (const bool* bExisting = GAreaExpanded.Find(AreaKey); bExisting && *bExisting == bExpanded)
	{
		return;
	}
	GAreaExpanded.Add(AreaKey, bExpanded);
	SaveAll();
}

FString CGUIState::GetPath()
{
	return FPaths::Combine(FPaths::ProjectConfigDir(), TEXT("CGRenderManager"), TEXT("UIState.json"));
}
