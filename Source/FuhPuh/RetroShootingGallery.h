#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RetroShootingGallery.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class USpotLightComponent;
class UTexture2D;
class USoundBase;
class UMaterialInstanceDynamic;
class ARetroTrailNpc;
class ARetroCharacter;

USTRUCT()
struct FRetroGalleryTarget
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USceneComponent> Pivot;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Board;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> PhotoPlane;

    UPROPERTY()
    float RailX = 0.f;

    UPROPERTY()
    float RailY = 0.f;

    UPROPERTY()
    float RailZ = 0.f;

    UPROPERTY()
    float SpeedX = 0.f;

    float CurrentAngle = 0.f;
    bool bKnockedDown = false;
    float RespawnTimer = 0.f;
};

// Stage 2 Encounter 5: Shurik-style carnival shooting gallery with 8 moving hinged photo targets.
// Local space: player stands at -Y looking toward +Y into the carnival booth.
UCLASS(Blueprintable)
class FUHPUH_API ARetroShootingGallery : public AActor
{
    GENERATED_BODY()

public:
    ARetroShootingGallery();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    // --- Designer / Blueprint Reference Slots ---

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gallery|Links")
    TObjectPtr<ARetroTrailNpc> HostNpc;

    // Optional custom photo texture applied to all 8 targets via M_PhotoTarget ("TargetTex" + "HasPhoto").
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gallery|Visuals")
    TObjectPtr<UTexture2D> TargetPhotoTexture;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gallery|Rules", meta=(ClampMin="1"))
    int32 RequiredHits = 8;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gallery|Rules")
    float RailSpeedTop = 95.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gallery|Rules")
    float RailSpeedBottom = 115.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gallery|Audio")
    TObjectPtr<USoundBase> ShotSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gallery|Audio")
    TObjectPtr<USoundBase> TargetHitSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gallery|Audio")
    TObjectPtr<USoundBase> MissSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gallery|Audio")
    TObjectPtr<USoundBase> WinSound;

    // --- Runtime State ---

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Gallery|State")
    int32 CurrentHits = 0;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Gallery|State")
    bool bPlayerAtCounter = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Gallery|State")
    bool bCompleted = false;

    // --- Core Components ---

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Gallery|Components")
    TObjectPtr<USceneComponent> Root;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Gallery|Lighting")
    TObjectPtr<UPointLightComponent> BoothLightL;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Gallery|Lighting")
    TObjectPtr<UPointLightComponent> BoothLightR;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Gallery|Lighting")
    TObjectPtr<USpotLightComponent> GallerySpotLight;

    // --- Public Gameplay API ---

    UFUNCTION(BlueprintCallable, Category="Gallery")
    void StartShooting(ARetroCharacter* Player);

    UFUNCTION(BlueprintCallable, Category="Gallery")
    void StopShooting(ARetroCharacter* Player);

    UFUNCTION(BlueprintCallable, Category="Gallery")
    void ResetGallery();

    UFUNCTION(BlueprintCallable, Category="Gallery")
    bool TryInteract(ARetroCharacter* Player);

    UFUNCTION(BlueprintCallable, Category="Gallery")
    bool TryFireShot(ARetroCharacter* Player);

    UFUNCTION(BlueprintCallable, Category="Gallery")
    bool IsPlayerAtCounter() const { return bPlayerAtCounter; }

    UFUNCTION(BlueprintCallable, Category="Gallery")
    FString GetActivePrompt(const ARetroCharacter* Player) const;

    UFUNCTION(BlueprintCallable, Category="Gallery")
    FString GetObjectiveHudText() const;

    UFUNCTION(BlueprintCallable, Category="Gallery")
    float GetHitsProgress() const;

private:
    UPROPERTY(VisibleAnywhere, Category="Gallery|Targets")
    TArray<FRetroGalleryTarget> Targets;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> SharedTargetMID;

    TWeakObjectPtr<ARetroCharacter> CachedPlayer;
    bool bMoveInputLocked = false;
    bool bDisabledHostBlocker = false;
    bool bHasSavedReturn = false;
    FVector SavedReturnLocation = FVector::ZeroVector;
    FRotator SavedReturnRotation = FRotator::ZeroRotator;

    UStaticMeshComponent* CreateBoxMesh(const FName& Name, USceneComponent* Parent, const FVector& RelLoc, const FVector& SizeCm, UStaticMesh* CubeAsset, bool bCollide);
    void BuildBoothShell(UStaticMesh* CubeAsset);
    void BuildTargets(UStaticMesh* CubeAsset, UStaticMesh* PlaneAsset);
    void ApplyBoothMaterials();
    void ApplyTargetTexture();
    void UnlockPlayer(ARetroCharacter* ExplicitPlayer);
    void ShowBark(const FString& Speaker, const FString& Line, float Duration = 3.5f) const;
    void PlayGallerySound(USoundBase* Sound) const;
};
