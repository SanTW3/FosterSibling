#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Components/ActorComponent.h"
#include "InputActionValue.h"
#include "RetroGameplay.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class UInputAction;
class UInputMappingContext;
class USoundBase;
class UAudioComponent;
class UPointLightComponent;
class UExponentialHeightFogComponent;
class UMaterialInstanceDynamic;
class UFont;
class URetroDialogueComponent;
class SWidget;
struct FRetroDialogueNode;
class ARetroPuzzleDirector;

UENUM(BlueprintType)
enum class ERetroInteraction : uint8 { Note, Sun, Moon, Eye, Gate };

// Can also be added to new mesh actors in the editor without a Blueprint graph.
UCLASS(ClassGroup=(Retro), meta=(BlueprintSpawnableComponent))
class FUHPUH_API URetroInteractionComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction") ERetroInteraction Kind = ERetroInteraction::Note;
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Interaction") TObjectPtr<ARetroPuzzleDirector> Director;
    UFUNCTION(BlueprintCallable, Category="Interaction") void Interact();
};

UCLASS(Blueprintable)
class FUHPUH_API ARetroCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ARetroCharacter();
    virtual void Tick(float DeltaSeconds) override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="First Person") TObjectPtr<UStaticMeshComponent> Arms;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="First Person") TObjectPtr<UStaticMeshComponent> LeftArm;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="First Person") TObjectPtr<UStaticMeshComponent> DuelPistolMesh;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="First Person") TObjectPtr<UStaticMeshComponent> GalleryRifleMesh;
    UFUNCTION(BlueprintCallable, Category="First Person") void PlayHandGesture(bool BothHands);
    UFUNCTION(BlueprintCallable, Category="First Person") void SetDuelPistolVisible(bool bVisible);
    UFUNCTION(BlueprintCallable, Category="First Person") void TriggerDuelPistolRecoil();
    UFUNCTION(BlueprintCallable, Category="First Person") void SetGalleryRifleVisible(bool bVisible);
    UFUNCTION(BlueprintCallable, Category="First Person") void TriggerGalleryRifleRecoil();
    UFUNCTION(BlueprintCallable, Category="Camera") void SetCameraCrouchOffset(float NewOffset) { CameraCrouchOffset = NewOffset; }
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera") float CameraCrouchOffset = 0.f;
    UFUNCTION(BlueprintCallable, Category="Admin") void SetAdminSpeedMultiplier(float Mult);
    UFUNCTION(BlueprintCallable, Category="Admin") void SetAdminNoclip(bool bEnable);
    UFUNCTION(BlueprintCallable, Category="Admin") float GetAdminSpeedMultiplier() const { return AdminSpeedMultiplier; }
    UFUNCTION(BlueprintCallable, Category="Admin") bool IsAdminNoclip() const { return bAdminNoclip; }
    virtual void PawnClientRestart() override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera") TObjectPtr<UCameraComponent> Camera;
private:
    float HandGestureTime = 1.f;
    bool BothHandsGesture = false;
    float PistolRecoil = 0.f;
    float RifleRecoil = 0.f;
    float CurrentCameraCrouchOffset = 0.f;
    float AdminSpeedMultiplier = 1.f;
    bool bAdminNoclip = false;
    FVector PistolBaseLocation = FVector(42.f, 18.f, -18.f);
    FRotator PistolBaseRotation = FRotator::ZeroRotator;
    FVector RifleBaseLocation = FVector(40.f, 17.f, -17.f);
    FRotator RifleBaseRotation = FRotator::ZeroRotator;
    UPROPERTY() TObjectPtr<UInputMappingContext> MovementContext;
    UPROPERTY() TObjectPtr<UInputAction> ForwardAction;
    UPROPERTY() TObjectPtr<UInputAction> RightAction;
    UPROPERTY() TObjectPtr<UInputAction> YawAction;
    UPROPERTY() TObjectPtr<UInputAction> PitchAction;
    void Forward(const FInputActionValue& Value);
    void Right(const FInputActionValue& Value);
    void LookYaw(const FInputActionValue& Value);
    void LookPitch(const FInputActionValue& Value);
};

