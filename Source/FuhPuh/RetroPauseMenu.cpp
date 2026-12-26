#include "RetroPauseMenu.h"
#include "RetroGameplay.h"
#include "RetroTrailNpc.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/AmbientSound.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

static const TCHAR* RetroSettingsSection = TEXT("/Script/FuhPuh.RetroSettings");

static FKey LoadKeyOrDefault(const TCHAR* Name, const FKey& DefaultKey)
{
    if (!GConfig) return DefaultKey;
    FString KeyStr;
    if (GConfig->GetString(RetroSettingsSection, Name, KeyStr, GGameUserSettingsIni) && !KeyStr.IsEmpty())
    {
        const FKey Parsed(*KeyStr);
        if (Parsed.IsValid()) return Parsed;
    }
    return DefaultKey;
}

static void SaveKey(const TCHAR* Name, const FKey& KeyValue)
{
    if (!GConfig || !KeyValue.IsValid()) return;
    GConfig->SetString(RetroSettingsSection, Name, *KeyValue.GetFName().ToString(), GGameUserSettingsIni);
}

FRetroUserSettings& FRetroUserSettings::Get()
{
    static FRetroUserSettings Instance;
    static bool bLoaded = false;
    if (!bLoaded)
    {
        bLoaded = true;
        Instance.Load();
    }
    return Instance;
}

void FRetroUserSettings::Load()
{
    if (!GConfig) return;

    // Gameplay
    GConfig->GetFloat(RetroSettingsSection, TEXT("MouseSensitivity"), MouseSensitivity, GGameUserSettingsIni);
    GConfig->GetBool(RetroSettingsSection, TEXT("bInvertMouseY"), bInvertMouseY, GGameUserSettingsIni);
    GConfig->GetFloat(RetroSettingsSection, TEXT("DuelWindowSeconds"), DuelWindowSeconds, GGameUserSettingsIni);

    // Keybinds
    KeyInteract = LoadKeyOrDefault(TEXT("KeyInteract"), EKeys::E);
    KeyRestart  = LoadKeyOrDefault(TEXT("KeyRestart"),  EKeys::R);
    KeyPauseAlt = LoadKeyOrDefault(TEXT("KeyPauseAlt"), EKeys::P);

    // Video
    GConfig->GetFloat(RetroSettingsSection, TEXT("CameraFov"), CameraFov, GGameUserSettingsIni);

    // Audio
    GConfig->GetFloat(RetroSettingsSection, TEXT("MasterVolume"), MasterVolume, GGameUserSettingsIni);
    GConfig->GetFloat(RetroSettingsSection, TEXT("MusicVolume"), MusicVolume, GGameUserSettingsIni);
    GConfig->GetFloat(RetroSettingsSection, TEXT("SfxVolume"), SfxVolume, GGameUserSettingsIni);
    GConfig->GetFloat(RetroSettingsSection, TEXT("VoiceVolume"), VoiceVolume, GGameUserSettingsIni);
    GConfig->GetFloat(RetroSettingsSection, TEXT("PauseDuckMultiplier"), PauseDuckMultiplier, GGameUserSettingsIni);

    // Interface
    GConfig->GetFloat(RetroSettingsSection, TEXT("HudFontScale"), HudFontScale, GGameUserSettingsIni);
    GConfig->GetBool(RetroSettingsSection, TEXT("bShowFps"), bShowFps, GGameUserSettingsIni);
    GConfig->GetBool(RetroSettingsSection, TEXT("bShowCrosshair"), bShowCrosshair, GGameUserSettingsIni);
    GConfig->GetBool(RetroSettingsSection, TEXT("bShowControlHints"), bShowControlHints, GGameUserSettingsIni);

    MouseSensitivity    = FMath::Clamp(MouseSensitivity, 0.4f, 2.0f);
    DuelWindowSeconds   = FMath::Clamp(DuelWindowSeconds, 0.4f, 1.5f);
    CameraFov           = FMath::Clamp(CameraFov, 75.f, 110.f);
    MasterVolume        = FMath::Clamp(MasterVolume, 0.f, 1.f);
    MusicVolume         = FMath::Clamp(MusicVolume, 0.f, 1.f);
    SfxVolume           = FMath::Clamp(SfxVolume, 0.f, 1.f);
    VoiceVolume         = FMath::Clamp(VoiceVolume, 0.f, 1.f);
    PauseDuckMultiplier = FMath::Clamp(PauseDuckMultiplier, 0.f, 1.f);
    HudFontScale        = FMath::Clamp(HudFontScale, 0.8f, 1.4f);
}

void FRetroUserSettings::Save() const
{
    if (!GConfig) return;

    GConfig->SetFloat(RetroSettingsSection, TEXT("MouseSensitivity"), MouseSensitivity, GGameUserSettingsIni);
    GConfig->SetBool(RetroSettingsSection, TEXT("bInvertMouseY"), bInvertMouseY, GGameUserSettingsIni);
    GConfig->SetFloat(RetroSettingsSection, TEXT("DuelWindowSeconds"), DuelWindowSeconds, GGameUserSettingsIni);

    SaveKey(TEXT("KeyInteract"), KeyInteract);
    SaveKey(TEXT("KeyRestart"),  KeyRestart);
    SaveKey(TEXT("KeyPauseAlt"), KeyPauseAlt);

    GConfig->SetFloat(RetroSettingsSection, TEXT("CameraFov"), CameraFov, GGameUserSettingsIni);

    GConfig->SetFloat(RetroSettingsSection, TEXT("MasterVolume"), MasterVolume, GGameUserSettingsIni);
    GConfig->SetFloat(RetroSettingsSection, TEXT("MusicVolume"), MusicVolume, GGameUserSettingsIni);
    GConfig->SetFloat(RetroSettingsSection, TEXT("SfxVolume"), SfxVolume, GGameUserSettingsIni);
    GConfig->SetFloat(RetroSettingsSection, TEXT("VoiceVolume"), VoiceVolume, GGameUserSettingsIni);
    GConfig->SetFloat(RetroSettingsSection, TEXT("PauseDuckMultiplier"), PauseDuckMultiplier, GGameUserSettingsIni);

    GConfig->SetFloat(RetroSettingsSection, TEXT("HudFontScale"), HudFontScale, GGameUserSettingsIni);
    GConfig->SetBool(RetroSettingsSection, TEXT("bShowFps"), bShowFps, GGameUserSettingsIni);
    GConfig->SetBool(RetroSettingsSection, TEXT("bShowCrosshair"), bShowCrosshair, GGameUserSettingsIni);
    GConfig->SetBool(RetroSettingsSection, TEXT("bShowControlHints"), bShowControlHints, GGameUserSettingsIni);

    GConfig->Flush(false, GGameUserSettingsIni);
}

static bool IsAmbientOrMusicComponent(const UAudioComponent* AC)
{
    if (!AC) return false;
    if (Cast<AAmbientSound>(AC->GetOwner()) != nullptr) return true;
    if (const USoundBase* Snd = AC->Sound)
    {
        const FString Name = Snd->GetName();
        if (Name.Contains(TEXT("Amb")) || Name.Contains(TEXT("Music")) || Name.Contains(TEXT("Drone"))
            || Name.Contains(TEXT("Wind")) || Name.Contains(TEXT("Forest")) || Name.Contains(TEXT("Room")))
        {
            return true;
        }
    }
    return false;
}

void FRetroUserSettings::ApplyAudioState(UWorld* World, bool bPaused) const
{
    if (!World) return;

    UAudioComponent* VoiceComp = nullptr;
    for (TActorIterator<ARetroPuzzleDirector> It(World); It; ++It)
    {
        VoiceComp = It->GetActiveVoiceComponent();
        break;
    }

    const float Duck = bPaused ? PauseDuckMultiplier : 1.0f;
    const bool bApplyMuffle = bPaused && PauseDuckMultiplier < 0.99f;

    for (TActorIterator<AActor> It(World); It; ++It)
    {
        TInlineComponentArray<UAudioComponent*> AudioComps;
        It->GetComponents<UAudioComponent>(AudioComps);
        for (UAudioComponent* AC : AudioComps)
        {
            if (!IsValid(AC)) continue;
            // Dispatch SetUISound(true) to the AudioThread so already-playing loops keep playing during SetPause(true).
            AC->SetUISound(true);
            if (bPaused)
            {
                AC->SetPaused(false);
            }

            float CategoryVol = SfxVolume;
            if (IsAmbientOrMusicComponent(AC))
            {
                CategoryVol = MusicVolume;
            }
            else if (AC == VoiceComp)
            {
                CategoryVol = VoiceVolume;
            }

            const float TargetVol = FMath::Clamp(MasterVolume * CategoryVol * Duck, 0.0f, 1.0f);
            AC->SetVolumeMultiplier(TargetVol);
            AC->SetLowPassFilterEnabled(bApplyMuffle);
            if (bApplyMuffle)
            {
                AC->SetLowPassFilterFrequency(1100.f);
            }
        }
    }
}

void FRetroUserSettings::ApplyToWorld(UWorld* World, bool bPaused) const
{
    if (!World) return;
    if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(World, 0))
    {
        if (auto* Hero = Cast<ARetroCharacter>(Pawn))
        {
            if (Hero->Camera)
            {
                Hero->Camera->SetFieldOfView(CameraFov);
            }
        }
    }
    for (TActorIterator<ARetroTrailNpc> It(World); It; ++It)
    {
        It->DuelReactionWindow = DuelWindowSeconds;
    }
    ApplyAudioState(World, bPaused);
}

