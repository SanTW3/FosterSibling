#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RetroChamberPuzzle.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UBoxComponent;
class UPostProcessComponent;
class UMaterialInstanceDynamic;
class USoundBase;
class ARetroCharacter;
class ARetroPuzzleDirector;
class URetroDialogueComponent;

UENUM(BlueprintType)
enum class ERetroPuzzleColor : uint8
{
    Blue = 0,
    Red = 1,
    Green = 2
};

UENUM(BlueprintType)
enum class ERetroColorPuzzleState : uint8
{
    Idle,
    Extending,
    Countdown,
    ShowingSequence,
    WaitingForInput,
    RoundClearPause,
    ErrorPause,
    Solved
};

// Starting chamber North-wall Color Sequence Screen + 3 button pedestals (Blue/Red/Green),
// plus the secret path: floating GTA/Fortnite Key drop, West Secret Door opposite exit,
// and the Secret Easter Egg Room behind it.
UCLASS(Blueprintable)
class FUHPUH_API ARetroChamberColorPuzzle : public AActor
{
    GENERATED_BODY()
public:
    ARetroChamberColorPuzzle();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    // Color sequence tuning
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle")
    int32 Round1Length = 4;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle")
    int32 Round2Length = 5;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle")
    float StepLitDuration = 0.72f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle")
    float StepGapDuration = 0.33f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle")
    float ScreenRetractedY = 528.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle")
    float ScreenExtendedY = 446.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle")
    float KeyPickupRadius = 85.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle")
    float KeyPickupCooldown = 1.6f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle")
    float InteractionDistance = 260.f;

    // Voiceover / SFX slots (assignable later in Editor/Blueprint)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Voice")
    TObjectPtr<USoundBase> VoiceColorBlue;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Voice")
    TObjectPtr<USoundBase> VoiceColorRed;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Voice")
    TObjectPtr<USoundBase> VoiceColorGreen;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Voice")
    TObjectPtr<USoundBase> VoiceRound1Clear;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Voice")
    TObjectPtr<USoundBase> VoiceAllClear;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Voice")
    TObjectPtr<USoundBase> VoiceWrongColor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Voice")
    TObjectPtr<USoundBase> VoicePadlockDeath;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Voice")
    TObjectPtr<USoundBase> VoiceSecretRoom;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SFX")
    TObjectPtr<USoundBase> ButtonSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SFX")
    TObjectPtr<USoundBase> KeyPickupSound;

    // State (visible for inspection & smoke test)
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State")
    ERetroColorPuzzleState PuzzleState = ERetroColorPuzzleState::Idle;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State")
    int32 CurrentRound = 1;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State")
    int32 InputIndex = 0;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State")
    bool bKeyDropped = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State")
    bool bHasSecretKey = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State")
    bool bSecretDoorOpen = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State")
    bool bEasterDiaryOpen = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State")
    bool bEasterDiscoActive = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State")
    bool bSecretRoomBurnedOut = false;

    // Public API
    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    void StartColorPuzzle();

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    void ReplayCurrentSequence();

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    void ForceMarkSolved(bool bKeepScreenRetracted = true);

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    void SpawnDroppedKey(const FVector& WorldOrigin, const FVector& StartLoc = FVector(565.f, 0.f, 135.f));

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    void PickupSecretKey(ARetroCharacter* Hero);

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    void ResetChamberPuzzle();

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    bool PressColorButton(ERetroPuzzleColor Color, ARetroCharacter* Hero = nullptr);

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    bool TryInteract(ARetroCharacter* Hero);

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    FString GetActivePrompt(ARetroCharacter* Hero) const;

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    bool IsPuzzleActive() const { return PuzzleState != ERetroColorPuzzleState::Idle && PuzzleState != ERetroColorPuzzleState::Solved; }

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    bool IsScreenExtended() const { return ScreenExtendAlpha > 0.90f; }

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    bool HasSecretKey() const { return bHasSecretKey; }

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    bool IsKeyDropped() const { return bKeyDropped; }

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    bool IsSecretDoorOpen() const { return bSecretDoorOpen; }

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    bool IsEasterDiaryOpen() const { return bEasterDiaryOpen; }

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    void SetEasterDiaryOpen(bool bOpen);

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    bool GetCountdownVisual(FString& OutText, float& OutProgress, FLinearColor& OutColor) const;

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    UPrimitiveComponent* GetHoveredHighlightComponent(ARetroCharacter* Hero) const;

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    ERetroPuzzleColor GetCurrentExpectedColor() const;

    UFUNCTION(BlueprintCallable, Category="Chamber Puzzle")
    int32 GetCurrentSequenceLength() const { return CurrentSequence.Num(); }

    // Screen assembly (North wall, Y=528 retracted -> Y=446 extended)
    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<USceneComponent> ScreenPivot;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UStaticMeshComponent> ScreenFrame;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UStaticMeshComponent> ScreenFace;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TArray<TObjectPtr<UStaticMeshComponent>> ScreenTrimMeshes;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UPointLightComponent> ScreenLight;

