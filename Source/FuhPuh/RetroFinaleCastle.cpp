#include "RetroFinaleCastle.h"
#include "RetroDialogue.h"
#include "RetroGameplay.h"
#include "RetroPauseMenu.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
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

namespace FinaleCastleHelpers
{
    UStaticMesh* TryLoadOptionalMesh(const TCHAR* ObjectPath)
    {
        const FString PathStr(ObjectPath);
        FString PackageName;
        if (PathStr.Split(TEXT("."), &PackageName, nullptr))
        {
            if (!FPackageName::DoesPackageExist(PackageName)) return nullptr;
        }
        return LoadObject<UStaticMesh>(nullptr, ObjectPath);
    }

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

    ARetroPuzzleDirector* FindDirector(UWorld* World)
    {
        if (!World) return nullptr;
        for (TActorIterator<ARetroPuzzleDirector> It(World); It; ++It)
        {
            return *It;
        }
        return nullptr;
    }

    void TintMeshBasic(UStaticMeshComponent* Comp, UMaterialInterface* BaseMat, const FLinearColor& Color)
    {
        if (!Comp || !BaseMat || !Comp->GetStaticMesh()) return;
        if (UMaterialInstanceDynamic* MID = Comp->CreateDynamicMaterialInstance(0, BaseMat))
        {
            MID->SetVectorParameterValue(TEXT("Color"), Color);
        }
    }
}

