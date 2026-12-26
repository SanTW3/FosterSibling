#include "RetroShootingGallery.h"
#include "RetroGameplay.h"
#include "RetroPauseMenu.h"
#include "RetroTrailNpc.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace GalleryHelpers
{
    UMaterialInterface* TryLoadOptionalMaterial(const TCHAR* ObjectPath)
    {
        const FString PathStr(ObjectPath);
        FString PackageName;
        if (PathStr.Split(TEXT("."), &PackageName, nullptr))
        {
            if (!FPackageName::DoesPackageExist(PackageName)) return nullptr;
        }
        return LoadObject<UMaterialInterface>(nullptr, ObjectPath);
    }

    USoundBase* TryLoadOptionalSound(const TCHAR* ObjectPath)
    {
        const FString PathStr(ObjectPath);
        FString PackageName;
        if (PathStr.Split(TEXT("."), &PackageName, nullptr))
        {
            if (!FPackageName::DoesPackageExist(PackageName)) return nullptr;
        }
        return LoadObject<USoundBase>(nullptr, ObjectPath);
    }

    ARetroPuzzleDirector* FindGalleryDirector(UWorld* World)
    {
        if (!World) return nullptr;
        for (TActorIterator<ARetroPuzzleDirector> It(World); It; ++It)
        {
            return *It;
        }
        return nullptr;
    }
}

ARetroShootingGallery::ARetroShootingGallery()
{
    PrimaryActorTick.bCanEverTick = true;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneAsset(TEXT("/Engine/BasicShapes/Plane.Plane"));

    UStaticMesh* CubeMesh = CubeAsset.Succeeded() ? CubeAsset.Object : nullptr;
    UStaticMesh* PlaneMesh = PlaneAsset.Succeeded() ? PlaneAsset.Object : nullptr;

    BuildBoothShell(CubeMesh);
    BuildTargets(CubeMesh, PlaneMesh);

    BoothLightL = CreateDefaultSubobject<UPointLightComponent>(TEXT("BoothLightL"));
    BoothLightL->SetupAttachment(Root);
    BoothLightL->SetRelativeLocation(FVector(-110.f, 0.f, 248.f));
    BoothLightL->SetIntensityUnits(ELightUnits::Candelas);
    BoothLightL->SetIntensity(42.f);
    BoothLightL->SetAttenuationRadius(560.f);
    BoothLightL->SetLightColor(FLinearColor(1.0f, 0.90f, 0.72f));
    BoothLightL->SetCastShadows(false);

    BoothLightR = CreateDefaultSubobject<UPointLightComponent>(TEXT("BoothLightR"));
    BoothLightR->SetupAttachment(Root);
    BoothLightR->SetRelativeLocation(FVector(110.f, 0.f, 248.f));
    BoothLightR->SetIntensityUnits(ELightUnits::Candelas);
    BoothLightR->SetIntensity(42.f);
    BoothLightR->SetAttenuationRadius(560.f);
    BoothLightR->SetLightColor(FLinearColor(1.0f, 0.90f, 0.72f));
    BoothLightR->SetCastShadows(false);

    GallerySpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("GallerySpotLight"));
    GallerySpotLight->SetupAttachment(Root);
    GallerySpotLight->SetRelativeLocation(FVector(0.f, -85.f, 260.f));
    GallerySpotLight->SetRelativeRotation((FVector(0.f, 80.f, 165.f) - FVector(0.f, -85.f, 260.f)).Rotation());
    GallerySpotLight->SetIntensityUnits(ELightUnits::Candelas);
    GallerySpotLight->SetIntensity(120.f);
    GallerySpotLight->SetAttenuationRadius(700.f);
    GallerySpotLight->SetInnerConeAngle(42.f);
    GallerySpotLight->SetOuterConeAngle(68.f);
    GallerySpotLight->SetLightColor(FLinearColor(1.0f, 0.95f, 0.85f));
    GallerySpotLight->SetCastShadows(false);
}