UCLASS(Blueprintable)
class FUHPUH_API ARetroPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void SetupInputComponent() override;
    UFUNCTION(BlueprintCallable, Category="Retro") void Interact();
    UFUNCTION(BlueprintCallable, Category="Retro") void FireDuelShot();
    UFUNCTION(BlueprintCallable, Category="Retro") void PullupClick();
    UFUNCTION(BlueprintCallable, Category="Retro") void Restart();
    UFUNCTION(BlueprintCallable, Category="Retro") void LeaveGame();
    UFUNCTION(BlueprintCallable, Category="Retro") void TogglePauseMenu();
    UFUNCTION(BlueprintCallable, Category="Retro") void SetPauseMenuOpen(bool bOpen);
    UFUNCTION(BlueprintCallable, Category="Retro") bool IsPauseMenuOpen() const { return bPauseMenuOpen; }
    UFUNCTION(BlueprintCallable, Category="Admin") void ToggleAdminPanel();
    UFUNCTION(BlueprintCallable, Category="Admin") void SetAdminPanelOpen(bool bOpen);
    UFUNCTION(BlueprintCallable, Category="Admin") bool IsAdminPanelOpen() const { return bAdminPanelOpen; }
    UFUNCTION(BlueprintCallable, Category="Retro") void RebindPlayerKeys();
    UFUNCTION(BlueprintCallable, Category="Retro") void ChooseDialogue1();
    UFUNCTION(BlueprintCallable, Category="Retro") void ChooseDialogue2();
    UFUNCTION(BlueprintCallable, Category="Retro") void ChooseDialogue3();
private:
    bool bPauseMenuOpen = false;
    TSharedPtr<SWidget> PauseMenuWidget;
    bool bAdminPanelOpen = false;
    TSharedPtr<SWidget> AdminPanelWidget;
};

