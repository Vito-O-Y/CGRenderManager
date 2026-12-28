#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Math/Color.h"
#include "Styling/CoreStyle.h"

/** 面板统一配色。 */
namespace CGRenderManagerStyle
{
	inline const FLinearColor SidebarColor = FLinearColor::FromSRGBColor(FColor(21, 21, 21, 255));
	inline const FLinearColor AccentColor = FLinearColor::FromSRGBColor(FColor(54, 135, 232, 255));
	inline const FLinearColor MutedText = FLinearColor::FromSRGBColor(FColor(123, 134, 150, 255));
}

/** 使用引擎默认复合字体（含 CJK 回退），只改字号 / 字形。 */
inline FSlateFontInfo MakeCJKFont(int32 Size, const FName& Typeface = NAME_None)
{
	const FName TypefaceName = Typeface.IsNone() ? FName(TEXT("Regular")) : Typeface;
	return FCoreStyle::GetDefaultFontStyle(TypefaceName, Size);
}
