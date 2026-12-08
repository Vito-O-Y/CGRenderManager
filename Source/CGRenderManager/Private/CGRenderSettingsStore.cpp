#include "CGRenderSettingsStore.h"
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
	ECGRenderTemplateType TemplateTypeFromInt(int32 Value)
	{
		if (Value == 1)
		{
			return ECGRenderTemplateType::PathTracing;
		}
		if (Value == 2)
		{
			return ECGRenderTemplateType::AOV;
		}
		return ECGRenderTemplateType::Lumen;
	}

	bool IsNameKeyEnabled(const FCGOutputNamingRule& Naming, const FString& Key)
	{
		if (Key == TEXT("ShotNumber")) { return Naming.bNameShotNumber; }
		if (Key == TEXT("QueueName")) { return Naming.bNameQueueName; }
		if (Key == TEXT("BigFolder")) { return Naming.bNameBigFolder; }
		if (Key == TEXT("SmallFolder")) { return Naming.bNameSmallFolder; }
		if (Key == TEXT("Custom1")) { return Naming.bCustomName1; }
		if (Key == TEXT("Custom2")) { return Naming.bCustomName2; }
		return false;
	}

	void NormalizeNameOrder(FCGOutputNamingRule& Naming)
	{
		// 去掉未启用的项。
		Naming.NameOrder.RemoveAll([&Naming](const FString& Key)
		{
			return !IsNameKeyEnabled(Naming, Key);
		});

		// 补齐启用但缺失的项（按默认顺序）。
		const TCHAR* DefaultOrder[] = { TEXT("ShotNumber"), TEXT("QueueName"), TEXT("BigFolder"), TEXT("SmallFolder"), TEXT("Custom1"), TEXT("Custom2") };
		for (const TCHAR* Key : DefaultOrder)
		{
			if (IsNameKeyEnabled(Naming, Key) && !Naming.NameOrder.Contains(Key))
			{
				Naming.NameOrder.Add(Key);
			}
		}
	}

	void NormalizeSettings(FCGRenderSettings& Settings)
	{
		// Lumen / 路径追踪 / AOV 三种模板按固定顺序补齐，并强制固定显示名。
		TArray<FCGRenderTemplate> Ordered;
		for (int32 TypeIndex = 0; TypeIndex < 3; ++TypeIndex)
		{
			const ECGRenderTemplateType Type = static_cast<ECGRenderTemplateType>(TypeIndex);
			const FCGRenderTemplate* Found = Settings.Templates.FindByPredicate([Type](const FCGRenderTemplate& Candidate)
			{
				return Candidate.Type == Type;
			});

			const FCGRenderTemplate Default = MakeDefaultRenderTemplate(Type);
			FCGRenderTemplate Template = Found ? *Found : Default;
			Template.Name = Default.Name;
			Template.Description = Default.Description;
			Ordered.Add(Template);
		}
		Settings.Templates = Ordered;

		if (Settings.Output.Naming.Separator.IsEmpty())
		{
			Settings.Output.Naming.Separator = TEXT("_");
		}

		// 格式互斥：EXR / PNG 只能二选一。
		if (!Settings.Output.bFormatEXR && !Settings.Output.bFormatPNG)
		{
			Settings.Output.bFormatEXR = true;
		}
		if (Settings.Output.bFormatEXR && Settings.Output.bFormatPNG)
		{
			Settings.Output.bFormatPNG = false;
		}

		NormalizeNameOrder(Settings.Output.Naming);
	}
}

FString FCGRenderSettingsStore::GetPath()
{
	return FPaths::Combine(FPaths::ProjectConfigDir(), TEXT("CGRenderManager"), TEXT("RenderSettings.json"));
}

