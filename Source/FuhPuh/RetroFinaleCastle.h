#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RetroFinaleCastle.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class USpotLightComponent;
class UAudioComponent;
class USoundBase;
class UPrimitiveComponent;
class URetroDialogueComponent;
class ARetroCharacter;

UENUM(BlueprintType)
enum class ERetroFinaleStage : uint8
{
    Idle                UMETA(DisplayName="Idle"),
    DialogueActive      UMETA(DisplayName="Dialogue Active"),
    Ejecting            UMETA(DisplayName="Ejecting Player"),
    CastleRumble        UMETA(DisplayName="Castle Rumble"),
    CastleFlying        UMETA(DisplayName="Castle Flying"),
    RepairBrokenDevice  UMETA(DisplayName="Repair Broken Device"),
    MistClearing        UMETA(DisplayName="Mist Clearing"),
    Completed           UMETA(DisplayName="Completed")
};

// Stage 4 Finale: Evil Egor's flying gothic castle perched over the old man's broken fog valve box.
// Local space: player approaches from -X through the grand open portal (X = -460, width 320, height 340).
UCLASS(Blueprintable)
class FUHPUH_API ARetroFinaleCastle : public AActor
{
    GENERATED_BODY()

public:
    ARetroFinaleCastle();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    // --- Designer / Blueprint Audio Slots ---

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Finale|Audio")
    TObjectPtr<USoundBase> EvilEgorVoice;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Finale|Audio")
    TObjectPtr<USoundBase> EjectSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Finale|Audio")
    TObjectPtr<USoundBase> CastleLiftoffSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Finale|Audio")
    TObjectPtr<USoundBase> RepairSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Finale|Audio")
    TObjectPtr<USoundBase> VictorySound;

    // --- Runtime State ---

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Finale|State")
    ERetroFinaleStage Stage = ERetroFinaleStage::Idle;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Finale|State")
    bool bCompleted = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Finale|State")
    bool bCastleGone = false;

    // --- Core Components ---

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Finale|Components")
    TObjectPtr<USceneComponent> Root;

    // Holds the entire castle structure, interior props, villain, throne, and lights so everything flies away as one unit.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Finale|Components")
    TObjectPtr<USceneComponent> CastleRig;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Finale|Components")
    TObjectPtr<UStaticMeshComponent> EvilThroneMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Finale|Components")
    TObjectPtr<UStaticMeshComponent> EvilEgorMesh;

    // Permanently grounded on Root so it stays behind when the castle blasts off.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Finale|Components")
    TObjectPtr<UStaticMeshComponent> ValveBoxMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Finale|Components")
    TObjectPtr<URetroDialogueComponent> Dialogue;

    // --- Lighting ---

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Finale|Lighting")
    TObjectPtr<UPointLightComponent> HallLightFront;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Finale|Lighting")
    TObjectPtr<USpotLightComponent> ThroneSpotLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Finale|Lighting")
    TObjectPtr<UPointLightComponent> CastleFacadeLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Finale|Lighting")
    TObjectPtr<UPointLightComponent> ThrusterLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Finale|Lighting")
    TObjectPtr<UPointLightComponent> RepairBeaconLight;

    // --- Public Gameplay API ---

    UFUNCTION(BlueprintCallable, Category="Finale")
    bool TryInteract(ARetroCharacter* Player);

    UFUNCTION(BlueprintCallable, Category="Finale")
    void ResetFinale();

    UFUNCTION(BlueprintCallable, Category="Finale")
    FString GetActivePrompt(const ARetroCharacter* Player) const;

    UFUNCTION(BlueprintCallable, Category="Finale")
    FString GetObjectiveHudText() const;

    UFUNCTION(BlueprintCallable, Category="Finale")
    bool IsFinaleSequenceActive() const;

    bool IsPlayerInsideCastle(const ARetroCharacter* Player) const;
    bool IsPlayerNearCastle(const ARetroCharacter* Player) const;

private:
    static constexpr float EjectDuration = 0.95f;
    static constexpr float EjectTeleportTime = 0.45f;
    static constexpr float RumbleDuration = 1.4f;
    static constexpr float FlyDuration = 5.5f;
    static constexpr float MistClearDuration = 2.8f;
    static constexpr float ValveInteractRadiusCm = 280.f;
    static constexpr float EgorInteractRadiusCm = 320.f;

    struct FCachedCollision
    {
        TWeakObjectPtr<UPrimitiveComponent> Component;
        ECollisionEnabled::Type DefaultCollision = ECollisionEnabled::NoCollision;
    };

    TArray<FCachedCollision> CachedCastleCollisions;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> FallbackThroneParts;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> FallbackEgorParts;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> FallbackValveParts;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> CastleWallMeshes;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> CastleAccentMeshes;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> CastleCarpetMeshes;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> ActiveEgorVoiceComp;

    FVector CastleRigBaseLocation = FVector::ZeroVector;
    FRotator CastleRigBaseRotation = FRotator::ZeroRotator;

    float PhaseTimer = 0.f;
    float TotalTime = 0.f;
    bool bPlayerEjected = false;
    bool bShoutBarkShown = false;
    bool bAutoDialogueTriggered = false;
    bool bValveRevealed = false;
    bool bUsingCustomValve = false;
    bool bEjectInputLocked = false;

    UFUNCTION()
    void HandleDialogueEvent(FName EventTag);

    UFUNCTION()
    void HandleDialogueEnded(URetroDialogueComponent* FinishedDialogue);

    void LoadOptionalAssets();
    void ApplyCastleMaterials();
    void SetupEvilEgorDialogue();
    void CacheCastleCollisions();
    void SetCastleCollisionActive(bool bActive);
    void SetValveBoxVisible(bool bVisible);
    void SetFallbackPartsState(TArray<TObjectPtr<UStaticMeshComponent>>& Parts, bool bVisible, bool bAllowCollision);
    void StartEvilEgorDialogue();
    void StopEgorVoice();
    void SetPlayerLocked(bool bLocked);
    void PerformPlayerEjection();
    void UpdateThrusterLight(float TimeSec, float IntensityScale);
    void SyncDirectorObjective() const;
    bool IsPlayerInHallTrigger(const ARetroCharacter* Player) const;
    bool IsPlayerNearEgor(const ARetroCharacter* Player) const;
    bool IsPlayerNearValve(const ARetroCharacter* Player) const;
};
