#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "Math/Color.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"

/** 面板统一配色。 */
namespace CGRenderManagerStyle
{
	/** sRGB 分量 → 线性颜色：灯光拆解页的配色直接照方案 A 示意图的设计取值。 */
	inline FLinearColor HexColor(uint8 R, uint8 G, uint8 B)
	{
		return FLinearColor::FromSRGBColor(FColor(R, G, B, 255));
	}

	inline const FLinearColor SidebarColor = FLinearColor::FromSRGBColor(FColor(21, 21, 21, 255));
	inline const FLinearColor AccentColor(0.12f, 0.48f, 0.82f, 1.0f);
	inline const FLinearColor MutedText(0.58f, 0.62f, 0.68f, 1.0f);

	// ---- 灯光拆解面板（方案 A 示意图）配色 ----
	inline const FLinearColor PageTitle = HexColor(0xEE, 0xF2, 0xF5);

	/** 卡片：背景 #23262A，描边 #3A4047。 */
	inline const FLinearColor CardBackground = HexColor(0x23, 0x26, 0x2A);
	inline const FLinearColor CardOutline = HexColor(0x3A, 0x40, 0x47);
	/** 卡片标题 #E2E6EA，标题行摘要 #8D969F，列表正文 #CDD3D9。 */
	inline const FLinearColor CardTitle = HexColor(0xE2, 0xE6, 0xEA);
	inline const FLinearColor CardSummary = HexColor(0x8D, 0x96, 0x9F);
	inline const FLinearColor CardText = HexColor(0xCD, 0xD3, 0xD9);

	/** 计数徽标：蓝底 #1C2A38、描边 #2C435B、文字 #8FB3D9。 */
	inline const FLinearColor CounterBackground = HexColor(0x1C, 0x2A, 0x38);
	inline const FLinearColor CounterOutline = HexColor(0x2C, 0x43, 0x5B);
	inline const FLinearColor CounterText = HexColor(0x8F, 0xB3, 0xD9);
	/** 灰色小徽标（名字归类规则的「N 条」）：底 #2A3036、描边 #3D454E、文字 #9AA5B0。 */
	inline const FLinearColor PillBackground = HexColor(0x2A, 0x30, 0x36);
	inline const FLinearColor PillOutline = HexColor(0x3D, 0x45, 0x4E);
	inline const FLinearColor PillText = HexColor(0x9A, 0xA5, 0xB0);

	/** 名字归类子卡片：背景 #1F2226，描边 #363B42。 */
	inline const FLinearColor SubCardBackground = HexColor(0x1F, 0x22, 0x26);
	inline const FLinearColor SubCardOutline = HexColor(0x36, 0x3B, 0x42);

	/** 上下文条：底 #1A1D20，描边 #31363C；标签 #8B949E，值 #EEF2F5。 */
	inline const FLinearColor ContextBackground = HexColor(0x1A, 0x1D, 0x20);
	inline const FLinearColor ContextOutline = HexColor(0x31, 0x36, 0x3C);
	inline const FLinearColor ContextLabel = HexColor(0x8B, 0x94, 0x9E);
	inline const FLinearColor ContextValue = HexColor(0xEE, 0xF2, 0xF5);
	/** 模板徽标：青底 #173F45、描边 #2A6A74、文字 #9FE6EF。 */
	inline const FLinearColor TemplateBadgeBackground = HexColor(0x17, 0x3F, 0x45);
	inline const FLinearColor TemplateBadgeOutline = HexColor(0x2A, 0x6A, 0x74);
	inline const FLinearColor TemplateBadgeText = HexColor(0x9F, 0xE6, 0xEF);
	/** 标题旁「?」圆标：描边 #6C7681，文字 #9AA5B0。 */
	inline const FLinearColor HelpOutline = HexColor(0x6C, 0x76, 0x81);
	inline const FLinearColor HelpText = HexColor(0x9A, 0xA5, 0xB0);

	/** 勾选 chip：未选 底 #181B1F / 描边 #6A727B；已选 底 #2B7FD4 / 描边 #4B98E6。 */
	inline const FLinearColor ChipFill = HexColor(0x18, 0x1B, 0x1F);
	inline const FLinearColor ChipHoverFill = HexColor(0x24, 0x29, 0x2F);
	inline const FLinearColor ChipPressedFill = HexColor(0x2D, 0x34, 0x3C);
	inline const FLinearColor ChipOutline = HexColor(0x6A, 0x72, 0x7B);
	inline const FLinearColor ChipHoverOutline = HexColor(0x9A, 0xA5, 0xB0);
	inline const FLinearColor ChipCheckedFill = HexColor(0x2B, 0x7F, 0xD4);
	inline const FLinearColor ChipCheckedHoverFill = HexColor(0x3A, 0x8F, 0xE4);
	inline const FLinearColor ChipCheckedPressedFill = HexColor(0x22, 0x6F, 0xBD);
	inline const FLinearColor ChipCheckedOutline = HexColor(0x4B, 0x98, 0xE6);
	inline const FLinearColor ChipText = HexColor(0xCD, 0xD3, 0xD9);
	inline const FLinearColor ChipCheckedText = HexColor(0xF2, 0xF6, 0xFA);

