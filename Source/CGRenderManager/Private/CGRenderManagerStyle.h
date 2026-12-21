#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "Math/Color.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

/** 使用引擎默认复合字体（含 CJK 回退），只改字号 / 字形。 */
inline FSlateFontInfo MakeCJKFont(int32 Size, const FName& Typeface = NAME_None)
{
	const FName TypefaceName = Typeface.IsNone() ? FName(TEXT("Regular")) : Typeface;
	return FCoreStyle::GetDefaultFontStyle(TypefaceName, Size);
}

/** 面板统一皮肤：字面色、圆角笔刷、按钮 / 输入框 / 下拉样式，以及卡片 / 胶囊工厂。 */
namespace CGRenderManagerStyle
{
	/** sRGB 分量 → 线性颜色：配色直接照方案 A 示意图的设计取值。 */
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

	// ---- 公共皮肤：字面色（输入框 / 字段标签 / 按钮） ----
	/** 字段标签：输入框上方的小标题。 */
	inline const FLinearColor FieldLabel = CardSummary;

	/** 输入框：底 #15181B、描边 #4A5159；悬停描边 #6C7681，焦点描边 #4B98E6，文字 #E4E8EC。 */
	inline const FLinearColor InputBackground = HexColor(0x15, 0x18, 0x1B);
	inline const FLinearColor InputOutline = HexColor(0x4A, 0x51, 0x59);
	inline const FLinearColor InputHoverOutline = HexColor(0x6C, 0x76, 0x81);
	inline const FLinearColor InputFocusedOutline = HexColor(0x4B, 0x98, 0xE6);
	inline const FLinearColor InputText = HexColor(0xE4, 0xE8, 0xEC);
	inline const FLinearColor InputFocusText = HexColor(0xF2, 0xF6, 0xFA);
	inline const FLinearColor InputReadOnlyBackground = HexColor(0x1C, 0x20, 0x24);
	inline const FLinearColor InputReadOnlyOutline = HexColor(0x2E, 0x34, 0x3A);
	inline const FLinearColor InputReadOnlyText = HexColor(0x9A, 0xA5, 0xB0);

	/** 主按钮（蓝）：底 #2B7FD4 / 悬停 #3A8FE4 / 按下 #226FBD / 描边 #4B98E6 / 字 #F2F6FA。 */
	inline const FLinearColor ButtonPrimaryFill = HexColor(0x2B, 0x7F, 0xD4);
	inline const FLinearColor ButtonPrimaryHoverFill = HexColor(0x3A, 0x8F, 0xE4);
	inline const FLinearColor ButtonPrimaryPressedFill = HexColor(0x22, 0x6F, 0xBD);
	inline const FLinearColor ButtonPrimaryOutline = HexColor(0x4B, 0x98, 0xE6);
	inline const FLinearColor ButtonPrimaryText = HexColor(0xF2, 0xF6, 0xFA);
	/** 次按钮（灰）：底 #2A2F36 / 悬停 #353B43 / 按下 #23272D / 描边 #4A5159 / 字 #E4E8EC。 */
	inline const FLinearColor ButtonSecondaryFill = HexColor(0x2A, 0x2F, 0x36);
	inline const FLinearColor ButtonSecondaryHoverFill = HexColor(0x35, 0x3B, 0x43);
	inline const FLinearColor ButtonSecondaryPressedFill = HexColor(0x23, 0x27, 0x2D);
	inline const FLinearColor ButtonSecondaryOutline = HexColor(0x4A, 0x51, 0x59);
	inline const FLinearColor ButtonSecondaryText = HexColor(0xE4, 0xE8, 0xEC);
	/** 危险按钮（红）：底 #3A2426 / 悬停 #4A2B2E / 按下 #2E1C1E / 描边 #7A3B3F / 字 #F2C4C4。 */
	inline const FLinearColor ButtonDangerFill = HexColor(0x3A, 0x24, 0x26);
	inline const FLinearColor ButtonDangerHoverFill = HexColor(0x4A, 0x2B, 0x2E);
	inline const FLinearColor ButtonDangerPressedFill = HexColor(0x2E, 0x1C, 0x1E);
	inline const FLinearColor ButtonDangerOutline = HexColor(0x7A, 0x3B, 0x3F);
	inline const FLinearColor ButtonDangerText = HexColor(0xF2, 0xC4, 0xC4);
	/** 禁用态：底 #222529 / 描边 #30353B / 字 #6C7681。 */
	inline const FLinearColor ButtonDisabledFill = HexColor(0x22, 0x25, 0x29);
	inline const FLinearColor ButtonDisabledOutline = HexColor(0x30, 0x35, 0x3B);
	inline const FLinearColor ButtonDisabledText = HexColor(0x6C, 0x76, 0x81);
	/** 可点击文字链接（提交页里的输出目录等）：亮蓝 #6FB1E8。 */
	inline const FLinearColor LinkText = HexColor(0x6F, 0xB1, 0xE8);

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

