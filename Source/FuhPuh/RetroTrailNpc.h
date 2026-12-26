#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RetroTrailNpc.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UBoxComponent;
class URetroDialogueComponent;
class USoundBase;
class ARetroSawRoom;
class ARetroShootingGallery;
class ARetroBeatStation;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRetroNpcEncounterSignature, ARetroTrailNpc*, Npc);

UENUM(BlueprintType)
enum class ERetroNpcPreset : uint8
{
    Custom              UMETA(DisplayName="Custom (Editor Nodes)"),
    ConfusionDialogue   UMETA(DisplayName="1 - Confusion Dialogue"),
    PistolDuel          UMETA(DisplayName="2 - Pistol Duel"),
    SawExperiment       UMETA(DisplayName="3 - Saw Room Experiment"),
    ShootingGallery     UMETA(DisplayName="5 - Carnival Shooting Gallery"),
    BeatmakerIgor       UMETA(DisplayName="6 - Igor Beatmaker & Freestyle")
};

UENUM(BlueprintType)
enum class ERetroDuelState : uint8
{
    Inactive,
    Ready,
    Draw,
    FalseStart,
    Lost,
    Won
};

// Base actor for trail NPC encounters (dialogue + voiceover + optional trail blocker).
UCLASS(Blueprintable)
class FUHPUH_API ARetroTrailNpc : public AActor
{
    GENERATED_BODY()
public:
    ARetroTrailNpc();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NPC")
    TObjectPtr<USceneComponent> Root;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NPC")
    TObjectPtr<UStaticMeshComponent> BodyMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NPC")
    TObjectPtr<UStaticMeshComponent> HeadMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NPC")
    TObjectPtr<UStaticMeshComponent> HatMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NPC")
    TObjectPtr<UStaticMeshComponent> HeldPropMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Duel")
    TObjectPtr<UStaticMeshComponent> BloodPuddleMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NPC")
    TObjectPtr<UBoxComponent> TrailBlocker;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NPC")
    TObjectPtr<URetroDialogueComponent> Dialogue;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter")
    FName EncounterId = FName("Encounter_01_Confusion");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter")
    ERetroNpcPreset Preset = ERetroNpcPreset::ConfusionDialogue;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter")
    bool bBlockTrailUntilCompleted = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter")
    bool bFacePlayer = true;

    // Local offset the NPC steps to after letting the player pass.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter")
    FVector StepAsideOffset = FVector(0.f, 155.f, 0.f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter")
    FText CompletedObjective;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Encounter")
    bool bEncounterCompleted = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Duel", meta=(ClampMin="0.2"))
    float DuelReactionWindow = 0.85f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Duel Audio")
    TObjectPtr<USoundBase> GunshotSound;

    // Dedicated slot for the user's funny scream voiceover clip when Семён loses the duel.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Duel Audio")
    TObjectPtr<USoundBase> ScreamSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Saw Room")
    TObjectPtr<ARetroSawRoom> LinkedSawRoom;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Saw Room")
    TObjectPtr<USoundBase> ThankYouVoice;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shooting Gallery")
    TObjectPtr<ARetroShootingGallery> LinkedGallery;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shooting Gallery")
    TObjectPtr<USoundBase> GalleryWinVoice;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beatmaker")
    TObjectPtr<ARetroBeatStation> LinkedBeatStation;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beatmaker")
    TObjectPtr<USoundBase> IgorReviewVoice;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Duel")
    ERetroDuelState DuelState = ERetroDuelState::Inactive;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Duel")
    float DuelReactionTime = 0.f;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Duel")
    FString DuelBannerTitle;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Duel")
    FString DuelBannerSubtitle;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Duel")
    bool bDuelCollapsed = false;

    UPROPERTY(BlueprintAssignable, Category="Encounter")
    FRetroNpcEncounterSignature OnEncounterCompleted;

    UFUNCTION(BlueprintCallable, Category="Encounter")
    void CompleteEncounter();

    UFUNCTION(BlueprintCallable, Category="Encounter")
    void ResetNpc();

    UFUNCTION(BlueprintCallable, Category="Saw Room")
    void FinishSawExperiment();

    UFUNCTION(BlueprintCallable, Category="Shooting Gallery")
    void FinishShootingGallery();

    UFUNCTION(BlueprintCallable, Category="Beatmaker")
    void FinishBeatmakerEncounter(bool bPlayVoice = true);

    UFUNCTION(BlueprintCallable, Category="Duel")
    void OnPlayerDuelShot();

    UFUNCTION(BlueprintCallable, Category="Duel")
    bool IsDuelActive() const;

protected:
    UFUNCTION()
    void HandleDialogueEvent(FName EventTag);

    void SetupConfusionDialoguePreset();
    void SetupPistolDuelPreset();
    void SetupSawExperimentPreset();
    void SetupShootingGalleryPreset();
    void SetupBeatmakerIgorPreset();
    void BeginDuelRound();

private:
    FVector InitialLocation = FVector::ZeroVector;
    FVector BaseLocation = FVector::ZeroVector;
    FVector TargetLocation = FVector::ZeroVector;
    bool bMovingAside = false;

    float DuelTimer = 0.f;
    float DuelDelay = 3.0f;
    float ScreamPanicRemain = 0.f;
    float HidePistolRemain = 0.f;
    bool bDuelInputLocked = false;

    float CollapseElapsed = 0.f;
    float CollapseRollDuration = 4.8f;
    FVector FallOrigin = FVector::ZeroVector;
    FVector RollRightDir = FVector::RightVector;
    FRotator FallBaseYawRot = FRotator::ZeroRotator;
    float PuddleProgress = 0.f;
    FVector PuddleWorldLoc = FVector::ZeroVector;
};
