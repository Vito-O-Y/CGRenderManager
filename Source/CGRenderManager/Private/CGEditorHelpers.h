#pragma once

#include "CoreMinimal.h"
#include "Misc/EngineVersionComparison.h"
#include "CGLightingData.h"
#include "CGRenderSettingsData.h"
#include "CGOutputSettingsObject.h"
#include "UObject/UnrealType.h"
#include "Logging/LogMacros.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Materials/MaterialParameterCollection.h"
#include "GameFramework/Actor.h"
#include "Engine/Light.h"
#include "Engine/SkyLight.h"

CGRENDERMANAGER_API DECLARE_LOG_CATEGORY_EXTERN(LogCGRenderManager, Log, All);

inline bool TryParseFrameNumber(const FString& Input, int32& OutValue)
{
	const FString Value = Input.TrimStartAndEnd();
	if (Value.IsEmpty()) return false;
	int32 StartIndex = (Value[0] == TEXT('-') || Value[0] == TEXT('+')) ? 1 : 0;
	if (StartIndex >= Value.Len()) return false;
	for (int32 Index = StartIndex; Index < Value.Len(); ++Index)
	{
		if (!FChar::IsDigit(Value[Index])) return false;
	}
	const int64 ParsedValue = FCString::Atoi64(*Value);
	if (ParsedValue < MIN_int32 || ParsedValue > MAX_int32) return false;
	OutValue = static_cast<int32>(ParsedValue);
	return true;
}

/**
 * JSON 文件原子保存：先写临时文件，把旧版本留一份为 <文件名>.bak，最后整文件替换。
 * 这样写盘中途崩溃/断电时，磁盘上至少保留一份完整可读的旧配置。
 */
inline bool SaveJsonAtomically(const FString& FilePath, const FString& JsonText)
{
	IFileManager& FileManager = IFileManager::Get();

	const FString Directory = FPaths::GetPath(FilePath);
	if (!Directory.IsEmpty())
	{
		FileManager.MakeDirectory(*Directory, true);
	}

	const FString TempPath = FilePath + TEXT(".tmp");
	if (!FFileHelper::SaveStringToFile(JsonText, *TempPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogCGRenderManager, Error, TEXT("[CGRenderManager] 临时文件写入失败: %s"), *TempPath);
		FileManager.Delete(*TempPath, false);
		return false;
	}

	// 旧版本统一备份到 <目录>/backup/ 下；失败也继续替换，避免因为备份失败导致配置无法保存。
	if (FileManager.FileExists(*FilePath))
	{
		const FString BackupDirectory = FPaths::Combine(FPaths::GetPath(FilePath), TEXT("backup"));
		FileManager.MakeDirectory(*BackupDirectory, true);
		const FString BackupPath = FPaths::Combine(BackupDirectory, FPaths::GetCleanFilename(FilePath) + TEXT(".bak"));
		FileManager.Delete(*BackupPath, false);
		if (FileManager.Copy(*BackupPath, *FilePath, true) != COPY_OK)
		{
			UE_LOG(LogCGRenderManager, Warning, TEXT("[CGRenderManager] 旧配置备份失败（继续替换）: %s"), *FilePath);
		}
	}

	if (!FileManager.Move(*FilePath, *TempPath))
	{
		UE_LOG(LogCGRenderManager, Error, TEXT("[CGRenderManager] 替换配置失败: %s"), *FilePath);
		FileManager.Delete(*TempPath, false);
		return false;
	}
	return true;
}

/** 扫描材质参数集：所有名字以 Emissive 开头（大小写不敏感）的标量参数都算一个自发光通道，保持参数集里的顺序。 */
inline TArray<FString> ScanEmissiveChannels(const TSoftObjectPtr<UMaterialParameterCollection>& Collection)
{
	TArray<FString> Channels;
	const UMaterialParameterCollection* CollectionAsset = Collection.LoadSynchronous();
	if (!CollectionAsset)
	{
		return Channels;
	}
	for (const FName& ParameterName : CollectionAsset->GetScalarParameterNames())
	{
		if (ParameterName.ToString().StartsWith(TEXT("Emissive"), ESearchCase::IgnoreCase))
		{
			Channels.Add(ParameterName.ToString());
		}
	}
	return Channels;
}