	/** 灯光拆解页的圆角卡片（SExpandableArea 的外框）。 */
	inline const FSlateBrush& LightingCardBrush()
	{
		static const FSlateRoundedBoxBrush Brush(CardBackground, 4.0f, CardOutline, 1.0f);
		return Brush;
	}

	/** 名字归类规则的内嵌小卡片。 */
	inline const FSlateBrush& LightingSubCardBrush()
	{
		static const FSlateRoundedBoxBrush Brush(SubCardBackground, 3.0f, SubCardOutline, 1.0f);
		return Brush;
	}

	/** 蓝色计数胶囊（「已开 2 / 6」「显示 12 / 共 50」）。 */
	inline const FSlateBrush& LightingCounterBrush()
	{
		static const FSlateRoundedBoxBrush Brush(CounterBackground, 9.0f, CounterOutline, 1.0f);
		return Brush;
	}

	/** 灰色小胶囊（名字归类规则的「3 条」）。 */
	inline const FSlateBrush& LightingPillBrush()
	{
		static const FSlateRoundedBoxBrush Brush(PillBackground, 9.0f, PillOutline, 1.0f);
		return Brush;
	}

	/** 上下文条。 */
	inline const FSlateBrush& LightingContextBrush()
	{
		static const FSlateRoundedBoxBrush Brush(ContextBackground, 3.0f, ContextOutline, 1.0f);
		return Brush;
	}

	/** 模板徽标（Lumen / 路径追踪 / AOV / ID）。 */
	inline const FSlateBrush& LightingTemplateBadgeBrush()
	{
		static const FSlateRoundedBoxBrush Brush(TemplateBadgeBackground, 9.0f, TemplateBadgeOutline, 1.0f);
		return Brush;
	}

	/** 标题旁「?」的圆标。 */
	inline const FSlateBrush& LightingHelpBrush()
	{
		static const FSlateRoundedBoxBrush Brush(PillBackground, 9.0f, HelpOutline, 1.0f);
		return Brush;
	}

	/** 勾选 chip 的样式：ToggleButton 型 SCheckBox 的选中/未选中/悬停/按下底图都是圆角矩形。 */
	inline const FCheckBoxStyle& LightingChipStyle()
	{
		static const FCheckBoxStyle Style = []()
		{
			FCheckBoxStyle Out;
			Out.SetCheckBoxType(ESlateCheckBoxType::ToggleButton);
			Out.SetUncheckedImage(FSlateRoundedBoxBrush(ChipFill, 3.0f, ChipOutline, 1.0f));
			Out.SetUncheckedHoveredImage(FSlateRoundedBoxBrush(ChipHoverFill, 3.0f, ChipHoverOutline, 1.0f));
			Out.SetUncheckedPressedImage(FSlateRoundedBoxBrush(ChipPressedFill, 3.0f, ChipHoverOutline, 1.0f));
			Out.SetCheckedImage(FSlateRoundedBoxBrush(ChipCheckedFill, 3.0f, ChipCheckedOutline, 1.0f));
			Out.SetCheckedHoveredImage(FSlateRoundedBoxBrush(ChipCheckedHoverFill, 3.0f, ChipCheckedOutline, 1.0f));
			Out.SetCheckedPressedImage(FSlateRoundedBoxBrush(ChipCheckedPressedFill, 3.0f, ChipCheckedOutline, 1.0f));
			// 不用半选状态；给一个和未选一致的底图，避免默认白块。
			Out.SetUndeterminedImage(FSlateRoundedBoxBrush(ChipFill, 3.0f, ChipOutline, 1.0f));
			Out.SetUndeterminedHoveredImage(FSlateRoundedBoxBrush(ChipHoverFill, 3.0f, ChipHoverOutline, 1.0f));
			Out.SetUndeterminedPressedImage(FSlateRoundedBoxBrush(ChipPressedFill, 3.0f, ChipHoverOutline, 1.0f));
			Out.SetPadding(FMargin(8.0f, 4.0f, 10.0f, 4.0f));
			Out.SetBorderBackgroundColor(FLinearColor::White);
			return Out;
		}();
		return Style;
	}
}

/** 使用引擎默认复合字体（含 CJK 回退），只改字号 / 字形。 */
inline FSlateFontInfo MakeCJKFont(int32 Size, const FName& Typeface = NAME_None)
{
	const FName TypefaceName = Typeface.IsNone() ? FName(TEXT("Regular")) : Typeface;
	return FCoreStyle::GetDefaultFontStyle(TypefaceName, Size);
}
