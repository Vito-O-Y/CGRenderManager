#pragma once

#include "CoreMinimal.h"
#include "Misc/EngineVersionComparison.h"
#include "CGLightingData.h"
#include "CGRenderSettingsData.h"
#include "CGOutputSettingsObject.h"
#include "UObject/UnrealType.h"
#include "Logging/LogMacros.h"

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

/** 确保「文件夹开关（灯光层）」始终包含 Color / Emissive00 / Emissive01 三个固定层。 */
inline void EnsureSpecialLightFolders(TArray<FCGLightFolderState>& Folders)
{
	struct FSpecialLayer
	{
		const TCHAR* Name;
		ECGLightLayerKind Kind;
		bool bDefaultEnabled;
	};

	const FSpecialLayer Specials[] =
	{
		{ TEXT("Color"), ECGLightLayerKind::ColorAll, false },
		{ TEXT("Emissive00"), ECGLightLayerKind::EmissiveNone, false },
		{ TEXT("Emissive01"), ECGLightLayerKind::EmissiveNone, false }
	};

	TArray<FCGLightFolderState> NormalFolders;
	for (const FCGLightFolderState& Folder : Folders)
	{
		if (Folder.Kind == ECGLightLayerKind::Normal && Folder.ActorCount != 0)
		{
			NormalFolders.Add(Folder);
		}
	}

	TArray<FCGLightFolderState> Result;
	for (const FSpecialLayer& Special : Specials)
	{
		FCGLightFolderState* Existing = Folders.FindByPredicate([&Special](const FCGLightFolderState& Folder)
		{
			return Folder.FolderName == Special.Name;
		});

		FCGLightFolderState State;
		if (Existing)
		{
			State = *Existing;
		}
		else
		{
			State.FolderName = Special.Name;
			State.bEnabled = Special.bDefaultEnabled;
		}
		State.Kind = Special.Kind;
		// 固定层不属于任何 _Light 大文件夹。
		State.ParentFolder.Reset();

		if (Special.Kind == ECGLightLayerKind::ColorAll)
		{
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
		}
		else
		{
			State.Children.Reset();
		}

		Result.Add(State);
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

/** AOV 模板：只保留一个 AOV 开关。 */
inline void EnsureAOVLightFolder(TArray<FCGLightFolderState>& Folders)
{
	FCGLightFolderState* Existing = Folders.FindByPredicate([](const FCGLightFolderState& Folder)
	{
		return Folder.Kind == ECGLightLayerKind::AOV;
	});

	FCGLightFolderState State;
	if (Existing)
	{
		State = *Existing;
	}
	else
	{
		State.FolderName = TEXT("AOV");
		State.bEnabled = true;
	}
	State.Kind = ECGLightLayerKind::AOV;
	State.ParentFolder.Reset();
	State.Children.Reset();

	Folders.Reset();
	Folders.Add(State);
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