/** 确保「文件夹开关（灯光层）」始终包含 Color / EmissiveAll 两个固定层 + 每个自发光通道一个 EmissiveChannel 层。 */
inline void EnsureSpecialLightFolders(TArray<FCGLightFolderState>& Folders, const TArray<FString>& Channels)
{
	TArray<FCGLightFolderState> NormalFolders;
	for (const FCGLightFolderState& Folder : Folders)
	{
		if (Folder.Kind == ECGLightLayerKind::Normal && Folder.ActorCount != 0)
		{
			NormalFolders.Add(Folder);
		}
	}

	TArray<FCGLightFolderState> Result;

	// Color：旧数据保留勾选；子文件夹清单按当前扫描结果重建（已有的保留原勾选，新出现的默认勾选）。
	{
		const FCGLightFolderState* Existing = Folders.FindByPredicate([](const FCGLightFolderState& Folder)
		{
			return Folder.Kind == ECGLightLayerKind::ColorAll || Folder.FolderName == TEXT("Color");
		});
		FCGLightFolderState State;
		if (Existing)
		{
			State = *Existing;
		}
		State.FolderName = TEXT("Color");
		State.Kind = ECGLightLayerKind::ColorAll;
		State.ParentFolder.Reset();
		State.ParameterName.Reset();

		TArray<FCGLightSubfolderState> NewChildren;
		for (const FCGLightFolderState& Normal : NormalFolders)
		{
			const FString& Name = Normal.FolderName;
			FCGLightSubfolderState* ExistingChild = State.Children.FindByPredicate([&Name](const FCGLightSubfolderState& Child)
			{
				return Child.FolderName == Name;
			});

			FCGLightSubfolderState Child;
			Child.FolderName = Name;
			Child.bEnabled = ExistingChild ? ExistingChild->bEnabled : true;
			Child.ActorCount = Normal.ActorCount;
			NewChildren.Add(Child);
		}
		State.Children = MoveTemp(NewChildren);
		Result.Add(MoveTemp(State));
	}

	// EmissiveAll：渲染所有自发光通道（不渲染灯光层）。旧的 Emissive00 改名而来、保留勾选；旧的 Emissive01 丢弃。
	{
		const FCGLightFolderState* Existing = Folders.FindByPredicate([](const FCGLightFolderState& Folder)
		{
			return Folder.FolderName == TEXT("EmissiveAll") || Folder.FolderName == TEXT("Emissive00") || Folder.Kind == ECGLightLayerKind::EmissiveNone;
		});
		FCGLightFolderState State;
		if (Existing)
		{
			State = *Existing;
		}
		State.FolderName = TEXT("EmissiveAll");
		State.Kind = ECGLightLayerKind::EmissiveNone;
		State.ParentFolder.Reset();
		State.ParameterName.Reset();
		State.Children.Reset();
		Result.Add(MoveTemp(State));
	}

	// 每个自发光通道一个固定层：只保留该通道（=1），其余自发光通道 =0，同时隐藏全部 _Light 演员。
	for (const FString& Channel : Channels)
	{
		if (Channel.IsEmpty())
		{
			continue;
		}
		const FCGLightFolderState* Existing = Folders.FindByPredicate([&Channel](const FCGLightFolderState& Folder)
		{
			return Folder.Kind == ECGLightLayerKind::EmissiveChannel
				&& (Folder.ParameterName.Equals(Channel, ESearchCase::IgnoreCase) || Folder.FolderName.Equals(Channel, ESearchCase::IgnoreCase));
		});
		FCGLightFolderState State;
		if (Existing)
		{
			State = *Existing;
		}
		State.FolderName = Channel;
		State.Kind = ECGLightLayerKind::EmissiveChannel;
		State.ParentFolder.Reset();
		State.ParameterName = Channel;
		State.Children.Reset();
		Result.Add(MoveTemp(State));
	}

	for (const FCGLightFolderState& Folder : Folders)
	{
		if (Folder.Kind == ECGLightLayerKind::Normal)
		{
			Result.Add(Folder);
		}
	}

	Folders = MoveTemp(Result);
}