ARetroFinaleCastle::ARetroFinaleCastle()
{
    PrimaryActorTick.bCanEverTick = true;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    CastleRig = CreateDefaultSubobject<USceneComponent>(TEXT("CastleRig"));
    CastleRig->SetupAttachment(Root);

    Dialogue = CreateDefaultSubobject<URetroDialogueComponent>(TEXT("Dialogue"));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeAsset(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    UStaticMesh* CubeMesh = CubeAsset.Succeeded() ? CubeAsset.Object : nullptr;
    UStaticMesh* CylMesh = CylAsset.Succeeded() ? CylAsset.Object : nullptr;
    UStaticMesh* ConeMesh = ConeAsset.Succeeded() ? ConeAsset.Object : nullptr;
    UStaticMesh* SphereMesh = SphereAsset.Succeeded() ? SphereAsset.Object : nullptr;

    auto MakePart = [&](const FName& Name, USceneComponent* Parent, UStaticMesh* Mesh,
        const FVector& Loc, const FVector& SizeCm, const FRotator& Rot, bool bCollide) -> UStaticMeshComponent*
    {
        UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(Parent);
        Part->SetRelativeLocation(Loc);
        Part->SetRelativeRotation(Rot);
        Part->SetRelativeScale3D(SizeCm / 100.f);
        if (Mesh) Part->SetStaticMesh(Mesh);
        if (bCollide)
        {
            Part->SetCollisionProfileName(TEXT("BlockAll"));
        }
        else
        {
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
        return Part;
    };

    // --- Main Gothic Hall Structure (attached to CastleRig) ---
    // Floor: 960 x 880 x 14 cm at (0,0,7), top surface at Z = 14.
    CastleWallMeshes.Add(MakePart(TEXT("CastleFloor"), CastleRig, CubeMesh, FVector(0.f, 0.f, 7.f), FVector(960.f, 880.f, 14.f), FRotator::ZeroRotator, true));

    // Back wall (+X), Left wall (-Y), Right wall (+Y), Z in [0, 520].
    CastleWallMeshes.Add(MakePart(TEXT("CastleBackWall"), CastleRig, CubeMesh, FVector(460.f, 0.f, 260.f), FVector(40.f, 880.f, 520.f), FRotator::ZeroRotator, true));
    CastleWallMeshes.Add(MakePart(TEXT("CastleLeftWall"), CastleRig, CubeMesh, FVector(0.f, -420.f, 260.f), FVector(960.f, 40.f, 520.f), FRotator::ZeroRotator, true));
    CastleWallMeshes.Add(MakePart(TEXT("CastleRightWall"), CastleRig, CubeMesh, FVector(0.f, 420.f, 260.f), FVector(960.f, 40.f, 520.f), FRotator::ZeroRotator, true));

    // Front walls at X = -460 leaving wide open grand portal: Y in [-160, +160] (320 cm wide) x Z in [0, 340] (340 cm tall).
    CastleWallMeshes.Add(MakePart(TEXT("CastleFrontLeftWall"), CastleRig, CubeMesh, FVector(-460.f, -300.f, 260.f), FVector(40.f, 280.f, 520.f), FRotator::ZeroRotator, true));
    CastleWallMeshes.Add(MakePart(TEXT("CastleFrontRightWall"), CastleRig, CubeMesh, FVector(-460.f, 300.f, 260.f), FVector(40.f, 280.f, 520.f), FRotator::ZeroRotator, true));
    CastleWallMeshes.Add(MakePart(TEXT("CastleFrontLintel"), CastleRig, CubeMesh, FVector(-460.f, 0.f, 430.f), FVector(40.f, 320.f, 180.f), FRotator::ZeroRotator, true));

    // Roof slab at Z = 520.
    CastleWallMeshes.Add(MakePart(TEXT("CastleRoof"), CastleRig, CubeMesh, FVector(0.f, 0.f, 520.f), FVector(980.f, 900.f, 24.f), FRotator::ZeroRotator, true));

    // Decorative gold trims framing the grand portal lintel and cornice.
    CastleAccentMeshes.Add(MakePart(TEXT("PortalGoldTrimTop"), CastleRig, CubeMesh, FVector(-482.f, 0.f, 346.f), FVector(12.f, 390.f, 16.f), FRotator::ZeroRotator, false));
    CastleAccentMeshes.Add(MakePart(TEXT("RoofCorniceFront"), CastleRig, CubeMesh, FVector(-484.f, 0.f, 532.f), FVector(20.f, 910.f, 14.f), FRotator::ZeroRotator, false));
    CastleAccentMeshes.Add(MakePart(TEXT("RoofCorniceBack"), CastleRig, CubeMesh, FVector(484.f, 0.f, 532.f), FVector(20.f, 910.f, 14.f), FRotator::ZeroRotator, false));

    // Battlements along front & sides.
    const float FrontMerlonYs[] = { -320.f, -200.f, -80.f, 80.f, 200.f, 320.f };
    for (int32 i = 0; i < UE_ARRAY_COUNT(FrontMerlonYs); ++i)
    {
        CastleWallMeshes.Add(MakePart(*FString::Printf(TEXT("FrontMerlon_%d"), i), CastleRig, CubeMesh,
            FVector(-472.f, FrontMerlonYs[i], 556.f), FVector(30.f, 64.f, 48.f), FRotator::ZeroRotator, false));
    }
    const float SideMerlonXs[] = { -300.f, -150.f, 0.f, 150.f, 300.f };
    for (int32 i = 0; i < UE_ARRAY_COUNT(SideMerlonXs); ++i)
    {
        CastleWallMeshes.Add(MakePart(*FString::Printf(TEXT("LeftMerlon_%d"), i), CastleRig, CubeMesh,
            FVector(SideMerlonXs[i], -432.f, 556.f), FVector(64.f, 30.f, 48.f), FRotator::ZeroRotator, false));
        CastleWallMeshes.Add(MakePart(*FString::Printf(TEXT("RightMerlon_%d"), i), CastleRig, CubeMesh,
            FVector(SideMerlonXs[i], 432.f, 556.f), FVector(64.f, 30.f, 48.f), FRotator::ZeroRotator, false));
    }

    // 4 tall corner towers at (+-460, +-420), height 780 cm, diameter 210 cm, topped by gothic conical spires (Z 780..1040).
    const FVector2D TowerCoords[] = {
        FVector2D(-460.f, -420.f),
        FVector2D(-460.f,  420.f),
        FVector2D( 460.f, -420.f),
        FVector2D( 460.f,  420.f)
    };
    for (int32 i = 0; i < UE_ARRAY_COUNT(TowerCoords); ++i)
    {
        const FVector2D& XY = TowerCoords[i];
        CastleWallMeshes.Add(MakePart(*FString::Printf(TEXT("CornerTower_%d"), i), CastleRig, CylMesh,
            FVector(XY.X, XY.Y, 390.f), FVector(210.f, 210.f, 780.f), FRotator::ZeroRotator, true));
        CastleAccentMeshes.Add(MakePart(*FString::Printf(TEXT("TowerCollar_%d"), i), CastleRig, CylMesh,
            FVector(XY.X, XY.Y, 774.f), FVector(240.f, 240.f, 22.f), FRotator::ZeroRotator, false));
        CastleWallMeshes.Add(MakePart(*FString::Printf(TEXT("TowerSpire_%d"), i), CastleRig, ConeMesh,
            FVector(XY.X, XY.Y, 910.f), FVector(260.f, 260.f, 260.f), FRotator::ZeroRotator, false));
    }

    // Dramatic entrance columns flanking the portal at (-485, +-178, 175).
    for (int32 Side = -1; Side <= 1; Side += 2)
    {
        const FString Suffix = (Side < 0) ? TEXT("L") : TEXT("R");
        const float ColY = 178.f * Side;
        CastleWallMeshes.Add(MakePart(*FString::Printf(TEXT("PortalColumn_%s"), *Suffix), CastleRig, CylMesh,
            FVector(-485.f, ColY, 175.f), FVector(46.f, 46.f, 350.f), FRotator::ZeroRotator, true));
        CastleAccentMeshes.Add(MakePart(*FString::Printf(TEXT("PortalColumnBase_%s"), *Suffix), CastleRig, CubeMesh,
            FVector(-485.f, ColY, 14.f), FVector(64.f, 64.f, 28.f), FRotator::ZeroRotator, false));
        CastleAccentMeshes.Add(MakePart(*FString::Printf(TEXT("PortalColumnCap_%s"), *Suffix), CastleRig, CubeMesh,
            FVector(-485.f, ColY, 342.f), FVector(66.f, 66.f, 20.f), FRotator::ZeroRotator, false));
    }

    // Interior crimson carpet runner covering X in [-450, +200].
    CastleCarpetMeshes.Add(MakePart(TEXT("InteriorCarpet"), CastleRig, CubeMesh,
        FVector(-125.f, 0.f, 15.f), FVector(650.f, 165.f, 2.f), FRotator::ZeroRotator, false));

    // Gold border edges along interior carpet.
    CastleAccentMeshes.Add(MakePart(TEXT("InteriorCarpetTrimL"), CastleRig, CubeMesh,
        FVector(-125.f, -85.f, 15.2f), FVector(650.f, 8.f, 2.2f), FRotator::ZeroRotator, false));
    CastleAccentMeshes.Add(MakePart(TEXT("InteriorCarpetTrimR"), CastleRig, CubeMesh,
        FVector(-125.f, 85.f, 15.2f), FVector(650.f, 8.f, 2.2f), FRotator::ZeroRotator, false));

    // Gentle entrance ramp leading from outside ground (-660, Z=0) flush to interior floor (-445, Z=14).
    const float RampLen = 216.f;
    const float RampPitchDeg = FMath::RadiansToDegrees(FMath::Atan2(14.f, 215.f));
    const float RampPitchRad = FMath::DegreesToRadians(RampPitchDeg);
    const FVector RampSlabCenter(-552.5f + 7.f * FMath::Sin(RampPitchRad), 0.f, 7.f - 7.f * FMath::Cos(RampPitchRad));
    CastleWallMeshes.Add(MakePart(TEXT("EntranceRamp"), CastleRig, CubeMesh,
        RampSlabCenter, FVector(RampLen, 210.f, 14.f), FRotator(RampPitchDeg, 0.f, 0.f), true));
    const FVector RampCarpetCenter(-552.5f - 1.f * FMath::Sin(RampPitchRad), 0.f, 7.f + 1.f * FMath::Cos(RampPitchRad));
    CastleCarpetMeshes.Add(MakePart(TEXT("EntranceCarpet"), CastleRig, CubeMesh,
        RampCarpetCenter, FVector(RampLen, 165.f, 2.f), FRotator(RampPitchDeg, 0.f, 0.f), false));

    // Raised throne dais at (250, 0, 22), 220 x 260 x 18 cm (top at Z = 31) + front step.
    CastleWallMeshes.Add(MakePart(TEXT("ThroneDais"), CastleRig, CubeMesh,
        FVector(250.f, 0.f, 22.f), FVector(220.f, 260.f, 18.f), FRotator::ZeroRotator, true));
    CastleWallMeshes.Add(MakePart(TEXT("ThroneDaisStep"), CastleRig, CubeMesh,
        FVector(125.f, 0.f, 18.f), FVector(38.f, 195.f, 10.f), FRotator::ZeroRotator, true));
    CastleAccentMeshes.Add(MakePart(TEXT("ThroneDaisTrim"), CastleRig, CubeMesh,
        FVector(140.f, 0.f, 29.f), FVector(12.f, 266.f, 6.f), FRotator::ZeroRotator, false));

    // --- Evil Throne & Evil Egor (attached to CastleRig, facing -X via Yaw=180) ---
    EvilThroneMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EvilThroneMesh"));
    EvilThroneMesh->SetupAttachment(CastleRig);
    EvilThroneMesh->SetRelativeLocation(FVector(285.f, 0.f, 32.f));
    EvilThroneMesh->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
    EvilThroneMesh->SetCollisionProfileName(TEXT("BlockAll"));

    // Fallback gothic stone throne (local +X is front).
    FallbackThroneParts.Add(MakePart(TEXT("FallbackThroneSeat"), EvilThroneMesh, CubeMesh, FVector(0.f, 0.f, 32.f), FVector(64.f, 96.f, 64.f), FRotator::ZeroRotator, true));
    FallbackThroneParts.Add(MakePart(TEXT("FallbackThroneBack"), EvilThroneMesh, CubeMesh, FVector(-26.f, 0.f, 132.f), FVector(18.f, 104.f, 178.f), FRotator::ZeroRotator, true));
    FallbackThroneParts.Add(MakePart(TEXT("FallbackThroneArmL"), EvilThroneMesh, CubeMesh, FVector(8.f, -46.f, 70.f), FVector(68.f, 16.f, 28.f), FRotator::ZeroRotator, false));
    FallbackThroneParts.Add(MakePart(TEXT("FallbackThroneArmR"), EvilThroneMesh, CubeMesh, FVector(8.f, 46.f, 70.f), FVector(68.f, 16.f, 28.f), FRotator::ZeroRotator, false));
    FallbackThroneParts.Add(MakePart(TEXT("FallbackThroneCrown"), EvilThroneMesh, ConeMesh, FVector(-26.f, 0.f, 236.f), FVector(28.f, 60.f, 42.f), FRotator::ZeroRotator, false));

    EvilEgorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EvilEgorMesh"));
    EvilEgorMesh->SetupAttachment(CastleRig);
    EvilEgorMesh->SetRelativeLocation(FVector(220.f, 0.f, 32.f));
    EvilEgorMesh->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
    EvilEgorMesh->SetCollisionProfileName(TEXT("BlockAll"));

    // Fallback Evil Egor silhouette (cloak body, dramatic shoulders, head, dark crown, glowing crimson eyes).
    FallbackEgorParts.Add(MakePart(TEXT("FallbackEgorBody"), EvilEgorMesh, CylMesh, FVector(0.f, 0.f, 68.f), FVector(46.f, 46.f, 136.f), FRotator::ZeroRotator, true));
    FallbackEgorParts.Add(MakePart(TEXT("FallbackEgorCape"), EvilEgorMesh, CubeMesh, FVector(-18.f, 0.f, 78.f), FVector(12.f, 84.f, 138.f), FRotator(8.f, 0.f, 0.f), false));
    FallbackEgorParts.Add(MakePart(TEXT("FallbackEgorShoulders"), EvilEgorMesh, CubeMesh, FVector(0.f, 0.f, 128.f), FVector(34.f, 88.f, 22.f), FRotator::ZeroRotator, false));
    FallbackEgorParts.Add(MakePart(TEXT("FallbackEgorHead"), EvilEgorMesh, SphereMesh, FVector(0.f, 0.f, 158.f), FVector(36.f, 34.f, 40.f), FRotator::ZeroRotator, false));
    FallbackEgorParts.Add(MakePart(TEXT("FallbackEgorCrown"), EvilEgorMesh, ConeMesh, FVector(0.f, 0.f, 192.f), FVector(32.f, 32.f, 34.f), FRotator::ZeroRotator, false));
    FallbackEgorParts.Add(MakePart(TEXT("FallbackEgorEyeL"), EvilEgorMesh, SphereMesh, FVector(16.f, -8.f, 162.f), FVector(7.f, 7.f, 5.f), FRotator::ZeroRotator, false));
    FallbackEgorParts.Add(MakePart(TEXT("FallbackEgorEyeR"), EvilEgorMesh, SphereMesh, FVector(16.f, 8.f, 162.f), FVector(7.f, 7.f, 5.f), FRotator::ZeroRotator, false));

    // --- Grounded Fog Valve Box (child of Root, stays behind when castle lifts off!) ---
    ValveBoxMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ValveBoxMesh"));
    ValveBoxMesh->SetupAttachment(Root);
    ValveBoxMesh->SetRelativeLocation(FVector(0.f, 0.f, 0.f));
    ValveBoxMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ValveBoxMesh->SetVisibility(false, true);

    // Fallback metal control cabinet + red valve handwheel + warning lamp cap.
    FallbackValveParts.Add(MakePart(TEXT("FallbackValveCabinet"), ValveBoxMesh, CubeMesh, FVector(0.f, 0.f, 65.f), FVector(56.f, 82.f, 130.f), FRotator::ZeroRotator, false));
    FallbackValveParts.Add(MakePart(TEXT("FallbackValveBase"), ValveBoxMesh, CubeMesh, FVector(0.f, 0.f, 8.f), FVector(74.f, 98.f, 16.f), FRotator::ZeroRotator, false));
    FallbackValveParts.Add(MakePart(TEXT("FallbackValvePipeL"), ValveBoxMesh, CylMesh, FVector(0.f, -54.f, 52.f), FVector(16.f, 16.f, 104.f), FRotator::ZeroRotator, false));
    FallbackValveParts.Add(MakePart(TEXT("FallbackValvePipeR"), ValveBoxMesh, CylMesh, FVector(0.f, 54.f, 52.f), FVector(16.f, 16.f, 104.f), FRotator::ZeroRotator, false));
    FallbackValveParts.Add(MakePart(TEXT("FallbackValveStem"), ValveBoxMesh, CylMesh, FVector(-34.f, 0.f, 82.f), FVector(10.f, 10.f, 18.f), FRotator(90.f, 0.f, 0.f), false));
    FallbackValveParts.Add(MakePart(TEXT("FallbackValveWheel"), ValveBoxMesh, CylMesh, FVector(-44.f, 0.f, 82.f), FVector(46.f, 46.f, 8.f), FRotator(90.f, 0.f, 0.f), false));
    FallbackValveParts.Add(MakePart(TEXT("FallbackValveBeaconCap"), ValveBoxMesh, SphereMesh, FVector(0.f, 0.f, 138.f), FVector(22.f, 22.f, 22.f), FRotator::ZeroRotator, false));

    // --- Lighting attached to CastleRig (Candelas, CastShadows = false) ---
    HallLightFront = CreateDefaultSubobject<UPointLightComponent>(TEXT("HallLightFront"));
    HallLightFront->SetupAttachment(CastleRig);
    HallLightFront->SetRelativeLocation(FVector(-180.f, 0.f, 360.f));
    HallLightFront->SetIntensityUnits(ELightUnits::Candelas);
    HallLightFront->SetIntensity(85.f);
    HallLightFront->SetAttenuationRadius(1100.f);
    HallLightFront->SetLightColor(FLinearColor(1.0f, 0.62f, 0.24f));
    HallLightFront->SetCastShadows(false);

    ThroneSpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("ThroneSpotLight"));
    ThroneSpotLight->SetupAttachment(CastleRig);
    ThroneSpotLight->SetRelativeLocation(FVector(55.f, 0.f, 420.f));
    ThroneSpotLight->SetRelativeRotation(FRotator(-60.f, 0.f, 0.f));
    ThroneSpotLight->SetIntensityUnits(ELightUnits::Candelas);
    ThroneSpotLight->SetIntensity(190.f);
    ThroneSpotLight->SetAttenuationRadius(950.f);
    ThroneSpotLight->SetInnerConeAngle(22.f);
    ThroneSpotLight->SetOuterConeAngle(44.f);
    ThroneSpotLight->SetLightColor(FLinearColor(0.92f, 0.16f, 0.42f));
    ThroneSpotLight->SetCastShadows(false);

    CastleFacadeLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CastleFacadeLight"));
    CastleFacadeLight->SetupAttachment(CastleRig);
    CastleFacadeLight->SetRelativeLocation(FVector(-600.f, 0.f, 280.f));
    CastleFacadeLight->SetIntensityUnits(ELightUnits::Candelas);
    CastleFacadeLight->SetIntensity(145.f);
    CastleFacadeLight->SetAttenuationRadius(1300.f);
    CastleFacadeLight->SetLightColor(FLinearColor(0.76f, 0.34f, 0.88f));
    CastleFacadeLight->SetCastShadows(false);

    ThrusterLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ThrusterLight"));
    ThrusterLight->SetupAttachment(CastleRig);
    ThrusterLight->SetRelativeLocation(FVector(0.f, 0.f, -40.f));
    ThrusterLight->SetIntensityUnits(ELightUnits::Candelas);
    ThrusterLight->SetIntensity(0.f);
    ThrusterLight->SetAttenuationRadius(2400.f);
    ThrusterLight->SetLightColor(FLinearColor(1.0f, 0.45f, 0.12f));
    ThrusterLight->SetCastShadows(false);

    // --- Grounded Repair Beacon Light (child of Root) ---
    RepairBeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RepairBeaconLight"));
    RepairBeaconLight->SetupAttachment(Root);
    RepairBeaconLight->SetRelativeLocation(FVector(-25.f, 0.f, 175.f));
    RepairBeaconLight->SetIntensityUnits(ELightUnits::Candelas);
    RepairBeaconLight->SetIntensity(0.f);
    RepairBeaconLight->SetAttenuationRadius(680.f);
    RepairBeaconLight->SetLightColor(FLinearColor(1.0f, 0.10f, 0.08f));
    RepairBeaconLight->SetCastShadows(false);
}

void ARetroFinaleCastle::BeginPlay()
{
    Super::BeginPlay();

    if (CastleRig)
    {
        CastleRigBaseLocation = CastleRig->GetRelativeLocation();
        CastleRigBaseRotation = CastleRig->GetRelativeRotation();
    }

    LoadOptionalAssets();
    ApplyCastleMaterials();
    SetupEvilEgorDialogue();
    CacheCastleCollisions();

    if (Dialogue)
    {
        Dialogue->OnDialogueEvent.RemoveDynamic(this, &ARetroFinaleCastle::HandleDialogueEvent);
        Dialogue->OnDialogueEvent.AddDynamic(this, &ARetroFinaleCastle::HandleDialogueEvent);
        Dialogue->OnDialogueEnded.RemoveDynamic(this, &ARetroFinaleCastle::HandleDialogueEnded);
        Dialogue->OnDialogueEnded.AddDynamic(this, &ARetroFinaleCastle::HandleDialogueEnded);
    }

    SetValveBoxVisible(false);
    if (ThrusterLight) ThrusterLight->SetIntensity(0.f);
    if (RepairBeaconLight) RepairBeaconLight->SetIntensity(0.f);
}

void ARetroFinaleCastle::EndPlay(const EEndPlayReason::Type Reason)
{
    StopEgorVoice();
    if (bEjectInputLocked)
    {
        SetPlayerLocked(false);
    }
    Super::EndPlay(Reason);
}

void ARetroFinaleCastle::LoadOptionalAssets()
{
    // Evil Throne
    if (EvilThroneMesh && !EvilThroneMesh->GetStaticMesh())
    {
        if (UStaticMesh* CustomThrone = FinaleCastleHelpers::TryLoadOptionalMesh(TEXT("/Game/RetroPrototype/Stage4/SM_EvilThrone.SM_EvilThrone")))
        {
            EvilThroneMesh->SetStaticMesh(CustomThrone);
            SetFallbackPartsState(FallbackThroneParts, false, false);
        }
        else
        {
            SetFallbackPartsState(FallbackThroneParts, true, true);
        }
    }
    else if (EvilThroneMesh && EvilThroneMesh->GetStaticMesh())
    {
        SetFallbackPartsState(FallbackThroneParts, false, false);
    }

    // Evil Egor
    if (EvilEgorMesh && !EvilEgorMesh->GetStaticMesh())
    {
        if (UStaticMesh* CustomEgor = FinaleCastleHelpers::TryLoadOptionalMesh(TEXT("/Game/RetroPrototype/Stage4/SM_EvilEgor.SM_EvilEgor")))
        {
            EvilEgorMesh->SetStaticMesh(CustomEgor);
            SetFallbackPartsState(FallbackEgorParts, false, false);
        }
        else
        {
            SetFallbackPartsState(FallbackEgorParts, true, true);
        }
    }
    else if (EvilEgorMesh && EvilEgorMesh->GetStaticMesh())
    {
        SetFallbackPartsState(FallbackEgorParts, false, false);
    }

    // Fog Valve Box (starts hidden on Root until castle lifts off)
    bUsingCustomValve = false;
    if (ValveBoxMesh)
    {
        if (!ValveBoxMesh->GetStaticMesh())
        {
            if (UStaticMesh* CustomValve = FinaleCastleHelpers::TryLoadOptionalMesh(TEXT("/Game/RetroPrototype/Stage4/SM_FogValveBox.SM_FogValveBox")))
            {
                ValveBoxMesh->SetStaticMesh(CustomValve);
                bUsingCustomValve = true;
            }
        }
        else
        {
            bUsingCustomValve = true;
        }
    }

    // Audio fallbacks (guarded by DoesPackageExist)
    if (!EjectSound)
    {
        EjectSound = FinaleCastleHelpers::TryLoadOptionalSound(TEXT("/Game/RetroPrototype/Audio/S_ThreeKnocks.S_ThreeKnocks"));
    }
    if (!CastleLiftoffSound)
    {
        CastleLiftoffSound = FinaleCastleHelpers::TryLoadOptionalSound(TEXT("/Game/RetroPrototype/Audio/S_ThreeKnocks.S_ThreeKnocks"));
    }
    if (!RepairSound)
    {
        RepairSound = FinaleCastleHelpers::TryLoadOptionalSound(TEXT("/Game/RetroPrototype/Audio/S_LeverClick.S_LeverClick"));
    }
}

void ARetroFinaleCastle::ApplyCastleMaterials()
{
    UMaterialInterface* BasicMat = FinaleCastleHelpers::TryLoadOptionalMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!BasicMat) return;

    const FLinearColor BasaltDark(0.09f, 0.085f, 0.11f);
    const FLinearColor BasaltMid(0.13f, 0.12f, 0.15f);
    const FLinearColor GoldTrim(0.76f, 0.58f, 0.20f);
    const FLinearColor CrimsonCarpet(0.46f, 0.05f, 0.06f);

    for (int32 i = 0; i < CastleWallMeshes.Num(); ++i)
    {
        FinaleCastleHelpers::TintMeshBasic(CastleWallMeshes[i], BasicMat, (i % 3 == 0) ? BasaltMid : BasaltDark);
    }
    for (UStaticMeshComponent* Accent : CastleAccentMeshes)
    {
        FinaleCastleHelpers::TintMeshBasic(Accent, BasicMat, GoldTrim);
    }
    for (UStaticMeshComponent* Carpet : CastleCarpetMeshes)
    {
        FinaleCastleHelpers::TintMeshBasic(Carpet, BasicMat, CrimsonCarpet);
    }

    // Fallback throne: obsidian stone with royal dark trim.
    for (int32 i = 0; i < FallbackThroneParts.Num(); ++i)
    {
        FinaleCastleHelpers::TintMeshBasic(FallbackThroneParts[i], BasicMat, (i == 4) ? GoldTrim : FLinearColor(0.07f, 0.06f, 0.09f));
    }

    // Fallback Evil Egor: dark cloak, crimson cape lining, pale villain head, bright red eyes.
    const FLinearColor EgorColors[] = {
        FLinearColor(0.07f, 0.05f, 0.10f), // body
        FLinearColor(0.32f, 0.04f, 0.09f), // cape
        FLinearColor(0.14f, 0.10f, 0.18f), // shoulders
        FLinearColor(0.76f, 0.68f, 0.66f), // head
        GoldTrim,                          // crown
        FLinearColor(1.0f, 0.10f, 0.08f),  // left eye
        FLinearColor(1.0f, 0.10f, 0.08f)   // right eye
    };
    for (int32 i = 0; i < FallbackEgorParts.Num(); ++i)
    {
        const FLinearColor C = (i < UE_ARRAY_COUNT(EgorColors)) ? EgorColors[i] : BasaltDark;
        FinaleCastleHelpers::TintMeshBasic(FallbackEgorParts[i], BasicMat, C);
    }

    // Fallback Fog Valve Box: industrial slate cabinet, brass pipes, bright red handwheel & beacon cap.
    const FLinearColor ValveColors[] = {
        FLinearColor(0.22f, 0.27f, 0.26f), // cabinet
        FLinearColor(0.14f, 0.15f, 0.16f), // base
        FLinearColor(0.55f, 0.42f, 0.18f), // pipe L
        FLinearColor(0.55f, 0.42f, 0.18f), // pipe R
        FLinearColor(0.30f, 0.30f, 0.32f), // stem
        FLinearColor(0.84f, 0.10f, 0.08f), // red handwheel
        FLinearColor(0.95f, 0.22f, 0.10f)  // beacon cap
    };
    for (int32 i = 0; i < FallbackValveParts.Num(); ++i)
    {
        const FLinearColor C = (i < UE_ARRAY_COUNT(ValveColors)) ? ValveColors[i] : FLinearColor(0.25f, 0.25f, 0.25f);
        FinaleCastleHelpers::TintMeshBasic(FallbackValveParts[i], BasicMat, C);
    }
}