UStaticMeshComponent* ARetroShootingGallery::CreateBoxMesh(const FName& Name, USceneComponent* Parent, const FVector& RelLoc, const FVector& SizeCm, UStaticMesh* CubeAsset, bool bCollide)
{
    UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(Name);
    Comp->SetupAttachment(Parent);
    Comp->SetRelativeLocation(RelLoc);
    Comp->SetRelativeScale3D(SizeCm / 100.f);
    if (CubeAsset) Comp->SetStaticMesh(CubeAsset);
    if (bCollide)
    {
        Comp->SetCollisionProfileName(TEXT("BlockAll"));
    }
    else
    {
        Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    return Comp;
}

void ARetroShootingGallery::BuildBoothShell(UStaticMesh* CubeAsset)
{
    // Counter, walls, roof awning, carnival signboard fascia, and twin metal rails.
    CreateBoxMesh(TEXT("BoothCounter"), Root, FVector(0.f, -120.f, 51.f), FVector(420.f, 45.f, 102.f), CubeAsset, true);
    CreateBoxMesh(TEXT("BoothWallL"), Root, FVector(-210.f, 20.f, 145.f), FVector(16.f, 300.f, 290.f), CubeAsset, true);
    CreateBoxMesh(TEXT("BoothWallR"), Root, FVector(210.f, 20.f, 145.f), FVector(16.f, 300.f, 290.f), CubeAsset, true);
    CreateBoxMesh(TEXT("BoothBackWall"), Root, FVector(0.f, 160.f, 145.f), FVector(436.f, 16.f, 290.f), CubeAsset, true);
    CreateBoxMesh(TEXT("BoothAwningRoof"), Root, FVector(0.f, 10.f, 290.f), FVector(446.f, 330.f, 18.f), CubeAsset, true);
    CreateBoxMesh(TEXT("BoothFascia"), Root, FVector(0.f, -142.f, 266.f), FVector(446.f, 16.f, 40.f), CubeAsset, false);
    CreateBoxMesh(TEXT("BoothPostL"), Root, FVector(-202.f, -135.f, 145.f), FVector(14.f, 14.f, 290.f), CubeAsset, true);
    CreateBoxMesh(TEXT("BoothPostR"), Root, FVector(202.f, -135.f, 145.f), FVector(14.f, 14.f, 290.f), CubeAsset, true);

    // Striped carnival valence blocks along the front awning fascia.
    for (int32 i = 0; i < 9; ++i)
    {
        const float StripeX = -192.f + i * 48.f;
        CreateBoxMesh(*FString::Printf(TEXT("BoothStripe_%d"), i), Root, FVector(StripeX, -152.f, 266.f), FVector(46.f, 4.f, 36.f), CubeAsset, false);
    }

    CreateBoxMesh(TEXT("BoothRailTop"), Root, FVector(0.f, 95.f, 178.f), FVector(400.f, 5.f, 5.f), CubeAsset, false);
    CreateBoxMesh(TEXT("BoothRailBottom"), Root, FVector(0.f, 55.f, 122.f), FVector(400.f, 5.f, 5.f), CubeAsset, false);
}

void ARetroShootingGallery::BuildTargets(UStaticMesh* CubeAsset, UStaticMesh* PlaneAsset)
{
    constexpr int32 PerRail = 4;
    constexpr float RailMinX = -185.f;
    constexpr float RailMaxX = 185.f;
    const float Spacing = (RailMaxX - RailMinX) / static_cast<float>(PerRail);

    Targets.Reserve(PerRail * 2);

    for (int32 RailIdx = 0; RailIdx < 2; ++RailIdx)
    {
        const bool bTopRail = (RailIdx == 0);
        const float RailY = bTopRail ? 95.f : 55.f;
        const float RailZ = bTopRail ? 178.f : 122.f;
        const float OffsetX = bTopRail ? 0.f : (Spacing * 0.5f);

        for (int32 i = 0; i < PerRail; ++i)
        {
            const int32 GlobalIdx = RailIdx * PerRail + i;
            const float StartX = RailMinX + OffsetX + i * Spacing;

            FRetroGalleryTarget T;
            T.RailX = StartX;
            T.RailY = RailY;
            T.RailZ = RailZ;
            T.SpeedX = bTopRail ? RailSpeedTop : -RailSpeedBottom;

            T.Pivot = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("TargetPivot_%d"), GlobalIdx));
            T.Pivot->SetupAttachment(Root);
            T.Pivot->SetRelativeLocation(FVector(StartX, RailY, RailZ));

            T.Board = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("TargetBoard_%d"), GlobalIdx));
            T.Board->SetupAttachment(T.Pivot);
            T.Board->SetRelativeLocation(FVector(0.f, 0.f, 20.f));
            T.Board->SetRelativeScale3D(FVector(0.34f, 0.04f, 0.40f));
            if (CubeAsset) T.Board->SetStaticMesh(CubeAsset);
            T.Board->SetCollisionProfileName(TEXT("BlockAll"));

            T.PhotoPlane = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("TargetPhoto_%d"), GlobalIdx));
            T.PhotoPlane->SetupAttachment(T.Pivot);
            T.PhotoPlane->SetRelativeLocation(FVector(0.f, -2.4f, 20.f));
            T.PhotoPlane->SetRelativeRotation(FRotator(0.f, 0.f, -90.f));
            T.PhotoPlane->SetRelativeScale3D(FVector(0.32f, 0.36f, 1.0f));
            if (PlaneAsset) T.PhotoPlane->SetStaticMesh(PlaneAsset);
            T.PhotoPlane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            T.PhotoPlane->SetCastShadow(false);

            Targets.Add(T);
        }
    }
}

