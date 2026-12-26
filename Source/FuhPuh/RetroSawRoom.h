#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RetroSawRoom.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UBoxComponent;
class UPointLightComponent;
class USpotLightComponent;
class UMediaSource;
class UMediaPlayer;
class UMediaTexture;
class USoundBase;
class UAudioComponent;
class UMaterialInstanceDynamic;
class UPhysicalMaterial;
class ARetroTrailNpc;
class ARetroCharacter;

UENUM(BlueprintType)
enum class ERetroSawStage : uint8
{
    Inactive        UMETA(DisplayName="Inactive"),
    Basketball      UMETA(DisplayName="Basketball"),
    KeyDropped      UMETA(DisplayName="Key Dropped"),
    TableAndHatch   UMETA(DisplayName="Table and Floor Hatch"),
    VentMaze        UMETA(DisplayName="Ventilation Maze"),
    ExitingToTrail  UMETA(DisplayName="Exiting to Trail"),
    Completed       UMETA(DisplayName="Completed")
};

// Underground "Комната Пилы" encounter: CRT TV, basketball hoop, ceiling key hatch,
// pushable physics table over center floor hatch, 15-cell ventilation duct maze, and manual exit hatch.
UCLASS(Blueprintable)
class FUHPUH_API ARetroSawRoom : public AActor
{
    GENERATED_BODY()

public:
    ARetroSawRoom();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    // --- Designer / Blueprint Reference Slots ---

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Saw Room|Links")
    TObjectPtr<ARetroTrailNpc> GuideNpc;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Saw Room|Media")
    TObjectPtr<UMediaSource> TvVideoSource;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Saw Room|Media")
    TObjectPtr<UMediaPlayer> TvMediaPlayer;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Saw Room|Media")
    TObjectPtr<UMediaTexture> TvMediaTexture;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Saw Room|Media")
    FVector TvScreenOffset = FVector(-23.0f, 10.5f, 0.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Saw Room|Media")
    FVector2D TvScreenSize = FVector2D(56.0f, 41.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Saw Room|Audio")
    TObjectPtr<USoundBase> ScoreSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Saw Room|Audio")
    TObjectPtr<USoundBase> HatchSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Saw Room|Audio")
    TObjectPtr<USoundBase> KeyPickupSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Saw Room|Audio")
    TObjectPtr<USoundBase> TvIntroVoice;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Saw Room|Rules", meta=(ClampMin="1"))
    int32 RequiredScores = 3;

    // --- Runtime State ---

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Saw Room|State")
    ERetroSawStage Stage = ERetroSawStage::Inactive;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Saw Room|State")
    int32 CurrentScores = 0;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Saw Room|State")
    bool bHoldingBall = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Saw Room|State")
    bool bHasKey = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Saw Room|State")
    bool bFloorHatchOpen = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Saw Room|State")
    bool bExitHatchOpen = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Saw Room|State")
    bool bPlayerInside = false;

    // --- Core Components ---

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Components")
    TObjectPtr<USceneComponent> Root;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Components")
    TObjectPtr<UStaticMeshComponent> FloorHatchMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Components")
    TObjectPtr<UStaticMeshComponent> CeilingHatchMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Components")
    TObjectPtr<UStaticMeshComponent> ExitHatchMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Components")
    TObjectPtr<UStaticMeshComponent> TvFrameMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Components")
    TObjectPtr<UStaticMeshComponent> TvScreenMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Components")
    TObjectPtr<UStaticMeshComponent> HoopMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Components")
    TObjectPtr<UBoxComponent> BackboardCollider;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Components")
    TObjectPtr<UBoxComponent> HoopScoreTrigger;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Components")
    TObjectPtr<UStaticMeshComponent> BasketballMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Components")
    TObjectPtr<UStaticMeshComponent> KeyMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Components")
    TObjectPtr<UStaticMeshComponent> PhysicsTableMesh;

    // --- Lighting ---

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Lighting")
    TObjectPtr<UPointLightComponent> OverheadLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Lighting")
    TObjectPtr<UPointLightComponent> TvGlowLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Lighting")
    TObjectPtr<USpotLightComponent> HoopSpotLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Lighting")
    TObjectPtr<UPointLightComponent> KeyLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Lighting")
    TObjectPtr<UPointLightComponent> ExitHatchLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Saw Room|Lighting")
    TArray<TObjectPtr<UPointLightComponent>> VentLights;

    // --- Public Gameplay API ---

    UFUNCTION(BlueprintCallable, Category="Saw Room")
    void StartEncounter(ARetroCharacter* Player);

    UFUNCTION(BlueprintCallable, Category="Saw Room")
    void ResetEncounter();

    UFUNCTION(BlueprintCallable, Category="Saw Room")
    bool TryInteract(ARetroCharacter* Player);

    UFUNCTION(BlueprintCallable, Category="Saw Room")
    bool TryThrowOrShoot(ARetroCharacter* Player);

    UFUNCTION(BlueprintCallable, Category="Saw Room")
    FString GetActivePrompt(const ARetroCharacter* Player) const;

    UFUNCTION(BlueprintCallable, Category="Saw Room")
    FString GetObjectiveHudText() const;

    UFUNCTION(BlueprintCallable, Category="Saw Room")
    bool IsPlayerInside() const { return bPlayerInside; }

private:
    enum class EFadePhase : uint8
    {
        None,
        EnterFadeOut,
        EnterHold,
        EnterFadeIn,
        ExitFadeOut,
        ExitHold,
        ExitFadeIn
    };

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> TvScreenMID;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> TvVoiceComponent;

    UPROPERTY(Transient)
    TObjectPtr<UPhysicalMaterial> BasketballPhysMat;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> FallbackBackboard;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> FallbackRim;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> FallbackTvBox;

    EFadePhase FadePhase = EFadePhase::None;
    float FadeTimer = 0.f;
    float ScoreCooldown = 0.f;
    float FlickerTime = 0.f;
    float CeilingHatchAngle = 0.f;
    float FloorHatchAngle = 0.f;
    float ExitHatchAngle = 0.f;
    float FeedbackTimer = 0.f;
    FString FeedbackCaption;

    bool bHasSavedReturn = false;
    FVector SavedReturnLocation = FVector::ZeroVector;
    FRotator SavedReturnRotation = FRotator::ZeroRotator;

    bool bCreatedTransientMediaPlayer = false;
    bool bCreatedTransientMediaTexture = false;

    TWeakObjectPtr<ARetroCharacter> CachedPlayer;

    static const FVector BallStartLocal;
    static const FVector TableStartLocal;
    static const FVector KeyDropLocal;
    static const FVector PlayerSpawnLocal;
    static const FVector PlayerLookTargetLocal;
    static const FVector FloorHatchClosedLocal;
    static const FVector CeilingHatchClosedLocal;
    static const FVector ExitHatchClosedLocal;

    UStaticMeshComponent* CreateBoxMesh(const FName& Name, USceneComponent* Parent, const FVector& RelLoc, const FVector& SizeCm, UStaticMesh* CubeAsset, bool bCollide = true);
    void BuildRoomShell(UStaticMesh* CubeAsset);
    void BuildVentMaze(UStaticMesh* CubeAsset);
    void BuildTableVisuals(UStaticMesh* CubeAsset);
    void ApplyRoomMaterials();
    void LoadOptionalAssets();
    void StartTvMediaAndVoice();
    void StopTvMediaAndVoice();
    void ResetBallPosition();
    void ResetTablePosition();
    void UpdateHatchAnimations(float DeltaSeconds);
    void UpdateFadeTransition(float DeltaSeconds);
    void UpdateTablePushAssist(ARetroCharacter* Player);
    void UpdateBasketballLogic(float DeltaSeconds, ARetroCharacter* Player);
    bool IsTableBlockingHatch() const;
    bool IsLookingNearComponent(const ARetroCharacter* Player, const USceneComponent* Comp, float MaxDist, float MinDot = 0.72f) const;
    void SetDirectorFade(float Alpha, const FString& Caption) const;
    void SetPlayerLocked(ARetroCharacter* Player, bool bLocked) const;
    void ShowRoomBark(const FString& Speaker, const FString& Line, float Duration = 3.5f) const;
    void PlayRoomSound(USoundBase* Sound, const FVector& LocalOffset, bool bVoice = false) const;
};