bool FCGRenderSettingsStore::Load(FCGRenderSettings& OutSettings)
{
	FCGRenderSettings Loaded = MakeDefaultRenderSettings();

	const FString FilePath = GetPath();
	FString JsonText;
	if (FFileHelper::LoadFileToString(JsonText, *FilePath))
	{
		TSharedPtr<FJsonObject> RootObject;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
		if (FJsonSerializer::Deserialize(Reader, RootObject) && RootObject.IsValid())
		{
			Loaded.Templates.Reset();

			const TArray<TSharedPtr<FJsonValue>>* TemplateArray = nullptr;
			if (RootObject->TryGetArrayField(TEXT("templates"), TemplateArray) && TemplateArray)
			{
				for (const TSharedPtr<FJsonValue>& Value : *TemplateArray)
				{
					const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
					if (!Object.IsValid())
					{
						continue;
					}

					FCGRenderTemplate Template;
					Template.Type = TemplateTypeFromInt(static_cast<int32>(Object->GetNumberField(TEXT("type"))));
					Object->TryGetStringField(TEXT("name"), Template.Name);
					Object->TryGetStringField(TEXT("description"), Template.Description);
					Object->TryGetStringField(TEXT("sourceConfigPath"), Template.SourceConfigPath);
					Loaded.Templates.Add(Template);
				}
			}

			const TSharedPtr<FJsonObject>* OutputObject = nullptr;
			if (RootObject->TryGetObjectField(TEXT("output"), OutputObject) && OutputObject && (*OutputObject).IsValid())
			{
				(*OutputObject)->TryGetStringField(TEXT("outputRoot"), Loaded.Output.OutputRoot);
				(*OutputObject)->TryGetBoolField(TEXT("formatEXR"), Loaded.Output.bFormatEXR);
				(*OutputObject)->TryGetBoolField(TEXT("formatPNG"), Loaded.Output.bFormatPNG);
				(*OutputObject)->TryGetBoolField(TEXT("halfResolution"), Loaded.Output.bHalfResolution);

				const TSharedPtr<FJsonObject>* NamingObject = nullptr;
				if ((*OutputObject)->TryGetObjectField(TEXT("naming"), NamingObject) && NamingObject && (*NamingObject).IsValid())
				{
					FCGOutputNamingRule& Naming = Loaded.Output.Naming;
					(*NamingObject)->TryGetBoolField(TEXT("folderShotNumber"), Naming.bFolderShotNumber);
					(*NamingObject)->TryGetBoolField(TEXT("folderQueueName"), Naming.bFolderQueueName);
					(*NamingObject)->TryGetBoolField(TEXT("folderBigFolder"), Naming.bFolderBigFolder);
					(*NamingObject)->TryGetBoolField(TEXT("folderSmallFolder"), Naming.bFolderSmallFolder);

					(*NamingObject)->TryGetStringField(TEXT("separator"), Naming.Separator);
					(*NamingObject)->TryGetBoolField(TEXT("nameShotNumber"), Naming.bNameShotNumber);
					(*NamingObject)->TryGetBoolField(TEXT("nameQueueName"), Naming.bNameQueueName);
					(*NamingObject)->TryGetBoolField(TEXT("nameBigFolder"), Naming.bNameBigFolder);
					(*NamingObject)->TryGetBoolField(TEXT("nameSmallFolder"), Naming.bNameSmallFolder);
					(*NamingObject)->TryGetBoolField(TEXT("customName1"), Naming.bCustomName1);
					(*NamingObject)->TryGetStringField(TEXT("customName1Text"), Naming.CustomName1);
					(*NamingObject)->TryGetBoolField(TEXT("customName2"), Naming.bCustomName2);
					(*NamingObject)->TryGetStringField(TEXT("customName2Text"), Naming.CustomName2);

					const TArray<TSharedPtr<FJsonValue>>* OrderArray = nullptr;
					if ((*NamingObject)->TryGetArrayField(TEXT("nameOrder"), OrderArray) && OrderArray)
					{
						Naming.NameOrder.Reset();
						for (const TSharedPtr<FJsonValue>& OrderValue : *OrderArray)
						{
							if (OrderValue.IsValid())
							{
								Naming.NameOrder.Add(OrderValue->AsString());
							}
						}
					}
				}
			}
		}
		else
		{
			UE_LOG(LogCGRenderManager, Error, TEXT("[CGRenderManager] 无法解析渲染参数数据: %s"), *FilePath);
		}
	}

	NormalizeSettings(Loaded);
	OutSettings = Loaded;
	return true;
}

