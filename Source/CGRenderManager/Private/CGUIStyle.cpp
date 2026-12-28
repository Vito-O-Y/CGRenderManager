#include "CGUIStyle.h"

#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Styling/SlateTypes.h"
#include "Styling/CoreStyle.h"
#include "Styling/AppStyle.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"

const FName FCGUIStyle::StyleName(TEXT("CGRenderManager.UI"));
TSharedPtr<FSlateStyleSet> FCGUIStyle::StyleInstance = nullptr;

namespace CGUIColors
{
    const FLinearColor Canvas       = FLinearColor(FColor(17, 19, 24));
    const FLinearColor Sidebar      = FLinearColor(FColor(21, 21, 21));
    const FLinearColor Panel        = FLinearColor(FColor(25, 29, 36));
    const FLinearColor SubCard      = FLinearColor(FColor(28, 33, 43));
    const FLinearColor Card         = FLinearColor(FColor(34, 40, 51));
    const FLinearColor CardHover    = FLinearColor(FColor(42, 50, 64));
    const FLinearColor Border       = FLinearColor(FColor(48, 56, 70));
    const FLinearColor TextPrimary  = FLinearColor(FColor(235, 239, 245));
    const FLinearColor TextSecond   = FLinearColor(FColor(166, 176, 190));
    const FLinearColor TextMuted    = FLinearColor(FColor(123, 134, 150));
    const FLinearColor Accent       = FLinearColor(FColor(54, 135, 232));
    const FLinearColor AccentSoft   = FLinearColor(FColor(31, 61, 92));
    const FLinearColor AccentStrong = FLinearColor(FColor(38, 92, 148));
    const FLinearColor AccentHover  = FLinearColor(FColor(72, 151, 245));
    const FLinearColor AccentDown   = FLinearColor(FColor(38, 108, 194));
    const FLinearColor Success      = FLinearColor(FColor(40, 185, 130));
    const FLinearColor Waiting      = FLinearColor(FColor(229, 163, 67));
    const FLinearColor Danger       = FLinearColor(FColor(228, 92, 98));
    const FLinearColor Info         = FLinearColor(FColor(85, 156, 225));
    const FLinearColor Disabled     = FLinearColor(FColor(78, 86, 98));
    // 浅色前景：深色语义胶囊 / 状态文字 / 链接文字。
    const FLinearColor SuccessText  = FLinearColor(FColor(118, 218, 179));
    const FLinearColor DangerText   = FLinearColor(FColor(255, 154, 159));
    const FLinearColor InfoText     = FLinearColor(FColor(140, 190, 240));
    const FLinearColor Link         = FLinearColor(FColor(114, 170, 232));
    // 镜头卡「生效范围」提示行：说明文字与加粗的取值片段。
    const FLinearColor TipText      = FLinearColor(FColor(142, 156, 175));
    const FLinearColor TipStrong    = FLinearColor(FColor(195, 208, 224));
    // 提交前检查：提示沿用琥珀色，警告改用红色标题 / 范围说明（细则与操作链接共用）。
    const FLinearColor PreflightTitle  = FLinearColor(FColor(241, 202, 136));
    const FLinearColor PreflightWarningTitle = FLinearColor(FColor(255, 181, 187));
    const FLinearColor PreflightDetail = FLinearColor(FColor(155, 167, 181));
    const FLinearColor PreflightMuted  = FLinearColor(FColor(151, 139, 118));
    const FLinearColor PreflightWarningMuted = FLinearColor(FColor(194, 140, 146));
    const FLinearColor PreflightAction = FLinearColor(FColor(156, 200, 247));
}

