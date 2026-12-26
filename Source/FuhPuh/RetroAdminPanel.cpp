#include "RetroAdminPanel.h"
#include "RetroBeatStation.h"
#include "RetroFinaleCastle.h"
#include "RetroGameplay.h"
#include "RetroPullupEncounter.h"
#include "RetroSawRoom.h"
#include "RetroShootingGallery.h"
#include "RetroTrailNpc.h"
#include "Components/BoxComponent.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

static ARetroPuzzleDirector* FindAdminDirector(UWorld* World)
{
    if (!World) return nullptr;
    for (TActorIterator<ARetroPuzzleDirector> It(World); It; ++It)
    {
        return *It;
    }
    return nullptr;
}

void SRetroAdminPanel::InitStyles()
{
    const FLinearColor Gold(0.76f, 0.61f, 0.32f, 0.90f);
    const FLinearColor BrightGold(0.96f, 0.82f, 0.46f, 1.f);
    const FLinearColor Teal(0.32f, 0.80f, 0.84f, 0.98f);

    TpBtnStyle = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.09f, 0.08f, 0.065f, 0.96f), 4.f, FLinearColor(0.46f, 0.36f, 0.21f, 0.78f), 1.1f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.19f, 0.15f, 0.10f, 0.98f), 4.f, BrightGold, 1.5f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.06f, 0.05f, 0.04f, 0.98f), 4.f, Gold, 1.2f))
        .SetNormalPadding(FMargin(0.f))
        .SetPressedPadding(FMargin(0.f, 1.f, 0.f, 0.f));

    CheatBtnStyle = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.085f, 0.075f, 0.065f, 0.96f), 4.f, FLinearColor(0.42f, 0.36f, 0.25f, 0.75f), 1.1f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.17f, 0.14f, 0.11f, 0.98f), 4.f, BrightGold, 1.5f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.05f, 0.045f, 0.04f, 0.98f), 4.f, Gold, 1.2f))
        .SetNormalPadding(FMargin(0.f))
        .SetPressedPadding(FMargin(0.f, 1.f, 0.f, 0.f));

    CheatActiveBtnStyle = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.07f, 0.20f, 0.22f, 0.98f), 4.f, Teal, 1.6f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.09f, 0.26f, 0.29f, 0.99f), 4.f, FLinearColor(0.50f, 0.95f, 0.98f, 1.f), 1.8f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.05f, 0.15f, 0.17f, 0.99f), 4.f, Teal, 1.5f))
        .SetNormalPadding(FMargin(0.f))
        .SetPressedPadding(FMargin(0.f, 1.f, 0.f, 0.f));

    AccentBtnStyle = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.22f, 0.16f, 0.08f, 0.96f), 4.f, Gold, 1.4f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.34f, 0.24f, 0.11f, 0.99f), 4.f, BrightGold, 1.8f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.14f, 0.10f, 0.05f, 0.98f), 4.f, Gold, 1.4f))
        .SetNormalPadding(FMargin(0.f))
        .SetPressedPadding(FMargin(0.f, 1.f, 0.f, 0.f));
}

FSlateFontInfo SRetroAdminPanel::MakeFont(float Size, FName Typeface) const
{
    if (MenuFont.IsValid())
    {
        return FSlateFontInfo(MenuFont.Get(), Size, Typeface);
    }
    return FCoreStyle::GetDefaultFontStyle(Typeface, FMath::RoundToInt(Size));
}

void SRetroAdminPanel::Construct(const FArguments& InArgs)
{
    OwnerPC = InArgs._OwnerPC;
    OnClose = InArgs._OnClose;
    MenuFont = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
    InitStyles();

    const FLinearColor Backdrop(0.01f, 0.01f, 0.01f, 0.45f);
    const FLinearColor OuterTeal(0.30f, 0.74f, 0.78f, 0.92f);
    const FLinearColor TrimDark(0.04f, 0.035f, 0.03f, 0.96f);
    const FLinearColor InnerGold(0.68f, 0.54f, 0.28f, 0.65f);
    const FLinearColor PanelBg(0.06f, 0.052f, 0.044f, 0.95f);

    ChildSlot
    [
        SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(Backdrop)
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(OuterTeal)
            .Padding(FMargin(2.f))
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(TrimDark)
                .Padding(FMargin(3.f))
                [
                    SNew(SBorder)
                    .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(InnerGold)
                    .Padding(FMargin(1.f))
                    [
                        SNew(SBorder)
                        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                        .BorderBackgroundColor(PanelBg)
                        .Padding(FMargin(22.f, 18.f))
                        [
                            SNew(SBox)
                            .WidthOverride(820.f)
                            [
                                SAssignNew(RootContent, SVerticalBox)
                            ]
                        ]
                    ]
                ]
            ]
        ]
    ];

    RebuildContent();
}