bool FCGRenderSettingsStore::Save(const FCGRenderSettings& Settings)
{
	TSharedRef<FJsonObject> RootObject = MakeShared<FJsonObject>();
	TArray<TSharedPtr<FJsonValue>> TemplateArray;

	for (const FCGRenderTemplate& Template : Settings.Templates)
	{
		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetNumberField(TEXT("type"), static_cast<int32>(Template.Type));
		Object->SetStringField(TEXT("name"), Template.Name);
		Object->SetStringField(TEXT("description"), Template.Description);
		Object->SetStringField(TEXT("sourceConfigPath"), Template.SourceConfigPath);
		TemplateArray.Add(MakeShared<FJsonValueObject>(Object.ToSharedPtr()));
	}

	RootObject->SetArrayField(TEXT("templates"), TemplateArray);

	const FCGGlobalOutputSettings& Output = Settings.Output;
	const FCGOutputNamingRule& Naming = Output.Naming;

	TSharedRef<FJsonObject> NamingObject = MakeShared<FJsonObject>();
	NamingObject->SetBoolField(TEXT("folderShotNumber"), Naming.bFolderShotNumber);
	NamingObject->SetBoolField(TEXT("folderQueueName"), Naming.bFolderQueueName);
	NamingObject->SetBoolField(TEXT("folderBigFolder"), Naming.bFolderBigFolder);
	NamingObject->SetBoolField(TEXT("folderSmallFolder"), Naming.bFolderSmallFolder);

	NamingObject->SetStringField(TEXT("separator"), Naming.Separator);
	NamingObject->SetBoolField(TEXT("nameShotNumber"), Naming.bNameShotNumber);
	NamingObject->SetBoolField(TEXT("nameQueueName"), Naming.bNameQueueName);
	NamingObject->SetBoolField(TEXT("nameBigFolder"), Naming.bNameBigFolder);
	NamingObject->SetBoolField(TEXT("nameSmallFolder"), Naming.bNameSmallFolder);
	NamingObject->SetBoolField(TEXT("customName1"), Naming.bCustomName1);
	NamingObject->SetStringField(TEXT("customName1Text"), Naming.CustomName1);
	NamingObject->SetBoolField(TEXT("customName2"), Naming.bCustomName2);
	NamingObject->SetStringField(TEXT("customName2Text"), Naming.CustomName2);

	TArray<TSharedPtr<FJsonValue>> OrderArray;
	for (const FString& Key : Naming.NameOrder)
	{
		OrderArray.Add(MakeShared<FJsonValueString>(Key));
	}
	NamingObject->SetArrayField(TEXT("nameOrder"), OrderArray);

	TSharedRef<FJsonObject> OutputObject = MakeShared<FJsonObject>();
	OutputObject->SetStringField(TEXT("outputRoot"), Output.OutputRoot);
	OutputObject->SetBoolField(TEXT("formatEXR"), Output.bFormatEXR);
	OutputObject->SetBoolField(TEXT("formatPNG"), Output.bFormatPNG);
	OutputObject->SetBoolField(TEXT("halfResolution"), Output.bHalfResolution);
	OutputObject->SetObjectField(TEXT("naming"), NamingObject);
	RootObject->SetObjectField(TEXT("output"), OutputObject);

	FString JsonText;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonText);
	RootObject->SetNumberField(TEXT("schemaVersion"), 2);
	if (!FJsonSerializer::Serialize(RootObject, Writer))
	{
		UE_LOG(LogCGRenderManager, Error, TEXT("[CGRenderManager] 渲染参数序列化失败。"));
		return false;
	}

	const FString FilePath = GetPath();
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), true);
	const bool bSaved = FFileHelper::SaveStringToFile(JsonText, *FilePath);
	if (!bSaved)
	{
		UE_LOG(LogCGRenderManager, Error, TEXT("[CGRenderManager] 渲染参数保存失败: %s"), *FilePath);
	}
	return bSaved;
}
