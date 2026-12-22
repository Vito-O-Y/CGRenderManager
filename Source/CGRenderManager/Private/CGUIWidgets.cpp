#include "CGUIWidgets.h"

#include "CGUIStyle.h"
#include "Styling/SlateStyle.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/Layout/SScrollBox.h"

void SCGCard::Construct(const FArguments& InArgs)
{
    TSharedRef<SVerticalBox> ContentBox = SNew(SVerticalBox);

    if (!InArgs._Title.IsEmpty())
    {
        ContentBox->AddSlot().AutoHeight()
        [
            SNew(STextBlock)
            .Text(InArgs._Title)
            .Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
            .ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
        ];
    }

    if (!InArgs._Description.IsEmpty())
    {
        ContentBox->AddSlot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 0.0f)
        [
            SNew(STextBlock)
            .Text(InArgs._Description)
            .Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
            .ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
            .AutoWrapText(true)
        ];
    }

    ContentBox->AddSlot().AutoHeight().Padding(InArgs._ContentPadding)
    [
        InArgs._Content.Widget
    ];

    ChildSlot
    [
        SNew(SBorder)
        .BorderImage(FCGUIStyle::Get().GetBrush("CG.Card"))
        .Padding(InArgs._Padding)
        [
            ContentBox
        ]
    ];
}

void SCGSectionHeader::Construct(const FArguments& InArgs)
{
    TSharedRef<SVerticalBox> Header = SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(STextBlock)
            .Text(InArgs._Title)
            .Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Section"))
            .ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
        ];

    if (!InArgs._Description.IsEmpty())
    {
        Header->AddSlot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 0.0f)
        [
            SNew(STextBlock)
            .Text(InArgs._Description)
            .Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
            .ColorAndOpacity(FCGUIStyle::ColorTextSecondary())
            .AutoWrapText(true)
        ];
    }

    ChildSlot [ Header ];
}

void SCGStatusBadge::Construct(const FArguments& InArgs)
{
    ChildSlot
    [
        SNew(SBorder)
        .BorderImage(FCGUIStyle::Get().GetBrush("CG.Badge.Neutral"))
        .BorderBackgroundColor(InArgs._Background)
        .Padding(FMargin(8.0f, 3.0f))
        [
            SNew(STextBlock)
            .Text(InArgs._Text)
            .Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
            .ColorAndOpacity(InArgs._Color)
        ]
    ];
}

void SCGActionButton::Construct(const FArguments& InArgs)
{
    const TCHAR* StyleKey = TEXT("CG.Button.Secondary");
    if (InArgs._Variant == EVariant::Primary)
    {
        StyleKey = TEXT("CG.Button.Primary");
    }
    else if (InArgs._Variant == EVariant::Quiet)
    {
        StyleKey = TEXT("CG.Button.Quiet");
    }

    ChildSlot
    [
        SNew(SButton)
        .ButtonStyle(&FCGUIStyle::Get().GetWidgetStyle<FButtonStyle>(FName(StyleKey)))
        .IsEnabled(InArgs._IsEnabled)
        .OnClicked(InArgs._OnClicked)
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            SNew(STextBlock)
            .Text(InArgs._Text)
            .Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
            .ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
        ]
    ];
}

void SCGFieldRow::Construct(const FArguments& InArgs)
{
    TSharedRef<SVerticalBox> LabelBox = SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(STextBlock)
            .Text(InArgs._Label)
            .Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
            .ColorAndOpacity(FCGUIStyle::ColorTextPrimary())
        ];

    if (!InArgs._Description.IsEmpty())
    {
        LabelBox->AddSlot().AutoHeight().Padding(0.0f, 3.0f, 8.0f, 0.0f)
        [
            SNew(STextBlock)
            .Text(InArgs._Description)
            .Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Small"))
            .ColorAndOpacity(FCGUIStyle::ColorTextMuted())
            .AutoWrapText(true)
        ];
    }

    ChildSlot
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 16.0f, 0.0f)
        [
            SNew(SBox).WidthOverride(InArgs._LabelWidth)
            [ LabelBox ]
        ]
        + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
        [ InArgs._Content.Widget ]
    ];
}


void SCGTextInput::Construct(const FArguments& InArgs)
{
    ChildSlot
    [
        SNew(SEditableTextBox)
        .Style(&FCGUIStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(FName(TEXT("CG.Input.Text"))))
        .Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Body"))
        .Text(InArgs._Text)
        .HintText(InArgs._HintText)
        .IsReadOnly(InArgs._IsReadOnly)
        .OnTextChanged(InArgs._OnTextChanged)
        .OnTextCommitted(InArgs._OnTextCommitted)
    ];
}