void ARetroShootingGallery::BeginPlay()
{
    Super::BeginPlay();

    // Unconditionally recompute rail coordinates so targets are never stuck at (0,0,0) behind the counter.
    constexpr int32 PerRail = 4;
    constexpr float RailMinX = -185.f;
    constexpr float RailMaxX = 185.f;
    const float Spacing = (RailMaxX - RailMinX) / static_cast<float>(PerRail);
    for (int32 i = 0; i < Targets.Num(); ++i)
    {
        const bool bTopRail = (i < PerRail);
        const int32 LocalIdx = i % PerRail;
        const float OffsetX = bTopRail ? 0.f : (Spacing * 0.5f);

        FRetroGalleryTarget& T = Targets[i];
        T.RailX = RailMinX + OffsetX + LocalIdx * Spacing;
        T.RailY = bTopRail ? 95.f : 55.f;
        T.RailZ = bTopRail ? 178.f : 122.f;
        T.SpeedX = bTopRail ? RailSpeedTop : -RailSpeedBottom;
        T.bKnockedDown = false;
        T.RespawnTimer = 0.f;
        T.CurrentAngle = 0.f;

        if (T.Pivot)
        {
            T.Pivot->SetRelativeLocation(FVector(T.RailX, T.RailY, T.RailZ));
            T.Pivot->SetRelativeRotation(FRotator::ZeroRotator);
        }
        if (T.Board) T.Board->SetVisibility(true);
        if (T.PhotoPlane) T.PhotoPlane->SetVisibility(true);
    }

    if (!ShotSound)
    {
        ShotSound = GalleryHelpers::TryLoadOptionalSound(TEXT("/Game/RetroPrototype/Audio/S_ThreeKnocks.S_ThreeKnocks"));
    }
    if (!TargetHitSound)
    {
        TargetHitSound = GalleryHelpers::TryLoadOptionalSound(TEXT("/Game/RetroPrototype/Audio/S_LeverClick.S_LeverClick"));
    }

    if (!HostNpc)
    {
        for (TActorIterator<ARetroTrailNpc> It(GetWorld()); It; ++It)
        {
            if (It->Preset == ERetroNpcPreset::ShootingGallery)
            {
                HostNpc = *It;
                break;
            }
        }
    }
    if (HostNpc && !HostNpc->LinkedGallery)
    {
        HostNpc->LinkedGallery = this;
    }

    ApplyBoothMaterials();
    ApplyTargetTexture();
}

void ARetroShootingGallery::EndPlay(const EEndPlayReason::Type Reason)
{
    UnlockPlayer(nullptr);
    Super::EndPlay(Reason);
}

