#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Math/Color.h"
#include "Styling/CoreStyle.h"

/** 面板统一配色。 */
namespace CGRenderManagerStyle
{
	inline const FLinearColor SidebarColor = FLinearColor::FromSRGBColor(FColor(21, 21, 21, 255));
	inline const FLinearColor AccentColor(0.12f, 0.48f, 0.82f, 1.0f);
	inline const FLinearColor MutedText(0.58f, 0.62f, 0.68f, 1.0f);
}

/** 使用引擎默认复合字体（含 CJK 回退），只改字号 / 字形。 */
inline FSlateFontInfo MakeCJKFont(int32 Size, const FName& Typeface = NAME_None)
{
	const FName TypefaceName = Typeface.IsNone() ? FName(TEXT("Regular")) : Typeface;
	return FCoreStyle::GetDefaultFontStyle(TypefaceName, Size);
}