/** 按名字保留固定灯光层的旧开关状态，缺失的层按默认开关补齐；同类的其它层丢弃。 */
inline void RebuildFixedLightFolders(TArray<FCGLightFolderState>& Folders, ECGLightLayerKind Kind, const TArray<TPair<FString, bool>>& Definitions)
{
	TArray<FCGLightFolderState> Result;
	for (const TPair<FString, bool>& Definition : Definitions)
	{
		FCGLightFolderState State;
		if (const FCGLightFolderState* Existing = Folders.FindByPredicate([Kind, &Definition](const FCGLightFolderState& Folder)
		{
			return Folder.Kind == Kind && Folder.FolderName.Equals(Definition.Key, ESearchCase::IgnoreCase);
		}))
		{
			State = *Existing;
		}
		else
		{
			State.bEnabled = Definition.Value;
		}

		State.FolderName = Definition.Key;
		State.Kind = Kind;
		State.ParentFolder.Reset();
		State.Children.Reset();
		Result.Add(State);
	}

	Folders = MoveTemp(Result);
}

/** AOV 模板：固定 AOV / AOV1 / AOV2 / AOV3 四个灯光层开关，默认只开 AOV。 */
inline void EnsureAOVLightFolders(TArray<FCGLightFolderState>& Folders)
{
	RebuildFixedLightFolders(Folders, ECGLightLayerKind::AOV, {
		{ TEXT("AOV"), true },
		{ TEXT("AOV1"), false },
		{ TEXT("AOV2"), false },
		{ TEXT("AOV3"), false }
	});
}

/** ID 模板：固定 ID1 / ID2 / ID3 / ID4 四个灯光层开关，默认只开 ID1。 */
inline void EnsureIDLightFolders(TArray<FCGLightFolderState>& Folders)
{
	RebuildFixedLightFolders(Folders, ECGLightLayerKind::ID, {
		{ TEXT("ID1"), true },
		{ TEXT("ID2"), false },
		{ TEXT("ID3"), false },
		{ TEXT("ID4"), false }
	});
}

/** 通过反射按名称设置枚举属性。 */
inline bool SetEnumPropertyByName(UObject* Object, FName PropertyName, const FString& EnumValueName)
{
	if (!Object || EnumValueName.IsEmpty())
	{
		return false;
	}

	FProperty* Property = Object->GetClass()->FindPropertyByName(PropertyName);
	if (!Property)
	{
		return false;
	}

	auto FindEnumValue = [&EnumValueName](UEnum* Enum) -> int64
	{
		if (!Enum)
		{
			return INDEX_NONE;
		}

		const FString FullName = FString::Printf(TEXT("%s::%s"), *Enum->GetName(), *EnumValueName);
		int64 Value = Enum->GetValueByNameString(FullName);
		if (Value == INDEX_NONE)
		{
			Value = Enum->GetValueByNameString(EnumValueName);
		}
		return Value;
	};

	if (FEnumProperty* EnumProperty = CastField<FEnumProperty>(Property))
	{
		const int64 Value = FindEnumValue(EnumProperty->GetEnum());
		if (Value == INDEX_NONE || !EnumProperty->GetUnderlyingProperty())
		{
			return false;
		}

		EnumProperty->GetUnderlyingProperty()->SetIntPropertyValue(EnumProperty->ContainerPtrToValuePtr<void>(Object), Value);
		return true;
	}

	if (FByteProperty* ByteProperty = CastField<FByteProperty>(Property))
	{
		const int64 Value = FindEnumValue(ByteProperty->Enum);
		if (Value == INDEX_NONE)
		{
			return false;
		}

		ByteProperty->SetPropertyValue(ByteProperty->ContainerPtrToValuePtr<void>(Object), static_cast<uint8>(Value));
		return true;
	}

	return false;
}

/** 小队列模板是否为 AOV。 */
inline bool IsAOVTemplate(ECGQueueTemplate Template)
{
	return Template == ECGQueueTemplate::AOV;
}

/** 小队列模板是否为 ID。 */
inline bool IsIDTemplate(ECGQueueTemplate Template)
{
	return Template == ECGQueueTemplate::ID;
}