FReply SRetroAdminPanel::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
    const FKey K = InKeyEvent.GetKey();
    if (K == EKeys::F4 || K == EKeys::Insert || K == EKeys::Escape)
    {
        OnClose.ExecuteIfBound();
        return FReply::Handled();
    }
    return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

TSharedRef<SWidget> SRetroAdminPanel::MakeDivider()
{
    return SNew(SBox)
        .HeightOverride(1.f)
        .Padding(FMargin(0.f, 5.f))
        [
            SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.55f, 0.45f, 0.25f, 0.40f))
        ];
}

TSharedRef<SWidget> SRetroAdminPanel::MakeSectionHeader(const FText& Title)
{
    return SNew(SBox)
        .Padding(FMargin(2.f, 6.f, 2.f, 4.f))
        [
            SNew(STextBlock)
            .Text(Title)
            .Font(MakeFont(10.f, FName("Bold")))
            .ColorAndOpacity(FLinearColor(0.46f, 0.90f, 0.92f, 0.98f))
        ];
}

TSharedRef<SWidget> SRetroAdminPanel::MakeButton(const FText& Label, const FButtonStyle& Style, FOnClicked OnClicked, float Height, FLinearColor TextColor)
{
    return SNew(SBox)
        .HeightOverride(Height)
        .Padding(FMargin(0.f, 2.f))
        [
            SNew(SButton)
            .ButtonStyle(&Style)
            .ContentPadding(FMargin(10.f, 0.f))
            .HAlign(HAlign_Left)
            .VAlign(VAlign_Center)
            .OnClicked(OnClicked)
            [
                SNew(STextBlock)
                .Text(Label)
                .Font(MakeFont(9.8f, FName("Regular")))
                .ColorAndOpacity(TextColor)
            ]
        ];
}

