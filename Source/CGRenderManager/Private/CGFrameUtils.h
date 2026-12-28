#pragma once

#include "CoreMinimal.h"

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
