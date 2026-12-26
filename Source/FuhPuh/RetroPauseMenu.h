#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Widgets/SCompoundWidget.h"

class APlayerController;
class SVerticalBox;
class STextBlock;
class UFont;
class UWorld;

enum class ERetroSettingsTab : uint8
{
    Gameplay,
    Keybinds,
    Video,
    Audio,
    Interface
};

struct FRetroUserSettings
{
    // Gameplay
    float MouseSensitivity = 1.0f;     // 0.4 .. 2.0
    bool bInvertMouseY = false;
    float DuelWindowSeconds = 0.85f;   // 0.55 / 0.85 / 1.20

    // Keybinds
    FKey KeyInteract = EKeys::E;
    FKey KeyRestart = EKeys::R;
    FKey KeyPauseAlt = EKeys::P;

    // Video
    float CameraFov = 90.0f;           // 75 .. 110

    // Audio
    float MasterVolume = 1.0f;         // 0.0 .. 1.0
    float MusicVolume = 0.85f;         // 0.0 .. 1.0
    float SfxVolume = 1.0f;            // 0.0 .. 1.0
    float VoiceVolume = 1.0f;          // 0.0 .. 1.0
    float PauseDuckMultiplier = 0.42f; // 0.0 / 0.25 / 0.42 / 0.65 / 1.0

    // Interface
    float HudFontScale = 1.0f;         // 0.8 .. 1.4
    bool bShowFps = false;
    bool bShowCrosshair = true;
    bool bShowControlHints = true;

    static FRetroUserSettings& Get();
    void Load();
    void Save() const;

    float GetEffectiveSfxVolume() const { return FMath::Clamp(MasterVolume * SfxVolume, 0.f, 1.f); }
    float GetEffectiveVoiceVolume() const { return FMath::Clamp(MasterVolume * VoiceVolume, 0.f, 1.f); }
    float GetEffectiveMusicVolume() const { return FMath::Clamp(MasterVolume * MusicVolume, 0.f, 1.f); }

    void ApplyAudioState(UWorld* World, bool bPaused) const;
    void ApplyToWorld(UWorld* World, bool bPaused = false) const;
};

class SRetroPauseMenu : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SRetroPauseMenu) {}
        SLATE_ARGUMENT(TWeakObjectPtr<APlayerController>, OwnerPC)
        SLATE_ARGUMENT(FSimpleDelegate, OnResume)
        SLATE_ARGUMENT(FSimpleDelegate, OnRestart)
        SLATE_ARGUMENT(FSimpleDelegate, OnQuit)
        SLATE_ARGUMENT(FSimpleDelegate, OnOpenAdmin)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
    TWeakObjectPtr<APlayerController> OwnerPC;
    FSimpleDelegate OnResume;
    FSimpleDelegate OnRestart;
    FSimpleDelegate OnQuit;
    FSimpleDelegate OnOpenAdmin;

    bool bShowingSettings = false;
    ERetroSettingsTab ActiveTab = ERetroSettingsTab::Video;
    FName ListeningBindAction = NAME_None;
    FText PreviewTitle;
    FText PreviewDescription;

    TSharedPtr<SVerticalBox> PanelContent;
    TWeakObjectPtr<UFont> MenuFont;

    FButtonStyle ActionBtnStyle;
    FButtonStyle PrimaryBtnStyle;
    FButtonStyle StepBtnStyle;
    FButtonStyle TabBtnStyle;
    FButtonStyle ActiveTabBtnStyle;
    FButtonStyle KeyBtnStyle;
    FButtonStyle ListeningKeyBtnStyle;

    void InitStyles();
    FSlateFontInfo MakeFont(float Size, FName Typeface = FName("Regular")) const;
    void SetPreviewInfo(const FText& Title, const FText& Description);
    void RebuildContent();

    TSharedRef<SWidget> BuildMainPanel();
    TSharedRef<SWidget> BuildSettingsPanel();
    TSharedRef<SWidget> BuildTabBar();
    TSharedRef<SWidget> BuildTabButton(const FText& Label, ERetroSettingsTab Tab);
    TSharedRef<SWidget> BuildActiveTabContent();
    TSharedRef<SWidget> BuildGameplayTab();
    TSharedRef<SWidget> BuildKeybindsTab();
    TSharedRef<SWidget> BuildVideoTab();
    TSharedRef<SWidget> BuildAudioTab();
    TSharedRef<SWidget> BuildInterfaceTab();
    TSharedRef<SWidget> BuildPreviewPane();
    TSharedRef<SWidget> BuildMeterBar(float Ratio, FLinearColor FillColor, float Width = 180.f, float Height = 5.f);

    TSharedRef<SWidget> MakeDivider();
    TSharedRef<SWidget> MakeSectionHeader(const FText& Title);
    TSharedRef<SWidget> MakeActionButton(const FText& Label, FOnClicked OnClickedDelegate, bool bPrimary = false, float MinWidth = 320.f);
    TSharedRef<SWidget> MakeCycleRow(const FText& Label, const FText& ValueText, float FillRatio, FOnClicked OnPrev, FOnClicked OnNext, bool bAltRow = false, const FText& Desc = FText::GetEmpty());
    TSharedRef<SWidget> MakeKeybindRow(const FText& Label, FName ActionName, const FKey& CurrentKey, bool bAltRow = false);
    TSharedRef<SWidget> MakeStaticKeyRow(const FText& Label, const FText& KeyLabel, bool bAltRow = false);

    // Apply callbacks
    void ApplyGraphicsQuality(int32 Level);
    void ApplyShadowQuality(int32 Level);
    void ApplyAntiAliasing(int32 Level);
    void ApplyResolutionScale(float Percent);
    void ApplyFrameRateLimit(float Limit);
    void ApplyVSync(bool bEnabled);
    void ApplyFullscreenMode(EWindowMode::Type Mode);
    void ApplyFontScale(float NewScale);
    void ApplyMouseSensitivity(float NewSens);
    void ApplyCameraFov(float NewFov);
    void ToggleInvertMouseY();
    void ApplyDuelWindow(float Seconds);
    void ToggleShowFps();
    void ToggleShowCrosshair();
    void ToggleShowControlHints();
    void ApplyMasterVolume(float Vol);
    void ApplyMusicVolume(float Vol);
    void ApplySfxVolume(float Vol);
    void ApplyVoiceVolume(float Vol);
    void ApplyPauseDuck(float Mult);
    void PlayAudioTest();
    void ResetDefaults();
};