void SRetroAdminPanel::RebuildContent()
{
    if (!RootContent.IsValid()) return;
    RootContent->ClearChildren();

    UWorld* World = OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr;
    ARetroCharacter* Hero = World ? Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(World, 0)) : nullptr;
    ARetroPuzzleDirector* Director = FindAdminDirector(World);

    const FVector Pos = Hero ? Hero->GetActorLocation() : FVector::ZeroVector;
    const float SpeedMult = Hero ? Hero->GetAdminSpeedMultiplier() : 1.f;
    const bool bNoclip = Hero ? Hero->IsAdminNoclip() : false;
    const bool bIgnoreFog = Director ? Director->bAdminIgnoreFog : false;
    const bool bMistClear = Director ? Director->bMistCleared : false;

    const FLinearColor Gold(0.95f, 0.80f, 0.44f, 1.f);
    const FLinearColor Cyan(0.55f, 0.95f, 0.97f, 1.f);
    const FLinearColor Paper(0.88f, 0.84f, 0.72f, 1.f);

    // Header
    RootContent->AddSlot().AutoHeight()
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(STextBlock)
                .Text(FText::FromString(TEXT("АДМИН-ПАНЕЛЬ / ТЕСТЕР   [F4 / Insert]")))
                .Font(MakeFont(13.5f, FName("Bold")))
                .ColorAndOpacity(Gold)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 2.f, 0.f, 0.f))
            [
                SNew(STextBlock)
                .Text(FText::FromString(FString::Printf(TEXT("Позиция: X=%.0f  Y=%.0f  Z=%.0f"), Pos.X, Pos.Y, Pos.Z)))
                .Font(MakeFont(9.2f))
                .ColorAndOpacity(FLinearColor(0.72f, 0.68f, 0.58f, 1.f))
            ]
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
        [
            SNew(SBox).WidthOverride(120.f).HeightOverride(30.f)
            [
                SNew(SButton)
                .ButtonStyle(&AccentBtnStyle)
                .ContentPadding(FMargin(0.f))
                .HAlign(HAlign_Center)
                .VAlign(VAlign_Center)
                .OnClicked_Lambda([this]() {
                    OnClose.ExecuteIfBound();
                    return FReply::Handled();
                })
                [
                    SNew(STextBlock)
                    .Text(FText::FromString(TEXT("Закрыть")))
                    .Font(MakeFont(10.f, FName("Bold")))
                    .ColorAndOpacity(Gold)
                ]
            ]
        ]
    ];

    RootContent->AddSlot().AutoHeight() [ MakeDivider() ];

    // Two-column body
    TSharedPtr<SVerticalBox> LeftCol;
    TSharedPtr<SVerticalBox> RightCol;

    RootContent->AddSlot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 4.f))
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1.05f).Padding(FMargin(0.f, 0.f, 12.f, 0.f))
        [
            SAssignNew(LeftCol, SVerticalBox)
        ]
        + SHorizontalBox::Slot().AutoWidth()
        [
            SNew(SBox).WidthOverride(1.f)
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(0.55f, 0.45f, 0.25f, 0.35f))
            ]
        ]
        + SHorizontalBox::Slot().FillWidth(0.95f).Padding(FMargin(12.f, 0.f, 0.f, 0.f))
        [
            SAssignNew(RightCol, SVerticalBox)
        ]
    ];

    // LEFT COLUMN: Teleports
    LeftCol->AddSlot().AutoHeight() [ MakeSectionHeader(FText::FromString(TEXT("ТЕЛЕПОРТ К ЛОКАЦИЯМ И NPC"))) ];
    LeftCol->AddSlot().AutoHeight() [ MakeButton(FText::FromString(TEXT("0. Стартовая комната")), TpBtnStyle, FOnClicked::CreateLambda([this]() {
        TeleportToWorld(FVector(-200.f, 0.f, 98.f), 0.f, 0.f, TEXT("Стартовая комната"));
        return FReply::Handled();
    })) ];
    LeftCol->AddSlot().AutoHeight() [ MakeButton(FText::FromString(TEXT("0б. Выход из пещеры (начало тропы)")), TpBtnStyle, FOnClicked::CreateLambda([this]() {
        TeleportToWorld(FVector(2350.f, 120.f, 98.f), 0.f, 0.f, TEXT("Выход из пещеры"));
        return FReply::Handled();
    })) ];
    LeftCol->AddSlot().AutoHeight() [ MakeButton(FText::FromString(TEXT("1. Ефим — путаница в диалоге")), TpBtnStyle, FOnClicked::CreateLambda([this]() {
        TeleportToNpcPreset(static_cast<uint8>(ERetroNpcPreset::ConfusionDialogue), 220.f, TEXT("Ефим"));
        return FReply::Handled();
    })) ];
    LeftCol->AddSlot().AutoHeight() [ MakeButton(FText::FromString(TEXT("2. Семён — дуэль на пистолетах")), TpBtnStyle, FOnClicked::CreateLambda([this]() {
        TeleportToNpcPreset(static_cast<uint8>(ERetroNpcPreset::PistolDuel), 240.f, TEXT("Семён"));
        return FReply::Handled();
    })) ];
    LeftCol->AddSlot().AutoHeight() [ MakeButton(FText::FromString(TEXT("3. Глеб — Комната Пилы (снаружи)")), TpBtnStyle, FOnClicked::CreateLambda([this]() {
        TeleportToNpcPreset(static_cast<uint8>(ERetroNpcPreset::SawExperiment), 220.f, TEXT("Глеб"));
        return FReply::Handled();
    })) ];
    LeftCol->AddSlot().AutoHeight() [ MakeButton(FText::FromString(TEXT("3б. Внутрь Комнаты Пилы (баскетбол)")), AccentBtnStyle, FOnClicked::CreateLambda([this]() {
        TeleportIntoSawRoom();
        return FReply::Handled();
    }), 30.f, Gold) ];
    LeftCol->AddSlot().AutoHeight() [ MakeButton(FText::FromString(TEXT("4. Турник + PS1 дуэт (Егор)")), TpBtnStyle, FOnClicked::CreateLambda([this]() {
        TeleportToPullup();
        return FReply::Handled();
    })) ];
    LeftCol->AddSlot().AutoHeight() [ MakeButton(FText::FromString(TEXT("5. Федя + Тир «Операция Ы»")), TpBtnStyle, FOnClicked::CreateLambda([this]() {
        TeleportToNpcPreset(static_cast<uint8>(ERetroNpcPreset::ShootingGallery), 240.f, TEXT("Федя / Тир"));
        return FReply::Handled();
    })) ];
    LeftCol->AddSlot().AutoHeight() [ MakeButton(FText::FromString(TEXT("6. Славик + Студия Игоря (бит)")), TpBtnStyle, FOnClicked::CreateLambda([this]() {
        TeleportToNpcPreset(static_cast<uint8>(ERetroNpcPreset::BeatmakerIgor), 240.f, TEXT("Славик / Студия"));
        return FReply::Handled();
    })) ];
    LeftCol->AddSlot().AutoHeight() [ MakeButton(FText::FromString(TEXT("7. ФИНАЛ: Замок Злого Егора")), AccentBtnStyle, FOnClicked::CreateLambda([this]() {
        TeleportToFinaleCastle();
        return FReply::Handled();
    }), 30.f, Gold) ];

    // RIGHT COLUMN: Cheats
    RightCol->AddSlot().AutoHeight() [ MakeSectionHeader(FText::FromString(TEXT("СКОРОСТЬ БЕГА"))) ];
    TSharedPtr<SHorizontalBox> SpeedRow;
    RightCol->AddSlot().AutoHeight().Padding(FMargin(0.f, 2.f, 0.f, 6.f))
    [
        SAssignNew(SpeedRow, SHorizontalBox)
    ];
    for (float Mult : { 1.f, 2.f, 4.f, 8.f })
    {
        const bool bActive = FMath::IsNearlyEqual(SpeedMult, Mult, 0.1f);
        SpeedRow->AddSlot().FillWidth(1.f).Padding(FMargin(2.f, 0.f))
        [
            SNew(SBox).HeightOverride(30.f)
            [
                SNew(SButton)
                .ButtonStyle(bActive ? &CheatActiveBtnStyle : &CheatBtnStyle)
                .ContentPadding(FMargin(0.f))
                .HAlign(HAlign_Center)
                .VAlign(VAlign_Center)
                .OnClicked_Lambda([this, Mult]() {
                    if (UWorld* W = OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr)
                    {
                        if (auto* H = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(W, 0)))
                        {
                            H->SetAdminSpeedMultiplier(Mult);
                            StatusMessage = FString::Printf(TEXT("Скорость бега: %.0fx"), Mult);
                        }
                    }
                    RebuildContent();
                    return FReply::Handled();
                })
                [
                    SNew(STextBlock)
                    .Text(FText::FromString(FString::Printf(TEXT("%.0fx"), Mult)))
                    .Font(MakeFont(10.f, FName("Bold")))
                    .ColorAndOpacity(bActive ? Cyan : Paper)
                ]
            ]
        ];
    }

    RightCol->AddSlot().AutoHeight() [ MakeSectionHeader(FText::FromString(TEXT("ЧИТЫ И УСКОРЕНИЕ ТЕСТА"))) ];

    RightCol->AddSlot().AutoHeight() [ MakeButton(
        FText::FromString(bNoclip ? TEXT("Полёт / Ноуклип: ВКЛ (Space / Ctrl)") : TEXT("Полёт / Ноуклип: Выкл (Space / Ctrl)")),
        bNoclip ? CheatActiveBtnStyle : CheatBtnStyle,
        FOnClicked::CreateLambda([this, bNoclip]() {
            if (UWorld* W = OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr)
            {
                if (auto* H = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(W, 0)))
                {
                    H->SetAdminNoclip(!bNoclip);
                    StatusMessage = !bNoclip ? TEXT("Ноуклип включён (Space вверх / Ctrl вниз)") : TEXT("Ноуклип выключен");
                }
            }
            RebuildContent();
            return FReply::Handled();
        }),
        30.f, bNoclip ? Cyan : Paper
    ) ];

    RightCol->AddSlot().AutoHeight() [ MakeButton(
        FText::FromString(bIgnoreFog ? TEXT("Иммунитет к туману: ВКЛ") : TEXT("Иммунитет к туману: Выкл")),
        bIgnoreFog ? CheatActiveBtnStyle : CheatBtnStyle,
        FOnClicked::CreateLambda([this, bIgnoreFog]() {
            if (ARetroPuzzleDirector* D = FindAdminDirector(OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr))
            {
                D->bAdminIgnoreFog = !bIgnoreFog;
                if (D->bAdminIgnoreFog) D->FogDanger = 0.f;
                StatusMessage = D->bAdminIgnoreFog ? TEXT("Иммунитет к туману включён") : TEXT("Иммунитет к туману выключен");
            }
            RebuildContent();
            return FReply::Handled();
        }),
        30.f, bIgnoreFog ? Cyan : Paper
    ) ];

    RightCol->AddSlot().AutoHeight() [ MakeButton(
        FText::FromString(bMistClear ? TEXT("Туман: рассеян (нажми чтобы вернуть)") : TEXT("Рассеять туман в лесу")),
        bMistClear ? CheatActiveBtnStyle : CheatBtnStyle,
        FOnClicked::CreateLambda([this, bMistClear]() {
            if (ARetroPuzzleDirector* D = FindAdminDirector(OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr))
            {
                D->SetMistCleared(!bMistClear);
                StatusMessage = !bMistClear ? TEXT("Туман рассеивается") : TEXT("Туман возвращён");
            }
            RebuildContent();
            return FReply::Handled();
        }),
        30.f, bMistClear ? Cyan : Paper
    ) ];

    RightCol->AddSlot().AutoHeight() [ MakeButton(
        FText::FromString(TEXT("Открыть стартовую дверь (скип загадки)")),
        CheatBtnStyle,
        FOnClicked::CreateLambda([this]() {
            if (ARetroPuzzleDirector* D = FindAdminDirector(OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr))
            {
                D->AdminOpenStartGate();
                StatusMessage = TEXT("Стартовая дверь открыта!");
            }
            RebuildContent();
            return FReply::Handled();
        })
    ) ];

    RightCol->AddSlot().AutoHeight() [ MakeButton(
        FText::FromString(TEXT("Убрать все барьеры NPC на тропе")),
        CheatBtnStyle,
        FOnClicked::CreateLambda([this]() {
            RemoveAllNpcBlockers();
            RebuildContent();
            return FReply::Handled();
        })
    ) ];

    RightCol->AddSlot().AutoHeight() [ MakeButton(
        FText::FromString(TEXT("Пропустить текущую мини-игру")),
        AccentBtnStyle,
        FOnClicked::CreateLambda([this]() {
            SkipCurrentMiniGame();
            RebuildContent();
            return FReply::Handled();
        }),
        32.f, Gold
    ) ];

    RightCol->AddSlot().AutoHeight() [ MakeDivider() ];

    RightCol->AddSlot().AutoHeight() [ MakeButton(
        FText::FromString(TEXT("Полный рестарт уровня [R]")),
        CheatBtnStyle,
        FOnClicked::CreateLambda([this]() {
            if (auto* RPC = Cast<ARetroPlayerController>(OwnerPC.Get()))
            {
                RPC->SetAdminPanelOpen(false);
            }
            if (ARetroPuzzleDirector* D = FindAdminDirector(OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr))
            {
                D->RestartPuzzle();
            }
            return FReply::Handled();
        })
    ) ];

    if (!StatusMessage.IsEmpty())
    {
        RootContent->AddSlot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 0.f))
        [
            SNew(STextBlock)
            .Text(FText::FromString(StatusMessage))
            .Font(MakeFont(9.5f, FName("Bold")))
            .ColorAndOpacity(Cyan)
        ];
    }
}