void SRetroPauseMenu::InitStyles()
{
    const FLinearColor AntiqueGold(0.74f, 0.59f, 0.31f, 0.85f);
    const FLinearColor BrightGold(0.96f, 0.80f, 0.44f, 1.0f);
    const FLinearColor TealEdge(0.32f, 0.72f, 0.76f, 0.95f);

    ActionBtnStyle = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.09f, 0.075f, 0.06f, 0.96f), 5.f, FLinearColor(0.46f, 0.36f, 0.20f, 0.78f), 1.2f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.18f, 0.14f, 0.09f, 0.98f), 5.f, BrightGold, 1.6f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.06f, 0.05f, 0.04f, 0.98f), 5.f, AntiqueGold, 1.4f))
        .SetNormalPadding(FMargin(0.f))
        .SetPressedPadding(FMargin(0.f, 1.f, 0.f, 0.f));

    PrimaryBtnStyle = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.22f, 0.16f, 0.08f, 0.96f), 5.f, AntiqueGold, 1.5f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.34f, 0.24f, 0.11f, 0.99f), 5.f, BrightGold, 2.0f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.14f, 0.10f, 0.05f, 0.98f), 5.f, AntiqueGold, 1.5f))
        .SetNormalPadding(FMargin(0.f))
        .SetPressedPadding(FMargin(0.f, 1.f, 0.f, 0.f));

    StepBtnStyle = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.11f, 0.09f, 0.07f, 0.96f), 4.f, FLinearColor(0.55f, 0.43f, 0.23f, 0.85f), 1.1f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.25f, 0.19f, 0.10f, 0.99f), 4.f, BrightGold, 1.5f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.07f, 0.055f, 0.04f, 0.98f), 4.f, AntiqueGold, 1.1f))
        .SetNormalPadding(FMargin(0.f))
        .SetPressedPadding(FMargin(0.f, 1.f, 0.f, 0.f));

    TabBtnStyle = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.08f, 0.065f, 0.05f, 0.92f), 12.f, FLinearColor(0.42f, 0.33f, 0.19f, 0.65f), 1.1f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.16f, 0.13f, 0.09f, 0.96f), 12.f, AntiqueGold, 1.4f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.10f, 0.08f, 0.06f, 0.98f), 12.f, BrightGold, 1.4f))
        .SetNormalPadding(FMargin(0.f))
        .SetPressedPadding(FMargin(0.f, 1.f, 0.f, 0.f));

    ActiveTabBtnStyle = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.07f, 0.17f, 0.19f, 0.98f), 12.f, TealEdge, 1.8f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.09f, 0.22f, 0.24f, 0.99f), 12.f, FLinearColor(0.46f, 0.85f, 0.88f, 1.f), 2.0f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.06f, 0.14f, 0.16f, 0.99f), 12.f, TealEdge, 1.6f))
        .SetNormalPadding(FMargin(0.f))
        .SetPressedPadding(FMargin(0.f, 1.f, 0.f, 0.f));

    KeyBtnStyle = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.12f, 0.10f, 0.08f, 0.95f), 4.f, FLinearColor(0.55f, 0.43f, 0.24f, 0.85f), 1.2f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.22f, 0.17f, 0.10f, 0.98f), 4.f, BrightGold, 1.6f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.08f, 0.06f, 0.04f, 0.98f), 4.f, AntiqueGold, 1.2f))
        .SetNormalPadding(FMargin(0.f))
        .SetPressedPadding(FMargin(0.f, 1.f, 0.f, 0.f));

    ListeningKeyBtnStyle = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.08f, 0.20f, 0.22f, 0.98f), 4.f, TealEdge, 1.8f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.10f, 0.24f, 0.26f, 0.99f), 4.f, TealEdge, 2.0f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.07f, 0.16f, 0.18f, 0.99f), 4.f, TealEdge, 1.6f))
        .SetNormalPadding(FMargin(0.f))
        .SetPressedPadding(FMargin(0.f, 1.f, 0.f, 0.f));
}

FSlateFontInfo SRetroPauseMenu::MakeFont(float Size, FName Typeface) const
{
    if (MenuFont.IsValid())
    {
        return FSlateFontInfo(MenuFont.Get(), Size, Typeface);
    }
    return FCoreStyle::GetDefaultFontStyle(Typeface, FMath::RoundToInt(Size));
}

void SRetroPauseMenu::SetPreviewInfo(const FText& Title, const FText& Description)
{
    PreviewTitle = Title;
    PreviewDescription = Description;
}

void SRetroPauseMenu::Construct(const FArguments& InArgs)
{
    OwnerPC = InArgs._OwnerPC;
    OnResume = InArgs._OnResume;
    OnRestart = InArgs._OnRestart;
    OnQuit = InArgs._OnQuit;
    OnOpenAdmin = InArgs._OnOpenAdmin;
    MenuFont = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
    InitStyles();

    SetPreviewInfo(
        FText::FromString(TEXT("Видео и графика")),
        FText::FromString(TEXT("Все изменения применяются мгновенно и видны прямо за окном настроек."))
    );

    const FLinearColor BackdropColor(0.012f, 0.010f, 0.008f, 0.66f);
    const FLinearColor OuterGold(0.74f, 0.59f, 0.31f, 0.92f);
    const FLinearColor TrimDark(0.04f, 0.032f, 0.025f, 0.96f);
    const FLinearColor InnerGold(0.46f, 0.36f, 0.19f, 0.55f);
    const FLinearColor PanelBg(0.068f, 0.055f, 0.042f, 0.95f);

    ChildSlot
    [
        SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(BackdropColor)
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(OuterGold)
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
                        .Padding(FMargin(26.f, 20.f))
                        [
                            SAssignNew(PanelContent, SVerticalBox)
                        ]
                    ]
                ]
            ]
        ]
    ];

    RebuildContent();
}

FReply SRetroPauseMenu::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
    if (ListeningBindAction != NAME_None)
    {
        const FKey PressedKey = InKeyEvent.GetKey();
        if (PressedKey == EKeys::Escape)
        {
            ListeningBindAction = NAME_None;
            SetPreviewInfo(
                FText::FromString(TEXT("Назначение отменено")),
                FText::FromString(TEXT("Нажми на любую кнопку клавиши, чтобы переназначить действие."))
            );
            RebuildContent();
            return FReply::Handled();
        }
        if (PressedKey.IsValid() && !PressedKey.IsMouseButton() && !PressedKey.IsModifierKey())
        {
            FRetroUserSettings& S = FRetroUserSettings::Get();
            if (ListeningBindAction == FName("Interact"))      S.KeyInteract = PressedKey;
            else if (ListeningBindAction == FName("Restart"))  S.KeyRestart = PressedKey;
            else if (ListeningBindAction == FName("PauseAlt")) S.KeyPauseAlt = PressedKey;
            S.Save();

            if (ARetroPlayerController* RPC = Cast<ARetroPlayerController>(OwnerPC.Get()))
            {
                RPC->RebindPlayerKeys();
            }

            SetPreviewInfo(
                FText::FromString(TEXT("Клавиша сохранена")),
                FText::FromString(FString::Printf(TEXT("Назначена клавиша: %s"), *PressedKey.GetDisplayName().ToString()))
            );
            ListeningBindAction = NAME_None;
            RebuildContent();
            return FReply::Handled();
        }
        return FReply::Handled();
    }
    return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

void SRetroPauseMenu::RebuildContent()
{
    if (!PanelContent.IsValid()) return;
    PanelContent->ClearChildren();
    PanelContent->AddSlot()
    .AutoHeight()
    [
        bShowingSettings ? BuildSettingsPanel() : BuildMainPanel()
    ];
}

TSharedRef<SWidget> SRetroPauseMenu::MakeDivider()
{
    return SNew(SBox)
        .HeightOverride(1.f)
        .Padding(FMargin(0.f, 6.f))
        [
            SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.72f, 0.56f, 0.29f, 0.38f))
        ];
}

TSharedRef<SWidget> SRetroPauseMenu::MakeSectionHeader(const FText& Title)
{
    return SNew(SBox)
        .Padding(FMargin(6.f, 10.f, 6.f, 4.f))
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(FMargin(0.f, 0.f, 8.f, 0.f))
            [
                SNew(SBox).HeightOverride(1.f)
                [
                    SNew(SBorder)
                    .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(FLinearColor(0.68f, 0.54f, 0.28f, 0.28f))
                ]
            ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [
                SNew(STextBlock)
                .Text(Title)
                .Font(MakeFont(9.5f, FName("Bold")))
                .ColorAndOpacity(FLinearColor(0.88f, 0.72f, 0.38f, 0.96f))
            ]
            + SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(FMargin(8.f, 0.f, 0.f, 0.f))
            [
                SNew(SBox).HeightOverride(1.f)
                [
                    SNew(SBorder)
                    .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(FLinearColor(0.68f, 0.54f, 0.28f, 0.28f))
                ]
            ]
        ];
}

