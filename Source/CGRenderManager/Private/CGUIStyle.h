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
    static const FLinearColor& ColorWaiting();
    static const FLinearColor& ColorDanger();
    static const FLinearColor& ColorInfo();
    static const FLinearColor& ColorSuccessText();
    static const FLinearColor& ColorDangerText();
    static const FLinearColor& ColorInfoText();
    static const FLinearColor& ColorLink();
    /** 镜头卡「生效范围」提示行：说明文字与加粗的取值片段。 */
    static const FLinearColor& ColorTipText();
    static const FLinearColor& ColorTipStrong();
    /** 提交前检查：警告红色 / 提示琥珀色的标题、说明与「去处理 ›」链接。 */
    static const FLinearColor& ColorPreflightTitle();
    static const FLinearColor& ColorPreflightWarningTitle();
    static const FLinearColor& ColorPreflightDetail();
    static const FLinearColor& ColorPreflightMuted();
    static const FLinearColor& ColorPreflightWarningMuted();
    static const FLinearColor& ColorPreflightAction();

private:
    static TSharedPtr<FSlateStyleSet> StyleInstance;
};
