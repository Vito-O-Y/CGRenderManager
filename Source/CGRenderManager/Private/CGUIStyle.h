#pragma once

#include "CoreMinimal.h"

class FSlateStyleSet;
class ISlateStyle;

/**
 * CGRenderManager 局部视觉系统。
 * 只注册插件自己的 Slate Style，不修改 FAppStyle / FCoreStyle，避免污染 UE 编辑器其他面板。
 */
class FCGUIStyle
{
public:
    static void Initialize();
    static void Shutdown();
    static bool IsInitialized();
    static const ISlateStyle& Get();

    static const FName StyleName;

    // Surface / text / semantic tokens
    static const FLinearColor& ColorCanvas();
    static const FLinearColor& ColorSidebar();
    static const FLinearColor& ColorPanel();
    static const FLinearColor& ColorCard();
    static const FLinearColor& ColorCardHover();
    static const FLinearColor& ColorBorder();
    static const FLinearColor& ColorTextPrimary();
    static const FLinearColor& ColorTextSecondary();
    static const FLinearColor& ColorTextMuted();
    static const FLinearColor& ColorAccent();
    static const FLinearColor& ColorAccentSoft();
    static const FLinearColor& ColorAccentStrong();
    static const FLinearColor& ColorSuccess();
    static const FLinearColor& ColorWarning();
    static const FLinearColor& ColorDanger();
    static const FLinearColor& ColorInfo();
    // 浅色前景（用于深色语义胶囊 / 预检提示上的文字与链接）。
    static const FLinearColor& ColorSuccessText();
    static const FLinearColor& ColorDangerText();
    static const FLinearColor& ColorWarningText();
    static const FLinearColor& ColorWarningMuted();
    static const FLinearColor& ColorInfoText();
    static const FLinearColor& ColorLink();

private:
    static TSharedPtr<FSlateStyleSet> StyleInstance;
};