void ARetroFinaleCastle::SetupEvilEgorDialogue()
{
    if (!Dialogue || Dialogue->Nodes.Num() > 0) return;

    Dialogue->SpeakerName = FText::FromString(TEXT("Злой Егор"));
    Dialogue->InteractionPrompt = FText::FromString(TEXT("[E] Поговорить со Злым Егором"));
    Dialogue->bPlayVoiceAtActorLocation = true;
    Dialogue->StartNodeIndex = 0;
    Dialogue->RepeatNodeIndex = INDEX_NONE;

    FRetroDialogueNode Node0;
    Node0.Line = FText::FromString(TEXT("Наконец-то ты добрался до моего мрачного замка, Игорь! Готовься к великой битве с Тёмным Властелином Егором!"));
    Node0.Choices = {
        { FText::FromString(TEXT("Слушай, у старика тут клапан сломался, туман валит.")), 1, NAME_None },
        { FText::FromString(TEXT("А зачем ты вообще построил замок посреди болота?")), 1, NAME_None },
        { FText::FromString(TEXT("Мне некогда драться — убирай замок со щитка!")), INDEX_NONE, FName(TEXT("EjectAndFlyCastle")) }
    };

    FRetroDialogueNode Node1;
    Node1.Line = FText::FromString(TEXT("Какое ещё болото?! Это СЕРЬЁЗНАЯ цитадель зла! Здесь полагается дрожать перед моей мощью, а не заниматься ремонтом!"));
    Node1.Choices = {
        { FText::FromString(TEXT("Но дед просил быстренько починить сантехнику...")), 2, NAME_None },
        { FText::FromString(TEXT("Серьёзно, замок стоит прямо на клапане старика.")), 2, NAME_None },
        { FText::FromString(TEXT("Ладно, сам попросил — подвинься.")), INDEX_NONE, FName(TEXT("EjectAndFlyCastle")) }
    };

    FRetroDialogueNode Node2;
    Node2.Line = FText::FromString(TEXT("САНТЕХНИКОЙ?! В МОЁМ МРАЧНОМ ЗАМКЕ?! ВОН ОТСЮДА! Я ВООБЩЕ УЛЕТАЮ В ДРУГОЙ БИОМ!"));
    Node2.Choices = {
        { FText::FromString(TEXT("Эй, постой—")), INDEX_NONE, FName(TEXT("EjectAndFlyCastle")) }
    };

    Dialogue->Nodes = { Node0, Node1, Node2 };
}