void SRetroAdminPanel::PreparePlayerForTeleport()
{
    UWorld* World = OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr;
    if (!World) return;
    ARetroCharacter* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(World, 0));
    ARetroPuzzleDirector* Director = FindAdminDirector(World);

    if (Director)
    {
        Director->CloseDialogue();
        Director->ScreenFadeAlpha = 0.f;
        Director->ScreenFadeCaption.Empty();
    }
    for (TActorIterator<ARetroShootingGallery> It(World); It; ++It)
    {
        if (It->IsPlayerAtCounter()) It->StopShooting(Hero);
    }
    if (Hero)
    {
        Hero->SetCameraCrouchOffset(0.f);
        Hero->SetDuelPistolVisible(false);
        Hero->SetGalleryRifleVisible(false);
        if (UCharacterMovementComponent* MoveComp = Hero->GetCharacterMovement())
        {
            if (MoveComp->MovementMode == MOVE_None)
            {
                MoveComp->SetMovementMode(Hero->IsAdminNoclip() ? MOVE_Flying : MOVE_Walking);
            }
        }
    }
    if (OwnerPC.IsValid())
    {
        OwnerPC->SetIgnoreMoveInput(false);
        OwnerPC->SetIgnoreLookInput(false);
    }
}

void SRetroAdminPanel::TeleportToWorld(const FVector& Pos, float Yaw, float Pitch, const FString& Label)
{
    UWorld* World = OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr;
    if (!World) return;
    ARetroCharacter* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(World, 0));
    if (!Hero) return;

    PreparePlayerForTeleport();
    Hero->SetActorLocationAndRotation(Pos, FRotator(0.f, Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
    if (UCharacterMovementComponent* MoveComp = Hero->GetCharacterMovement())
    {
        MoveComp->StopMovementImmediately();
    }
    if (OwnerPC.IsValid())
    {
        OwnerPC->SetControlRotation(FRotator(Pitch, Yaw, 0.f));
    }
    StatusMessage = FString::Printf(TEXT("Телепорт: %s"), *Label);
    OnClose.ExecuteIfBound();
}

void SRetroAdminPanel::TeleportToNpcPreset(uint8 PresetValue, float FrontDist, const FString& Label)
{
    UWorld* World = OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr;
    if (!World) return;
    const ERetroNpcPreset Desired = static_cast<ERetroNpcPreset>(PresetValue);
    for (TActorIterator<ARetroTrailNpc> It(World); It; ++It)
    {
        if (It->Preset == Desired)
        {
            // Place player approaching from -X side facing +X toward the NPC
            const FVector Target = It->GetActorLocation();
            TeleportToWorld(FVector(Target.X - FrontDist, Target.Y, 98.f), 0.f, -2.f, Label);
            return;
        }
    }
    StatusMessage = FString::Printf(TEXT("NPC не найден: %s"), *Label);
}

void SRetroAdminPanel::TeleportIntoSawRoom()
{
    UWorld* World = OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr;
    if (!World) return;
    ARetroCharacter* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(World, 0));
    if (!Hero) return;

    for (TActorIterator<ARetroSawRoom> It(World); It; ++It)
    {
        PreparePlayerForTeleport();
        OnClose.ExecuteIfBound();
        It->StartEncounter(Hero);
        return;
    }
    StatusMessage = TEXT("Комната Пилы не найдена");
}