/** 是否使用独立数据（AOV / ID）：与 Lumen/路径追踪的灯光层数据互不共用。 */
inline bool IsSeparateDataTemplate(ECGQueueTemplate Template)
{
	return IsAOVTemplate(Template) || IsIDTemplate(Template);
}

/** 模板在界面上的显示名（与小队列列表的模板下拉框保持一致）。 */
inline FString GetQueueTemplateDisplayName(ECGQueueTemplate Template)
{
	switch (Template)
	{
	case ECGQueueTemplate::PathTracing: return TEXT("路径追踪");
	case ECGQueueTemplate::AOV: return TEXT("AOV");
	case ECGQueueTemplate::ID: return TEXT("ID");
	default: return TEXT("Lumen");
	}
}

/** 队列名是否为 AOV 汇总队列（Aov_All / All_AOV，大小写不敏感，兼容 1/2/3 等后缀）。 */
inline bool IsAOVQueueName(const FString& Name)
{
	return Name.StartsWith(TEXT("Aov_All"), ESearchCase::IgnoreCase)
		|| Name.StartsWith(TEXT("All_AOV"), ESearchCase::IgnoreCase);
}

/** 路径是否属于灯光层：存在以 "_Light" 结尾的路径段。 */
inline bool IsLightFolderPath(const FString& Folder)
{
	if (Folder.IsEmpty())
	{
		return false;
	}

	TArray<FString> Segments;
	Folder.ParseIntoArray(Segments, TEXT("/"), true);
	for (const FString& Segment : Segments)
	{
		if (Segment.EndsWith(TEXT("_Light"), ESearchCase::IgnoreCase))
		{
			return true;
		}
	}
	return false;
}

/**
 * 是否落在某个灯光层的子文件夹里：路径中最后一个 "_Light" 段后面还有段。
 * 直接放在 "_Light" 根下（没有子文件夹）的 Actor 不算灯光层物件，
 * 隔离渲染时不会被隐藏（天空大气、色彩校正等常驻场景物件）。
 *
 * 兼容「层文件夹本身也以 _Light 结尾」的命名：如 character_light/env_Light，
 * 最后一段是 _Light、但上一级也是 _Light（灯光根目录），这层的 Actor 就是该灯光层的物件。
 */
inline bool IsLightLayerFolderPath(const FString& Folder)
{
	if (Folder.IsEmpty())
	{
		return false;
	}

	TArray<FString> Segments;
	Folder.ParseIntoArray(Segments, TEXT("/"), true);
	for (int32 Index = Segments.Num() - 1; Index >= 0; --Index)
	{
		if (Segments[Index].EndsWith(TEXT("_Light"), ESearchCase::IgnoreCase))
		{
			if (Index + 1 < Segments.Num())
			{
				return true;
			}
			// 层文件夹本身以 _Light 结尾：只有当它直接挂在另一个 _Light 根目录下时才算灯光层，
			// 避免把 "_Light" 根目录里的常驻物件（自己就在根下）也算进来。
			return Index > 0 && Segments[Index - 1].EndsWith(TEXT("_Light"), ESearchCase::IgnoreCase);
		}
	}
	return false;
}

/** 提取灯光层：每个 "_Light" 段 → (大文件夹名, 子文件夹名)。 */
inline void GetLightFolderLayers(const FString& Folder, TArray<TPair<FString, FString>>& OutLayers)
{
	OutLayers.Reset();
	if (Folder.IsEmpty())
	{
		return;
	}

	TArray<FString> Segments;
	Folder.ParseIntoArray(Segments, TEXT("/"), true);
	for (int32 Index = 0; Index < Segments.Num(); ++Index)
	{
		if (Segments[Index].EndsWith(TEXT("_Light"), ESearchCase::IgnoreCase) && Segments.IsValidIndex(Index + 1))
		{
			const TPair<FString, FString> Layer(Segments[Index], Segments[Index + 1]);

			bool bAlreadyAdded = false;
			for (const TPair<FString, FString>& Existing : OutLayers)
			{
				if (Existing.Key == Layer.Key && Existing.Value == Layer.Value)
				{
					bAlreadyAdded = true;
					break;
				}
			}

			if (!bAlreadyAdded)
			{
				OutLayers.Add(Layer);
			}
		}
	}
}