void ARetroFinaleCastle::CacheCastleCollisions()
{
    CachedCastleCollisions.Empty();
    if (!CastleRig) return;

    TArray<USceneComponent*> Descendants;
    CastleRig->GetChildrenComponents(true, Descendants);
    for (USceneComponent* Child : Descendants)
    {
        if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Child))
        {
            FCachedCollision Entry;
            Entry.Component = Prim;
            Entry.DefaultCollision = Prim->GetCollisionEnabled();
            CachedCastleCollisions.Add(Entry);
        }
    }
}

void ARetroFinaleCastle::SetCastleCollisionActive(bool bActive)
{
    for (const FCachedCollision& Entry : CachedCastleCollisions)
    {
        if (UPrimitiveComponent* Prim = Entry.Component.Get())
        {
            Prim->SetCollisionEnabled(bActive ? Entry.DefaultCollision : ECollisionEnabled::NoCollision);
        }
    }
}

void ARetroFinaleCastle::SetFallbackPartsState(TArray<TObjectPtr<UStaticMeshComponent>>& Parts, bool bVisible, bool bAllowCollision)
{
    for (UStaticMeshComponent* Part : Parts)
    {
        if (!Part) continue;
        Part->SetVisibility(bVisible);
        if (bVisible && bAllowCollision)
        {
            Part->SetCollisionProfileName(TEXT("BlockAll"));
        }
        else
        {
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
    }
}

void ARetroFinaleCastle::SetValveBoxVisible(bool bVisible)
{
    bValveRevealed = bVisible;
    if (!ValveBoxMesh) return;

    ValveBoxMesh->SetVisibility(bVisible, true);
    if (bUsingCustomValve)
    {
        ValveBoxMesh->SetCollisionProfileName(TEXT("BlockAll"));
        ValveBoxMesh->SetCollisionEnabled(bVisible ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
        SetFallbackPartsState(FallbackValveParts, false, false);
    }
    else
    {
        ValveBoxMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        SetFallbackPartsState(FallbackValveParts, bVisible, bVisible);
    }
}

void ARetroFinaleCastle::StopEgorVoice()
{
    if (IsValid(ActiveEgorVoiceComp))
    {
        ActiveEgorVoiceComp->Stop();
        ActiveEgorVoiceComp->DestroyComponent();
    }
    ActiveEgorVoiceComp = nullptr;
}

void ARetroFinaleCastle::SetPlayerLocked(bool bLocked)
{
    bEjectInputLocked = bLocked;
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        PC->SetIgnoreMoveInput(bLocked);
        PC->SetIgnoreLookInput(bLocked);
        if (bLocked && PC->GetPawn())
        {
            PC->GetPawn()->ConsumeMovementInputVector();
            if (ACharacter* Char = Cast<ACharacter>(PC->GetPawn()))
            {
                if (UCharacterMovementComponent* Move = Char->GetCharacterMovement())
                {
                    Move->StopMovementImmediately();
                }
            }
        }
    }
}

void ARetroFinaleCastle::StartEvilEgorDialogue()
{
    ARetroPuzzleDirector* Director = FinaleCastleHelpers::FindDirector(GetWorld());
    if (!Director || !Dialogue || Director->Dead || Director->Finished || Director->IsDialogueOpen()) return;

    Stage = ERetroFinaleStage::DialogueActive;
    bAutoDialogueTriggered = true;
    SyncDirectorObjective();

    if (Director->StartDialogue(Dialogue, 0))
    {
        StopEgorVoice();
        if (EvilEgorVoice)
        {
            const FVector VoiceLoc = EvilEgorMesh ? EvilEgorMesh->GetComponentLocation() : GetActorLocation();
            ActiveEgorVoiceComp = UGameplayStatics::SpawnSoundAtLocation(
                this,
                EvilEgorVoice,
                VoiceLoc,
                FRotator::ZeroRotator,
                FRetroUserSettings::Get().GetEffectiveVoiceVolume()
            );
            if (ActiveEgorVoiceComp)
            {
                ActiveEgorVoiceComp->SetUISound(true);
            }
        }
    }
    else
    {
        Stage = ERetroFinaleStage::Idle;
    }
}

void ARetroFinaleCastle::HandleDialogueEvent(FName EventTag)
{
    if (EventTag != FName(TEXT("EjectAndFlyCastle"))) return;
    if (Stage != ERetroFinaleStage::Idle && Stage != ERetroFinaleStage::DialogueActive) return;

    StopEgorVoice();

    if (ARetroPuzzleDirector* Director = FinaleCastleHelpers::FindDirector(GetWorld()))
    {
        if (Director->IsDialogueOpen())
        {
            Director->CloseDialogue();
        }
        Director->ScreenFadeAlpha = 0.f;
        Director->ScreenFadeCaption = TEXT("ЗЛОЙ ЕГОР ВЫШВЫРНУЛ ТЕБЯ ИЗ ЗАМКА!");
    }

    if (EjectSound)
    {
        UGameplayStatics::PlaySound2D(this, EjectSound, FRetroUserSettings::Get().GetEffectiveSfxVolume());
    }

    Stage = ERetroFinaleStage::Ejecting;
    PhaseTimer = 0.f;
    bPlayerEjected = false;
    SetPlayerLocked(true);
    SyncDirectorObjective();
}

void ARetroFinaleCastle::HandleDialogueEnded(URetroDialogueComponent* FinishedDialogue)
{
    StopEgorVoice();
    // If dialogue ended before ejection fired, return to Idle so the player can talk to Evil Egor again via [E].
    if (Stage == ERetroFinaleStage::DialogueActive)
    {
        Stage = ERetroFinaleStage::Idle;
    }
}

void ARetroFinaleCastle::PerformPlayerEjection()
{
    bPlayerEjected = true;
    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC) return;

    if (APawn* Pawn = PC->GetPawn())
    {
        const FVector TargetWorldLoc = GetActorTransform().TransformPosition(FVector(-920.f, 0.f, 98.f));
        Pawn->SetActorLocation(TargetWorldLoc, false, nullptr, ETeleportType::TeleportPhysics);
        if (ACharacter* Char = Cast<ACharacter>(Pawn))
        {
            if (UCharacterMovementComponent* Move = Char->GetCharacterMovement())
            {
                Move->StopMovementImmediately();
            }
        }
    }

    // Face +X in castle local space, tilted slightly upward (+14 deg pitch) to frame the entire castle facade.
    const FRotator TargetWorldRot = GetActorTransform().TransformRotation(FRotator(14.f, 0.f, 0.f).Quaternion()).Rotator();
    PC->SetControlRotation(TargetWorldRot);
}