void SRetroAdminPanel::TeleportToPullup()
{
    UWorld* World = OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr;
    if (!World) return;
    for (TActorIterator<ARetroPullupEncounter> It(World); It; ++It)
    {
        const FVector Target = It->GetActorLocation();
        TeleportToWorld(FVector(Target.X - 320.f, Target.Y, 98.f), 0.f, 4.f, TEXT("Турник"));
        return;
    }
    StatusMessage = TEXT("Турник не найден");
}

void SRetroAdminPanel::TeleportToFinaleCastle()
{
    UWorld* World = OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr;
    if (!World) return;
    for (TActorIterator<ARetroFinaleCastle> It(World); It; ++It)
    {
        const FVector Target = It->GetActorLocation();
        TeleportToWorld(FVector(Target.X - 720.f, Target.Y, 98.f), 0.f, 8.f, TEXT("Замок Злого Егора"));
        return;
    }
    StatusMessage = TEXT("Финальный замок не найден");
}

void SRetroAdminPanel::RemoveAllNpcBlockers()
{
    UWorld* World = OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr;
    if (!World) return;
    int32 Count = 0;
    for (TActorIterator<ARetroTrailNpc> It(World); It; ++It)
    {
        It->bBlockTrailUntilCompleted = false;
        if (It->TrailBlocker)
        {
            It->TrailBlocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            ++Count;
        }
    }
    for (TActorIterator<ARetroPullupEncounter> It(World); It; ++It)
    {
        if (It->TrailBlocker)
        {
            It->TrailBlocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            ++Count;
        }
    }
    StatusMessage = FString::Printf(TEXT("Отключено барьеров: %d"), Count);
}

