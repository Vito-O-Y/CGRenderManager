#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/DeclarativeSyntaxSupport.h"

class SBorder;

/** 通用卡片容器：可选标题/说明，内容由调用方完全控制。 */
class SCGCard : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCGCard)
        : _Title(FText::GetEmpty())
        , _Description(FText::GetEmpty())
        , _Padding(FMargin(16.0f))
        , _ContentPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f))
    {}
        SLATE_ARGUMENT(FText, Title)
        SLATE_ARGUMENT(FText, Description)
        SLATE_ARGUMENT(FMargin, Padding)
        SLATE_ARGUMENT(FMargin, ContentPadding)
        SLATE_DEFAULT_SLOT(FArguments, Content)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
};

/** 页面内统一的分组标题。 */
class SCGSectionHeader : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCGSectionHeader)
        : _Title(FText::GetEmpty())
        , _Description(FText::GetEmpty())
    {}
        SLATE_ARGUMENT(FText, Title)
        SLATE_ARGUMENT(FText, Description)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
};

/** 状态标签。状态文本与颜色由调用者显式指定，避免业务状态与 UI 控件耦合。 */
class SCGStatusBadge : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCGStatusBadge)
        : _Text(FText::GetEmpty())
        , _Color(FLinearColor::White)
        , _Background(FLinearColor(0.19f, 0.22f, 0.27f, 1.0f))
    {}
        SLATE_ARGUMENT(FText, Text)
        SLATE_ARGUMENT(FLinearColor, Color)
        SLATE_ARGUMENT(FLinearColor, Background)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
};

/** 可复用操作按钮。 */
class SCGActionButton : public SCompoundWidget
{
public:
    enum class EVariant : uint8 { Primary, Secondary, Quiet };

    SLATE_BEGIN_ARGS(SCGActionButton)
        : _Text(FText::GetEmpty())
        , _Variant(EVariant::Secondary)
        , _IsEnabled(true)
    {}
        SLATE_ARGUMENT(FText, Text)
        SLATE_ARGUMENT(EVariant, Variant)
        SLATE_ARGUMENT(bool, IsEnabled)
        SLATE_EVENT(FOnClicked, OnClicked)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
};

/** 带标签和辅助说明的字段行；输入控件通过 Content 插槽传入。 */
class SCGFieldRow : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCGFieldRow)
        : _Label(FText::GetEmpty())
        , _Description(FText::GetEmpty())
        , _LabelWidth(150.0f)
    {}
        SLATE_ARGUMENT(FText, Label)
        SLATE_ARGUMENT(FText, Description)
        SLATE_ARGUMENT(float, LabelWidth)
        SLATE_DEFAULT_SLOT(FArguments, Content)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
};


/** 使用 CG 主题的单行文本输入框，委托由页面传入。 */
class SCGTextInput : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCGTextInput)
        : _Text(FText::GetEmpty())
        , _HintText(FText::GetEmpty())
        , _IsReadOnly(false)
    {}
        SLATE_ARGUMENT(FText, Text)
        SLATE_ARGUMENT(FText, HintText)
        SLATE_ARGUMENT(bool, IsReadOnly)
        SLATE_EVENT(FOnTextChanged, OnTextChanged)
        SLATE_EVENT(FOnTextCommitted, OnTextCommitted)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
};

/** 视觉控件样例页：供开发期间在 UE 内检查主题与交互控件，不连接任何业务数据。 */
class SCGUIStyleGallery : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCGUIStyleGallery) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

private:
    TArray<TSharedPtr<FString>> PreviewComboItems;
};
