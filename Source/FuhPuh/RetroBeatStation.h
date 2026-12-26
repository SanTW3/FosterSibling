#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RetroBeatStation.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UAudioComponent;
class USoundBase;
class UMaterialInstanceDynamic;
class ARetroTrailNpc;
class ARetroCharacter;

UENUM(BlueprintType)
enum class ERetroBeatStage : uint8
{
    WaitingForBeat      UMETA(DisplayName="Waiting for Beat"),
    BuildingBeat        UMETA(DisplayName="Building Beat"),
    ReadyForFreestyle   UMETA(DisplayName="Ready for Freestyle"),
    RecordingFreestyle  UMETA(DisplayName="Recording Freestyle"),
    IgorEvaluating      UMETA(DisplayName="Igor Evaluating"),
    Completed           UMETA(DisplayName="Completed")
};

// Stage 3 Encounter 6: Igor's pedestal PC beatmaker station & studio microphone for freestyle recording.
// Local space: pedestal front, PC screen, and studio mic face +X.
UCLASS(Blueprintable)
class FUHPUH_API ARetroBeatStation : public AActor
{
    GENERATED_BODY()

public:
    ARetroBeatStation();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    // --- Designer / Blueprint Parameters ---

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beat Station|Links")
    TObjectPtr<ARetroTrailNpc> HostNpc;

    // Up to 4 looping stem tracks: 0=Ударные, 1=Бас 808, 2=Синт-мелодия, 3=Хай-хэты и FX.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beat Station|Audio")
    TArray<TObjectPtr<USoundBase>> BeatLayerSounds;

    // Optional single full beat loop alternative whose volume ramps up as layers are added (ActiveLayers / 4).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beat Station|Audio")
    TObjectPtr<USoundBase> FullBeatLoopSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beat Station|Audio")
    TObjectPtr<USoundBase> ClickSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beat Station|Audio")
    TObjectPtr<USoundBase> FreestyleVoice;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beat Station|Audio")
    TObjectPtr<USoundBase> IgorReviewVoice;

    // Local offset of PcScreenMesh relative to PcMesh (editable to match exact SM_BeatPc screen recess).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beat Station|Visuals")
    FVector PcScreenOffset = FVector(12.f, 0.f, 38.f);

    // Physical screen size (width, height) in cm.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beat Station|Visuals")
    FVector2D PcScreenSize = FVector2D(36.f, 26.f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beat Station|Rules", meta=(ClampMin="40.0"))
    float BeatBpm = 112.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Beat Station|Rules", meta=(ClampMin="1.0"))
    float FreestyleDuration = 6.0f;

    // --- Runtime State ---

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Beat Station|State")
    ERetroBeatStage Stage = ERetroBeatStage::WaitingForBeat;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Beat Station|State")
    int32 ActiveLayers = 0;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Beat Station|State")
    float FreestyleTimer = 0.f;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Beat Station|State")
    float EvalTimer = 0.f;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Beat Station|State")
    bool bCompleted = false;

    // --- Components ---

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Beat Station|Components")
    TObjectPtr<USceneComponent> Root;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Beat Station|Components")
    TObjectPtr<UStaticMeshComponent> PedestalMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Beat Station|Components")
    TObjectPtr<UStaticMeshComponent> PedestalTrimCap;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Beat Station|Components")
    TObjectPtr<UStaticMeshComponent> PcMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Beat Station|Components")
    TObjectPtr<UStaticMeshComponent> PcScreenMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Beat Station|Components")
    TObjectPtr<UStaticMeshComponent> MicMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Beat Station|Lighting")
    TObjectPtr<UPointLightComponent> BeatLightL;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Beat Station|Lighting")
    TObjectPtr<UPointLightComponent> BeatLightR;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Beat Station|Lighting")
    TObjectPtr<UPointLightComponent> RecLight;

    // --- Public Gameplay API ---

    UFUNCTION(BlueprintCallable, Category="Beat Station")
    bool TryInteract(ARetroCharacter* Player);

    UFUNCTION(BlueprintCallable, Category="Beat Station")
    void ResetStation();

    UFUNCTION(BlueprintCallable, Category="Beat Station")
    FString GetActivePrompt(const ARetroCharacter* Player) const;

    UFUNCTION(BlueprintCallable, Category="Beat Station")
    FString GetObjectiveHudText() const;

    UFUNCTION(BlueprintCallable, Category="Beat Station")
    bool IsRecordingFreestyle() const { return Stage == ERetroBeatStage::RecordingFreestyle; }

    UFUNCTION(BlueprintCallable, Category="Beat Station")
    float GetRecordingProgress() const;

    bool IsRecordingOrEvaluating() const
    {
        return Stage == ERetroBeatStage::RecordingFreestyle || Stage == ERetroBeatStage::IgorEvaluating;
    }

private:
    static constexpr int32 MaxBeatLayers = 4;
    static constexpr float InteractRadiusCm = 300.f;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UAudioComponent>> BeatLayerComps;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> FullBeatLoopComp;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> ActiveFreestyleVoiceComp;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> ScreenMID;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> FallbackPcParts;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> FallbackMicParts;

    bool bScreenUsesBeatMaterial = false;
    FVector MicBaseRelativeLocation = FVector(35.f, 92.f, 0.f);
    float BeatClock = 0.f;
    int32 LastQuarterBeat = -1;
    float PulseValue = 0.f;
    float LightFlash = 0.f;
    int32 CurrentFreestyleLineIdx = -1;

    void LoadOptionalAssets();
    void ApplyPedestalMaterials();
    void ApplyScreenMaterial();
    void UpdateScreenParams(float RecordingFlag);
    void UpdateBeatAudioVolumes();
    void StopAllBeatAudio();
    void EnsureLoopAudioComponents();
    void StartLayerAudio(int32 LayerIdx);
    void EmitFallbackBeatClick(int32 BeatIndex);
    bool HasAnyAssignedLoopAudioForActiveLayers() const;
    bool IsPlayerInRange(const ARetroCharacter* Player) const;
    void SetFallbackPartsVisible(TArray<TObjectPtr<UStaticMeshComponent>>& Parts, bool bVisible);
    void ShowBark(const FString& Speaker, const FString& Line, float Duration = 4.2f) const;
    static const TCHAR* GetLayerDisplayName(int32 LayerIndex);
};
