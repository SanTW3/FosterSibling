#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RetroSmokeTest.generated.h"

class ARetroPlayerController;
class ARetroPuzzleDirector;
struct FHitResult;

// Only spawned with -RetroSmokeTest in a non-shipping build.
UCLASS(NotBlueprintable, Transient)
class ARetroSmokeTest : public AActor
{
    GENERATED_BODY()
public:
    ARetroSmokeTest();
    virtual void Tick(float DeltaSeconds) override;
private:
    float Elapsed = 0;
    float NextStepAt = 1.5f;
    int32 Step = -10;
    FVector Start;
    UPROPERTY() TObjectPtr<ARetroPlayerController> PC;
    UPROPERTY() TObjectPtr<ARetroPuzzleDirector> Director;
    void Key(FKey Key, bool Down);
    void Aim(AActor* Actor, FVector Offset);
    bool Check(bool Condition, const TCHAR* Label);
    // Opt-in extension: -RetroSmokeTest -ForestTraversalTest. No gameplay teleport
    // is used between the existing X=400 setup and the final return to the cave.
    bool BuildForestTraversal();
    bool ForestGroundPoint(const FVector& XY, FVector& Center) const;
    bool ForestEdgeClear(const FVector& From, const FVector& To, FHitResult* BlockingHit = nullptr) const;
    void TickForestTraversal(float DeltaSeconds);
    void LogForestBlock(const FVector& Target) const;
    void SetForestForward(bool Pressed);
    TArray<FVector> ForestWaypoints;
    TMap<int32, FString> ForestCheckpoints;
    int32 ForestWaypoint = 0;
    float ForestElapsed = 0.f;
    float ForestStuckTime = 0.f;
    float ForestFallingTime = 0.f;
    float ForestBestDistance = TNumericLimits<float>::Max();
    bool ForestWalking = false;
    bool ForestForwardPressed = false;
    bool ForestFarEndReached = false;
};