/** 演员文件夹是否落在目标文件夹内：相等 / 以 Target/ 开头 / 任意一段等于 Target。 */
inline bool FolderMatchesTarget(const FString& Folder, const FString& Target)
{
	if (Target.IsEmpty())
	{
		return false;
	}
	if (Folder.Equals(Target, ESearchCase::IgnoreCase))
	{
		return true;
	}
	if (Folder.StartsWith(Target + TEXT("/"), ESearchCase::IgnoreCase))
	{
		return true;
	}

	TArray<FString> Segments;
	Folder.ParseIntoArray(Segments, TEXT("/"), true);
	for (const FString& Segment : Segments)
	{
		if (Segment.Equals(Target, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}
	return false;
}

/** 名字归类规则里，该演员是否算「灯」（点光 / 聚光 / 矩形光 / 平行光 / 天光）。 */
inline bool IsLightActorForNameRule(const AActor* Actor)
{
	return Actor != nullptr && (Actor->IsA<ALight>() || Actor->IsA<ASkyLight>());
}

/** 灯光名字是否命中规则文字：同时比对 ActorLabel 与对象名，不区分大小写，名字中包含该文字即命中。 */
inline bool LightNameMatchesRule(const AActor* Actor, const FString& Keyword)
{
	if (!Actor)
	{
		return false;
	}
	const FString Trimmed = Keyword.TrimStartAndEnd();
	if (Trimmed.IsEmpty())
	{
		return false;
	}
	return Actor->GetActorLabel().Contains(Trimmed, ESearchCase::IgnoreCase)
		|| Actor->GetName().Contains(Trimmed, ESearchCase::IgnoreCase);
}

/** 层名是否是固定层（Color / EmissiveAll / 自发光通道），固定层不能当名字归类规则的目标层。 */
inline bool IsReservedLightLayerName(const FString& LayerName, const TArray<FString>& EmissiveChannels)
{
	if (LayerName.Equals(TEXT("Color"), ESearchCase::IgnoreCase) || LayerName.Equals(TEXT("EmissiveAll"), ESearchCase::IgnoreCase))
	{
		return true;
	}
	for (const FString& Channel : EmissiveChannels)
	{
		if (Channel.Equals(LayerName, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}
	return false;
}

/** 该演员是否被某条名字归类规则归入 Target 灯光层（层名不区分大小写）。 */
inline bool ActorMatchesLightNameRule(const AActor* Actor, const TArray<FCGLightNameRule>& Rules, const FString& TargetLayer)
{
	if (TargetLayer.IsEmpty() || Rules.Num() == 0 || !IsLightActorForNameRule(Actor))
	{
		return false;
	}
	for (const FCGLightNameRule& Rule : Rules)
	{
		if (!Rule.LayerName.TrimStartAndEnd().Equals(TargetLayer, ESearchCase::IgnoreCase))
		{
			continue;
		}
		if (LightNameMatchesRule(Actor, Rule.NamePrefix))
		{
			return true;
		}
	}
	return false;
}

/** 该演员是否命中任意一条有效的名字归类规则（命中即视为灯光层物件，参与可见 / 隐藏判定）。 */
inline bool ActorMatchesAnyLightNameRule(const AActor* Actor, const TArray<FCGLightNameRule>& Rules)
{
	if (Rules.Num() == 0 || !IsLightActorForNameRule(Actor))
	{
		return false;
	}
	for (const FCGLightNameRule& Rule : Rules)
	{
		if (Rule.LayerName.TrimStartAndEnd().IsEmpty())
		{
			continue;
		}
		if (LightNameMatchesRule(Actor, Rule.NamePrefix))
		{
			return true;
		}
	}
	return false;
}

inline FString AOVIdTypeToString(ECGAOVIdType Value)
{
	switch (Value)
	{
	case ECGAOVIdType::Material:
		return TEXT("Material");
	case ECGAOVIdType::Actor:
		return TEXT("Actor");
	case ECGAOVIdType::ActorWithHierarchy:
		return TEXT("ActorWithHierarchy");
	case ECGAOVIdType::Folder:
		return TEXT("Folder");
	case ECGAOVIdType::Layer:
		return TEXT("Layer");
	default:
		return TEXT("Full");
	}
}