TSharedRef<SWidget> SRetroPauseMenu::BuildMeterBar(float Ratio, FLinearColor FillColor, float Width, float Height)
{
    const float Clamped = FMath::Clamp(Ratio, 0.0f, 1.0f);
    return SNew(SBox)
        .WidthOverride(Width)
        .HeightOverride(Height)
        [
            SNew(SOverlay)
            + SOverlay::Slot()
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(0.16f, 0.13f, 0.10f, 0.95f))
            ]
            + SOverlay::Slot()
            .HAlign(HAlign_Left)
            [
                SNew(SBox)
                .WidthOverride(Width * Clamped)
                [
                    SNew(SBorder)
                    .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(FillColor)
                ]
            ]
        ];
}

TSharedRef<SWidget> SRetroPauseMenu::MakeActionButton(const FText& Label, FOnClicked OnClickedDelegate, bool bPrimary, float MinWidth)
{
    return SNew(SBox)
        .MinDesiredWidth(MinWidth)
        .HeightOverride(40.f)
        .Padding(FMargin(0.f, 4.f))
        [
            SNew(SButton)
            .ButtonStyle(bPrimary ? &PrimaryBtnStyle : &ActionBtnStyle)
            .ContentPadding(FMargin(0.f))
            .HAlign(HAlign_Center)
            .VAlign(VAlign_Center)
            .OnClicked(OnClickedDelegate)
            [
                SNew(STextBlock)
                .Text(Label)
                .Font(MakeFont(12.f, bPrimary ? FName("Bold") : FName("Regular")))
                .ColorAndOpacity(bPrimary ? FLinearColor(0.98f, 0.92f, 0.76f, 1.f) : FLinearColor(0.90f, 0.85f, 0.73f, 1.f))
            ]
        ];
}

TSharedRef<SWidget> SRetroPauseMenu::MakeCycleRow(const FText& Label, const FText& ValueText, float FillRatio, FOnClicked OnPrev, FOnClicked OnNext, bool bAltRow, const FText& Desc)
{
    const FLinearColor Gold(0.91f, 0.75f, 0.41f, 1.f);
    const FLinearColor Paper(0.91f, 0.87f, 0.77f, 1.f);
    const FLinearColor RowBg = bAltRow ? FLinearColor(0.11f, 0.09f, 0.068f, 0.56f) : FLinearColor(0.055f, 0.045f, 0.036f, 0.36f);

    FOnClicked WrapPrev = FOnClicked::CreateLambda([this, Label, Desc, OnPrev]() {
        if (!Desc.IsEmpty()) SetPreviewInfo(Label, Desc);
        return OnPrev.IsBound() ? OnPrev.Execute() : FReply::Handled();
    });
    FOnClicked WrapNext = FOnClicked::CreateLambda([this, Label, Desc, OnNext]() {
        if (!Desc.IsEmpty()) SetPreviewInfo(Label, Desc);
        return OnNext.IsBound() ? OnNext.Execute() : FReply::Handled();
    });

    return SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(RowBg)
        .Padding(FMargin(10.f, 5.f))
        .ToolTipText(Desc)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot()
            .FillWidth(1.f)
            .VAlign(VAlign_Center)
            [
                SNew(STextBlock)
                .Text(Label)
                .Font(MakeFont(10.8f))
                .ColorAndOpacity(Paper)
            ]
            + SHorizontalBox::Slot()
            .AutoWidth()
            .VAlign(VAlign_Center)
            .Padding(FMargin(8.f, 0.f, 5.f, 0.f))
            [
                SNew(SBox)
                .WidthOverride(30.f)
                .HeightOverride(26.f)
                [
                    SNew(SButton)
                    .ButtonStyle(&StepBtnStyle)
                    .ContentPadding(FMargin(0.f))
                    .HAlign(HAlign_Center)
                    .VAlign(VAlign_Center)
                    .OnClicked(WrapPrev)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("−")))
                        .Font(MakeFont(13.5f, FName("Bold")))
                        .ColorAndOpacity(Gold)
                    ]
                ]
            ]
            + SHorizontalBox::Slot()
            .AutoWidth()
            .VAlign(VAlign_Center)
            [
                SNew(SBox)
                .WidthOverride(168.f)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot()
                    .AutoHeight()
                    .HAlign(HAlign_Center)
                    [
                        SNew(STextBlock)
                        .Text(ValueText)
                        .Font(MakeFont(10.5f, FName("Bold")))
                        .ColorAndOpacity(Gold)
                    ]
                    + SVerticalBox::Slot()
                    .AutoHeight()
                    .HAlign(HAlign_Center)
                    .Padding(FMargin(0.f, 3.f, 0.f, 0.f))
                    [
                        BuildMeterBar(FillRatio, Gold, 160.f, 4.5f)
                    ]
                ]
            ]
            + SHorizontalBox::Slot()
            .AutoWidth()
            .VAlign(VAlign_Center)
            .Padding(FMargin(5.f, 0.f, 0.f, 0.f))
            [
                SNew(SBox)
                .WidthOverride(30.f)
                .HeightOverride(26.f)
                [
                    SNew(SButton)
                    .ButtonStyle(&StepBtnStyle)
                    .ContentPadding(FMargin(0.f))
                    .HAlign(HAlign_Center)
                    .VAlign(VAlign_Center)
                    .OnClicked(WrapNext)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("+")))
                        .Font(MakeFont(13.5f, FName("Bold")))
                        .ColorAndOpacity(Gold)
                    ]
                ]
            ]
        ];
}

TSharedRef<SWidget> SRetroPauseMenu::MakeKeybindRow(const FText& Label, FName ActionName, const FKey& CurrentKey, bool bAltRow)
{
    const bool bListening = (ListeningBindAction == ActionName);
    const FLinearColor Paper(0.91f, 0.87f, 0.77f, 1.f);
    const FLinearColor KeyColor = bListening ? FLinearColor(0.55f, 0.94f, 0.96f, 1.f) : FLinearColor(0.92f, 0.77f, 0.42f, 1.f);
    const FLinearColor RowBg = bAltRow ? FLinearColor(0.11f, 0.09f, 0.068f, 0.56f) : FLinearColor(0.055f, 0.045f, 0.036f, 0.36f);
    const FText BtnLabel = bListening
        ? FText::FromString(TEXT("Нажми клавишу..."))
        : CurrentKey.GetDisplayName();

    return SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(RowBg)
        .Padding(FMargin(10.f, 5.f))
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
            [
                SNew(STextBlock).Text(Label).Font(MakeFont(10.8f)).ColorAndOpacity(Paper)
            ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [
                SNew(SBox).WidthOverride(180.f).HeightOverride(28.f)
                [
                    SNew(SButton)
                    .ButtonStyle(bListening ? &ListeningKeyBtnStyle : &KeyBtnStyle)
                    .ContentPadding(FMargin(0.f))
                    .HAlign(HAlign_Center)
                    .VAlign(VAlign_Center)
                    .OnClicked_Lambda([this, ActionName, Label]() {
                        ListeningBindAction = ActionName;
                        SetPreviewInfo(
                            Label,
                            FText::FromString(TEXT("Нажми новую клавишу на клавиатуре (или Esc для отмены)."))
                        );
                        FSlateApplication::Get().SetKeyboardFocus(AsShared());
                        RebuildContent();
                        return FReply::Handled();
                    })
                    [
                        SNew(STextBlock)
                        .Text(BtnLabel)
                        .Font(MakeFont(10.5f, FName("Bold")))
                        .ColorAndOpacity(KeyColor)
                    ]
                ]
            ]
        ];
}

TSharedRef<SWidget> SRetroPauseMenu::MakeStaticKeyRow(const FText& Label, const FText& KeyLabel, bool bAltRow)
{
    const FLinearColor RowBg = bAltRow ? FLinearColor(0.09f, 0.075f, 0.058f, 0.42f) : FLinearColor(0.048f, 0.04f, 0.032f, 0.28f);
    return SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(RowBg)
        .Padding(FMargin(10.f, 5.f))
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
            [
                SNew(STextBlock).Text(Label).Font(MakeFont(10.5f)).ColorAndOpacity(FLinearColor(0.76f, 0.72f, 0.63f, 1.f))
            ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [
                SNew(SBox).WidthOverride(180.f).HAlign(HAlign_Center)
                [
                    SNew(STextBlock).Text(KeyLabel).Font(MakeFont(10.2f)).ColorAndOpacity(FLinearColor(0.68f, 0.60f, 0.44f, 1.f))
                ]
            ]
        ];
}