void ARetroFinaleCastle::UpdateThrusterLight(float TimeSec, float IntensityScale)
{
    if (!ThrusterLight) return;

    const float Flicker = 0.88f + 0.12f * FMath::Sin(TimeSec * 42.f) + 0.08f * FMath::Cos(TimeSec * 29.f);
    const float ColorMix = 0.5f + 0.5f * FMath::Sin(TimeSec * 16.f);
    const FLinearColor OrangeFlame(1.0f, 0.42f, 0.10f);
    const FLinearColor CyanFlame(0.24f, 0.86f, 1.0f);

    ThrusterLight->SetLightColor(FMath::Lerp(OrangeFlame, CyanFlame, ColorMix * 0.6f));
    ThrusterLight->SetIntensity(380.f * Flicker * IntensityScale);
}

void ARetroFinaleCastle::SyncDirectorObjective() const
{
    if (ARetroPuzzleDirector* Director = FinaleCastleHelpers::FindDirector(GetWorld()))
    {
        const FString Text = GetObjectiveHudText();
        if (!Text.IsEmpty())
        {
            Director->Objective = Text;
        }
    }
}

void ARetroFinaleCastle::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    TotalTime += DeltaSeconds;

    ARetroPuzzleDirector* Director = FinaleCastleHelpers::FindDirector(GetWorld());
    ARetroCharacter* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));

    switch (Stage)
    {
        case ERetroFinaleStage::Idle:
        {
            if (!bCompleted && !bAutoDialogueTriggered && Director && !Director->Dead && !Director->Finished && !Director->IsDialogueOpen())
            {
                if (IsPlayerInHallTrigger(Hero))
                {
                    StartEvilEgorDialogue();
                }
            }
            break;
        }
        case ERetroFinaleStage::DialogueActive:
        {
            if (!Director || !Director->IsDialogueOpen())
            {
                StopEgorVoice();
                Stage = ERetroFinaleStage::Idle;
            }
            break;
        }
        case ERetroFinaleStage::Ejecting:
        {
            PhaseTimer += DeltaSeconds;
            if (PhaseTimer >= EjectTeleportTime && !bPlayerEjected)
            {
                PerformPlayerEjection();
            }

            // Fade in 0..0.38s, hold 0.38..0.55s, fade out 0.55..0.95s.
            float Alpha = 0.f;
            if (PhaseTimer < 0.38f)
            {
                Alpha = FMath::Clamp(PhaseTimer / 0.38f, 0.f, 1.f);
            }
            else if (PhaseTimer < 0.55f)
            {
                Alpha = 1.f;
            }
            else
            {
                Alpha = FMath::Clamp(1.f - (PhaseTimer - 0.55f) / (EjectDuration - 0.55f), 0.f, 1.f);
            }

            if (Director)
            {
                Director->ScreenFadeAlpha = Alpha;
                Director->ScreenFadeCaption = TEXT("ЗЛОЙ ЕГОР ВЫШВЫРНУЛ ТЕБЯ ИЗ ЗАМКА!");
            }

            if (PhaseTimer >= EjectDuration)
            {
                if (!bPlayerEjected)
                {
                    PerformPlayerEjection();
                }
                if (Director)
                {
                    Director->ScreenFadeAlpha = 0.f;
                    Director->ScreenFadeCaption.Empty();
                }
                SetPlayerLocked(false);

                Stage = ERetroFinaleStage::CastleRumble;
                PhaseTimer = 0.f;
                SyncDirectorObjective();

                if (!bValveRevealed)
                {
                    SetValveBoxVisible(true);
                }
                UpdateThrusterLight(TotalTime, 1.f);

                if (CastleLiftoffSound)
                {
                    const FVector SoundLoc = CastleRig ? CastleRig->GetComponentLocation() : GetActorLocation();
                    UGameplayStatics::PlaySoundAtLocation(this, CastleLiftoffSound, SoundLoc, FRetroUserSettings::Get().GetEffectiveSfxVolume());
                }
            }
            break;
        }
        case ERetroFinaleStage::CastleRumble:
        {
            PhaseTimer += DeltaSeconds;
            const float Norm = FMath::Clamp(PhaseTimer / RumbleDuration, 0.f, 1.f);
            const float ShakeAmp = 16.f * FMath::Lerp(0.45f, 1.0f, Norm);

            if (CastleRig)
            {
                const float OffsetX = FMath::Sin(TotalTime * 61.f) * ShakeAmp;
                const float OffsetY = FMath::Cos(TotalTime * 53.f) * ShakeAmp;
                const float OffsetZ = FMath::Abs(FMath::Sin(TotalTime * 47.f)) * 7.f * Norm;
                CastleRig->SetRelativeLocation(CastleRigBaseLocation + FVector(OffsetX, OffsetY, OffsetZ));
            }

            UpdateThrusterLight(TotalTime, FMath::Lerp(0.6f, 1.15f, Norm));

            if (PhaseTimer >= RumbleDuration)
            {
                Stage = ERetroFinaleStage::CastleFlying;
                PhaseTimer = 0.f;
                bShoutBarkShown = false;
                SyncDirectorObjective();
            }
            break;
        }
        case ERetroFinaleStage::CastleFlying:
        {
            PhaseTimer += DeltaSeconds;
            const float Norm = FMath::Clamp(PhaseTimer / FlyDuration, 0.f, 1.f);
            const float LiftZ = 9500.f * FMath::Pow(Norm, 2.25f);
            const float WobbleX = FMath::Sin(Norm * 14.f) * 28.f * (1.f - 0.35f * Norm);
            const float WobbleY = FMath::Cos(Norm * 17.f) * 24.f * (1.f - 0.35f * Norm);
            const float WobblePitch = FMath::Cos(Norm * 14.f) * 3.0f;
            const float WobbleRoll = FMath::Sin(Norm * 18.f) * 4.0f;
            const float SpinYaw = Norm * 125.f;

            if (CastleRig)
            {
                CastleRig->SetRelativeLocation(CastleRigBaseLocation + FVector(WobbleX, WobbleY, LiftZ));
                CastleRig->SetRelativeRotation(CastleRigBaseRotation + FRotator(WobblePitch, SpinYaw, WobbleRoll));
            }

            UpdateThrusterLight(TotalTime, 1.2f);

            if (!bShoutBarkShown && Norm >= 0.12f)
            {
                bShoutBarkShown = true;
                if (Director)
                {
                    Director->SayBark(TEXT("ЗЛОЙ ЕГОР"), TEXT("Увидимся в сиквеле, Игооооорь!!"), nullptr, 4.2f);
                }
            }

            if (PhaseTimer >= FlyDuration)
            {
                if (CastleRig)
                {
                    CastleRig->SetVisibility(false, true);
                }
                SetCastleCollisionActive(false);
                if (ThrusterLight)
                {
                    ThrusterLight->SetIntensity(0.f);
                }

                bCastleGone = true;
                Stage = ERetroFinaleStage::RepairBrokenDevice;
                PhaseTimer = 0.f;
                SyncDirectorObjective();

                if (Director)
                {
                    Director->SayBark(
                        TEXT("ИГОРЬ"),
                        TEXT("Так вот где был щиток старика — прямо под замком! Быстренько починим!"),
                        nullptr,
                        4.8f
                    );
                }
            }
            break;
        }
        case ERetroFinaleStage::RepairBrokenDevice:
        {
            if (RepairBeaconLight)
            {
                const float Flash = 0.5f + 0.5f * FMath::Sin(TotalTime * 8.5f);
                RepairBeaconLight->SetLightColor(FLinearColor(1.0f, 0.10f, 0.08f));
                RepairBeaconLight->SetIntensity(18.f + 98.f * Flash);
            }
            break;
        }
        case ERetroFinaleStage::MistClearing:
        {
            PhaseTimer += DeltaSeconds;
            if (RepairBeaconLight)
            {
                RepairBeaconLight->SetLightColor(FLinearColor(0.12f, 0.95f, 0.36f));
                RepairBeaconLight->SetIntensity(58.f);
            }

            if (PhaseTimer >= MistClearDuration)
            {
                Stage = ERetroFinaleStage::Completed;
                bCompleted = true;
                SyncDirectorObjective();
                if (Director)
                {
                    Director->TriggerVictoryEnding();
                }
            }
            break;
        }
        case ERetroFinaleStage::Completed:
        {
            if (RepairBeaconLight)
            {
                RepairBeaconLight->SetLightColor(FLinearColor(0.12f, 0.95f, 0.36f));
                RepairBeaconLight->SetIntensity(55.f);
            }
            break;
        }
    }
}