void ARetroShootingGallery::ApplyBoothMaterials()
{
    UMaterialInterface* BasicMat = GalleryHelpers::TryLoadOptionalMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!BasicMat) return;

    auto TintComp = [&](UStaticMeshComponent* Comp, const FLinearColor& Color)
    {
        if (!Comp || !Comp->GetStaticMesh()) return;
        if (UMaterialInstanceDynamic* MID = Comp->CreateDynamicMaterialInstance(0, BasicMat))
        {
            MID->SetVectorParameterValue(TEXT("Color"), Color);
        }
    };

    const FLinearColor WoodCounter(0.32f, 0.18f, 0.08f);
    const FLinearColor CarnivalRed(0.58f, 0.10f, 0.12f);
    const FLinearColor CarnivalCream(0.86f, 0.78f, 0.62f);
    const FLinearColor BackdropCrimson(0.16f, 0.04f, 0.06f);
    const FLinearColor RailMetal(0.45f, 0.46f, 0.48f);
    const FLinearColor BoardWood(0.42f, 0.28f, 0.14f);

    TInlineComponentArray<UStaticMeshComponent*> Meshes(this);
    for (UStaticMeshComponent* M : Meshes)
    {
        if (!M) continue;
        const FString Name = M->GetName();
        if (Name == TEXT("BoothCounter")) TintComp(M, WoodCounter);
        else if (Name == TEXT("BoothBackWall")) TintComp(M, BackdropCrimson);
        else if (Name == TEXT("BoothWallL") || Name == TEXT("BoothWallR") || Name == TEXT("BoothAwningRoof") || Name == TEXT("BoothFascia")) TintComp(M, CarnivalRed);
        else if (Name == TEXT("BoothPostL") || Name == TEXT("BoothPostR")) TintComp(M, WoodCounter);
        else if (Name.StartsWith(TEXT("BoothStripe_")))
        {
            const int32 StripeIdx = FCString::Atoi(*Name.RightChop(12));
            TintComp(M, (StripeIdx % 2 == 0) ? CarnivalCream : CarnivalRed);
        }
        else if (Name.StartsWith(TEXT("BoothRail"))) TintComp(M, RailMetal);
        else if (Name.StartsWith(TEXT("TargetBoard_"))) TintComp(M, BoardWood);
    }
}

void ARetroShootingGallery::ApplyTargetTexture()
{
    UMaterialInterface* PhotoMat = GalleryHelpers::TryLoadOptionalMaterial(TEXT("/Game/RetroPrototype/Gallery/M_PhotoTarget.M_PhotoTarget"));
    if (PhotoMat)
    {
        SharedTargetMID = UMaterialInstanceDynamic::Create(PhotoMat, this);
        if (SharedTargetMID)
        {
            if (TargetPhotoTexture)
            {
                SharedTargetMID->SetTextureParameterValue(TEXT("TargetTex"), TargetPhotoTexture);
                SharedTargetMID->SetScalarParameterValue(TEXT("HasPhoto"), 1.0f);
            }
            else
            {
                SharedTargetMID->SetScalarParameterValue(TEXT("HasPhoto"), 0.0f);
            }

            for (const FRetroGalleryTarget& T : Targets)
            {
                if (T.PhotoPlane)
                {
                    T.PhotoPlane->SetMaterial(0, SharedTargetMID);
                }
            }
            return;
        }
    }

    // Fallback material when M_PhotoTarget is not yet imported.
    if (UMaterialInterface* BasicMat = GalleryHelpers::TryLoadOptionalMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
    {
        SharedTargetMID = UMaterialInstanceDynamic::Create(BasicMat, this);
        if (SharedTargetMID)
        {
            SharedTargetMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.95f, 0.90f, 0.72f));
            for (const FRetroGalleryTarget& T : Targets)
            {
                if (T.PhotoPlane)
                {
                    T.PhotoPlane->SetMaterial(0, SharedTargetMID);
                }
            }
        }
    }
}

void ARetroShootingGallery::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    constexpr float RailMinX = -185.f;
    constexpr float RailMaxX = 185.f;
    constexpr float RailSpan = RailMaxX - RailMinX;

    for (FRetroGalleryTarget& T : Targets)
    {
        T.RailX += T.SpeedX * DeltaSeconds;
        while (T.RailX > RailMaxX) T.RailX -= RailSpan;
        while (T.RailX < RailMinX) T.RailX += RailSpan;

        if (T.bKnockedDown)
        {
            T.RespawnTimer -= DeltaSeconds;
            if (T.RespawnTimer <= 0.f)
            {
                T.bKnockedDown = false;
                T.RespawnTimer = 0.f;
            }
        }

        // Positive Roll (+88 deg) tips local +Z backward toward +Y (away from player standing at -Y).
        const float DesiredAngle = T.bKnockedDown ? 88.f : 0.f;
        T.CurrentAngle = FMath::FInterpTo(T.CurrentAngle, DesiredAngle, DeltaSeconds, T.bKnockedDown ? 14.f : 8.f);

        if (T.Pivot)
        {
            T.Pivot->SetRelativeLocation(FVector(T.RailX, T.RailY, T.RailZ));
            T.Pivot->SetRelativeRotation(FRotator(0.f, 0.f, T.CurrentAngle));
        }
    }
}