TSharedRef<SWidget> SRetroPauseMenu::BuildMainPanel()
{
    const FLinearColor Gold(0.92f, 0.76f, 0.42f, 1.f);
    const FLinearColor Sub(0.74f, 0.69f, 0.58f, 1.f);
    const FRetroUserSettings& S = FRetroUserSettings::Get();

    return SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 2.f, 0.f, 4.f))
        [
            SNew(STextBlock)
            .Text(FText::FromString(TEXT("ПАУЗА")))
            .Font(MakeFont(20.f, FName("Bold")))
            .ColorAndOpacity(Gold)
        ]
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 0.f, 0.f, 4.f))
        [
            SNew(STextBlock)
            .Text(FText::FromString(TEXT("ЛЕСНАЯ ТРОПА  /  ПОРУЧЕНИЕ СТАРИКА")))
            .Font(MakeFont(9.5f))
            .ColorAndOpacity(Sub)
        ]
        + SVerticalBox::Slot().AutoHeight() [ MakeDivider() ]
        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 0.f))
        [
            MakeActionButton(FText::FromString(TEXT("Продолжить игру")), FOnClicked::CreateLambda([this]() {
                OnResume.ExecuteIfBound();
                return FReply::Handled();
            }), true)
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeActionButton(FText::FromString(TEXT("Настройки")), FOnClicked::CreateLambda([this]() {
                bShowingSettings = true;
                ListeningBindAction = NAME_None;
                RebuildContent();
                return FReply::Handled();
            }))
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeActionButton(FText::FromString(TEXT("Админ-панель [F4]")), FOnClicked::CreateLambda([this]() {
                OnOpenAdmin.ExecuteIfBound();
                return FReply::Handled();
            }))
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeActionButton(FText::FromString(TEXT("Начать сначала")), FOnClicked::CreateLambda([this]() {
                OnRestart.ExecuteIfBound();
                return FReply::Handled();
            }))
        ]
        + SVerticalBox::Slot().AutoHeight() [ MakeDivider() ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeActionButton(FText::FromString(TEXT("Выйти из игры")), FOnClicked::CreateLambda([this]() {
                OnQuit.ExecuteIfBound();
                return FReply::Handled();
            }))
        ]
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 8.f, 0.f, 0.f))
        [
            SNew(STextBlock)
            .Text(FText::FromString(FString::Printf(TEXT("Esc или %s — вернуться в игру"), *S.KeyPauseAlt.GetDisplayName().ToString())))
            .Font(MakeFont(9.f))
            .ColorAndOpacity(FLinearColor(0.60f, 0.55f, 0.46f, 1.f))
        ];
}

TSharedRef<SWidget> SRetroPauseMenu::BuildTabButton(const FText& Label, ERetroSettingsTab Tab)
{
    const bool bActive = (ActiveTab == Tab);
    const FLinearColor TextCol = bActive
        ? FLinearColor(0.66f, 0.96f, 0.98f, 1.f)
        : FLinearColor(0.84f, 0.77f, 0.62f, 0.92f);

    return SNew(SBox)
        .MinDesiredWidth(138.f)
        .HeightOverride(32.f)
        .Padding(FMargin(4.f, 0.f))
        [
            SNew(SButton)
            .ButtonStyle(bActive ? &ActiveTabBtnStyle : &TabBtnStyle)
            .ContentPadding(FMargin(10.f, 0.f))
            .HAlign(HAlign_Center)
            .VAlign(VAlign_Center)
            .OnClicked_Lambda([this, Tab]() {
                ActiveTab = Tab;
                ListeningBindAction = NAME_None;
                switch (Tab)
                {
                    case ERetroSettingsTab::Gameplay:
                        SetPreviewInfo(FText::FromString(TEXT("Игра")), FText::FromString(TEXT("Управление камерой и баланс сложности дуэли.")));
                        break;
                    case ERetroSettingsTab::Keybinds:
                        SetPreviewInfo(FText::FromString(TEXT("Назначение клавиш")), FText::FromString(TEXT("Нажми на кнопку клавиши, затем нажми новую кнопку на клавиатуре.")));
                        break;
                    case ERetroSettingsTab::Video:
                        SetPreviewInfo(FText::FromString(TEXT("Видео и графика")), FText::FromString(TEXT("Изменения качества, FOV и масштаба сразу видны на 3D-сцене за окном.")));
                        break;
                    case ERetroSettingsTab::Audio:
                        SetPreviewInfo(FText::FromString(TEXT("Аудио и пауза")), FText::FromString(TEXT("В паузе музыка и звуки не обрываются — они мягко приглушаются НЧ-фильтром.")));
                        break;
                    case ERetroSettingsTab::Interface:
                        SetPreviewInfo(FText::FromString(TEXT("Интерфейс")), FText::FromString(TEXT("Подстрой размер шрифта субтитров, прицел и подсказки управления.")));
                        break;
                }
                RebuildContent();
                return FReply::Handled();
            })
            [
                SNew(STextBlock)
                .Text(Label)
                .Font(MakeFont(10.5f, bActive ? FName("Bold") : FName("Regular")))
                .ColorAndOpacity(TextCol)
            ]
        ];
}

TSharedRef<SWidget> SRetroPauseMenu::BuildTabBar()
{
    return SNew(SBox)
        .Padding(FMargin(0.f, 0.f, 0.f, 8.f))
        .HAlign(HAlign_Center)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth() [ BuildTabButton(FText::FromString(TEXT("Игра")), ERetroSettingsTab::Gameplay) ]
            + SHorizontalBox::Slot().AutoWidth() [ BuildTabButton(FText::FromString(TEXT("Назначение клавиш")), ERetroSettingsTab::Keybinds) ]
            + SHorizontalBox::Slot().AutoWidth() [ BuildTabButton(FText::FromString(TEXT("Видео")), ERetroSettingsTab::Video) ]
            + SHorizontalBox::Slot().AutoWidth() [ BuildTabButton(FText::FromString(TEXT("Аудио")), ERetroSettingsTab::Audio) ]
            + SHorizontalBox::Slot().AutoWidth() [ BuildTabButton(FText::FromString(TEXT("Интерфейс")), ERetroSettingsTab::Interface) ]
        ];
}

static FText QualityLevelName(int32 Level)
{
    switch (FMath::Clamp(Level, 0, 3))
    {
        case 0: return FText::FromString(TEXT("Низкое"));
        case 1: return FText::FromString(TEXT("Среднее"));
        case 2: return FText::FromString(TEXT("Высокое"));
        default: return FText::FromString(TEXT("Ультра"));
    }
}

static FText WindowModeLabel(EWindowMode::Type Mode)
{
    switch (Mode)
    {
        case EWindowMode::Fullscreen: return FText::FromString(TEXT("Полный экран"));
        case EWindowMode::WindowedFullscreen: return FText::FromString(TEXT("Без рамки"));
        default: return FText::FromString(TEXT("Оконный"));
    }
}

