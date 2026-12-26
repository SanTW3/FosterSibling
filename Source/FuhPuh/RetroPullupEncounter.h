#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RetroPullupEncounter.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UBoxComponent;
class USpotLightComponent;
class UPointLightComponent;
class URetroDialogueComponent;
class USoundBase;
class ARetroCharacter;

UENUM(BlueprintType)
enum class ERetroPullupStage : uint8
{
    Inactive    UMETA(DisplayName="Inactive"),
    IntroFlyIn  UMETA(DisplayName="Intro Fly-In"),
    ReadyToHang UMETA(DisplayName="Ready to Hang"),
    Hanging     UMETA(DisplayName="Hanging"),
    Completed   UMETA(DisplayName="Completed")
};

// Stage 2 Encounter 4: pull-up bar clicker with sweeping concert spotlights and swooping PS1 duo.
// Local space: player approaches from -X, crossbar runs along Y at X = 0.
UCLASS(Blueprintable)
class FUHPUH_API ARetroPullupEncounter : public AActor
{
    GENERATED_BODY()

public:
    ARetroPullupEncounter();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    // --- Designer / Blueprint Parameters ---

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pullup|Rules", meta=(ClampMin="1"))
    int32 RequiredReps = 12;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pullup|Rules", meta=(ClampMin="0.01"))
    float ClickGain = 0.24f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pullup|Rules", meta=(ClampMin="0.0"))
    float DecayRate = 0.30f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pullup|Audio")
    TObjectPtr<USoundBase> ConcertIntroSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pullup|Audio")
    TObjectPtr<USoundBase> RepSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pullup|Audio")
    TObjectPtr<USoundBase> SuccessSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pullup|Audio")
    TObjectPtr<USoundBase> DialogueVoiceIntro;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pullup|Audio")
    TObjectPtr<USoundBase> DialogueVoiceWin;

    // --- Runtime State ---

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Pullup|State")
    ERetroPullupStage Stage = ERetroPullupStage::Inactive;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Pullup|State")
    int32 CurrentReps = 0;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Pullup|State")
    float RepProgress = 0.f;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Pullup|State")
    bool bCompleted = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Pullup|State")
    bool bEncounterTriggered = false;

    // --- Components ---

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pullup|Components")
    TObjectPtr<USceneComponent> Root;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pullup|Components")
    TObjectPtr<UStaticMeshComponent> BarMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pullup|Components")
    TObjectPtr<UBoxComponent> TrailBlocker;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pullup|Components")
    TObjectPtr<UStaticMeshComponent> FriendAMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pullup|Components")
    TObjectPtr<UStaticMeshComponent> EgorMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pullup|Components")
    TObjectPtr<UStaticMeshComponent> GripHandL;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pullup|Components")
    TObjectPtr<UStaticMeshComponent> GripHandR;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pullup|Components")
    TObjectPtr<UStaticMeshComponent> GripArmL;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pullup|Components")
    TObjectPtr<UStaticMeshComponent> GripArmR;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pullup|Lighting")
    TObjectPtr<USpotLightComponent> SpotMagenta;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pullup|Lighting")
    TObjectPtr<USpotLightComponent> SpotCyan;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pullup|Lighting")
    TObjectPtr<USpotLightComponent> SpotGold;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pullup|Lighting")
    TObjectPtr<UPointLightComponent> ConcertFillLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pullup|Components")
    TObjectPtr<URetroDialogueComponent> Dialogue;

    // --- Public Gameplay API ---

    UFUNCTION(BlueprintCallable, Category="Pullup")
    bool TryInteract(ARetroCharacter* Player);

    UFUNCTION(BlueprintCallable, Category="Pullup")
    bool TryPullClick(ARetroCharacter* Player);

    UFUNCTION(BlueprintCallable, Category="Pullup")
    void ResetEncounter();

    UFUNCTION(BlueprintCallable, Category="Pullup")
    bool IsPlayerHanging() const { return Stage == ERetroPullupStage::Hanging; }

    UFUNCTION(BlueprintCallable, Category="Pullup")
    FString GetActivePrompt(const ARetroCharacter* Player) const;

    UFUNCTION(BlueprintCallable, Category="Pullup")
    FString GetObjectiveHudText() const;

    UFUNCTION(BlueprintCallable, Category="Pullup")
    float GetHudProgress() const;

protected:
    UFUNCTION()
    void HandleDialogueEvent(FName EventTag);

private:
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> FallbackBarParts;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> FallbackFriendAParts;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> FallbackEgorParts;

    TWeakObjectPtr<ARetroCharacter> CachedPlayer;
    bool bPlayerMoveLocked = false;
    bool bUsingCustomBar = false;
    bool bUsingCustomFriendA = false;
    bool bUsingCustomEgor = false;

    float IntroElapsed = 0.f;
    float BobTime = 0.f;
    float LightTime = 0.f;
    float CheerTimer = 0.f;
    bool bMovingDuoAside = false;

    FVector FriendALandingLocal = FVector(75.f, -145.f, 0.f);
    FVector EgorLandingLocal = FVector(75.f, 145.f, 0.f);
    FVector FriendAAsideLocal = FVector(75.f, -270.f, 0.f);
    FVector EgorAsideLocal = FVector(75.f, 270.f, 0.f);
    FVector FriendACurrentLocal = FVector(75.f, -145.f, 700.f);
    FVector EgorCurrentLocal = FVector(75.f, 145.f, 700.f);

    void LoadOptionalAssets();
    void SetupIntroDialogue();
    void StartIntroFlyIn();
    void BeginHanging(ARetroCharacter* Player);
    void CompleteEncounter(ARetroCharacter* Player);
    void UpdateConcertLights(float DeltaSeconds);
    void UpdateDuoTransforms(float DeltaSeconds);
    void SetSpotlightsMode(bool bActive, bool bVictory);
    void SetGripHandsVisible(bool bVisible);
    void UpdateGripArms(float CurrentCameraLocalZ);
    void SetFallbackPartsVisible(TArray<TObjectPtr<UStaticMeshComponent>>& Parts, bool bVisible);
    void UnlockPlayerIfNeeded(ARetroCharacter* ExplicitPlayer);
    void ShowBark(const FString& Speaker, const FString& Line, float Duration = 3.8f) const;
    void PlayPullupSound(USoundBase* Sound, bool bVoice = false) const;
};