    // 3 Button Pedestals (0=Blue X=+105, 1=Red X=0, 2=Green X=-105)
    UPROPERTY(VisibleAnywhere, Category="Components")
    TArray<TObjectPtr<UStaticMeshComponent>> PedestalMeshes;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TArray<TObjectPtr<UStaticMeshComponent>> PedestalTrimMeshes;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TArray<TObjectPtr<UStaticMeshComponent>> PedestalDecorMeshes;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TArray<TObjectPtr<UStaticMeshComponent>> ButtonMeshes;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TArray<TObjectPtr<UPointLightComponent>> PedestalLights;

    // Floating GTA/Fortnite key drop
    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<USceneComponent> KeyDropRoot;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UStaticMeshComponent> KeyMesh;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UStaticMeshComponent> KeyBeamMesh;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UStaticMeshComponent> KeyRingMesh;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UPointLightComponent> KeyLight;

    // West secret door opposite the main exit
    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<USceneComponent> SecretDoorPivot;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UStaticMeshComponent> SecretDoorPanel;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UStaticMeshComponent> SecretKeyholePlaque;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UStaticMeshComponent> SecretPortalLantern;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UPointLightComponent> SecretPortalLight;

    // Secret Easter Egg Room behind West door
    UPROPERTY(VisibleAnywhere, Category="Components")
    TArray<TObjectPtr<UStaticMeshComponent>> SecretRoomMeshes;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UStaticMeshComponent> TrophyPadlockMesh;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<URetroDialogueComponent> TrophyDialogue;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UStaticMeshComponent> EasterButtonMesh;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<USceneComponent> EasterDiaryPivot;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UStaticMeshComponent> EasterDiaryMesh;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TArray<TObjectPtr<UStaticMeshComponent>> EasterBookMeshes;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UPointLightComponent> EasterLightMain;

    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UPointLightComponent> EasterLightAccent;

    // Bounded local PostProcess (Mortal Shell mood for cave chamber, secret room, and corridor only)
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Atmosphere")
    TObjectPtr<UBoxComponent> CavePostProcessBounds = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Atmosphere")
    TObjectPtr<UPostProcessComponent> CavePostProcess = nullptr;

private:
    UPROPERTY()
    TArray<ERetroPuzzleColor> CurrentSequence;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> ScreenMID;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInstanceDynamic>> ButtonMIDs;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> EasterButtonMID;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> TrophyFaceMID;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInstanceDynamic>> EasterFrameMIDs;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> InfernoFlameMeshes;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> InfernoEmberMeshes;

    UPROPERTY(Transient)
    TObjectPtr<UPointLightComponent> EasterFireLight;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> BurnedBloodMeshes;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> SecretRoomDecorMeshes;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> SecretRoomFlameFixtures;

    TArray<FVector> InfernoFlameBaseLocs;
    TArray<FVector> InfernoFlameBaseScales;
    TArray<FVector> InfernoEmberSeeds;

    float ScreenExtendAlpha = 0.f;
    int32 CountdownStep = 0;
    float CountdownStepElapsed = 0.f;
    int32 PlaybackIndex = 0;
    float StateTimer = 0.f;
    bool bShowingGap = false;
    float FlashTimer = 0.f;
    float KeyAnimTime = 0.f;
    float SecretDoorAngle = 0.f;
    float EasterDiscoTime = 0.f;
    float InfernoAlpha = 0.f;
    float CurseBarkCooldown = 0.f;
    int32 CurseLineIndex = 0;
    int32 LastAppliedRollFrame = -1;
    bool bSuppressScreenAfterSolve = false;
    bool bInfernoEverTriggered = false;
    bool bNoticedBurnedSecretRoom = false;
    float TrophyBlessingFlash = 0.f;
    float ButtonPressAlpha[3] = { 0.f, 0.f, 0.f };
    FVector KeySpawnStartLoc = FVector(565.f, 0.f, 135.f);
    FVector KeyBaseLocation = FVector(485.f, 0.f, 92.f);
    bool bKeyAutoPickupArmed = false;

    void GenerateSequence(int32 Length);
    void BeginCountdown();
    void ApplyCountdownStepVisual(int32 Step);
    void BeginSequencePlayback();
    void SetScreenColor(const FLinearColor& Color, float GlowStrength, float LightIntensity);
    void ApplyMaterials();
    ARetroPuzzleDirector* FindDirector() const;
    AActor* TracePlayerLook(ARetroCharacter* Hero, UPrimitiveComponent*& OutHitComp) const;
    int32 GetButtonIndexForComponent(const UPrimitiveComponent* Comp) const;
    bool IsDiaryComponent(const UPrimitiveComponent* Comp) const;
    void PlayColorCue(ERetroPuzzleColor Color);
    void SetupTrophyDeityDialogue();
    void CreateInfernoVisuals();
    void CreateBurnedBloodVisuals();
    void CreateSecretRoomDecor();
    void ApplySecretRoomBurnedAftermath();
    void ApplyEyeRollAndCurseMaterials(int32 RollFrame, float CurseGlow);
    void SpeakNextPadlockCurse(bool bImmediate = false);
    UFUNCTION()
    void OnTrophyDialogueEvent(FName EventTag);
    static FLinearColor ColorToLinear(ERetroPuzzleColor Color);
    static FString ColorToRussian(ERetroPuzzleColor Color);
    void SetKeyDropVisible(bool bVisible);
    UStaticMeshComponent* MakeBox(const FName& Name, USceneComponent* Parent, const FVector& Loc, const FVector& Scale, bool bCollision = true);
};