bool ARetroFinaleCastle::TryInteract(ARetroCharacter* Player)
{
    if (!Player || bCompleted) return false;

    if (Stage == ERetroFinaleStage::Idle)
    {
        if (IsPlayerNearEgor(Player))
        {
            StartEvilEgorDialogue();
            return true;
        }
        return false;
    }

    if (Stage == ERetroFinaleStage::RepairBrokenDevice)
    {
        if (!IsPlayerNearValve(Player)) return false;

        Player->PlayHandGesture(true);

        const FVector ValveLoc = ValveBoxMesh ? ValveBoxMesh->GetComponentLocation() : GetActorLocation();
        if (RepairSound)
        {
            UGameplayStatics::PlaySoundAtLocation(this, RepairSound, ValveLoc, FRetroUserSettings::Get().GetEffectiveSfxVolume());
        }
        if (VictorySound)
        {
            UGameplayStatics::PlaySound2D(this, VictorySound, FRetroUserSettings::Get().GetEffectiveSfxVolume());
        }

        if (RepairBeaconLight)
        {
            RepairBeaconLight->SetLightColor(FLinearColor(0.12f, 0.95f, 0.36f));
            RepairBeaconLight->SetIntensity(58.f);
        }

        if (ARetroPuzzleDirector* Director = FinaleCastleHelpers::FindDirector(GetWorld()))
        {
            Director->ClearForestMist();
            Director->SayBark(
                TEXT("ИГОРЬ"),
                TEXT("Постучал, подкрутил — заработало! Туман рассеивается!"),
                nullptr,
                4.5f
            );
        }

        Stage = ERetroFinaleStage::MistClearing;
        PhaseTimer = 0.f;
        SyncDirectorObjective();
        return true;
    }

    return false;
}