	// ---- 公共皮肤：通用笔刷（与灯光拆解页共用同一套取值） ----
	/** 通用圆角卡片外框（底 #23262A、描边 #3A4047）。 */
	inline const FSlateBrush& CardBrush() { return LightingCardBrush(); }
	/** 卡片里的子卡片（如镜头列表的一条记录、名字归类规则）。 */
	inline const FSlateBrush& SubCardBrush() { return LightingSubCardBrush(); }
	/** 蓝色计数胶囊。 */
	inline const FSlateBrush& CounterPillBrush() { return LightingCounterBrush(); }
	/** 灰色小胶囊。 */
	inline const FSlateBrush& TagPillBrush() { return LightingPillBrush(); }
	/** 深色上下文条。 */
	inline const FSlateBrush& ContextBarBrush() { return LightingContextBrush(); }
	/** 模板徽标（青底）。 */
	inline const FSlateBrush& TemplateBadgeBrush() { return LightingTemplateBadgeBrush(); }
	/** 标题旁的「?」圆标底图。 */
	inline const FSlateBrush& HelpBadgeBrush() { return LightingHelpBrush(); }

	// ---- 公共皮肤：按钮样式 ----
	/** 自绘圆角按钮：normal / hovered / pressed / disabled 都是圆角底图 + 1px 描边；文字色由 SButton 自动取用。 */
	inline FButtonStyle MakeRoundedButtonStyle(const FLinearColor& Fill, const FLinearColor& HoverFill, const FLinearColor& PressedFill, const FLinearColor& Outline, const FLinearColor& Foreground)
	{
		FButtonStyle Out;
		Out.SetNormal(FSlateRoundedBoxBrush(Fill, 3.0f, Outline, 1.0f));
		Out.SetHovered(FSlateRoundedBoxBrush(HoverFill, 3.0f, Outline, 1.0f));
		Out.SetPressed(FSlateRoundedBoxBrush(PressedFill, 3.0f, Outline, 1.0f));
		Out.SetDisabled(FSlateRoundedBoxBrush(ButtonDisabledFill, 3.0f, ButtonDisabledOutline, 1.0f));
		Out.SetNormalForeground(FSlateColor(Foreground));
		Out.SetHoveredForeground(FSlateColor(Foreground));
		Out.SetPressedForeground(FSlateColor(Foreground));
		Out.SetDisabledForeground(FSlateColor(ButtonDisabledText));
		// SButton 的实际内边距 = 调用方 ContentPadding + 这里的 NormalPadding / PressedPadding。
		Out.SetNormalPadding(FMargin(12.0f, 4.0f));
		Out.SetPressedPadding(FMargin(12.0f, 5.0f, 12.0f, 3.0f));
		return Out;
	}

	/** 主按钮（蓝）：新增 / 提交等主动作；也用于帧模式按钮的「当前选中」态。 */
	inline const FButtonStyle& PrimaryButtonStyle()
	{
		static const FButtonStyle Style = MakeRoundedButtonStyle(ButtonPrimaryFill, ButtonPrimaryHoverFill, ButtonPrimaryPressedFill, ButtonPrimaryOutline, ButtonPrimaryText);
		return Style;
	}

	/** 次按钮（灰）：重新加载 / 帧模式按钮的未选中态等普通动作。 */
	inline const FButtonStyle& SecondaryButtonStyle()
	{
		static const FButtonStyle Style = MakeRoundedButtonStyle(ButtonSecondaryFill, ButtonSecondaryHoverFill, ButtonSecondaryPressedFill, ButtonSecondaryOutline, ButtonSecondaryText);
		return Style;
	}

	/** 危险按钮（红）：删除等破坏性动作。 */
	inline const FButtonStyle& DangerButtonStyle()
	{
		static const FButtonStyle Style = MakeRoundedButtonStyle(ButtonDangerFill, ButtonDangerHoverFill, ButtonDangerPressedFill, ButtonDangerOutline, ButtonDangerText);
		return Style;
	}

	/** 下拉框的按钮部分：与输入框同配色（深底、细描边、悬停 / 按下描边变亮），右侧保留 App 样式的下拉箭头。 */
	inline const FButtonStyle& ComboBoxFieldButtonStyle()
	{
		static const FButtonStyle Style = []()
		{
			FButtonStyle Out = MakeRoundedButtonStyle(InputBackground, InputBackground, InputBackground, InputOutline, InputText);
			Out.SetHovered(FSlateRoundedBoxBrush(InputBackground, 3.0f, InputHoverOutline, 1.0f));
			Out.SetPressed(FSlateRoundedBoxBrush(InputBackground, 3.0f, InputFocusedOutline, 1.0f));
			Out.SetNormalPadding(FMargin(8.0f, 4.0f));
			Out.SetPressedPadding(FMargin(8.0f, 5.0f, 8.0f, 3.0f));
			return Out;
		}();
		return Style;
	}