UCLASS(Blueprintable)
class FUHPUH_API ARetroPuzzleDirector : public AActor
{
    GENERATED_BODY()
public:
    ARetroPuzzleDirector();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Scene") TObjectPtr<AActor> Note;
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Scene") TObjectPtr<AActor> LeverSun;
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Scene") TObjectPtr<AActor> LeverMoon;
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Scene") TObjectPtr<AActor> LeverEye;
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Scene") TObjectPtr<AActor> Door;
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Scene") TObjectPtr<AActor> Apparition;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction", meta=(ClampMin="50")) float InteractionDistance = 260.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle") FVector DoorTravel = FVector(0,0,315);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle") bool bSwingDoorSideways = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle") float DoorSwingAngle = -92.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle", meta=(ClampMin="10.0")) float DoorHalfWidth = 112.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle", meta=(ClampMin="0.1")) float DoorSpeed = 1.4f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle") bool bCoupledLevers = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle") float ExitX = 6900.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle") bool EndAtExit = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere", meta=(ClampMin="0.1")) float ScareDelay = 1.7f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere") TObjectPtr<USoundBase> LeverSound;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere") TObjectPtr<USoundBase> KnockSound;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate Spirit Voice") TObjectPtr<USoundBase> VoiceSunOn;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate Spirit Voice") TObjectPtr<USoundBase> VoiceMoonOn;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate Spirit Voice") TObjectPtr<USoundBase> VoiceEyeOn;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate Spirit Voice") TObjectPtr<USoundBase> VoiceAllThreeWrong;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate Spirit Voice") TObjectPtr<USoundBase> VoiceSolved;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate Spirit Voice", meta=(ClampMin="1.0")) float PadlockTalkFps = 9.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fog Boundary") bool EnableFogBoundary = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fog Boundary") float FogStartX = 15200.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fog Boundary") float FogLethalX = 17000.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fog Boundary") float FogStartY = 3000.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fog Boundary") float FogLethalY = 4600.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fog Boundary", meta=(ClampMin="0.01")) float MaxFogDensity = 3.2f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fog Boundary", meta=(ClampMin="0.001")) float MinFogHeightFalloff = 0.004f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fog Boundary", meta=(ClampMin="0.1")) float MaxVolumetricExtinctionScale = 4.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fog Boundary") float OffTrailFogDensity = 1.45f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fog Boundary") float OffTrailVolumetricExtinction = 2.4f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fog Boundary") float MilkyFogEmissiveStrength = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fog Boundary") FLinearColor LethalFogColor = FLinearColor(0.88f, 0.92f, 0.93f, 1.f);
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") bool SunOn = false;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") bool MoonOn = false;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") bool EyeOn = false;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") bool NoteOpen = false;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") bool bPadlockKilled = false;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") bool bPadlockCrawled = false;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") int32 PadlockPokeCount = 0;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") float BarkShakeIntensity = 0.f;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") bool Solved = false;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") bool Finished = false;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") bool Dead = false;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") bool bMistCleared = false;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") float MistClearAlpha = 0.f;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Admin") bool bAdminIgnoreFog = false;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") float FogDanger = 0.f;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") float ScreenFadeAlpha = 0.f;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") FString ScreenFadeCaption;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") bool ScarePlayed = false;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") FString Prompt;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") FString Objective;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") FString BarkSpeaker;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") FString BarkLine;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="State") float BarkTimeRemaining = 0.f;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Dialogue") TObjectPtr<URetroDialogueComponent> ActiveDialogue;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Dialogue") int32 ActiveDialogueNodeIndex = INDEX_NONE;
    UFUNCTION(BlueprintCallable, Category="Interaction") void Interact();
    UFUNCTION(BlueprintCallable, Category="Interaction") void HandleInteraction(ERetroInteraction Kind);
    UFUNCTION(BlueprintCallable, Category="Puzzle") void RestartPuzzle();
    UFUNCTION(BlueprintCallable, Category="Puzzle") void KillPadlock();
    UFUNCTION(BlueprintCallable, Category="Puzzle") void PokeSolvedPadlock();
    UFUNCTION(BlueprintCallable, Category="Puzzle") void OnColorPuzzleSolved();
    UFUNCTION(BlueprintCallable, Category="Dialogue") void OnGateDialogueEvent(FName EventTag);
    UFUNCTION(BlueprintCallable, Category="Puzzle") void ClearForestMist();
    UFUNCTION(BlueprintCallable, Category="Admin") void SetMistCleared(bool bClear);
    UFUNCTION(BlueprintCallable, Category="Admin") void AdminOpenStartGate();
    UFUNCTION(BlueprintCallable, Category="Puzzle") void TriggerVictoryEnding();
    UFUNCTION(BlueprintCallable, Category="Dialogue") bool IsDialogueOpen() const { return ActiveDialogue != nullptr && ActiveDialogueNodeIndex != INDEX_NONE; }
    UFUNCTION(BlueprintCallable, Category="Dialogue") bool StartDialogue(URetroDialogueComponent* Dialogue, int32 NodeIndex = -1);
    UFUNCTION(BlueprintCallable, Category="Dialogue") void AdvanceDialogue();
    UFUNCTION(BlueprintCallable, Category="Dialogue") void ChooseDialogueOption(int32 ChoiceIndex);
    UFUNCTION(BlueprintCallable, Category="Dialogue") void CloseDialogue();
    void SayBark(const FString& Speaker, const FString& Line, USoundBase* VoiceClip, float Duration = 4.5f, float ShakeIntensity = 0.f);
    URetroInteractionComponent* TraceInteraction() const;
    URetroDialogueComponent* TraceDialogue() const;
    const FRetroDialogueNode* GetActiveDialogueNode() const;
    bool IsVoicePlaying() const;
    UAudioComponent* GetActiveVoiceComponent() const { return ActiveVoiceComponent; }