TSharedRef<SWidget> SRetroPauseMenu::BuildGameplayTab()
{
    const FRetroUserSettings& S = FRetroUserSettings::Get();
    const FText DuelLabel = (S.DuelWindowSeconds >= 1.1f)
        ? FText::FromString(TEXT("1.20 с (легко)"))
        : (S.DuelWindowSeconds <= 0.65f ? FText::FromString(TEXT("0.55 с (сложно)")) : FText::FromString(TEXT("0.85 с (норма)")));
    const float DuelRatio = FMath::Clamp((S.DuelWindowSeconds - 0.4f) / 1.0f, 0.1f, 1.0f);

    return SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight() [ MakeSectionHeader(FText::FromString(TEXT("УПРАВЛЕНИЕ И КАМЕРА"))) ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Чувствительность мыши")),
                FText::FromString(FString::Printf(TEXT("%.2fx"), S.MouseSensitivity)),
                (S.MouseSensitivity - 0.4f) / 1.6f,
                FOnClicked::CreateLambda([this]() { ApplyMouseSensitivity(FMath::Clamp(FRetroUserSettings::Get().MouseSensitivity - 0.15f, 0.4f, 2.0f)); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this]() { ApplyMouseSensitivity(FMath::Clamp(FRetroUserSettings::Get().MouseSensitivity + 0.15f, 0.4f, 2.0f)); return FReply::Handled(); }),
                false,
                FText::FromString(TEXT("Скорость поворота камеры от первого лица."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Инверсия мыши по Y")),
                S.bInvertMouseY ? FText::FromString(TEXT("Вкл")) : FText::FromString(TEXT("Выкл")),
                S.bInvertMouseY ? 1.0f : 0.12f,
                FOnClicked::CreateLambda([this]() { ToggleInvertMouseY(); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this]() { ToggleInvertMouseY(); return FReply::Handled(); }),
                true,
                FText::FromString(TEXT("Переворачивает вертикальный обзор мышью."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight() [ MakeSectionHeader(FText::FromString(TEXT("МИНИ-ИГРЫ"))) ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Окно реакции в дуэли")),
                DuelLabel,
                DuelRatio,
                FOnClicked::CreateLambda([this]() {
                    const float Cur = FRetroUserSettings::Get().DuelWindowSeconds;
                    if (Cur >= 1.1f) ApplyDuelWindow(0.85f);
                    else if (Cur >= 0.7f) ApplyDuelWindow(0.55f);
                    else ApplyDuelWindow(1.20f);
                    return FReply::Handled();
                }),
                FOnClicked::CreateLambda([this]() {
                    const float Cur = FRetroUserSettings::Get().DuelWindowSeconds;
                    if (Cur <= 0.65f) ApplyDuelWindow(0.85f);
                    else if (Cur <= 1.0f) ApplyDuelWindow(1.20f);
                    else ApplyDuelWindow(0.55f);
                    return FReply::Handled();
                }),
                false,
                FText::FromString(TEXT("Сколько времени даётся на выстрел после сигнала «ОГОНЬ!» в дуэли с Семёном."))
            )
        ];
}

TSharedRef<SWidget> SRetroPauseMenu::BuildKeybindsTab()
{
    const FRetroUserSettings& S = FRetroUserSettings::Get();
    return SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight() [ MakeSectionHeader(FText::FromString(TEXT("ПЕРЕНАЗНАЧАЕМЫЕ КЛАВИШИ"))) ]
        + SVerticalBox::Slot().AutoHeight() [ MakeKeybindRow(FText::FromString(TEXT("Взаимодействие / Диалог")), FName("Interact"), S.KeyInteract, false) ]
        + SVerticalBox::Slot().AutoHeight() [ MakeKeybindRow(FText::FromString(TEXT("Перезапуск уровня")), FName("Restart"), S.KeyRestart, true) ]
        + SVerticalBox::Slot().AutoHeight() [ MakeKeybindRow(FText::FromString(TEXT("Пауза (доп. клавиша)")), FName("PauseAlt"), S.KeyPauseAlt, false) ]
        + SVerticalBox::Slot().AutoHeight() [ MakeSectionHeader(FText::FromString(TEXT("БАЗОВЫЕ КЛАВИШИ"))) ]
        + SVerticalBox::Slot().AutoHeight() [ MakeStaticKeyRow(FText::FromString(TEXT("Движение")), FText::FromString(TEXT("W / A / S / D")), false) ]
        + SVerticalBox::Slot().AutoHeight() [ MakeStaticKeyRow(FText::FromString(TEXT("Прыжок")), FText::FromString(TEXT("Пробел")), true) ]
        + SVerticalBox::Slot().AutoHeight() [ MakeStaticKeyRow(FText::FromString(TEXT("Выстрел в дуэли")), FText::FromString(TEXT("ЛКМ")), false) ]
        + SVerticalBox::Slot().AutoHeight() [ MakeStaticKeyRow(FText::FromString(TEXT("Выбор ответа в диалоге")), FText::FromString(TEXT("1 / 2 / 3")), true) ]
        + SVerticalBox::Slot().AutoHeight() [ MakeStaticKeyRow(FText::FromString(TEXT("Меню паузы (всегда)")), FText::FromString(TEXT("Esc")), false) ];
}

TSharedRef<SWidget> SRetroPauseMenu::BuildVideoTab()
{
    const FRetroUserSettings& S = FRetroUserSettings::Get();
    UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr;

    const EWindowMode::Type CurMode = GUS ? GUS->GetFullscreenMode() : EWindowMode::WindowedFullscreen;
    const bool bVSync = GUS ? GUS->IsVSyncEnabled() : false;
    const float CurFpsLimit = GUS ? GUS->GetFrameRateLimit() : 0.f;
    const int32 OverallQ = GUS ? FMath::Clamp(GUS->GetOverallScalabilityLevel(), 0, 3) : 2;
    const int32 ShadowQ  = GUS ? FMath::Clamp(GUS->GetShadowQuality(), 0, 3) : 2;
    const int32 AAQ      = GUS ? FMath::Clamp(GUS->GetAntiAliasingQuality(), 0, 3) : 2;

    float CurResScale = 100.f;
    if (GUS)
    {
        float CurNorm = 1.f, CurVal = 100.f, MinVal = 50.f, MaxVal = 100.f;
        GUS->GetResolutionScaleInformationEx(CurNorm, CurVal, MinVal, MaxVal);
        CurResScale = FMath::RoundToFloat(CurVal);
    }

    const FText FpsText = (CurFpsLimit <= 0.f)
        ? FText::FromString(TEXT("Без лимита"))
        : FText::FromString(FString::Printf(TEXT("%.0f FPS"), CurFpsLimit));
    const float FpsRatio = (CurFpsLimit <= 0.f) ? 1.0f : FMath::Clamp(CurFpsLimit / 120.f, 0.2f, 0.9f);

    const float ModeRatio = (CurMode == EWindowMode::Fullscreen) ? 1.0f : (CurMode == EWindowMode::WindowedFullscreen ? 0.66f : 0.33f);

    return SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight() [ MakeSectionHeader(FText::FromString(TEXT("ОСНОВНОЕ"))) ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Режим экрана")),
                WindowModeLabel(CurMode),
                ModeRatio,
                FOnClicked::CreateLambda([this, CurMode]() {
                    static const EWindowMode::Type Modes[] = { EWindowMode::Windowed, EWindowMode::WindowedFullscreen, EWindowMode::Fullscreen };
                    int32 Idx = 1;
                    for (int32 i = 0; i < 3; ++i) if (CurMode == Modes[i]) { Idx = i; break; }
                    ApplyFullscreenMode(Modes[(Idx + 2) % 3]);
                    return FReply::Handled();
                }),
                FOnClicked::CreateLambda([this, CurMode]() {
                    static const EWindowMode::Type Modes[] = { EWindowMode::Windowed, EWindowMode::WindowedFullscreen, EWindowMode::Fullscreen };
                    int32 Idx = 1;
                    for (int32 i = 0; i < 3; ++i) if (CurMode == Modes[i]) { Idx = i; break; }
                    ApplyFullscreenMode(Modes[(Idx + 1) % 3]);
                    return FReply::Handled();
                }),
                false,
                FText::FromString(TEXT("Переключает оконный, безрамочный и полноэкранный режимы (в отдельной сборке)."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Вертикальная синхронизация")),
                bVSync ? FText::FromString(TEXT("Вкл")) : FText::FromString(TEXT("Выкл")),
                bVSync ? 1.0f : 0.12f,
                FOnClicked::CreateLambda([this, bVSync]() { ApplyVSync(!bVSync); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this, bVSync]() { ApplyVSync(!bVSync); return FReply::Handled(); }),
                true,
                FText::FromString(TEXT("Синхронизирует частоту кадров с монитором для устранения разрывов изображения."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Лимит FPS")),
                FpsText,
                FpsRatio,
                FOnClicked::CreateLambda([this, CurFpsLimit]() {
                    static const float Limits[] = { 30.f, 60.f, 120.f, 0.f };
                    int32 Idx = 3;
                    for (int32 i = 0; i < 4; ++i) if (FMath::Abs(CurFpsLimit - Limits[i]) < 5.f) { Idx = i; break; }
                    ApplyFrameRateLimit(Limits[(Idx + 3) % 4]);
                    return FReply::Handled();
                }),
                FOnClicked::CreateLambda([this, CurFpsLimit]() {
                    static const float Limits[] = { 30.f, 60.f, 120.f, 0.f };
                    int32 Idx = 3;
                    for (int32 i = 0; i < 4; ++i) if (FMath::Abs(CurFpsLimit - Limits[i]) < 5.f) { Idx = i; break; }
                    ApplyFrameRateLimit(Limits[(Idx + 1) % 4]);
                    return FReply::Handled();
                }),
                false,
                FText::FromString(TEXT("Ограничивает максимальную частоту кадров."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Поле зрения (FOV)")),
                FText::FromString(FString::Printf(TEXT("%.0f°"), S.CameraFov)),
                (S.CameraFov - 75.f) / 35.f,
                FOnClicked::CreateLambda([this]() { ApplyCameraFov(FMath::Clamp(FRetroUserSettings::Get().CameraFov - 5.f, 75.f, 110.f)); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this]() { ApplyCameraFov(FMath::Clamp(FRetroUserSettings::Get().CameraFov + 5.f, 75.f, 110.f)); return FReply::Handled(); }),
                true,
                FText::FromString(TEXT("Угол обзора камеры — меняется сразу прямо за окном."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight() [ MakeSectionHeader(FText::FromString(TEXT("КАЧЕСТВО"))) ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Общее качество")),
                QualityLevelName(OverallQ),
                (OverallQ + 1) / 4.f,
                FOnClicked::CreateLambda([this, OverallQ]() { ApplyGraphicsQuality((OverallQ + 3) % 4); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this, OverallQ]() { ApplyGraphicsQuality((OverallQ + 1) % 4); return FReply::Handled(); }),
                false,
                FText::FromString(TEXT("Единый профиль графики Unreal Engine."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Масштаб рендера 3D")),
                FText::FromString(FString::Printf(TEXT("%.0f%%"), CurResScale)),
                (CurResScale - 50.f) / 50.f,
                FOnClicked::CreateLambda([this, CurResScale]() {
                    static const float Steps[] = { 60.f, 75.f, 90.f, 100.f };
                    int32 Idx = 3;
                    for (int32 i = 0; i < 4; ++i) if (FMath::Abs(CurResScale - Steps[i]) < 8.f) { Idx = i; break; }
                    ApplyResolutionScale(Steps[(Idx + 3) % 4]);
                    return FReply::Handled();
                }),
                FOnClicked::CreateLambda([this, CurResScale]() {
                    static const float Steps[] = { 60.f, 75.f, 90.f, 100.f };
                    int32 Idx = 3;
                    for (int32 i = 0; i < 4; ++i) if (FMath::Abs(CurResScale - Steps[i]) < 8.f) { Idx = i; break; }
                    ApplyResolutionScale(Steps[(Idx + 1) % 4]);
                    return FReply::Handled();
                }),
                true,
                FText::FromString(TEXT("Снижает внутреннее разрешение 3D-сцены ради более высокого FPS."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Качество теней")),
                QualityLevelName(ShadowQ),
                (ShadowQ + 1) / 4.f,
                FOnClicked::CreateLambda([this, ShadowQ]() { ApplyShadowQuality((ShadowQ + 3) % 4); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this, ShadowQ]() { ApplyShadowQuality((ShadowQ + 1) % 4); return FReply::Handled(); }),
                false,
                FText::FromString(TEXT("Детализация и дальность теней в лесу и комнате."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Сглаживание (AA)")),
                (AAQ == 0) ? FText::FromString(TEXT("Выкл")) : QualityLevelName(AAQ),
                (AAQ + 1) / 4.f,
                FOnClicked::CreateLambda([this, AAQ]() { ApplyAntiAliasing((AAQ + 3) % 4); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this, AAQ]() { ApplyAntiAliasing((AAQ + 1) % 4); return FReply::Handled(); }),
                true,
                FText::FromString(TEXT("Убирает лесенку на краях объектов и листвы."))
            )
        ];
}

TSharedRef<SWidget> SRetroPauseMenu::BuildAudioTab()
{
    const FRetroUserSettings& S = FRetroUserSettings::Get();
    const int32 DuckPct = FMath::RoundToInt(S.PauseDuckMultiplier * 100.f);
    FText DuckLabel = FText::FromString(FString::Printf(TEXT("Сильно (%d%%)"), DuckPct));
    if (S.PauseDuckMultiplier >= 0.99f) DuckLabel = FText::FromString(TEXT("Выкл (100%)"));
    else if (S.PauseDuckMultiplier >= 0.58f) DuckLabel = FText::FromString(FString::Printf(TEXT("Слегка (%d%%)"), DuckPct));
    else if (S.PauseDuckMultiplier >= 0.36f) DuckLabel = FText::FromString(FString::Printf(TEXT("Мягко (%d%%)"), DuckPct));
    else if (S.PauseDuckMultiplier <= 0.01f) DuckLabel = FText::FromString(TEXT("Тишина (0%)"));

    return SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight() [ MakeSectionHeader(FText::FromString(TEXT("ГРОМКОСТЬ"))) ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Общая громкость")),
                FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(S.MasterVolume * 100.f))),
                S.MasterVolume,
                FOnClicked::CreateLambda([this]() { ApplyMasterVolume(FMath::Clamp(FRetroUserSettings::Get().MasterVolume - 0.1f, 0.f, 1.f)); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this]() { ApplyMasterVolume(FMath::Clamp(FRetroUserSettings::Get().MasterVolume + 0.1f, 0.f, 1.f)); return FReply::Handled(); }),
                false,
                FText::FromString(TEXT("Главный регулятор громкости всей игры."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Музыка и окружение")),
                FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(S.MusicVolume * 100.f))),
                S.MusicVolume,
                FOnClicked::CreateLambda([this]() { ApplyMusicVolume(FMath::Clamp(FRetroUserSettings::Get().MusicVolume - 0.1f, 0.f, 1.f)); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this]() { ApplyMusicVolume(FMath::Clamp(FRetroUserSettings::Get().MusicVolume + 0.1f, 0.f, 1.f)); return FReply::Handled(); }),
                true,
                FText::FromString(TEXT("Громкость фоновой музыки и лесных/подземных звуков."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Звуковые эффекты")),
                FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(S.SfxVolume * 100.f))),
                S.SfxVolume,
                FOnClicked::CreateLambda([this]() { ApplySfxVolume(FMath::Clamp(FRetroUserSettings::Get().SfxVolume - 0.1f, 0.f, 1.f)); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this]() { ApplySfxVolume(FMath::Clamp(FRetroUserSettings::Get().SfxVolume + 0.1f, 0.f, 1.f)); return FReply::Handled(); }),
                false,
                FText::FromString(TEXT("Рычаги, стук, выстрелы и прочие эффекты."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Озвучка и диалоги")),
                FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(S.VoiceVolume * 100.f))),
                S.VoiceVolume,
                FOnClicked::CreateLambda([this]() { ApplyVoiceVolume(FMath::Clamp(FRetroUserSettings::Get().VoiceVolume - 0.1f, 0.f, 1.f)); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this]() { ApplyVoiceVolume(FMath::Clamp(FRetroUserSettings::Get().VoiceVolume + 0.1f, 0.f, 1.f)); return FReply::Handled(); }),
                true,
                FText::FromString(TEXT("Голоса NPC, замка и крик Семёна."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight() [ MakeSectionHeader(FText::FromString(TEXT("ПОВЕДЕНИЕ В ПАУЗЕ"))) ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Приглушение в паузе")),
                DuckLabel,
                S.PauseDuckMultiplier,
                FOnClicked::CreateLambda([this]() {
                    static const float Steps[] = { 0.0f, 0.25f, 0.42f, 0.65f, 1.0f };
                    const float Cur = FRetroUserSettings::Get().PauseDuckMultiplier;
                    int32 Idx = 2;
                    for (int32 i = 0; i < 5; ++i) if (FMath::Abs(Cur - Steps[i]) < 0.08f) { Idx = i; break; }
                    ApplyPauseDuck(Steps[(Idx + 4) % 5]);
                    return FReply::Handled();
                }),
                FOnClicked::CreateLambda([this]() {
                    static const float Steps[] = { 0.0f, 0.25f, 0.42f, 0.65f, 1.0f };
                    const float Cur = FRetroUserSettings::Get().PauseDuckMultiplier;
                    int32 Idx = 2;
                    for (int32 i = 0; i < 5; ++i) if (FMath::Abs(Cur - Steps[i]) < 0.08f) { Idx = i; break; }
                    ApplyPauseDuck(Steps[(Idx + 1) % 5]);
                    return FReply::Handled();
                }),
                false,
                FText::FromString(TEXT("Музыка и окружение продолжают играть в паузе, но приглушаются тёплым фильтром 1100 Гц."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 10.f, 0.f, 0.f))
        [
            MakeActionButton(FText::FromString(TEXT("Проверить звук")), FOnClicked::CreateLambda([this]() {
                PlayAudioTest();
                return FReply::Handled();
            }), false, 220.f)
        ];
}

TSharedRef<SWidget> SRetroPauseMenu::BuildInterfaceTab()
{
    const FRetroUserSettings& S = FRetroUserSettings::Get();
    const int32 FontPct = FMath::RoundToInt(S.HudFontScale * 100.f);

    return SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight() [ MakeSectionHeader(FText::FromString(TEXT("ОТОБРАЖЕНИЕ HUD"))) ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Размер шрифта HUD")),
                FText::FromString(FString::Printf(TEXT("%d%%"), FontPct)),
                (S.HudFontScale - 0.8f) / 0.6f,
                FOnClicked::CreateLambda([this]() { ApplyFontScale(FMath::Clamp(FRetroUserSettings::Get().HudFontScale - 0.1f, 0.8f, 1.4f)); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this]() { ApplyFontScale(FMath::Clamp(FRetroUserSettings::Get().HudFontScale + 0.1f, 0.8f, 1.4f)); return FReply::Handled(); }),
                false,
                FText::FromString(TEXT("Масштаб текста целей, подсказок, реплик и диалогов."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Счётчик FPS на экране")),
                S.bShowFps ? FText::FromString(TEXT("Вкл")) : FText::FromString(TEXT("Выкл")),
                S.bShowFps ? 1.0f : 0.12f,
                FOnClicked::CreateLambda([this]() { ToggleShowFps(); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this]() { ToggleShowFps(); return FReply::Handled(); }),
                true,
                FText::FromString(TEXT("Показывает текущий FPS в правом верхнем углу экрана."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Точка прицела")),
                S.bShowCrosshair ? FText::FromString(TEXT("Вкл")) : FText::FromString(TEXT("Выкл")),
                S.bShowCrosshair ? 1.0f : 0.12f,
                FOnClicked::CreateLambda([this]() { ToggleShowCrosshair(); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this]() { ToggleShowCrosshair(); return FReply::Handled(); }),
                false,
                FText::FromString(TEXT("Небольшая точка по центру экрана для удобного наведения."))
            )
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            MakeCycleRow(
                FText::FromString(TEXT("Подсказки управления внизу")),
                S.bShowControlHints ? FText::FromString(TEXT("Вкл")) : FText::FromString(TEXT("Выкл")),
                S.bShowControlHints ? 1.0f : 0.12f,
                FOnClicked::CreateLambda([this]() { ToggleShowControlHints(); return FReply::Handled(); }),
                FOnClicked::CreateLambda([this]() { ToggleShowControlHints(); return FReply::Handled(); }),
                true,
                FText::FromString(TEXT("Показывает строку горячих клавиш в нижней части экрана."))
            )
        ];
}

TSharedRef<SWidget> SRetroPauseMenu::BuildActiveTabContent()
{
    switch (ActiveTab)
    {
        case ERetroSettingsTab::Gameplay:  return BuildGameplayTab();
        case ERetroSettingsTab::Keybinds:  return BuildKeybindsTab();
        case ERetroSettingsTab::Video:     return BuildVideoTab();
        case ERetroSettingsTab::Audio:     return BuildAudioTab();
        case ERetroSettingsTab::Interface: return BuildInterfaceTab();
        default:                           return BuildVideoTab();
    }
}

TSharedRef<SWidget> SRetroPauseMenu::BuildPreviewPane()
{
    const FLinearColor Gold(0.91f, 0.75f, 0.41f, 1.f);
    const FLinearColor Teal(0.42f, 0.84f, 0.86f, 1.f);
    const FLinearColor Paper(0.90f, 0.86f, 0.75f, 1.f);
    const FLinearColor Muted(0.70f, 0.65f, 0.54f, 1.f);
    const FRetroUserSettings& S = FRetroUserSettings::Get();
    UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr;

    TSharedRef<SVerticalBox> CardBody = SNew(SVerticalBox);

    if (ActiveTab == ERetroSettingsTab::Video)
    {
        const int32 OverallQ = GUS ? FMath::Clamp(GUS->GetOverallScalabilityLevel(), 0, 3) : 2;
        float CurResScale = 100.f;
        if (GUS)
        {
            float N = 1.f, V = 100.f, Mn = 50.f, Mx = 100.f;
            GUS->GetResolutionScaleInformationEx(N, V, Mn, Mx);
            CurResScale = FMath::RoundToFloat(V);
        }
        CardBody->AddSlot().AutoHeight().Padding(FMargin(0.f, 2.f))
        [
            SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Профиль: %s  |  FOV: %.0f°"), *QualityLevelName(OverallQ).ToString(), S.CameraFov)))
            .Font(MakeFont(10.5f, FName("Bold"))).ColorAndOpacity(Gold)
        ];
        CardBody->AddSlot().AutoHeight().Padding(FMargin(0.f, 4.f))
        [
            BuildMeterBar((OverallQ + 1) / 4.f, Teal, 255.f, 6.f)
        ];
        CardBody->AddSlot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 2.f))
        [
            SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("3D масштаб: %.0f%%   |   VSync: %s"), CurResScale, (GUS && GUS->IsVSyncEnabled()) ? TEXT("Вкл") : TEXT("Выкл"))))
            .Font(MakeFont(9.8f)).ColorAndOpacity(Paper)
        ];
        CardBody->AddSlot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 0.f))
        [
            SNew(STextBlock)
            .AutoWrapText(true)
            .Text(FText::FromString(TEXT("Фон за меню обновляется в реальном времени — сравнивай тени, сглаживание и угол обзора прямо сейчас.")))
            .Font(MakeFont(9.2f)).ColorAndOpacity(Muted)
        ];
    }
    else if (ActiveTab == ERetroSettingsTab::Audio)
    {
        auto MixerRow = [&](const TCHAR* Name, float Val, FLinearColor Col) {
            CardBody->AddSlot().AutoHeight().Padding(FMargin(0.f, 3.f))
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
                [ SNew(STextBlock).Text(FText::FromString(Name)).Font(MakeFont(9.6f)).ColorAndOpacity(Paper) ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(6.f, 0.f))
                [ BuildMeterBar(Val, Col, 118.f, 5.f) ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [ SNew(SBox).WidthOverride(36.f).HAlign(HAlign_Right)[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Val * 100.f)))).Font(MakeFont(9.2f)).ColorAndOpacity(Gold) ] ]
            ];
        };
        MixerRow(TEXT("Общая"), S.MasterVolume, Gold);
        MixerRow(TEXT("Музыка"), S.MasterVolume * S.MusicVolume, Teal);
        MixerRow(TEXT("Эффекты"), S.MasterVolume * S.SfxVolume, Gold);
        MixerRow(TEXT("Озвучка"), S.MasterVolume * S.VoiceVolume, Gold);
        MixerRow(TEXT("В паузе"), S.PauseDuckMultiplier, FLinearColor(0.88f, 0.56f, 0.30f, 1.f));
        CardBody->AddSlot().AutoHeight().Padding(FMargin(0.f, 8.f, 0.f, 0.f))
        [
            SNew(STextBlock)
            .AutoWrapText(true)
            .Text(S.PauseDuckMultiplier < 0.99f
                ? FText::FromString(TEXT("Активно мягкое приглушение (НЧ-фильтр 1100 Гц): музыка и звуки не прерываются."))
                : FText::FromString(TEXT("Приглушение отключено: звук в паузе играет на полной громкости.")))
            .Font(MakeFont(9.2f)).ColorAndOpacity(Teal)
        ];
    }
    else if (ActiveTab == ERetroSettingsTab::Interface)
    {
        const int32 FontPct = FMath::RoundToInt(S.HudFontScale * 100.f);
        CardBody->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 4.f, 0.f, 8.f))
        [
            SNew(STextBlock)
            .AutoWrapText(true)
            .Text(FText::FromString(FString::Printf(TEXT("Шрифт %d%%:\n«Эй! Дверь заперта, дёрни рычаги!»"), FontPct)))
            .Font(MakeFont(11.2f * S.HudFontScale))
            .ColorAndOpacity(Paper)
        ];
        CardBody->AddSlot().AutoHeight().Padding(FMargin(0.f, 4.f))
        [
            SNew(STextBlock)
            .Text(FText::FromString(FString::Printf(TEXT("Прицел: %s   |   FPS: %s   |   Подсказки: %s"),
                S.bShowCrosshair ? TEXT("Вкл") : TEXT("Выкл"),
                S.bShowFps ? TEXT("Вкл") : TEXT("Выкл"),
                S.bShowControlHints ? TEXT("Вкл") : TEXT("Выкл"))))
            .Font(MakeFont(9.4f)).ColorAndOpacity(Gold)
        ];
    }
    else if (ActiveTab == ERetroSettingsTab::Keybinds)
    {
        CardBody->AddSlot().AutoHeight().Padding(FMargin(0.f, 4.f))
        [
            SNew(STextBlock)
            .AutoWrapText(true)
            .Text(ListeningBindAction != NAME_None
                ? FText::FromString(TEXT("Ожидание нажатия клавиши...\nНажми нужную кнопку на клавиатуре или Esc для отмены."))
                : FText::FromString(FString::Printf(TEXT("Текущие привязки:\n• Действие: %s\n• Рестарт: %s\n• Пауза: Esc / %s"),
                    *S.KeyInteract.GetDisplayName().ToString(),
                    *S.KeyRestart.GetDisplayName().ToString(),
                    *S.KeyPauseAlt.GetDisplayName().ToString())))
            .Font(MakeFont(10.f)).ColorAndOpacity(ListeningBindAction != NAME_None ? Teal : Paper)
        ];
    }
    else
    {
        CardBody->AddSlot().AutoHeight().Padding(FMargin(0.f, 4.f))
        [
            SNew(STextBlock)
            .AutoWrapText(true)
            .Text(FText::FromString(FString::Printf(TEXT("• Чувствительность: %.2fx\n• Инверсия Y: %s\n• Окно дуэли: %.2f с"),
                S.MouseSensitivity,
                S.bInvertMouseY ? TEXT("Вкл") : TEXT("Выкл"),
                S.DuelWindowSeconds)))
            .Font(MakeFont(10.f)).ColorAndOpacity(Paper)
        ];
    }

    return SNew(SBox)
        .WidthOverride(295.f)
        .Padding(FMargin(16.f, 4.f, 0.f, 0.f))
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 2.f, 0.f, 8.f))
            [
                SNew(STextBlock)
                .Text(PreviewTitle.IsEmpty() ? FText::FromString(TEXT("Предпросмотр")) : PreviewTitle)
                .Font(MakeFont(13.5f, FName("Bold")))
                .ColorAndOpacity(Gold)
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 0.f, 0.f, 6.f))
            [
                SNew(STextBlock)
                .Text(FText::FromString(TEXT("ПРЕДПРОСМОТР")))
                .Font(MakeFont(8.8f, FName("Bold")))
                .ColorAndOpacity(Muted)
            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(0.66f, 0.52f, 0.27f, 0.55f))
                .Padding(FMargin(1.f))
                [
                    SNew(SBorder)
                    .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(FLinearColor(0.04f, 0.036f, 0.03f, 0.96f))
                    .Padding(FMargin(14.f, 12.f))
                    [
                        CardBody
                    ]
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(FMargin(2.f, 12.f, 2.f, 0.f))
            [
                SNew(STextBlock)
                .AutoWrapText(true)
                .Text(PreviewDescription)
                .Font(MakeFont(9.6f))
                .ColorAndOpacity(Muted)
            ]
        ];
}

TSharedRef<SWidget> SRetroPauseMenu::BuildSettingsPanel()
{
    const FLinearColor Gold(0.92f, 0.76f, 0.42f, 1.f);
    const FLinearColor Paper(0.92f, 0.88f, 0.77f, 1.f);

    return SNew(SBox)
        .WidthOverride(890.f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight() [ BuildTabBar() ]
            + SVerticalBox::Slot().AutoHeight() [ MakeDivider() ]
            + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 4.f))
            [
                SNew(SBox)
                .HeightOverride(390.f)
                [
                    SNew(SHorizontalBox)
                    // Left scrollable settings column
                    + SHorizontalBox::Slot().FillWidth(1.f)
                    [
                        SNew(SScrollBox)
                        + SScrollBox::Slot()
                        .Padding(FMargin(0.f, 0.f, 12.f, 0.f))
                        [
                            BuildActiveTabContent()
                        ]
                    ]
                    // Vertical antique gold divider
                    + SHorizontalBox::Slot().AutoWidth().Padding(FMargin(4.f, 8.f))
                    [
                        SNew(SBox).WidthOverride(1.f)
                        [
                            SNew(SBorder)
                            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                            .BorderBackgroundColor(FLinearColor(0.72f, 0.56f, 0.29f, 0.48f))
                        ]
                    ]
                    // Right live preview & explanation pane
                    + SHorizontalBox::Slot().AutoWidth()
                    [
                        BuildPreviewPane()
                    ]
                ]
            ]
            + SVerticalBox::Slot().AutoHeight() [ MakeDivider() ]
            // Bottom Back / Reset row (matching BG3 screenshot)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 6.f, 0.f, 0.f))
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(FMargin(8.f, 0.f))
                [
                    SNew(SBox).WidthOverride(200.f).HeightOverride(36.f)
                    [
                        SNew(SButton)
                        .ButtonStyle(&PrimaryBtnStyle)
                        .ContentPadding(FMargin(0.f))
                        .HAlign(HAlign_Center).VAlign(VAlign_Center)
                        .OnClicked(FOnClicked::CreateLambda([this]() {
                            ListeningBindAction = NAME_None;
                            bShowingSettings = false;
                            RebuildContent();
                            return FReply::Handled();
                        }))
                        [
                            SNew(STextBlock).Text(FText::FromString(TEXT("Назад"))).Font(MakeFont(11.5f, FName("Bold"))).ColorAndOpacity(Gold)
                        ]
                    ]
                ]
                + SHorizontalBox::Slot().AutoWidth().Padding(FMargin(8.f, 0.f))
                [
                    SNew(SBox).WidthOverride(200.f).HeightOverride(36.f)
                    [
                        SNew(SButton)
                        .ButtonStyle(&ActionBtnStyle)
                        .ContentPadding(FMargin(0.f))
                        .HAlign(HAlign_Center).VAlign(VAlign_Center)
                        .OnClicked(FOnClicked::CreateLambda([this]() { ResetDefaults(); return FReply::Handled(); }))
                        [
                            SNew(STextBlock).Text(FText::FromString(TEXT("Сбросить"))).Font(MakeFont(11.5f)).ColorAndOpacity(Paper)
                        ]
                    ]
                ]
            ]
        ];
}

void SRetroPauseMenu::ApplyGraphicsQuality(int32 Level)
{
    if (UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
    {
        GUS->SetOverallScalabilityLevel(FMath::Clamp(Level, 0, 3));
        GUS->ApplySettings(false);
        GUS->SaveSettings();
    }
    RebuildContent();
}

void SRetroPauseMenu::ApplyShadowQuality(int32 Level)
{
    if (UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
    {
        GUS->SetShadowQuality(FMath::Clamp(Level, 0, 3));
        GUS->ApplySettings(false);
        GUS->SaveSettings();
    }
    RebuildContent();
}

void SRetroPauseMenu::ApplyAntiAliasing(int32 Level)
{
    if (UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
    {
        GUS->SetAntiAliasingQuality(FMath::Clamp(Level, 0, 3));
        GUS->ApplySettings(false);
        GUS->SaveSettings();
    }
    RebuildContent();
}

void SRetroPauseMenu::ApplyResolutionScale(float Percent)
{
    if (UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
    {
        GUS->SetResolutionScaleValueEx(FMath::Clamp(Percent, 50.f, 100.f));
        GUS->ApplySettings(false);
        GUS->SaveSettings();
    }
    RebuildContent();
}

void SRetroPauseMenu::ApplyFrameRateLimit(float Limit)
{
    if (UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
    {
        GUS->SetFrameRateLimit(FMath::Max(0.f, Limit));
        GUS->ApplySettings(false);
        GUS->SaveSettings();
    }
    RebuildContent();
}

void SRetroPauseMenu::ApplyVSync(bool bEnabled)
{
    if (UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
    {
        GUS->SetVSyncEnabled(bEnabled);
        GUS->ApplySettings(false);
        GUS->SaveSettings();
    }
    RebuildContent();
}

void SRetroPauseMenu::ApplyFullscreenMode(EWindowMode::Type Mode)
{
    if (UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
    {
        GUS->SetFullscreenMode(Mode);
        GUS->ApplySettings(false);
        GUS->SaveSettings();
    }
    RebuildContent();
}

void SRetroPauseMenu::ApplyFontScale(float NewScale)
{
    FRetroUserSettings& S = FRetroUserSettings::Get();
    S.HudFontScale = FMath::Clamp(NewScale, 0.8f, 1.4f);
    S.Save();
    RebuildContent();
}

void SRetroPauseMenu::ApplyMouseSensitivity(float NewSens)
{
    FRetroUserSettings& S = FRetroUserSettings::Get();
    S.MouseSensitivity = FMath::Clamp(NewSens, 0.4f, 2.0f);
    S.Save();
    RebuildContent();
}

void SRetroPauseMenu::ApplyCameraFov(float NewFov)
{
    FRetroUserSettings& S = FRetroUserSettings::Get();
    S.CameraFov = FMath::Clamp(NewFov, 75.f, 110.f);
    S.Save();
    if (OwnerPC.IsValid()) S.ApplyToWorld(OwnerPC->GetWorld(), true);
    RebuildContent();
}

void SRetroPauseMenu::ToggleInvertMouseY()
{
    FRetroUserSettings& S = FRetroUserSettings::Get();
    S.bInvertMouseY = !S.bInvertMouseY;
    S.Save();
    RebuildContent();
}

void SRetroPauseMenu::ApplyDuelWindow(float Seconds)
{
    FRetroUserSettings& S = FRetroUserSettings::Get();
    S.DuelWindowSeconds = FMath::Clamp(Seconds, 0.4f, 1.5f);
    S.Save();
    if (OwnerPC.IsValid()) S.ApplyToWorld(OwnerPC->GetWorld(), true);
    RebuildContent();
}

void SRetroPauseMenu::ToggleShowFps()
{
    FRetroUserSettings& S = FRetroUserSettings::Get();
    S.bShowFps = !S.bShowFps;
    S.Save();
    RebuildContent();
}

void SRetroPauseMenu::ToggleShowCrosshair()
{
    FRetroUserSettings& S = FRetroUserSettings::Get();
    S.bShowCrosshair = !S.bShowCrosshair;
    S.Save();
    RebuildContent();
}

void SRetroPauseMenu::ToggleShowControlHints()
{
    FRetroUserSettings& S = FRetroUserSettings::Get();
    S.bShowControlHints = !S.bShowControlHints;
    S.Save();
    RebuildContent();
}

void SRetroPauseMenu::ApplyMasterVolume(float Vol)
{
    FRetroUserSettings& S = FRetroUserSettings::Get();
    S.MasterVolume = FMath::Clamp(Vol, 0.f, 1.f);
    S.Save();
    if (OwnerPC.IsValid()) S.ApplyAudioState(OwnerPC->GetWorld(), true);
    RebuildContent();
}

void SRetroPauseMenu::ApplyMusicVolume(float Vol)
{
    FRetroUserSettings& S = FRetroUserSettings::Get();
    S.MusicVolume = FMath::Clamp(Vol, 0.f, 1.f);
    S.Save();
    if (OwnerPC.IsValid()) S.ApplyAudioState(OwnerPC->GetWorld(), true);
    RebuildContent();
}

void SRetroPauseMenu::ApplySfxVolume(float Vol)
{
    FRetroUserSettings& S = FRetroUserSettings::Get();
    S.SfxVolume = FMath::Clamp(Vol, 0.f, 1.f);
    S.Save();
    if (OwnerPC.IsValid()) S.ApplyAudioState(OwnerPC->GetWorld(), true);
    RebuildContent();
}

void SRetroPauseMenu::ApplyVoiceVolume(float Vol)
{
    FRetroUserSettings& S = FRetroUserSettings::Get();
    S.VoiceVolume = FMath::Clamp(Vol, 0.f, 1.f);
    S.Save();
    if (OwnerPC.IsValid()) S.ApplyAudioState(OwnerPC->GetWorld(), true);
    RebuildContent();
}

void SRetroPauseMenu::ApplyPauseDuck(float Mult)
{
    FRetroUserSettings& S = FRetroUserSettings::Get();
    S.PauseDuckMultiplier = FMath::Clamp(Mult, 0.f, 1.f);
    S.Save();
    if (OwnerPC.IsValid()) S.ApplyAudioState(OwnerPC->GetWorld(), true);
    RebuildContent();
}

void SRetroPauseMenu::PlayAudioTest()
{
    if (!OwnerPC.IsValid()) return;
    UWorld* World = OwnerPC->GetWorld();
    if (!World) return;
    if (USoundBase* TestSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/RetroPrototype/Audio/S_Lever.S_Lever")))
    {
        if (UAudioComponent* AC = UGameplayStatics::SpawnSound2D(World, TestSound, FMath::Max(0.05f, FRetroUserSettings::Get().GetEffectiveSfxVolume()), 1.0f, 0.0f, nullptr, false, true))
        {
            AC->SetUISound(true);
        }
    }
}

void SRetroPauseMenu::ResetDefaults()
{
    FRetroUserSettings& S = FRetroUserSettings::Get();
    S.MouseSensitivity = 1.0f;
    S.bInvertMouseY = false;
    S.DuelWindowSeconds = 0.85f;
    S.KeyInteract = EKeys::E;
    S.KeyRestart = EKeys::R;
    S.KeyPauseAlt = EKeys::P;
    S.CameraFov = 90.0f;
    S.MasterVolume = 1.0f;
    S.MusicVolume = 0.85f;
    S.SfxVolume = 1.0f;
    S.VoiceVolume = 1.0f;
    S.PauseDuckMultiplier = 0.42f;
    S.HudFontScale = 1.0f;
    S.bShowFps = false;
    S.bShowCrosshair = true;
    S.bShowControlHints = true;
    S.Save();

    if (ARetroPlayerController* RPC = Cast<ARetroPlayerController>(OwnerPC.Get()))
    {
        RPC->RebindPlayerKeys();
    }
    if (OwnerPC.IsValid()) S.ApplyToWorld(OwnerPC->GetWorld(), true);
    if (UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
    {
        GUS->SetOverallScalabilityLevel(2);
        GUS->SetResolutionScaleValueEx(100.f);
        GUS->SetFrameRateLimit(0.f);
        GUS->SetVSyncEnabled(false);
        GUS->ApplySettings(false);
        GUS->SaveSettings();
    }
    RebuildContent();
}