void ARetroShootingGallery::StartShooting(ARetroCharacter* Player)
{
    if (!Player || bCompleted) return;

    CachedPlayer = Player;
    bPlayerAtCounter = true;

    SavedReturnLocation = Player->GetActorLocation();
    SavedReturnRotation = Player->GetActorRotation();
    bHasSavedReturn = true;

    // Temporarily disable host NPC TrailBlocker so it can never push or spin the player at the counter.
    if (HostNpc && HostNpc->TrailBlocker)
    {
        HostNpc->TrailBlocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        bDisabledHostBlocker = true;
    }

    const FVector CounterWorldPos = GetActorTransform().TransformPosition(FVector(0.f, -215.f, 98.f));
    const FRotator CounterWorldRot(0.f, GetActorRotation().Yaw + 90.f, 0.f);
    Player->SetActorLocationAndRotation(CounterWorldPos, CounterWorldRot, false, nullptr, ETeleportType::TeleportPhysics);
    Player->ConsumeMovementInputVector();
    if (UCharacterMovementComponent* MoveComp = Player->GetCharacterMovement())
    {
        MoveComp->StopMovementImmediately();
        MoveComp->SetMovementMode(MOVE_None);
    }

    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        PC->SetControlRotation(FRotator(2.f, CounterWorldRot.Yaw, 0.f));
        PC->SetIgnoreMoveInput(true);
        bMoveInputLocked = true;
    }

    Player->SetGalleryRifleVisible(true);
    ShowBark(TEXT("ТИР «У ФЕДИ»"), FString::Printf(TEXT("Целься мышью и стреляй ЛКМ! Выбей %d мишеней. [E] — отойти от прилавка."), RequiredHits), 4.0f);
}

void ARetroShootingGallery::StopShooting(ARetroCharacter* Player)
{
    bPlayerAtCounter = false;
    UnlockPlayer(Player);
}

bool ARetroShootingGallery::TryInteract(ARetroCharacter* Player)
{
    if (!Player) return false;

    if (bPlayerAtCounter)
    {
        StopShooting(Player);
        return true;
    }

    if (bCompleted) return false;

    const FVector CounterCenterWorld = GetActorTransform().TransformPosition(FVector(0.f, -120.f, 0.f));
    if (FVector::Dist2D(Player->GetActorLocation(), CounterCenterWorld) <= 340.f)
    {
        StartShooting(Player);
        return true;
    }

    return false;
}

bool ARetroShootingGallery::TryFireShot(ARetroCharacter* Player)
{
    if (!bPlayerAtCounter || bCompleted || !Player) return false;

    Player->TriggerGalleryRifleRecoil();
    PlayGallerySound(ShotSound);

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC || !GetWorld()) return false;

    FVector EyeLoc;
    FRotator EyeRot;
    PC->GetPlayerViewPoint(EyeLoc, EyeRot);

    FCollisionQueryParams Query(SCENE_QUERY_STAT(GalleryShot), false, Player);
    FHitResult Hit;
    const FVector End = EyeLoc + EyeRot.Vector() * 1200.f;

    if (GetWorld()->LineTraceSingleByChannel(Hit, EyeLoc, End, ECC_Visibility, Query))
    {
        UPrimitiveComponent* HitComp = Hit.GetComponent();
        if (HitComp)
        {
            for (FRetroGalleryTarget& T : Targets)
            {
                if (T.bKnockedDown) continue;
                if (HitComp == T.Board || HitComp == T.PhotoPlane)
                {
                    T.bKnockedDown = true;
                    T.RespawnTimer = 3.2f;
                    ++CurrentHits;
                    PlayGallerySound(TargetHitSound);

                    if (CurrentHits >= RequiredHits)
                    {
                        bCompleted = true;
                        PlayGallerySound(WinSound);
                        StopShooting(Player);

                        if (!HostNpc)
                        {
                            for (TActorIterator<ARetroTrailNpc> It(GetWorld()); It; ++It)
                            {
                                if (It->Preset == ERetroNpcPreset::ShootingGallery)
                                {
                                    HostNpc = *It;
                                    break;
                                }
                            }
                        }
                        if (HostNpc)
                        {
                            HostNpc->FinishShootingGallery();
                        }
                    }
                    else
                    {
                        ShowBark(TEXT("ТИР «У ФЕДИ»"), FString::Printf(TEXT("Попадание! Выбито %d из %d!"), CurrentHits, RequiredHits), 2.0f);
                    }
                    return true;
                }
            }
        }
    }

    PlayGallerySound(MissSound);
    return false;
}