void ARetroFinaleCastle::ResetFinale()
{
    StopEgorVoice();
    if (bEjectInputLocked)
    {
        SetPlayerLocked(false);
    }

    Stage = ERetroFinaleStage::Idle;
    bCompleted = false;
    bCastleGone = false;
    PhaseTimer = 0.f;
    bPlayerEjected = false;
    bShoutBarkShown = false;
    bAutoDialogueTriggered = false;

    if (CastleRig)
    {
        CastleRig->SetRelativeLocation(CastleRigBaseLocation);
        CastleRig->SetRelativeRotation(CastleRigBaseRotation);
        CastleRig->SetVisibility(true, true);
    }
    SetCastleCollisionActive(true);
    SetValveBoxVisible(false);

    if (ThrusterLight)
    {
        ThrusterLight->SetIntensity(0.f);
    }
    if (RepairBeaconLight)
    {
        RepairBeaconLight->SetIntensity(0.f);
    }

    if (Dialogue)
    {
        Dialogue->StartNodeIndex = 0;
    }

    if (ARetroPuzzleDirector* Director = FinaleCastleHelpers::FindDirector(GetWorld()))
    {
        Director->ScreenFadeAlpha = 0.f;
        Director->ScreenFadeCaption.Empty();
    }
}

FString ARetroFinaleCastle::GetActivePrompt(const ARetroCharacter* Player) const
{
    if (!Player || bCompleted) return FString();

    if (Stage == ERetroFinaleStage::Idle && IsPlayerNearEgor(Player))
    {
        return TEXT("[E] Поговорить со Злым Егором");
    }
    if (Stage == ERetroFinaleStage::RepairBrokenDevice && IsPlayerNearValve(Player))
    {
        return TEXT("[E] Быстренько починить клапан старика");
    }
    return FString();
}