void SCGUIStyleGallery::Construct(const FArguments& InArgs)
{
    PreviewComboItems.Reset();
    PreviewComboItems.Add(MakeShared<FString>(TEXT("Lumen")));
    PreviewComboItems.Add(MakeShared<FString>(TEXT("路径追踪")));
    PreviewComboItems.Add(MakeShared<FString>(TEXT("AOV")));

    ChildSlot
    [
        SNew(SBorder)
        .BorderImage(FCGUIStyle::Get().GetBrush("CG.Panel"))
        .Padding(24.0f)
        [
            SNew(SScrollBox)
            + SScrollBox::Slot()
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 18.0f)
                [
                    SNew(SCGSectionHeader)
                    .Title(FText::FromString(TEXT("UI 2.0 控件预览")))
                    .Description(FText::FromString(TEXT("Dark Studio · Slate Design System / UE 5.6.1")))
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f)
                [
                    SNew(SCGCard)
                    .Title(FText::FromString(TEXT("操作按钮")))
                    .Description(FText::FromString(TEXT("主操作、次操作与低权重操作保持明确层级。")))
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 8.0f, 0.0f)
                        [ SNew(SCGActionButton).Text(FText::FromString(TEXT("生成渲染队列"))).Variant(SCGActionButton::EVariant::Primary).OnClicked(FOnClicked::CreateLambda([] { return FReply::Handled(); })) ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 8.0f, 0.0f)
                        [ SNew(SCGActionButton).Text(FText::FromString(TEXT("刷新"))).Variant(SCGActionButton::EVariant::Secondary).OnClicked(FOnClicked::CreateLambda([] { return FReply::Handled(); })) ]
                        + SHorizontalBox::Slot().AutoWidth()
                        [ SNew(SCGActionButton).Text(FText::FromString(TEXT("更多"))).Variant(SCGActionButton::EVariant::Quiet).OnClicked(FOnClicked::CreateLambda([] { return FReply::Handled(); })) ]
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f)
                [
                    SNew(SCGCard)
                    .Title(FText::FromString(TEXT("任务状态")))
                    .ContentPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 10.0f, 0.0f)
                        [ SNew(SCGStatusBadge).Text(FText::FromString(TEXT("已完成"))).Color(FCGUIStyle::ColorSuccess()).Background(FLinearColor(0.08f, 0.25f, 0.20f, 1.0f)) ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 10.0f, 0.0f)
                        [ SNew(SCGStatusBadge).Text(FText::FromString(TEXT("等待中"))).Color(FCGUIStyle::ColorWarning()).Background(FLinearColor(0.28f, 0.20f, 0.10f, 1.0f)) ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 10.0f, 0.0f)
                        [ SNew(SCGStatusBadge).Text(FText::FromString(TEXT("渲染失败"))).Color(FCGUIStyle::ColorDanger()).Background(FLinearColor(0.29f, 0.13f, 0.15f, 1.0f)) ]
                        + SHorizontalBox::Slot().AutoWidth()
                        [ SNew(SCGStatusBadge).Text(FText::FromString(TEXT("渲染中"))).Color(FCGUIStyle::ColorInfo()).Background(FLinearColor(0.10f, 0.20f, 0.32f, 1.0f)) ]
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f)
                [
                    SNew(SCGCard)
                    .Title(FText::FromString(TEXT("表单控件")))
                    .ContentPadding(FMargin(0.0f, 14.0f, 0.0f, 0.0f))
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
                        [
                            SNew(SCGFieldRow)
                            .Label(FText::FromString(TEXT("输出目录")))
                            .Description(FText::FromString(TEXT("渲染文件保存的根目录。")))
                            [ SNew(SCGTextInput).Text(FText::FromString(TEXT("Project/Render"))).HintText(FText::FromString(TEXT("选择输出目录"))) ]
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
                        [
                            SNew(SCGFieldRow)
                            .Label(FText::FromString(TEXT("渲染模板")))
                            [
                                SNew(SComboBox<TSharedPtr<FString>>)
                                .OptionsSource(&PreviewComboItems)
                                .OnGenerateWidget_Lambda([](TSharedPtr<FString> Item) -> TSharedRef<SWidget>
                                {
                                    return SNew(STextBlock).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Tiny")).Text(Item.IsValid() ? FText::FromString(*Item) : FText::GetEmpty());
                                })
                                [ SNew(STextBlock).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Tiny")).Text(FText::FromString(TEXT("Lumen"))) ]
                            ]
                        ]
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            SNew(SCheckBox)
                            .IsChecked(ECheckBoxState::Checked)
                            [ SNew(STextBlock).Font(FCGUIStyle::Get().GetFontStyle("CG.Font.Tiny")).Text(FText::FromString(TEXT("启用 EXR 输出"))).ColorAndOpacity(FCGUIStyle::ColorTextPrimary()) ]
                        ]
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SCGCard)
                    .Title(FText::FromString(TEXT("渲染进度")))
                    .ContentPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
                    [
                        SNew(SProgressBar)
                        .Percent(0.68f)
                        .FillColorAndOpacity(FCGUIStyle::ColorAccent())
                    ]
                ]
            ]
        ]
    ];
}