void SRetroAdminPanel::SkipCurrentMiniGame()
{
    UWorld* World = OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr;
    if (!World) return;
    ARetroCharacter* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(World, 0));
    if (!Hero) return;

    // 1. Inside Saw Room -> return to trail and complete Gleb
    for (TActorIterator<ARetroSawRoom> It(World); It; ++It)
    {
        if (It->IsPlayerInside())
        {
            ARetroTrailNpc* Guide = It->GuideNpc;
            It->ResetEncounter();
            PreparePlayerForTeleport();
            if (Guide)
            {
                const FVector GLoc = Guide->GetActorLocation();
                Hero->SetActorLocationAndRotation(FVector(GLoc.X - 200.f, GLoc.Y, 98.f), FRotator(0.f, 0.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
                Guide->FinishSawExperiment();
            }
            StatusMessage = TEXT("Комната Пилы пропущена");
            OnClose.ExecuteIfBound();
            return;
        }
    }

    // 2. Pull-up bar hanging or nearby -> complete immediately
    for (TActorIterator<ARetroPullupEncounter> It(World); It; ++It)
    {
        if (!It->bCompleted && (It->IsPlayerHanging() || FVector::Dist2D(Hero->GetActorLocation(), It->GetActorLocation()) <= 480.f))
        {
            for (int32 i = 0; i < 80 && !It->bCompleted; ++i)
            {
                It->TryPullClick(Hero);
            }
            StatusMessage = TEXT("Турник засчитан!");
            OnClose.ExecuteIfBound();
            return;
        }
    }

    // 3. Shooting gallery active or nearby -> complete immediately
    for (TActorIterator<ARetroShootingGallery> It(World); It; ++It)
    {
        if (!It->bCompleted && (It->IsPlayerAtCounter() || FVector::Dist2D(Hero->GetActorLocation(), It->GetActorLocation()) <= 600.f))
        {
            It->StopShooting(Hero);
            It->bCompleted = true;
            if (It->HostNpc) It->HostNpc->FinishShootingGallery();
            StatusMessage = TEXT("Тир пройден!");
            OnClose.ExecuteIfBound();
            return;
        }
    }

    // 4. Beatmaker station nearby -> complete immediately
    for (TActorIterator<ARetroBeatStation> It(World); It; ++It)
    {
        if (!It->bCompleted && FVector::Dist2D(Hero->GetActorLocation(), It->GetActorLocation()) <= 520.f)
        {
            It->ActiveLayers = 4;
            It->Stage = ERetroBeatStage::Completed;
            It->bCompleted = true;
            if (It->HostNpc) It->HostNpc->FinishBeatmakerEncounter(false);
            StatusMessage = TEXT("Бит и фристайл засчитаны!");
            OnClose.ExecuteIfBound();
            return;
        }
    }

    // 5. Finale castle nearby -> complete valve repair and clear mist
    for (TActorIterator<ARetroFinaleCastle> It(World); It; ++It)
    {
        if (!It->bCompleted && FVector::Dist2D(Hero->GetActorLocation(), It->GetActorLocation()) <= 1400.f)
        {
            if (ARetroPuzzleDirector* D = FindAdminDirector(World))
            {
                D->ClearForestMist();
                D->TriggerVictoryEnding();
            }
            It->Stage = ERetroFinaleStage::Completed;
            It->bCompleted = true;
            StatusMessage = TEXT("Финал завершён, туман рассеян!");
            OnClose.ExecuteIfBound();
            return;
        }
    }

    StatusMessage = TEXT("Рядом нет активной мини-игры");
}
