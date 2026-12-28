#pragma once

#include "CoreMinimal.h"
#include "UObject/UnrealType.h"
#include "CGRenderSettingsData.h"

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