FString ARetroFinaleCastle::GetObjectiveHudText() const
{
    switch (Stage)
    {
        case ERetroFinaleStage::Idle:
            return TEXT("Осмотри мрачный замок и встреться с его хозяином.");
        case ERetroFinaleStage::DialogueActive:
            return TEXT("Выслушай пафосную речь Злого Егора.");
        case ERetroFinaleStage::Ejecting:
            return TEXT("Злой Егор выставляет тебя за ворота...");
        case ERetroFinaleStage::CastleRumble:
        case ERetroFinaleStage::CastleFlying:
            return TEXT("Смотри! Замок Злого Егора улетает в небо!");
        case ERetroFinaleStage::RepairBrokenDevice:
            return TEXT("Подойди к щитку старика и почини клапан [E].");
        case ERetroFinaleStage::MistClearing:
            return TEXT("Клапан починен — болотный туман рассеивается...");
        case ERetroFinaleStage::Completed:
            return TEXT("Дело сделано! Туман рассеялся над лесом.");
        default:
            return FString();
    }
}

bool ARetroFinaleCastle::IsFinaleSequenceActive() const
{
    return Stage == ERetroFinaleStage::Ejecting
        || Stage == ERetroFinaleStage::CastleRumble
        || Stage == ERetroFinaleStage::CastleFlying
        || Stage == ERetroFinaleStage::MistClearing;
}

bool ARetroFinaleCastle::IsPlayerInHallTrigger(const ARetroCharacter* Player) const
{
    if (!Player) return false;
    const FVector LocalPos = GetActorTransform().InverseTransformPosition(Player->GetActorLocation());
    return LocalPos.X >= -360.f && LocalPos.X <= 340.f && FMath::Abs(LocalPos.Y) < 320.f && LocalPos.Z > -120.f && LocalPos.Z < 420.f;
}

bool ARetroFinaleCastle::IsPlayerInsideCastle(const ARetroCharacter* Player) const
{
    if (!Player || bCastleGone) return false;
    const FVector LocalPos = GetActorTransform().InverseTransformPosition(Player->GetActorLocation());
    return LocalPos.X >= -520.f && LocalPos.X <= 460.f && FMath::Abs(LocalPos.Y) < 420.f && LocalPos.Z > -120.f && LocalPos.Z < 520.f;
}

bool ARetroFinaleCastle::IsPlayerNearCastle(const ARetroCharacter* Player) const
{
    if (!Player) return false;
    const FVector LocalPos = GetActorTransform().InverseTransformPosition(Player->GetActorLocation());
    return LocalPos.X >= -1300.f && LocalPos.X <= 600.f && FMath::Abs(LocalPos.Y) <= 750.f;
}

bool ARetroFinaleCastle::IsPlayerNearEgor(const ARetroCharacter* Player) const
{
    if (!Player || bCastleGone || !EvilEgorMesh) return false;
    return FVector::Dist2D(Player->GetActorLocation(), EvilEgorMesh->GetComponentLocation()) <= EgorInteractRadiusCm;
}

bool ARetroFinaleCastle::IsPlayerNearValve(const ARetroCharacter* Player) const
{
    if (!Player || !bValveRevealed || !ValveBoxMesh) return false;
    return FVector::Dist2D(Player->GetActorLocation(), ValveBoxMesh->GetComponentLocation()) <= ValveInteractRadiusCm;
}
