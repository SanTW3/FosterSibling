#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class APlayerController;
class SVerticalBox;
class UFont;

class SRetroAdminPanel : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SRetroAdminPanel) {}
        SLATE_ARGUMENT(TWeakObjectPtr<APlayerController>, OwnerPC)
        SLATE_ARGUMENT(FSimpleDelegate, OnClose)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
    TWeakObjectPtr<APlayerController> OwnerPC;
    FSimpleDelegate OnClose;
    TWeakObjectPtr<UFont> MenuFont;
    TSharedPtr<SVerticalBox> RootContent;
    FString StatusMessage;

    FButtonStyle TpBtnStyle;
    FButtonStyle CheatBtnStyle;
    FButtonStyle CheatActiveBtnStyle;
    FButtonStyle AccentBtnStyle;

    void InitStyles();
    FSlateFontInfo MakeFont(float Size, FName Typeface = FName("Regular")) const;
    void RebuildContent();

    TSharedRef<SWidget> MakeSectionHeader(const FText& Title);
    TSharedRef<SWidget> MakeDivider();
    TSharedRef<SWidget> MakeButton(const FText& Label, const FButtonStyle& Style, FOnClicked OnClicked, float Height = 30.f, FLinearColor TextColor = FLinearColor(0.92f, 0.87f, 0.74f, 1.f));

    void PreparePlayerForTeleport();
    void TeleportToWorld(const FVector& Pos, float Yaw, float Pitch, const FString& Label);
    void TeleportToNpcPreset(uint8 PresetValue, float FrontDist, const FString& Label);
    void TeleportIntoSawRoom();
    void TeleportToPullup();
    void TeleportToFinaleCastle();
    void RemoveAllNpcBlockers();
    void SkipCurrentMiniGame();
};