void ARetroShootingGallery::ResetGallery()
{
    UnlockPlayer(nullptr);
    bPlayerAtCounter = false;
    bCompleted = false;
    CurrentHits = 0;

    for (FRetroGalleryTarget& T : Targets)
    {
        T.bKnockedDown = false;
        T.RespawnTimer = 0.f;
        T.CurrentAngle = 0.f;
        if (T.Pivot)
        {
            T.Pivot->SetRelativeRotation(FRotator::ZeroRotator);
        }
    }
}

FString ARetroShootingGallery::GetActivePrompt(const ARetroCharacter* Player) const
{
    if (bCompleted) return FString();
    if (bPlayerAtCounter)
    {
        return FString::Printf(TEXT("[ЛКМ] Выстрел   [E] Отойти от прилавка (%d/%d)"), CurrentHits, RequiredHits);
    }
    if (Player)
    {
        const FVector CounterCenterWorld = GetActorTransform().TransformPosition(FVector(0.f, -120.f, 0.f));
        if (FVector::Dist2D(Player->GetActorLocation(), CounterCenterWorld) <= 340.f)
        {
            return FString::Printf(TEXT("[E] Пострелять в тире (%d мишеней)"), RequiredHits);
        }
    }
    return FString();
}

FString ARetroShootingGallery::GetObjectiveHudText() const
{
    return FString::Printf(TEXT("Тир: %d/%d"), CurrentHits, RequiredHits);
}

float ARetroShootingGallery::GetHitsProgress() const
{
    return RequiredHits > 0 ? FMath::Clamp(static_cast<float>(CurrentHits) / static_cast<float>(RequiredHits), 0.f, 1.f) : 0.f;
}

void ARetroShootingGallery::UnlockPlayer(ARetroCharacter* ExplicitPlayer)
{
    ARetroCharacter* Hero = ExplicitPlayer ? ExplicitPlayer : CachedPlayer.Get();
    if (Hero)
    {
        Hero->SetGalleryRifleVisible(false);
        if (UCharacterMovementComponent* MoveComp = Hero->GetCharacterMovement())
        {
            if (MoveComp->MovementMode == MOVE_None)
            {
                MoveComp->SetMovementMode(MOVE_Walking);
            }
        }
    }
    if (bDisabledHostBlocker)
    {
        const bool bSmokeTest = FParse::Param(FCommandLine::Get(), TEXT("RetroSmokeTest"));
        if (!bCompleted && !bSmokeTest && HostNpc && HostNpc->bBlockTrailUntilCompleted && HostNpc->TrailBlocker)
        {
            HostNpc->TrailBlocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        }
        bDisabledHostBlocker = false;
    }
    if (bMoveInputLocked)
    {
        if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
        {
            PC->SetIgnoreMoveInput(false);
        }
        bMoveInputLocked = false;
    }
    CachedPlayer.Reset();
}

void ARetroShootingGallery::ShowBark(const FString& Speaker, const FString& Line, float Duration) const
{
    if (ARetroPuzzleDirector* Director = GalleryHelpers::FindGalleryDirector(GetWorld()))
    {
        Director->SayBark(Speaker, Line, nullptr, Duration);
    }
}

void ARetroShootingGallery::PlayGallerySound(USoundBase* Sound) const
{
    if (!Sound) return;
    UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation(), FRetroUserSettings::Get().GetEffectiveSfxVolume());
}