private:
    FVector ClosedDoorLocation;
    FRotator ClosedDoorRotation = FRotator::ZeroRotator;
    float CurrentDoorAngle = 0.f;
    FTimerHandle ScareTimer;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> ActiveVoiceComponent;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> SunIndicatorLight;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> MoonIndicatorLight;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> EyeIndicatorLight;
    UPROPERTY(Transient) TObjectPtr<UExponentialHeightFogComponent> ForestFog;
    UPROPERTY(Transient) TObjectPtr<AActor> PadlockActor;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> PadlockFaceMID;
    FVector PadlockBaseRelativeLocation = FVector::ZeroVector;
    FRotator PadlockBaseRelativeRotation = FRotator::ZeroRotator;
    FVector PadlockDeadStartWorldLoc = FVector::ZeroVector;
    FRotator PadlockDeadStartWorldRot = FRotator::ZeroRotator;
    FVector PadlockDeadWorldLoc = FVector(525.f, 0.f, 16.f);
    FRotator PadlockDeadWorldRot = FRotator(86.f, 12.f, 14.f);
    float PadlockDeathAnimAlpha = 0.f;
    float PadlockTalkTimer = 0.f;
    float PadlockTalkRemain = 0.f;
    float PadlockHopAlpha = 0.f;
    float PadlockHopDir = 1.f;
    float PadlockPanicTremble = 0.f;
    float PadlockPupilU = 0.f;
    float PadlockPupilV = 0.f;
    int32 CurrentPadlockFrame = 4;
    float BaseFogDensity = 0.55f;
    float BaseFogHeightFalloff = 0.015f;
    float BaseFogStartDistance = 320.f;
    float BaseVolumetricStartDistance = 240.f;
    float BaseFogMaxOpacity = 0.995f;
    float BaseVolumetricExtinctionScale = 1.0f;
    float OffTrailFogAlpha = 0.f;
    FLinearColor BaseFogColor = FLinearColor(0.80f, 0.86f, 0.88f, 1.f);
    bool bNoticedPadlockCrawl = false;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> PadlockBloodMeshes;
    void CreatePadlockBloodTrail();
    void ApplyPadlockCrawlAftermath();
    struct FCaveFlameLight
    {
        TWeakObjectPtr<UPointLightComponent> Comp;
        FVector BaseLoc = FVector::ZeroVector;
        float BaseIntensity = 0.f;
        FLinearColor BaseColor = FLinearColor::White;
        float Phase = 0.f;
        bool bIsTorch = false;
    };
    TArray<FCaveFlameLight> CaveFlameLights;
    void CollectCaveFlameLights();
    void UpdateCaveFlameFlicker(float DeltaSeconds);
    void RegisterInteraction(AActor* Actor, ERetroInteraction Kind);
    void SetNoteOpen(bool Open);
    void PlayScare();
    void ToggleLever(AActor* Lever, bool& State, bool bPlayHandAndSound = true);
    void UpdateFogBoundary(float DeltaSeconds);
    void TriggerFogDeath();
    void EnterDialogueNode(int32 NodeIndex);
    void StopActiveVoice();
    void SetPlayerInputLocked(bool Locked);
    void SetupGateSpiritDialogue();
    void SetupTalkingPadlock();
    void UpdateTalkingPadlock(float DeltaSeconds);
    void UpdateHoverHighlight();
    void SetHighlightedComponents(const TArray<UPrimitiveComponent*>& NewComps);
    TArray<TWeakObjectPtr<UPrimitiveComponent>> HighlightedComponents;
    UPointLightComponent* CreateLeverIndicator(AActor* Lever, FLinearColor Color);
    void RefreshLeverIndicators();
};

class UTexture2D;

UCLASS()
class FUHPUH_API ARetroHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    UPROPERTY(Transient) TObjectPtr<UFont> HudFont;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> ParchmentTex;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> OpenBookTex;
};

UCLASS(Blueprintable)
class FUHPUH_API ARetroGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARetroGameMode();
    virtual void BeginPlay() override;
};