	// ---- 公共皮肤：输入框 / 下拉框样式 ----
	/** 单行输入框样式（SEditableTextBox）：深底圆角，悬停 / 焦点描边变亮，文字 9pt。 */
	inline const FEditableTextBoxStyle& InputStyle()
	{
		static const FEditableTextBoxStyle Style = []()
		{
			FEditableTextBoxStyle Out;
			Out.SetBackgroundImageNormal(FSlateRoundedBoxBrush(InputBackground, 3.0f, InputOutline, 1.0f));
			Out.SetBackgroundImageHovered(FSlateRoundedBoxBrush(InputBackground, 3.0f, InputHoverOutline, 1.0f));
			Out.SetBackgroundImageFocused(FSlateRoundedBoxBrush(InputBackground, 3.0f, InputFocusedOutline, 1.0f));
			Out.SetBackgroundImageReadOnly(FSlateRoundedBoxBrush(InputReadOnlyBackground, 3.0f, InputReadOnlyOutline, 1.0f));
			Out.SetForegroundColor(FSlateColor(InputText));
			Out.SetFocusedForegroundColor(FSlateColor(InputFocusText));
			Out.SetReadOnlyForegroundColor(FSlateColor(InputReadOnlyText));
			Out.SetPadding(FMargin(8.0f, 4.0f));
			Out.SetFont(MakeCJKFont(9));
			Out.TextStyle.SetColorAndOpacity(FSlateColor(InputText));
			return Out;
		}();
		return Style;
	}

	/** 下拉框样式（SComboBox）：沿用 App 样式「ComboBox」的箭头与内边距，按钮底图换成输入框配色。 */
	inline const FComboBoxStyle& ComboBoxSkinStyle()
	{
		static const FComboBoxStyle Style = []()
		{
			FComboBoxStyle Out = FAppStyle::Get().GetWidgetStyle<FComboBoxStyle>(TEXT("ComboBox"));
			FComboButtonStyle ComboButton = Out.ComboButtonStyle;
			ComboButton.SetButtonStyle(ComboBoxFieldButtonStyle());
			ComboButton.SetContentPadding(FMargin(8.0f, 3.0f));
			Out.SetComboButtonStyle(ComboButton);
			return Out;
		}();
		return Style;
	}

	// ---- 公共皮肤：卡片 / 胶囊工厂 ----
	/** 圆角卡片：外框底图 + 内边距，把内容包成一张卡片。 */
	inline TSharedRef<SWidget> MakeCard(const TSharedRef<SWidget>& Content, const FMargin& Padding = FMargin(12.0f, 10.0f))
	{
		return SNew(SBorder)
			.BorderImage(&CardBrush())
			.Padding(Padding)
			[
				Content
			];
	}

	/** 圆角子卡片：卡片里的条目（镜头列表的一条记录等）。 */
	inline TSharedRef<SWidget> MakeSubCard(const TSharedRef<SWidget>& Content, const FMargin& Padding = FMargin(10.0f, 8.0f))
	{
		return SNew(SBorder)
			.BorderImage(&SubCardBrush())
			.Padding(Padding)
			[
				Content
			];
	}

	/** 胶囊 / 徽标工厂：圆角底 + 小号字。Brush 为空时用灰色小胶囊。 */
	inline TSharedRef<SWidget> MakePill(const TAttribute<FText>& Text, const FSlateBrush* Brush = nullptr, const FLinearColor& TextColor = PillText, int32 FontSize = 8)
	{
		return SNew(SBorder)
			.BorderImage(Brush != nullptr ? Brush : &TagPillBrush())
			.Padding(FMargin(8.0f, 1.0f))
			[
				SNew(STextBlock)
				.Text(Text)
				.ColorAndOpacity(TextColor)
				.Font(MakeCJKFont(FontSize))
			];
	}

	/** 蓝色计数胶囊（「已开 N / M」「显示 N / 共 M」「共 N 条」）。 */
	inline TSharedRef<SWidget> MakeCounterPill(const TAttribute<FText>& Text)
	{
		return MakePill(Text, &CounterPillBrush(), CounterText);
	}

	/** 灰色标签胶囊（条数 / 中性信息）。 */
	inline TSharedRef<SWidget> MakeTagPill(const TAttribute<FText>& Text)
	{
		return MakePill(Text, &TagPillBrush(), PillText);
	}

	/** 模板徽标胶囊（Lumen / 路径追踪 / AOV / ID）。 */
	inline TSharedRef<SWidget> MakeTemplatePill(const TAttribute<FText>& Text)
	{
		return MakePill(Text, &TemplateBadgeBrush(), TemplateBadgeText);
	}
}