void FCGUIStyle::Initialize()
{
    if (StyleInstance.IsValid())
    {
        return;
    }

    TSharedRef<FSlateStyleSet> Style = MakeShared<FSlateStyleSet>(StyleName);

    // UE 5.6: FSlateRoundedBoxBrush is a brush implementation, not a style
    // definition type. Register it through the FSlateBrush* overload so the
    // style set stores the brush resource directly instead of instantiating
    // the generic DefinitionType::TypeName path.
    const auto SetBrush = [&Style](const FName PropertyName, FSlateBrush* Brush)
    {
        Style->Set(PropertyName, Brush);
    };
    const auto WithAlpha = [](const FLinearColor& Color, float Alpha)
    {
        return FLinearColor(Color.R, Color.G, Color.B, Alpha);
    };

    SetBrush("CG.Canvas", new FSlateRoundedBoxBrush(CGUIColors::Canvas, 0.0f));
    SetBrush("CG.Sidebar", new FSlateRoundedBoxBrush(CGUIColors::Sidebar, 0.0f));
    // 侧边栏品牌徽标「层叠光片（四层）」：Resources/BrandMark.png（144×144 透明底）按 36×36 逻辑尺寸显示。
    // 由样式集持有刷子所有权，打包时 Resources 目录随插件分发。
    if (const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("CGRenderManager")))
    {
        const FString BrandMarkPath = FPaths::ConvertRelativePathToFull(
            FPaths::Combine(Plugin->GetBaseDir(), TEXT("Resources"), TEXT("BrandMark.png")));
        SetBrush("CG.BrandMark", new FSlateDynamicImageBrush(FName(*BrandMarkPath), FVector2D(36.0, 36.0)));
        // 主工具栏按钮（LevelEditor 主工具栏 SlimToolBar 图标 20×20）与标签页图标（SDockTab 默认 16×16）
        // 共用同一张品牌图，统一掉引擎自带的场记板图标。
        SetBrush("CG.Icon.Toolbar", new FSlateDynamicImageBrush(FName(*BrandMarkPath), FVector2D(20.0, 20.0)));
        SetBrush("CG.Icon.Tab", new FSlateDynamicImageBrush(FName(*BrandMarkPath), FVector2D(16.0, 16.0)));
    }
    SetBrush("CG.Nav.Background", new FSlateRoundedBoxBrush(FLinearColor::White, 5.0f));
    SetBrush("CG.Selection.Background", new FSlateRoundedBoxBrush(CGUIColors::AccentSoft, 5.0f));
    SetBrush("CG.Selection.Border", new FSlateRoundedBoxBrush(CGUIColors::AccentSoft, 5.0f, CGUIColors::Accent, 1.0f));
	SetBrush("CG.Card", new FSlateRoundedBoxBrush(CGUIColors::Card, 6.0f, CGUIColors::Border, 1.0f));
	// 选中的小队列行：AccentSoft 底 + Accent 描边。SBorder 会把 BorderBackgroundColor 与刷子自身 tint 相乘，
	// 在 CG.Card 上再叠一层颜色只会更黑，所以选中态用独立的刷子。
	SetBrush("CG.Card.Selected", new FSlateRoundedBoxBrush(CGUIColors::AccentSoft, 6.0f, CGUIColors::Accent, 1.0f));
	SetBrush("CG.Card.Hover", new FSlateRoundedBoxBrush(CGUIColors::CardHover, 6.0f, CGUIColors::Border, 1.0f));
    SetBrush("CG.Panel", new FSlateRoundedBoxBrush(CGUIColors::Panel, 6.0f));
    SetBrush("CG.SubCard", new FSlateRoundedBoxBrush(CGUIColors::SubCard, 5.0f, CGUIColors::Border, 1.0f));
    // 嵌套子卡（如文件夹开关卡内的名字归类）：底色比一级 SubCard 更深、圆角更小，用来区分父子层级。
    SetBrush("CG.SubCard.Inset", new FSlateRoundedBoxBrush(CGUIColors::Panel, 4.0f, CGUIColors::Border, 1.0f));
    // 用于树形分组 / 可折叠区域，避免直接继承 UE 默认 ToolPanel.GroupBorder 的视觉。
    SetBrush("CG.GroupBorder", new FSlateRoundedBoxBrush(CGUIColors::SubCard, 5.0f, CGUIColors::Border, 1.0f));
    SetBrush("CG.Badge.Neutral", new FSlateRoundedBoxBrush(FLinearColor::White, 4.0f));
    SetBrush("CG.Badge.Success", new FSlateRoundedBoxBrush(FLinearColor(0.08f, 0.25f, 0.20f, 1.0f), 4.0f));
    SetBrush("CG.Badge.Danger", new FSlateRoundedBoxBrush(FLinearColor(0.29f, 0.13f, 0.15f, 1.0f), 4.0f));
    SetBrush("CG.Badge.Info", new FSlateRoundedBoxBrush(FLinearColor(0.10f, 0.20f, 0.32f, 1.0f), 4.0f));
    // 灯光拆解详情区：圆形「?」提示徽标（仅描边）与角色行卡片。
    SetBrush("CG.HelpBadge", new FSlateRoundedBoxBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f), 8.0f, FLinearColor(FColor(74, 85, 102)), 1.0f));
    SetBrush("CG.ActorRow", new FSlateRoundedBoxBrush(FLinearColor(FColor(30, 37, 49)), 5.0f, CGUIColors::Border, 1.0f));
    // 小队列拖动反馈：手柄三态、拖拽预览迷你卡、目标行插入线与轻微高亮。
    SetBrush("CG.DragHandle", new FSlateRoundedBoxBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f), 4.0f));
    SetBrush("CG.DragHandle.Hover", new FSlateRoundedBoxBrush(CGUIColors::CardHover, 4.0f, CGUIColors::Border, 1.0f));
    SetBrush("CG.DragHandle.Pressed", new FSlateRoundedBoxBrush(CGUIColors::AccentDown, 4.0f, CGUIColors::Accent, 1.0f));
    SetBrush("CG.DragPreview", new FSlateRoundedBoxBrush(CGUIColors::Card, 6.0f, CGUIColors::Accent, 1.0f));
    SetBrush("CG.DragPreview.Badge", new FSlateRoundedBoxBrush(CGUIColors::Accent, 4.0f));
    SetBrush("CG.DropIndicator", new FSlateRoundedBoxBrush(CGUIColors::Accent, 1.5f));
    SetBrush("CG.DropTarget", new FSlateRoundedBoxBrush(
        FLinearColor(CGUIColors::Accent.R, CGUIColors::Accent.G, CGUIColors::Accent.B, 0.12f), 5.0f,
        FLinearColor(CGUIColors::Accent.R, CGUIColors::Accent.G, CGUIColors::Accent.B, 0.85f), 1.0f));

    // 提交渲染页（2.2.12）：语义状态胶囊、镜头任务分组与 F12 键帽。
    SetBrush("CG.Transparent", new FSlateRoundedBoxBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f), 0.0f));
    SetBrush("CG.Pill.Neutral", new FSlateRoundedBoxBrush(FLinearColor(FColor(26, 32, 41)), 10.0f, FLinearColor(FColor(50, 61, 75)), 1.0f));
    SetBrush("CG.Pill.Success", new FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Success, 0.10f), 10.0f, WithAlpha(CGUIColors::Success, 0.27f), 1.0f));
    SetBrush("CG.Pill.Danger", new FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Danger, 0.13f), 10.0f, WithAlpha(CGUIColors::Danger, 0.38f), 1.0f));
    SetBrush("CG.Pill.Info", new FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Info, 0.12f), 10.0f, WithAlpha(CGUIColors::Info, 0.32f), 1.0f));
    SetBrush("CG.Submit.ListPanel", new FSlateRoundedBoxBrush(FLinearColor(FColor(22, 27, 34)), 5.0f, FLinearColor(FColor(40, 50, 63)), 1.0f));
    SetBrush("CG.Submit.ShotGroup", new FSlateRoundedBoxBrush(FLinearColor(FColor(32, 38, 49)), 6.0f, CGUIColors::Border, 1.0f));
	// 行底色与 ShotGroup 底色一致：给 5px 圆角，避免末行方角溢出分组卡片的圆角。
	SetBrush("CG.Submit.Row", new FSlateRoundedBoxBrush(FLinearColor(FColor(32, 38, 49)), 5.0f));
	SetBrush("CG.Submit.RowDivider", new FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Border, 0.58f), 0.0f));
	SetBrush("CG.Submit.FailRow", new FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Danger, 0.055f), 5.0f));
    SetBrush("CG.Submit.FailStrip", new FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Danger, 0.72f), 1.0f));
    SetBrush("CG.Submit.Keycap", new FSlateRoundedBoxBrush(FLinearColor(FColor(16, 48, 84)), 3.0f, WithAlpha(FLinearColor(FColor(222, 239, 255)), 0.38f), 1.0f));
    SetBrush("CG.Submit.InfoBadge", new FSlateRoundedBoxBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f), 7.0f, FLinearColor(FColor(82, 103, 127)), 1.0f));
    // 提交前检查（提示）：暗底琥珀描边 + 左侧 3px 竖条 + 圆形感叹号 + 行前小圆点。
    SetBrush("CG.Submit.Preflight", new FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Waiting, 0.065f), 5.0f, WithAlpha(CGUIColors::Waiting, 0.25f), 1.0f));
    SetBrush("CG.Submit.PreflightStrip", new FSlateRoundedBoxBrush(CGUIColors::Waiting, 1.5f));
    SetBrush("CG.Submit.PreflightIcon", new FSlateRoundedBoxBrush(CGUIColors::Waiting, 8.0f));
    SetBrush("CG.Submit.PreflightBullet", new FSlateRoundedBoxBrush(CGUIColors::Waiting, 1.5f));
    FButtonStyle PreflightLinkButton = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Waiting, 0.0f), 4.0f))
        .SetHovered(FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Waiting, 0.14f), 4.0f))
        .SetPressed(FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Waiting, 0.22f), 4.0f))
        .SetDisabled(FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Waiting, 0.0f), 4.0f))
        .SetNormalPadding(FMargin(6.0f, 3.0f))
        .SetPressedPadding(FMargin(6.0f, 4.0f, 6.0f, 2.0f));
    Style->Set("CG.Button.PreflightLink", PreflightLinkButton);
    // 提交前检查（警告）：使用红色语义色；报告中的提示行仍取上方琥珀色画笔。
    SetBrush("CG.Submit.PreflightWarning", new FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Danger, 0.07f), 5.0f, WithAlpha(CGUIColors::Danger, 0.30f), 1.0f));
    SetBrush("CG.Submit.PreflightWarningStrip", new FSlateRoundedBoxBrush(CGUIColors::Danger, 1.5f));
    SetBrush("CG.Submit.PreflightWarningIcon", new FSlateRoundedBoxBrush(CGUIColors::Danger, 8.0f));
    SetBrush("CG.Submit.PreflightWarningBullet", new FSlateRoundedBoxBrush(CGUIColors::Danger, 1.5f));
    FButtonStyle PreflightWarningLinkButton = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Danger, 0.0f), 4.0f))
        .SetHovered(FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Danger, 0.14f), 4.0f))
        .SetPressed(FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Danger, 0.22f), 4.0f))
        .SetDisabled(FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Danger, 0.0f), 4.0f))
        .SetNormalPadding(FMargin(6.0f, 3.0f))
        .SetPressedPadding(FMargin(6.0f, 4.0f, 6.0f, 2.0f));
    Style->Set("CG.Button.PreflightWarningLink", PreflightWarningLinkButton);

    const FSlateRoundedBoxBrush PrimaryNormal(CGUIColors::Accent, 5.0f);
    const FSlateRoundedBoxBrush PrimaryHover(CGUIColors::AccentHover, 5.0f);
    const FSlateRoundedBoxBrush PrimaryPressed(CGUIColors::AccentDown, 5.0f);
    const FSlateRoundedBoxBrush PrimaryDisabled(CGUIColors::Disabled, 5.0f);
    FButtonStyle PrimaryButton = FButtonStyle()
        .SetNormal(PrimaryNormal)
        .SetHovered(PrimaryHover)
        .SetPressed(PrimaryPressed)
        .SetDisabled(PrimaryDisabled)
        .SetNormalPadding(FMargin(12.0f, 7.0f))
        .SetPressedPadding(FMargin(12.0f, 8.0f, 12.0f, 6.0f));
    Style->Set("CG.Button.Primary", PrimaryButton);

    const FSlateRoundedBoxBrush SecondaryNormal(CGUIColors::Card, 5.0f, CGUIColors::Border, 1.0f);
    const FSlateRoundedBoxBrush SecondaryHover(CGUIColors::CardHover, 5.0f, CGUIColors::Accent, 1.0f);
    const FSlateRoundedBoxBrush SecondaryPressed(FLinearColor(0.12f, 0.17f, 0.24f, 1.0f), 5.0f, CGUIColors::Accent, 1.0f);
    FButtonStyle SecondaryButton = FButtonStyle()
        .SetNormal(SecondaryNormal)
        .SetHovered(SecondaryHover)
        .SetPressed(SecondaryPressed)
        .SetDisabled(PrimaryDisabled)
        .SetNormalPadding(FMargin(12.0f, 7.0f))
        .SetPressedPadding(FMargin(12.0f, 8.0f, 12.0f, 6.0f));
    Style->Set("CG.Button.Secondary", SecondaryButton);

    // 镜头列表的 Shot 按钮：未选中是深色描边小卡，选中是蓝色选中态；悬停 / 按下提亮。
    // 内边距为 0 —— 26px 高度由外层 SBox 限定，文字交给 VAlign_Center 垂直居中，不随字号撑高。
    FButtonStyle ShotButton = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(CGUIColors::SubCard, 5.0f, CGUIColors::Border, 1.0f))
        .SetHovered(FSlateRoundedBoxBrush(CGUIColors::CardHover, 5.0f, CGUIColors::Accent, 1.0f))
        .SetPressed(FSlateRoundedBoxBrush(CGUIColors::AccentSoft, 5.0f, CGUIColors::Accent, 1.0f))
        .SetDisabled(FSlateRoundedBoxBrush(CGUIColors::Panel, 5.0f, CGUIColors::Border, 1.0f))
        .SetNormalForeground(FSlateColor(CGUIColors::TextSecond))
        .SetHoveredForeground(FSlateColor(CGUIColors::TextPrimary))
        .SetPressedForeground(FSlateColor(CGUIColors::TextPrimary))
        .SetDisabledForeground(FSlateColor(CGUIColors::TextMuted))
        .SetNormalPadding(FMargin(0.0f))
        .SetPressedPadding(FMargin(0.0f));
    Style->Set("CG.Button.Shot", ShotButton);

    FButtonStyle ShotSelectedButton = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(CGUIColors::AccentSoft, 5.0f, CGUIColors::Accent, 1.0f))
        .SetHovered(FSlateRoundedBoxBrush(CGUIColors::AccentStrong, 5.0f, CGUIColors::AccentHover, 1.0f))
        .SetPressed(FSlateRoundedBoxBrush(CGUIColors::AccentDown, 5.0f, CGUIColors::AccentHover, 1.0f))
        .SetDisabled(FSlateRoundedBoxBrush(CGUIColors::Disabled, 5.0f))
        .SetNormalForeground(FSlateColor(FLinearColor::White))
        .SetHoveredForeground(FSlateColor(FLinearColor::White))
        .SetPressedForeground(FSlateColor(FLinearColor::White))
        .SetDisabledForeground(FSlateColor(CGUIColors::TextMuted))
        .SetNormalPadding(FMargin(0.0f))
        .SetPressedPadding(FMargin(0.0f));
    Style->Set("CG.Button.Shot.Selected", ShotSelectedButton);

    // 选中 Shot 左侧的竖向强调条（3x12，圆角 1.5 画成胶囊形）。
    SetBrush("CG.ShotIndicator", new FSlateRoundedBoxBrush(CGUIColors::Accent, 1.5f));

    // 镜头管理页（2.3.2）：帧范围模式三段切换。深色槽 + 两颗普通态按钮 + 选中态按钮（AccentSoft 底 + Accent 描边 + 白字）。
    SetBrush("CG.Segment", new FSlateRoundedBoxBrush(FLinearColor(FColor(21, 26, 34)), 5.0f, FLinearColor(FColor(42, 52, 65)), 1.0f));
    FButtonStyle SegmentButton = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f), 4.0f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(FColor(38, 46, 58)), 4.0f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(FColor(30, 37, 48)), 4.0f))
        .SetDisabled(FSlateRoundedBoxBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f), 4.0f))
        .SetNormalForeground(FSlateColor(FLinearColor(FColor(154, 167, 184))))
        .SetHoveredForeground(FSlateColor(CGUIColors::TextPrimary))
        .SetPressedForeground(FSlateColor(CGUIColors::TextPrimary))
        .SetDisabledForeground(FSlateColor(CGUIColors::TextMuted))
        .SetNormalPadding(FMargin(11.0f, 5.0f, 11.0f, 5.0f))
        .SetPressedPadding(FMargin(11.0f, 6.0f, 11.0f, 4.0f));
    Style->Set("CG.Button.Segment", SegmentButton);

    FButtonStyle SegmentSelectedButton = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(CGUIColors::AccentSoft, 4.0f, CGUIColors::Accent, 1.0f))
        .SetHovered(FSlateRoundedBoxBrush(CGUIColors::AccentStrong, 4.0f, CGUIColors::AccentHover, 1.0f))
        .SetPressed(FSlateRoundedBoxBrush(CGUIColors::AccentDown, 4.0f, CGUIColors::AccentHover, 1.0f))
        .SetDisabled(FSlateRoundedBoxBrush(CGUIColors::Disabled, 4.0f))
        .SetNormalForeground(FSlateColor(FLinearColor::White))
        .SetHoveredForeground(FSlateColor(FLinearColor::White))
        .SetPressedForeground(FSlateColor(FLinearColor::White))
        .SetDisabledForeground(FSlateColor(CGUIColors::TextMuted))
        .SetNormalPadding(FMargin(11.0f, 5.0f, 11.0f, 5.0f))
        .SetPressedPadding(FMargin(11.0f, 6.0f, 11.0f, 4.0f));
    Style->Set("CG.Button.Segment.Selected", SegmentSelectedButton);

    // 镜头卡的「删除」小按钮（深色底 + 描边 + 危险红字）与原地确认条上的「取消 / 确认删除」。
    FButtonStyle ShotDeleteButton = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(FColor(42, 50, 63)), 4.0f, FLinearColor(FColor(65, 76, 93)), 1.0f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(FColor(56, 48, 56)), 4.0f, CGUIColors::Danger, 1.0f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(FColor(66, 44, 52)), 4.0f, CGUIColors::Danger, 1.0f))
        .SetDisabled(FSlateRoundedBoxBrush(CGUIColors::Disabled, 4.0f))
        .SetNormalForeground(FSlateColor(CGUIColors::DangerText))
        .SetHoveredForeground(FSlateColor(FLinearColor::White))
        .SetPressedForeground(FSlateColor(FLinearColor::White))
        .SetDisabledForeground(FSlateColor(CGUIColors::TextMuted))
        .SetNormalPadding(FMargin(10.0f, 4.0f))
        .SetPressedPadding(FMargin(10.0f, 5.0f, 10.0f, 3.0f));
    Style->Set("CG.Button.ShotDelete", ShotDeleteButton);

    FButtonStyle InlineCancelButton = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(FColor(26, 32, 41)), 4.0f, FLinearColor(FColor(58, 70, 87)), 1.0f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(FColor(38, 46, 58)), 4.0f, FLinearColor(FColor(82, 103, 127)), 1.0f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(FColor(22, 27, 35)), 4.0f, FLinearColor(FColor(82, 103, 127)), 1.0f))
        .SetDisabled(FSlateRoundedBoxBrush(CGUIColors::Disabled, 4.0f))
        .SetNormalForeground(FSlateColor(CGUIColors::TextPrimary))
        .SetHoveredForeground(FSlateColor(FLinearColor::White))
        .SetPressedForeground(FSlateColor(FLinearColor::White))
        .SetDisabledForeground(FSlateColor(CGUIColors::TextMuted))
        .SetNormalPadding(FMargin(10.0f, 4.0f))
        .SetPressedPadding(FMargin(10.0f, 5.0f, 10.0f, 3.0f));
    Style->Set("CG.Button.InlineCancel", InlineCancelButton);

    FButtonStyle InlineDangerButton = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Danger, 0.16f), 4.0f, WithAlpha(CGUIColors::Danger, 0.55f), 1.0f))
        .SetHovered(FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Danger, 0.26f), 4.0f, CGUIColors::Danger, 1.0f))
        .SetPressed(FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Danger, 0.34f), 4.0f, CGUIColors::Danger, 1.0f))
        .SetDisabled(FSlateRoundedBoxBrush(CGUIColors::Disabled, 4.0f))
        .SetNormalForeground(FSlateColor(CGUIColors::DangerText))
        .SetHoveredForeground(FSlateColor(FLinearColor::White))
        .SetPressedForeground(FSlateColor(FLinearColor::White))
        .SetDisabledForeground(FSlateColor(CGUIColors::TextMuted))
        .SetNormalPadding(FMargin(10.0f, 4.0f))
        .SetPressedPadding(FMargin(10.0f, 5.0f, 10.0f, 3.0f));
    Style->Set("CG.Button.InlineDanger", InlineDangerButton);

    // 镜头卡底行：删除确认条底色、删除确认圆标、生效范围提示的圆形「!」徽标。
    SetBrush("CG.InlineConfirm", new FSlateRoundedBoxBrush(FLinearColor(FColor(32, 38, 49)), 5.0f, CGUIColors::Border, 1.0f));
    SetBrush("CG.DeleteBadge", new FSlateRoundedBoxBrush(WithAlpha(CGUIColors::Danger, 0.20f), 8.0f, WithAlpha(CGUIColors::Danger, 0.55f), 1.0f));
    SetBrush("CG.TipBadge", new FSlateRoundedBoxBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f), 7.0f, FLinearColor(FColor(82, 103, 127)), 1.0f));

    const FSlateRoundedBoxBrush QuietNormal(FLinearColor(0, 0, 0, 0), 4.0f);
    const FSlateRoundedBoxBrush QuietHover(FLinearColor(1, 1, 1, 0.055f), 4.0f);
    const FSlateRoundedBoxBrush QuietPressed(FLinearColor(1, 1, 1, 0.10f), 4.0f);
    FButtonStyle QuietButton = FButtonStyle()
        .SetNormal(QuietNormal)
        .SetHovered(QuietHover)
        .SetPressed(QuietPressed)
        .SetDisabled(QuietNormal)
        .SetNormalPadding(FMargin(10.0f, 7.0f))
        .SetPressedPadding(FMargin(10.0f, 8.0f, 10.0f, 6.0f));
    Style->Set("CG.Button.Quiet", QuietButton);

    // Navigation buttons use a neutral base; selected state is supplied by the widget attribute.
    const FSlateRoundedBoxBrush NavNormal(FLinearColor(1.0f, 1.0f, 1.0f, 0.0f), 5.0f);
    const FSlateRoundedBoxBrush NavHovered(FLinearColor(1.0f, 1.0f, 1.0f, 0.055f), 5.0f);
    const FSlateRoundedBoxBrush NavPressed(FLinearColor(1.0f, 1.0f, 1.0f, 0.09f), 5.0f);
    FButtonStyle NavButton = FButtonStyle()
        .SetNormal(NavNormal)
        .SetHovered(NavHovered)
        .SetPressed(NavPressed)
        .SetDisabled(NavNormal)
        .SetNormalPadding(FMargin(0.0f))
        .SetPressedPadding(FMargin(0.0f));
    Style->Set("CG.Button.Nav", NavButton);

    // 主工具栏 CG 入口按钮（2.3.13 · 方案 C）：暗底描边胶囊，和面板里的卡片 / 侧边栏选中态同一套语言。
    // 30 高 = 20px 图标 + 上下各 5；悬停描边亮成 Accent，按下更深；面板打开时换用下面的 Open 变体。
    const auto MakeToolbarButton = [](const FSlateRoundedBoxBrush& Normal, const FSlateRoundedBoxBrush& Hovered, const FSlateRoundedBoxBrush& Pressed, const FSlateRoundedBoxBrush& Disabled, const FLinearColor& NormalText, const FLinearColor& HotText)
    {
        return FButtonStyle()
            .SetNormal(Normal)
            .SetHovered(Hovered)
            .SetPressed(Pressed)
            .SetDisabled(Disabled)
            .SetNormalForeground(FSlateColor(NormalText))
            .SetHoveredForeground(FSlateColor(HotText))
            .SetPressedForeground(FSlateColor(HotText))
            .SetDisabledForeground(FSlateColor(CGUIColors::TextMuted))
            .SetNormalPadding(FMargin(10.0f, 5.0f, 12.0f, 5.0f))
            .SetPressedPadding(FMargin(10.0f, 5.0f, 12.0f, 5.0f));
    };
    Style->Set("CG.Button.Toolbar", MakeToolbarButton(
        FSlateRoundedBoxBrush(FLinearColor(FColor(27, 35, 49)), 5.0f, FLinearColor(FColor(60, 75, 95)), 1.0f),
        FSlateRoundedBoxBrush(FLinearColor(FColor(35, 47, 64)), 5.0f, FLinearColor(FColor(91, 143, 208)), 1.0f),
        FSlateRoundedBoxBrush(FLinearColor(FColor(22, 40, 62)), 5.0f, CGUIColors::Accent, 1.0f),
        FSlateRoundedBoxBrush(FLinearColor(FColor(30, 34, 41)), 5.0f, CGUIColors::Border, 1.0f),
        CGUIColors::TextPrimary,
        FLinearColor::White));

    // 打开态（面板标签页在前台）：AccentSoft 底 + Accent 描边，和侧边栏当前导航项选中态同款；悬停 / 按下不再跳色。
    const FSlateRoundedBoxBrush ToolbarOpenBrush(CGUIColors::AccentSoft, 5.0f, CGUIColors::Accent, 1.0f);
    Style->Set("CG.Button.Toolbar.Open", MakeToolbarButton(
        ToolbarOpenBrush, ToolbarOpenBrush, ToolbarOpenBrush, ToolbarOpenBrush,
        FLinearColor::White,
        FLinearColor::White));

    // 角色可见性四态：选中时使用的实色状态按钮（绿 / 琥珀 / 暗红 / 靛蓝）。
    const auto MakeStateButton = [](const FLinearColor& NormalColor, const FLinearColor& HoverColor, const FLinearColor& PressedColor, const FLinearColor& OutlineColor)
    {
        return FButtonStyle()
            .SetNormal(FSlateRoundedBoxBrush(NormalColor, 4.0f, OutlineColor, 1.0f))
            .SetHovered(FSlateRoundedBoxBrush(HoverColor, 4.0f, OutlineColor, 1.0f))
            .SetPressed(FSlateRoundedBoxBrush(PressedColor, 4.0f, OutlineColor, 1.0f))
            .SetDisabled(FSlateRoundedBoxBrush(CGUIColors::Disabled, 4.0f))
            .SetNormalPadding(FMargin(10.0f, 4.0f))
            .SetPressedPadding(FMargin(10.0f, 5.0f, 10.0f, 3.0f));
    };
    Style->Set("CG.Button.State.Visible", MakeStateButton(FLinearColor(FColor(30, 84, 66)), FLinearColor(FColor(37, 102, 80)), FLinearColor(FColor(24, 70, 55)), FLinearColor(FColor(46, 138, 104))));
    Style->Set("CG.Button.State.ShadowOnly", MakeStateButton(FLinearColor(FColor(84, 66, 28)), FLinearColor(FColor(102, 80, 34)), FLinearColor(FColor(70, 55, 23)), FLinearColor(FColor(160, 126, 58))));
    Style->Set("CG.Button.State.Hidden", MakeStateButton(FLinearColor(FColor(88, 40, 44)), FLinearColor(FColor(106, 48, 53)), FLinearColor(FColor(73, 33, 37)), FLinearColor(FColor(168, 78, 86))));
    Style->Set("CG.Button.State.Holdout", MakeStateButton(FLinearColor(FColor(34, 58, 92)), FLinearColor(FColor(42, 70, 110)), FLinearColor(FColor(28, 48, 77)), FLinearColor(FColor(84, 124, 178))));

    FEditableTextBoxStyle InputStyle = FAppStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox");
    InputStyle.BackgroundImageNormal = FSlateRoundedBoxBrush(CGUIColors::Panel, 4.0f, CGUIColors::Border, 1.0f);
    InputStyle.BackgroundImageHovered = FSlateRoundedBoxBrush(CGUIColors::CardHover, 4.0f, CGUIColors::Border, 1.0f);
    InputStyle.BackgroundImageFocused = FSlateRoundedBoxBrush(CGUIColors::Panel, 4.0f, CGUIColors::Accent, 1.0f);
    InputStyle.BackgroundImageReadOnly = FSlateRoundedBoxBrush(CGUIColors::Panel, 4.0f);
    InputStyle.ForegroundColor = FSlateColor(CGUIColors::TextPrimary);
    InputStyle.BackgroundColor = FSlateColor(FLinearColor::White);
    InputStyle.Padding = FMargin(9.0f, 6.0f);
    // 输入框文字同样缩一号（来自引擎 NormalText，默认 9 -> 8）。
    InputStyle.TextStyle.SetFontSize(InputStyle.TextStyle.Font.Size - 1.0f);
    Style->Set("CG.Input.Text", InputStyle);

    // 下拉框：沿用引擎 ComboBox 的展开箭头与弹出菜单，按钮外壳换成 CG 输入框外观。
    FComboBoxStyle ComboBoxStyle = FAppStyle::Get().GetWidgetStyle<FComboBoxStyle>(FName(TEXT("ComboBox")));
    ComboBoxStyle.ComboButtonStyle.ButtonStyle = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(CGUIColors::Panel, 4.0f, CGUIColors::Border, 1.0f))
        .SetHovered(FSlateRoundedBoxBrush(CGUIColors::CardHover, 4.0f, CGUIColors::Accent, 1.0f))
        .SetPressed(FSlateRoundedBoxBrush(CGUIColors::CardHover, 4.0f, CGUIColors::Accent, 1.0f))
        .SetDisabled(FSlateRoundedBoxBrush(CGUIColors::Panel, 4.0f))
        .SetNormalForeground(FSlateColor(CGUIColors::TextPrimary))
        .SetHoveredForeground(FSlateColor(CGUIColors::TextPrimary))
        .SetPressedForeground(FSlateColor(CGUIColors::TextPrimary))
        .SetDisabledForeground(FSlateColor(CGUIColors::TextMuted))
        .SetNormalPadding(FMargin(10.0f, 6.0f))
        .SetPressedPadding(FMargin(10.0f, 7.0f, 10.0f, 5.0f));
    Style->Set("CG.Combo", ComboBoxStyle);

    // 小队列行的模板下拉：外壳颜色与 CG.Combo / CG.Input.Text 一致（面板色底 + 描边，悬停/按下用强调描边），
    // 内边距沿用引擎默认 ComboBox 的紧凑规格（左右 8、上下 1），避免把 32px 行高的行撑高。
    FComboBoxStyle CompactComboBoxStyle(ComboBoxStyle);
    CompactComboBoxStyle.ComboButtonStyle.ButtonStyle
        .SetNormalPadding(FMargin(8.0f, 1.0f))
        .SetPressedPadding(FMargin(8.0f, 2.0f, 8.0f, 0.0f));
    Style->Set("CG.Combo.Compact", CompactComboBoxStyle);

    // 小队列行的名称预设下拉（只有箭头、无文字）：与 CG.Combo 同一外壳外观，但零内边距，
    // 让 24px 宽的外框刚好容纳 16px 箭头（默认 ComboButton 的 NormalPadding 8+8 会把箭头裁掉）。
    FButtonStyle ComboArrowButton = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(CGUIColors::Panel, 4.0f, CGUIColors::Border, 1.0f))
        .SetHovered(FSlateRoundedBoxBrush(CGUIColors::CardHover, 4.0f, CGUIColors::Accent, 1.0f))
        .SetPressed(FSlateRoundedBoxBrush(CGUIColors::CardHover, 4.0f, CGUIColors::Accent, 1.0f))
        .SetDisabled(FSlateRoundedBoxBrush(CGUIColors::Panel, 4.0f))
        .SetNormalForeground(FSlateColor(CGUIColors::TextPrimary))
        .SetHoveredForeground(FSlateColor(CGUIColors::TextPrimary))
        .SetPressedForeground(FSlateColor(CGUIColors::TextPrimary))
        .SetDisabledForeground(FSlateColor(CGUIColors::TextMuted))
        .SetNormalPadding(FMargin(0.0f))
        .SetPressedPadding(FMargin(0.0f));
    Style->Set("CG.Button.ComboArrow", ComboArrowButton);

    // 复选框：保留 Starship 的勾选图标，底框与前景色换成 CG 主题色。
    FCheckBoxStyle CheckBoxStyle = FAppStyle::Get().GetWidgetStyle<FCheckBoxStyle>(FName(TEXT("Checkbox")));
    // 注意：SCheckBox 里背景是用 SImage 画刷子画的，SImage 的期望尺寸取自 Brush.ImageSize；
    // 必须显式给 18x18（与 Starship 默认底框一致），否则 ImageSize 为 0，未勾选时底框会被布局成 0x0 而“消失”。
    const FVector2f CheckBoxImageSize(18.0f, 18.0f);
    CheckBoxStyle.SetBackgroundImage(FSlateRoundedBoxBrush(CGUIColors::Panel, 2.0f, CGUIColors::Border, 1.0f, CheckBoxImageSize));
    CheckBoxStyle.SetBackgroundHoveredImage(FSlateRoundedBoxBrush(CGUIColors::Panel, 2.0f, CGUIColors::Accent, 1.0f, CheckBoxImageSize));
    CheckBoxStyle.SetBackgroundPressedImage(FSlateRoundedBoxBrush(CGUIColors::CardHover, 2.0f, CGUIColors::Accent, 1.0f, CheckBoxImageSize));
    CheckBoxStyle.SetForegroundColor(FSlateColor(CGUIColors::Accent));
    CheckBoxStyle.SetHoveredForegroundColor(FSlateColor(CGUIColors::AccentHover));
    CheckBoxStyle.SetPressedForegroundColor(FSlateColor(CGUIColors::AccentDown));
    CheckBoxStyle.SetCheckedForegroundColor(FSlateColor(CGUIColors::Accent));
    CheckBoxStyle.SetCheckedHoveredForegroundColor(FSlateColor(CGUIColors::AccentHover));
    CheckBoxStyle.SetCheckedPressedForegroundColor(FSlateColor(CGUIColors::AccentDown));
    CheckBoxStyle.SetPadding(FMargin(4.0f, 4.0f));
    Style->Set("CG.CheckBox", CheckBoxStyle);

    // 侧边栏品牌标题：7 个汉字 Bold 17（记录 #119 在 15 基础上放大 2 号；36 徽标 + 11 间距 + 标题约 166px，仍在 200px 可视宽度内）。
    Style->Set("CG.Font.Brand", FCoreStyle::GetDefaultFontStyle("Bold", 17));
    Style->Set("CG.Font.Title", FCoreStyle::GetDefaultFontStyle("Bold", 17));
    Style->Set("CG.Font.PageTitle", FCoreStyle::GetDefaultFontStyle("Bold", 21));
    Style->Set("CG.Font.Section", FCoreStyle::GetDefaultFontStyle("Bold", 13));
    Style->Set("CG.Font.Body", FCoreStyle::GetDefaultFontStyle("Regular", 11));
    Style->Set("CG.Font.BodyBold", FCoreStyle::GetDefaultFontStyle("Bold", 11));
    Style->Set("CG.Font.Small", FCoreStyle::GetDefaultFontStyle("Regular", 9));
    Style->Set("CG.Font.SmallBold", FCoreStyle::GetDefaultFontStyle("Bold", 9));
    Style->Set("CG.Font.Tiny", FCoreStyle::GetDefaultFontStyle("Regular", 8));
    Style->Set("CG.Font.TinyBold", FCoreStyle::GetDefaultFontStyle("Bold", 8));
    Style->Set("CG.Font.Chevron", FCoreStyle::GetDefaultFontStyle("Regular", 15));

    // 按钮 .Text(...) 的文字默认取引擎 ButtonText（Regular 9）；这里注册缩一号的 8 号样式，
    // 并把字色固定为纯白（引擎 ButtonText 是 UseForeground，会跟随环境前景色，和「+ 新增镜头」按钮的纯白不一致）。
    FTextBlockStyle ButtonTextStyle = FCoreStyle::Get().GetWidgetStyle<FTextBlockStyle>(FName(TEXT("ButtonText")));
    ButtonTextStyle.SetFontSize(ButtonTextStyle.Font.Size - 1.0f);
    ButtonTextStyle.SetColorAndOpacity(FSlateColor(FLinearColor::White));
    Style->Set("CG.ButtonText", ButtonTextStyle);

    StyleInstance = Style;
    FSlateStyleRegistry::RegisterSlateStyle(Style.Get());
}

void FCGUIStyle::Shutdown()
{
    if (!StyleInstance.IsValid())
    {
        return;
    }

    FSlateStyleRegistry::UnRegisterSlateStyle(StyleInstance->GetStyleSetName());
    ensure(StyleInstance.IsUnique());
    StyleInstance.Reset();
}

bool FCGUIStyle::IsInitialized()
{
    return StyleInstance.IsValid();
}

const ISlateStyle& FCGUIStyle::Get()
{
    check(StyleInstance.IsValid());
    return *StyleInstance;
}

#define CGUI_COLOR_ACCESSOR(Name, Value) const FLinearColor& FCGUIStyle::Name() { return CGUIColors::Value; }
CGUI_COLOR_ACCESSOR(ColorCanvas, Canvas)
CGUI_COLOR_ACCESSOR(ColorSidebar, Sidebar)
CGUI_COLOR_ACCESSOR(ColorPanel, Panel)
CGUI_COLOR_ACCESSOR(ColorCard, Card)
CGUI_COLOR_ACCESSOR(ColorCardHover, CardHover)
CGUI_COLOR_ACCESSOR(ColorBorder, Border)
CGUI_COLOR_ACCESSOR(ColorTextPrimary, TextPrimary)
CGUI_COLOR_ACCESSOR(ColorTextSecondary, TextSecond)
CGUI_COLOR_ACCESSOR(ColorTextMuted, TextMuted)
CGUI_COLOR_ACCESSOR(ColorAccent, Accent)
CGUI_COLOR_ACCESSOR(ColorAccentSoft, AccentSoft)
CGUI_COLOR_ACCESSOR(ColorAccentStrong, AccentStrong)
CGUI_COLOR_ACCESSOR(ColorSuccess, Success)
CGUI_COLOR_ACCESSOR(ColorWaiting, Waiting)
CGUI_COLOR_ACCESSOR(ColorDanger, Danger)
CGUI_COLOR_ACCESSOR(ColorInfo, Info)
CGUI_COLOR_ACCESSOR(ColorSuccessText, SuccessText)
CGUI_COLOR_ACCESSOR(ColorDangerText, DangerText)
CGUI_COLOR_ACCESSOR(ColorInfoText, InfoText)
CGUI_COLOR_ACCESSOR(ColorLink, Link)
CGUI_COLOR_ACCESSOR(ColorTipText, TipText)
CGUI_COLOR_ACCESSOR(ColorTipStrong, TipStrong)
CGUI_COLOR_ACCESSOR(ColorPreflightTitle, PreflightTitle)
CGUI_COLOR_ACCESSOR(ColorPreflightWarningTitle, PreflightWarningTitle)
CGUI_COLOR_ACCESSOR(ColorPreflightDetail, PreflightDetail)
CGUI_COLOR_ACCESSOR(ColorPreflightMuted, PreflightMuted)
CGUI_COLOR_ACCESSOR(ColorPreflightWarningMuted, PreflightWarningMuted)
CGUI_COLOR_ACCESSOR(ColorPreflightAction, PreflightAction)
#undef CGUI_COLOR_ACCESSOR
