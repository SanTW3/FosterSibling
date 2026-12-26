#include "RetroSawRoom.h"
#include "RetroGameplay.h"
#include "RetroPauseMenu.h"
#include "RetroTrailNpc.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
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
#include "MediaPlayer.h"
#include "MediaSource.h"
#include "MediaTexture.h"
#include "Misc/PackageName.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

const FVector ARetroSawRoom::BallStartLocal(-150.f, 110.f, 35.f);
const FVector ARetroSawRoom::TableStartLocal(0.f, 0.f, 41.f);
const FVector ARetroSawRoom::KeyDropLocal(-40.f, -90.f, 355.f);
const FVector ARetroSawRoom::PlayerSpawnLocal(-250.f, -240.f, 98.f);
const FVector ARetroSawRoom::PlayerLookTargetLocal(100.f, 100.f, 160.f);
const FVector ARetroSawRoom::FloorHatchClosedLocal(0.f, 0.f, -4.f);
const FVector ARetroSawRoom::CeilingHatchClosedLocal(-40.f, -90.f, 383.f);
const FVector ARetroSawRoom::ExitHatchClosedLocal(640.f, 396.f, -109.f);

static UMaterialInterface* TryLoadOptionalMaterial(const TCHAR* ObjectPath)
{
    const FString PathStr(ObjectPath);
    FString PackageName;
    if (PathStr.Split(TEXT("."), &PackageName, nullptr))
    {
        if (!FPackageName::DoesPackageExist(PackageName)) return nullptr;
    }
    return LoadObject<UMaterialInterface>(nullptr, ObjectPath);
}

static UStaticMesh* TryLoadOptionalMesh(const TCHAR* ObjectPath)
{
    const FString PathStr(ObjectPath);
    FString PackageName;
    if (PathStr.Split(TEXT("."), &PackageName, nullptr))
    {
        if (!FPackageName::DoesPackageExist(PackageName)) return nullptr;
    }
    return LoadObject<UStaticMesh>(nullptr, ObjectPath);
}

static ARetroPuzzleDirector* FindSawDirector(UWorld* World)
{
    if (!World) return nullptr;
    for (TActorIterator<ARetroPuzzleDirector> It(World); It; ++It)
    {
        return *It;
    }
    return nullptr;
}

ARetroSawRoom::ARetroSawRoom()
{
    PrimaryActorTick.bCanEverTick = true;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneAsset(TEXT("/Engine/BasicShapes/Plane.Plane"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

    UStaticMesh* CubeMesh = CubeAsset.Succeeded() ? CubeAsset.Object : nullptr;
    UStaticMesh* SphereMesh = SphereAsset.Succeeded() ? SphereAsset.Object : nullptr;
    UStaticMesh* PlaneMesh = PlaneAsset.Succeeded() ? PlaneAsset.Object : nullptr;
    UStaticMesh* CylMesh = CylinderAsset.Succeeded() ? CylinderAsset.Object : nullptr;

    BuildRoomShell(CubeMesh);
    BuildVentMaze(CubeMesh);

    // Hatches
    FloorHatchMesh = CreateBoxMesh(TEXT("FloorHatchMesh"), Root, FloorHatchClosedLocal, FVector(140.f, 140.f, 8.f), CubeMesh, true);
    CeilingHatchMesh = CreateBoxMesh(TEXT("CeilingHatchMesh"), Root, CeilingHatchClosedLocal, FVector(88.f, 88.f, 6.f), CubeMesh, true);
    ExitHatchMesh = CreateBoxMesh(TEXT("ExitHatchMesh"), Root, ExitHatchClosedLocal, FVector(152.f, 14.f, 206.f), CubeMesh, true);

    // CRT TV frame + screen facing -X
    TvFrameMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TvFrameMesh"));
    TvFrameMesh->SetupAttachment(Root);
    TvFrameMesh->SetRelativeLocation(FVector(345.f, 0.f, 175.f));
    TvFrameMesh->SetCollisionProfileName(TEXT("BlockAll"));

    FallbackTvBox = CreateBoxMesh(TEXT("FallbackTvBox"), TvFrameMesh, FVector::ZeroVector, FVector(44.f, 90.f, 79.f), CubeMesh, true);

    TvScreenMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TvScreenMesh"));
    TvScreenMesh->SetupAttachment(TvFrameMesh);
    TvScreenMesh->SetRelativeLocation(TvScreenOffset);
    // Plane normal (+Z) -> (-X), U (+X) -> (+Y viewer right), V (+Y) -> (-Z down)
    TvScreenMesh->SetRelativeRotation(FRotator(0.f, 90.f, 90.f));
    TvScreenMesh->SetRelativeScale3D(FVector(TvScreenSize.X / 100.f, TvScreenSize.Y / 100.f, 1.0f));
    TvScreenMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TvScreenMesh->SetCastShadow(false);
    if (PlaneMesh) TvScreenMesh->SetStaticMesh(PlaneMesh);

    // Basketball hoop on +Y wall facing -Y
    HoopMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HoopMesh"));
    HoopMesh->SetupAttachment(Root);
    HoopMesh->SetRelativeLocation(FVector(40.f, 350.f, 235.f));
    HoopMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    FallbackBackboard = CreateBoxMesh(TEXT("FallbackBackboard"), HoopMesh, FVector(0.f, 2.f, 5.f), FVector(160.f, 6.f, 105.f), CubeMesh, false);
    FallbackRim = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FallbackRim"));
    FallbackRim->SetupAttachment(HoopMesh);
    FallbackRim->SetRelativeLocation(FVector(0.f, -36.f, -18.f));
    FallbackRim->SetRelativeScale3D(FVector(0.52f, 0.52f, 0.04f));
    FallbackRim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (CylMesh) FallbackRim->SetStaticMesh(CylMesh);

    BackboardCollider = CreateDefaultSubobject<UBoxComponent>(TEXT("BackboardCollider"));
    BackboardCollider->SetupAttachment(Root);
    BackboardCollider->SetRelativeLocation(FVector(40.f, 348.f, 240.f));
    BackboardCollider->SetBoxExtent(FVector(90.f, 4.f, 58.f));
    BackboardCollider->SetCollisionProfileName(TEXT("BlockAllDynamic"));

    HoopScoreTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("HoopScoreTrigger"));
    HoopScoreTrigger->SetupAttachment(Root);
    HoopScoreTrigger->SetRelativeLocation(FVector(40.f, 314.f, 208.f));
    HoopScoreTrigger->SetBoxExtent(FVector(24.f, 24.f, 18.f));
    HoopScoreTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // Physics basketball (diameter 26 cm, radius 13 cm)
    BasketballMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BasketballMesh"));
    BasketballMesh->SetupAttachment(Root);
    BasketballMesh->SetRelativeLocation(BallStartLocal);
    BasketballMesh->SetRelativeScale3D(FVector(0.26f));
    BasketballMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
    BasketballMesh->SetMobility(EComponentMobility::Movable);
    if (SphereMesh) BasketballMesh->SetStaticMesh(SphereMesh);

    // Ceiling-dropped brass key
    KeyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KeyMesh"));
    KeyMesh->SetupAttachment(Root);
    KeyMesh->SetRelativeLocation(KeyDropLocal);
    KeyMesh->SetRelativeScale3D(FVector(0.32f, 0.12f, 0.08f));
    KeyMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
    KeyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    KeyMesh->SetVisibility(false, true);
    KeyMesh->SetMobility(EComponentMobility::Movable);
    if (CubeMesh) KeyMesh->SetStaticMesh(CubeMesh);

    // Pushable physics table covering center floor hatch (165 x 125 x 80 cm collider)
    PhysicsTableMesh = CreateBoxMesh(TEXT("PhysicsTableMesh"), Root, TableStartLocal, FVector(165.f, 125.f, 80.f), CubeMesh, true);
    PhysicsTableMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
    PhysicsTableMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
    PhysicsTableMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    PhysicsTableMesh->SetMobility(EComponentMobility::Movable);
    PhysicsTableMesh->SetVisibility(false, false); // Hide collider box, show clean tabletop + legs children
    BuildTableVisuals(CubeMesh);

    // Lighting — UE 5.9 project uses LightUnits=Candelas with AutoExposure=False
    OverheadLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("OverheadLight"));
    OverheadLight->SetupAttachment(Root);
    OverheadLight->SetRelativeLocation(FVector(0.f, 0.f, 330.f));
    OverheadLight->SetIntensityUnits(ELightUnits::Candelas);
    OverheadLight->SetIntensity(38.f);
    OverheadLight->SetAttenuationRadius(950.f);
    OverheadLight->SetLightColor(FLinearColor(1.0f, 0.90f, 0.72f));
    OverheadLight->SetCastShadows(false);

    TvGlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TvGlowLight"));
    TvGlowLight->SetupAttachment(Root);
    TvGlowLight->SetRelativeLocation(FVector(298.f, 10.5f, 175.f));
    TvGlowLight->SetIntensityUnits(ELightUnits::Candelas);
    TvGlowLight->SetIntensity(12.f);
    TvGlowLight->SetAttenuationRadius(430.f);
    TvGlowLight->SetLightColor(FLinearColor(0.62f, 1.0f, 0.80f));
    TvGlowLight->SetCastShadows(false);

    HoopSpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("HoopSpotLight"));
    HoopSpotLight->SetupAttachment(Root);
    HoopSpotLight->SetRelativeLocation(FVector(40.f, 200.f, 325.f));
    HoopSpotLight->SetRelativeRotation((FVector(40.f, 335.f, 215.f) - FVector(40.f, 200.f, 325.f)).Rotation());
    HoopSpotLight->SetIntensityUnits(ELightUnits::Candelas);
    HoopSpotLight->SetIntensity(36.f);
    HoopSpotLight->SetAttenuationRadius(540.f);
    HoopSpotLight->SetInnerConeAngle(32.f);
    HoopSpotLight->SetOuterConeAngle(56.f);
    HoopSpotLight->SetLightColor(FLinearColor(1.0f, 0.94f, 0.82f));
    HoopSpotLight->SetCastShadows(false);

    KeyLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("KeyLight"));
    KeyLight->SetupAttachment(KeyMesh);
    KeyLight->SetRelativeLocation(FVector(0.f, 0.f, 24.f));
    KeyLight->SetIntensityUnits(ELightUnits::Candelas);
    KeyLight->SetIntensity(0.f);
    KeyLight->SetAttenuationRadius(360.f);
    KeyLight->SetLightColor(FLinearColor(1.0f, 0.82f, 0.25f));
    KeyLight->SetCastShadows(false);

    ExitHatchLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ExitHatchLight"));
    ExitHatchLight->SetupAttachment(Root);
    ExitHatchLight->SetRelativeLocation(FVector(640.f, 355.f, -72.f));
    ExitHatchLight->SetIntensityUnits(ELightUnits::Candelas);
    ExitHatchLight->SetIntensity(14.f);
    ExitHatchLight->SetAttenuationRadius(360.f);
    ExitHatchLight->SetLightColor(FLinearColor(0.48f, 1.0f, 0.58f));
    ExitHatchLight->SetCastShadows(false);

    const FVector VentLightLocs[4] = {
        FVector(0.f, 160.f, -45.f),
        FVector(0.f, 320.f, -45.f),
        FVector(320.f, 160.f, -45.f),
        FVector(480.f, 0.f, -45.f)
    };
    const FLinearColor VentLightColors[4] = {
        FLinearColor(0.70f, 0.82f, 0.94f),
        FLinearColor(0.95f, 0.78f, 0.52f),
        FLinearColor(0.70f, 0.82f, 0.94f),
        FLinearColor(0.95f, 0.78f, 0.52f)
    };
    for (int32 i = 0; i < 4; ++i)
    {
        UPointLightComponent* VL = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("VentLight_%d"), i));
        VL->SetupAttachment(Root);
        VL->SetRelativeLocation(VentLightLocs[i]);
        VL->SetIntensityUnits(ELightUnits::Candelas);
        VL->SetIntensity(7.5f);
        VL->SetAttenuationRadius(380.f);
        VL->SetLightColor(VentLightColors[i]);
        VL->SetCastShadows(false);
        VentLights.Add(VL);
    }
}

UStaticMeshComponent* ARetroSawRoom::CreateBoxMesh(const FName& Name, USceneComponent* Parent, const FVector& RelLoc, const FVector& SizeCm, UStaticMesh* CubeAsset, bool bCollide)
{
    UStaticMeshComponent* MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(Name);
    MeshComp->SetupAttachment(Parent);
    MeshComp->SetRelativeLocation(RelLoc);
    MeshComp->SetRelativeScale3D(SizeCm / 100.f);
    if (CubeAsset) MeshComp->SetStaticMesh(CubeAsset);
    if (bCollide)
    {
        MeshComp->SetCollisionProfileName(TEXT("BlockAll"));
    }
    else
    {
        MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    return MeshComp;
}

void ARetroSawRoom::BuildRoomShell(UStaticMesh* CubeAsset)
{
    // Interior: X, Y in [-380, +380], floor top Z=0, ceiling bottom Z=380.
    // Floor slabs (thickness 8 cm, Z in [-8, 0]), leaving 136 x 136 opening at X, Y in [-68, +68].
    CreateBoxMesh(TEXT("FloorSlab_West"),  Root, FVector(-244.f, 0.f, -4.f),    FVector(352.f, 840.f, 8.f), CubeAsset, true);
    CreateBoxMesh(TEXT("FloorSlab_East"),  Root, FVector(244.f, 0.f, -4.f),     FVector(352.f, 840.f, 8.f), CubeAsset, true);
    CreateBoxMesh(TEXT("FloorSlab_North"), Root, FVector(0.f, 244.f, -4.f),     FVector(136.f, 352.f, 8.f), CubeAsset, true);
    CreateBoxMesh(TEXT("FloorSlab_South"), Root, FVector(0.f, -244.f, -4.f),    FVector(136.f, 352.f, 8.f), CubeAsset, true);

    // Outer walls (40 cm thick, Z in [-8, 420] flush with floor slabs and vent ceiling)
    CreateBoxMesh(TEXT("Wall_PosX"), Root, FVector(400.f, 0.f, 206.f),  FVector(40.f, 840.f, 428.f), CubeAsset, true);
    CreateBoxMesh(TEXT("Wall_NegX"), Root, FVector(-400.f, 0.f, 206.f), FVector(40.f, 840.f, 428.f), CubeAsset, true);
    CreateBoxMesh(TEXT("Wall_PosY"), Root, FVector(0.f, 400.f, 206.f),  FVector(840.f, 40.f, 428.f), CubeAsset, true);
    CreateBoxMesh(TEXT("Wall_NegY"), Root, FVector(0.f, -400.f, 206.f), FVector(840.f, 40.f, 428.f), CubeAsset, true);

    // Ceiling slabs (thickness 20 cm, bottom Z=380, top Z=400), opening 84 x 84 cm centered at (-40, -90): X in [-82, +2], Y in [-132, -48]
    CreateBoxMesh(TEXT("CeilSlab_West"),  Root, FVector(-251.f, 0.f, 390.f),   FVector(338.f, 840.f, 20.f), CubeAsset, true);
    CreateBoxMesh(TEXT("CeilSlab_East"),  Root, FVector(211.f, 0.f, 390.f),    FVector(418.f, 840.f, 20.f), CubeAsset, true);
    CreateBoxMesh(TEXT("CeilSlab_North"), Root, FVector(-40.f, 186.f, 390.f),  FVector(84.f, 468.f, 20.f),  CubeAsset, true);
    CreateBoxMesh(TEXT("CeilSlab_South"), Root, FVector(-40.f, -276.f, 390.f), FVector(84.f, 288.f, 20.f),  CubeAsset, true);

    // Sealed dark recess box above ceiling hatch so no outside light leaks when hatch opens
    CreateBoxMesh(TEXT("CeilShaftCap"),   Root, FVector(-40.f, -90.f, 465.f),  FVector(140.f, 140.f, 16.f), CubeAsset, true);
    CreateBoxMesh(TEXT("CeilShaft_PX"),   Root, FVector(12.f, -90.f, 428.f),   FVector(20.f, 124.f, 84.f),  CubeAsset, true);
    CreateBoxMesh(TEXT("CeilShaft_NX"),   Root, FVector(-92.f, -90.f, 428.f),  FVector(20.f, 124.f, 84.f),  CubeAsset, true);
    CreateBoxMesh(TEXT("CeilShaft_PY"),   Root, FVector(-40.f, -38.f, 428.f),  FVector(124.f, 20.f, 84.f),  CubeAsset, true);
    CreateBoxMesh(TEXT("CeilShaft_NY"),   Root, FVector(-40.f, -142.f, 428.f), FVector(124.f, 20.f, 84.f),  CubeAsset, true);
}

void ARetroSawRoom::BuildVentMaze(UStaticMesh* CubeAsset)
{
    // 160 cm grid cells; floor top at Z=-210 (slab thickness 12, center -216); ceiling Z in [-8, 0] (thickness 8, center -4).
    // Cell (0,0) ceiling is already provided by the room's 4 floor slabs with the 136x136 center hatch opening.
    const TArray<FIntPoint> CellList = {
        {0, 0}, {0, 1}, {0, 2},
        {-1, 2}, {-2, 2},
        {1, 2}, {2, 2}, {2, 1}, {2, 0},
        {2, -1}, {2, -2},
        {3, 0}, {4, 0}, {4, 1}, {4, 2}
    };
    const TSet<FIntPoint> CellSet(CellList);
    constexpr float CellSize = 160.f;
    constexpr float WallThick = 12.f;
    constexpr float WallSpan = 172.f;
    constexpr float WallHeight = 214.f;
    constexpr float WallCenterZ = -109.f;

    auto CoordName = [](const TCHAR* Prefix, int32 GX, int32 GY, const TCHAR* Suffix) -> FName
    {
        return FName(*FString::Printf(TEXT("%s_%d_%d_%s"), Prefix, GX, GY, Suffix));
    };

    for (const FIntPoint& C : CellList)
    {
        const float CX = C.X * CellSize;
        const float CY = C.Y * CellSize;

        // Vent floor slab (slightly oversized to seal corners underneath walls)
        CreateBoxMesh(CoordName(TEXT("VentFloor"), C.X, C.Y, TEXT("F")), Root, FVector(CX, CY, -216.f), FVector(168.f, 168.f, 12.f), CubeAsset, true);

        // Vent ceiling slab (skip (0,0) — room floor slabs form its ceiling and hatch hole)
        if (!(C.X == 0 && C.Y == 0))
        {
            CreateBoxMesh(CoordName(TEXT("VentCeil"), C.X, C.Y, TEXT("C")), Root, FVector(CX, CY, -4.f), FVector(168.f, 168.f, 8.f), CubeAsset, true);
        }

        // Algorithmic exterior boundary walls: every shared edge between two cells in CellSet stays OPEN.
        if (!CellSet.Contains(FIntPoint(C.X + 1, C.Y)))
        {
            CreateBoxMesh(CoordName(TEXT("VentWall"), C.X, C.Y, TEXT("PX")), Root, FVector(CX + 80.f, CY, WallCenterZ), FVector(WallThick, WallSpan, WallHeight), CubeAsset, true);
        }
        if (!CellSet.Contains(FIntPoint(C.X - 1, C.Y)))
        {
            CreateBoxMesh(CoordName(TEXT("VentWall"), C.X, C.Y, TEXT("NX")), Root, FVector(CX - 80.f, CY, WallCenterZ), FVector(WallThick, WallSpan, WallHeight), CubeAsset, true);
        }
        if (!CellSet.Contains(FIntPoint(C.X, C.Y + 1)))
        {
            // Leave +Y edge of exit cell (4,2) for ExitHatchMesh (with a dark backing box behind it)
            if (C.X == 4 && C.Y == 2)
            {
                CreateBoxMesh(TEXT("VentExitBacking"), Root, FVector(CX, CY + 135.f, WallCenterZ), FVector(180.f, 16.f, 224.f), CubeAsset, true);
            }
            else
            {
                CreateBoxMesh(CoordName(TEXT("VentWall"), C.X, C.Y, TEXT("PY")), Root, FVector(CX, CY + 80.f, WallCenterZ), FVector(WallSpan, WallThick, WallHeight), CubeAsset, true);
            }
        }
        if (!CellSet.Contains(FIntPoint(C.X, C.Y - 1)))
        {
            CreateBoxMesh(CoordName(TEXT("VentWall"), C.X, C.Y, TEXT("NY")), Root, FVector(CX, CY - 80.f, WallCenterZ), FVector(WallSpan, WallThick, WallHeight), CubeAsset, true);
        }
    }
}

void ARetroSawRoom::BuildTableVisuals(UStaticMesh* CubeAsset)
{
    // PhysicsTableMesh is scaled (1.65, 1.25, 0.80), so cancel out parent scale on visual children cleanly.
    const FVector InvScale(1.f / 1.65f, 1.f / 1.25f, 1.f / 0.80f);
    auto MakePart = [&](const FName& Name, const FVector& LocalCm, const FVector& SizeCm)
    {
        UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(PhysicsTableMesh);
        Part->SetRelativeLocation(LocalCm * InvScale);
        Part->SetRelativeScale3D((SizeCm / 100.f) * InvScale);
        if (CubeAsset) Part->SetStaticMesh(CubeAsset);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetVisibility(true);
        return Part;
    };

    MakePart(TEXT("TableTopVisual"), FVector(0.f, 0.f, 34.f), FVector(165.f, 125.f, 12.f));
    MakePart(TEXT("TableLeg_FL"), FVector(70.f, 50.f, -6.f), FVector(12.f, 12.f, 68.f));
    MakePart(TEXT("TableLeg_FR"), FVector(70.f, -50.f, -6.f), FVector(12.f, 12.f, 68.f));
    MakePart(TEXT("TableLeg_BL"), FVector(-70.f, 50.f, -6.f), FVector(12.f, 12.f, 68.f));
    MakePart(TEXT("TableLeg_BR"), FVector(-70.f, -50.f, -6.f), FVector(12.f, 12.f, 68.f));
}

void ARetroSawRoom::LoadOptionalAssets()
{
    if (UStaticMesh* LoadedTv = TryLoadOptionalMesh(TEXT("/Game/RetroPrototype/SawRoom/SM_SawTv.SM_SawTv")))
    {
        TvFrameMesh->SetStaticMesh(LoadedTv);
        if (FallbackTvBox)
        {
            FallbackTvBox->SetVisibility(false);
            FallbackTvBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
        TvFrameMesh->SetCollisionProfileName(TEXT("BlockAll"));
    }

    if (UStaticMesh* LoadedHoop = TryLoadOptionalMesh(TEXT("/Game/RetroPrototype/SawRoom/SM_BasketballHoop.SM_BasketballHoop")))
    {
        HoopMesh->SetStaticMesh(LoadedHoop);
        if (FallbackBackboard) FallbackBackboard->SetVisibility(false);
        if (FallbackRim) FallbackRim->SetVisibility(false);
    }

    if (UStaticMesh* LoadedKey = TryLoadOptionalMesh(TEXT("/Game/RetroPrototype/SawRoom/SM_SawKey.SM_SawKey")))
    {
        KeyMesh->SetStaticMesh(LoadedKey);
        KeyMesh->SetRelativeScale3D(FVector(1.0f));
    }

    if (UMaterialInterface* BallMat = TryLoadOptionalMaterial(TEXT("/Game/RetroPrototype/SawRoom/M_Basketball.M_Basketball")))
    {
        BasketballMesh->SetMaterial(0, BallMat);
    }

    if (UMaterialInterface* TvScreenMat = TryLoadOptionalMaterial(TEXT("/Game/RetroPrototype/SawRoom/M_SawTvScreen.M_SawTvScreen")))
    {
        TvScreenMID = TvScreenMesh->CreateDynamicMaterialInstance(0, TvScreenMat);
    }
    else if (UMaterialInterface* BasicMat = TryLoadOptionalMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
    {
        TvScreenMID = TvScreenMesh->CreateDynamicMaterialInstance(0, BasicMat);
        if (TvScreenMID)
        {
            TvScreenMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.08f, 0.22f, 0.16f));
        }
    }

    if (TvScreenMID)
    {
        TvScreenMID->SetScalarParameterValue(TEXT("HasVideo"), 0.0f);
    }
}

void ARetroSawRoom::ApplyRoomMaterials()
{
    UMaterialInterface* BasicMat = TryLoadOptionalMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!BasicMat) return;

    auto TintComp = [&](UStaticMeshComponent* Comp, const FLinearColor& Color)
    {
        if (!Comp || !Comp->GetStaticMesh()) return;
        if (UMaterialInstanceDynamic* MID = Comp->CreateDynamicMaterialInstance(0, BasicMat))
        {
            MID->SetVectorParameterValue(TEXT("Color"), Color);
        }
    };

    const FLinearColor ConcreteWall(0.18f, 0.19f, 0.18f);
    const FLinearColor ConcreteFloor(0.13f, 0.13f, 0.12f);
    const FLinearColor VentMetal(0.11f, 0.13f, 0.15f);
    const FLinearColor HatchSteel(0.24f, 0.22f, 0.18f);
    const FLinearColor ExitGreenSteel(0.16f, 0.30f, 0.20f);
    const FLinearColor TableWood(0.27f, 0.16f, 0.08f);
    const FLinearColor BrassKey(0.92f, 0.72f, 0.20f);
    const FLinearColor TvBody(0.06f, 0.06f, 0.06f);
    const FLinearColor RimOrange(0.75f, 0.20f, 0.05f);

    TInlineComponentArray<UStaticMeshComponent*> Meshes(this);
    for (UStaticMeshComponent* M : Meshes)
    {
        if (!M || M == TvScreenMesh || M == BasketballMesh || M == HoopMesh || M == TvFrameMesh) continue;
        const FString Name = M->GetName();
        if (Name.StartsWith(TEXT("Wall_")) || Name.StartsWith(TEXT("CeilSlab_")) || Name.StartsWith(TEXT("CeilShaft")))
        {
            TintComp(M, ConcreteWall);
        }
        else if (Name.StartsWith(TEXT("FloorSlab_")))
        {
            TintComp(M, ConcreteFloor);
        }
        else if (Name.StartsWith(TEXT("Vent")))
        {
            TintComp(M, VentMetal);
        }
        else if (Name.StartsWith(TEXT("Table")))
        {
            TintComp(M, TableWood);
        }
    }

    TintComp(FloorHatchMesh, HatchSteel);
    TintComp(CeilingHatchMesh, HatchSteel);
    TintComp(ExitHatchMesh, ExitGreenSteel);
    if (FallbackTvBox && FallbackTvBox->IsVisible()) TintComp(FallbackTvBox, TvBody);
    if (FallbackBackboard && FallbackBackboard->IsVisible()) TintComp(FallbackBackboard, FLinearColor(0.85f, 0.85f, 0.80f));
    if (FallbackRim && FallbackRim->IsVisible()) TintComp(FallbackRim, RimOrange);

    if (KeyMesh->GetStaticMesh() && !TryLoadOptionalMesh(TEXT("/Game/RetroPrototype/SawRoom/SM_SawKey.SM_SawKey")))
    {
        TintComp(KeyMesh, BrassKey);
    }
    if (BasketballMesh->GetStaticMesh() && !TryLoadOptionalMaterial(TEXT("/Game/RetroPrototype/SawRoom/M_Basketball.M_Basketball")))
    {
        TintComp(BasketballMesh, FLinearColor(0.78f, 0.30f, 0.07f));
    }
}

void ARetroSawRoom::BeginPlay()
{
    Super::BeginPlay();

    LoadOptionalAssets();
    ApplyRoomMaterials();
    if (TvScreenMesh)
    {
        TvScreenMesh->SetRelativeLocation(TvScreenOffset);
        TvScreenMesh->SetRelativeScale3D(FVector(TvScreenSize.X / 100.f, TvScreenSize.Y / 100.f, 1.0f));
    }

    // Physical material for lively basketball bounce
    BasketballPhysMat = NewObject<UPhysicalMaterial>(this, TEXT("SawBasketballPhysMat"), RF_Transient);
    BasketballPhysMat->Friction = 0.65f;
    BasketballPhysMat->Restitution = 0.72f;
    BasketballPhysMat->RestitutionCombineMode = EFrictionCombineMode::Max;

    if (BasketballMesh)
    {
        BasketballMesh->SetPhysMaterialOverride(BasketballPhysMat);
        BasketballMesh->SetSimulatePhysics(true);
        BasketballMesh->SetMassOverrideInKg(NAME_None, 0.65f, true);
        BasketballMesh->SetLinearDamping(0.25f);
        BasketballMesh->SetAngularDamping(0.45f);
        ResetBallPosition();
    }

    if (PhysicsTableMesh)
    {
        PhysicsTableMesh->SetSimulatePhysics(true);
        PhysicsTableMesh->SetMassOverrideInKg(NAME_None, 30.f, true);
        PhysicsTableMesh->SetLinearDamping(3.0f);
        PhysicsTableMesh->SetAngularDamping(5.0f);
        PhysicsTableMesh->BodyInstance.bLockXRotation = true;
        PhysicsTableMesh->BodyInstance.bLockYRotation = true;
        ResetTablePosition();
    }

    if (KeyMesh)
    {
        KeyMesh->SetSimulatePhysics(false);
        KeyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        KeyMesh->SetVisibility(false, true);
    }

    if (TvVideoSource && Stage != ERetroSawStage::Inactive)
    {
        StartTvMediaAndVoice();
    }
}

void ARetroSawRoom::EndPlay(const EEndPlayReason::Type Reason)
{
    StopTvMediaAndVoice();
    if (ARetroCharacter* Hero = CachedPlayer.Get())
    {
        Hero->SetCameraCrouchOffset(0.f);
    }
    SetDirectorFade(0.f, FString());
    Super::EndPlay(Reason);
}

void ARetroSawRoom::StartTvMediaAndVoice()
{
    if (TvVideoSource)
    {
        if (!TvMediaPlayer)
        {
            TvMediaPlayer = NewObject<UMediaPlayer>(this, TEXT("TransientSawTvMediaPlayer"), RF_Transient);
            bCreatedTransientMediaPlayer = true;
        }
        if (!TvMediaTexture)
        {
            TvMediaTexture = NewObject<UMediaTexture>(this, TEXT("TransientSawTvMediaTexture"), RF_Transient);
            bCreatedTransientMediaTexture = true;
        }
        if (TvMediaPlayer && TvMediaTexture)
        {
            TvMediaTexture->SetMediaPlayer(TvMediaPlayer);
            TvMediaTexture->UpdateResource();
            TvMediaPlayer->SetLooping(true);
            TvMediaPlayer->OpenSource(TvVideoSource);

            if (TvScreenMID)
            {
                TvScreenMID->SetTextureParameterValue(TEXT("VideoTex"), TvMediaTexture);
                TvScreenMID->SetScalarParameterValue(TEXT("HasVideo"), 1.0f);
            }
        }
    }
    else if (TvScreenMID)
    {
        TvScreenMID->SetScalarParameterValue(TEXT("HasVideo"), 0.0f);
    }

    if (TvIntroVoice && TvFrameMesh)
    {
        if (IsValid(TvVoiceComponent))
        {
            TvVoiceComponent->Stop();
            TvVoiceComponent->DestroyComponent();
            TvVoiceComponent = nullptr;
        }
        const float Vol = FRetroUserSettings::Get().GetEffectiveVoiceVolume();
        TvVoiceComponent = UGameplayStatics::SpawnSoundAtLocation(this, TvIntroVoice, TvFrameMesh->GetComponentLocation(), FRotator::ZeroRotator, Vol);
        if (TvVoiceComponent)
        {
            TvVoiceComponent->SetUISound(true);
        }
    }
}

void ARetroSawRoom::StopTvMediaAndVoice()
{
    if (IsValid(TvVoiceComponent))
    {
        TvVoiceComponent->Stop();
        TvVoiceComponent->DestroyComponent();
        TvVoiceComponent = nullptr;
    }
    if (TvMediaPlayer)
    {
        TvMediaPlayer->Close();
    }
    if (TvScreenMID)
    {
        TvScreenMID->SetScalarParameterValue(TEXT("HasVideo"), 0.0f);
    }
}

void ARetroSawRoom::ResetBallPosition()
{
    bHoldingBall = false;
    if (!BasketballMesh) return;
    BasketballMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    BasketballMesh->SetSimulatePhysics(true);
    BasketballMesh->SetWorldLocationAndRotation(
        GetActorTransform().TransformPosition(BallStartLocal),
        GetActorRotation(),
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );
    BasketballMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
    BasketballMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
}

void ARetroSawRoom::ResetTablePosition()
{
    if (!PhysicsTableMesh) return;
    PhysicsTableMesh->SetWorldLocationAndRotation(
        GetActorTransform().TransformPosition(TableStartLocal),
        GetActorRotation(),
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );
    PhysicsTableMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
    PhysicsTableMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
}

void ARetroSawRoom::StartEncounter(ARetroCharacter* Player)
{
    if (FadePhase != EFadePhase::None || Stage == ERetroSawStage::Completed) return;
    if (!Player)
    {
        Player = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    }
    if (!Player) return;

    CachedPlayer = Player;
    SavedReturnLocation = Player->GetActorLocation();
    if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
    {
        SavedReturnRotation = PC->GetControlRotation();
    }
    bHasSavedReturn = true;

    if (ARetroPuzzleDirector* Director = FindSawDirector(GetWorld()))
    {
        Director->CloseDialogue();
    }

    // Reset room props fresh before entering
    CurrentScores = 0;
    bHoldingBall = false;
    bHasKey = false;
    bFloorHatchOpen = false;
    bExitHatchOpen = false;
    CeilingHatchAngle = 0.f;
    FloorHatchAngle = 0.f;
    ExitHatchAngle = 0.f;
    ScoreCooldown = 0.f;
    FeedbackTimer = 0.f;
    FeedbackCaption.Empty();

    if (FloorHatchMesh)
    {
        FloorHatchMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        FloorHatchMesh->SetRelativeLocationAndRotation(FloorHatchClosedLocal, FRotator::ZeroRotator);
    }
    if (CeilingHatchMesh)
    {
        CeilingHatchMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        CeilingHatchMesh->SetRelativeLocationAndRotation(CeilingHatchClosedLocal, FRotator::ZeroRotator);
    }
    if (ExitHatchMesh)
    {
        ExitHatchMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        ExitHatchMesh->SetRelativeLocationAndRotation(ExitHatchClosedLocal, FRotator::ZeroRotator);
    }
    if (KeyMesh)
    {
        KeyMesh->SetSimulatePhysics(false);
        KeyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        KeyMesh->SetVisibility(false, true);
        KeyMesh->SetRelativeLocationAndRotation(KeyDropLocal, FRotator::ZeroRotator);
    }
    if (KeyLight) KeyLight->SetIntensity(0.f);

    ResetBallPosition();
    ResetTablePosition();

    SetPlayerLocked(Player, true);
    FadePhase = EFadePhase::EnterFadeOut;
    FadeTimer = 0.f;
    SetDirectorFade(0.f, TEXT("Спустя пару минут..."));
}

void ARetroSawRoom::ResetEncounter()
{
    StopTvMediaAndVoice();

    if (ARetroCharacter* Hero = CachedPlayer.Get())
    {
        Hero->SetCameraCrouchOffset(0.f);
        SetPlayerLocked(Hero, false);
    }
    else if (ARetroCharacter* FallbackHero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        FallbackHero->SetCameraCrouchOffset(0.f);
        SetPlayerLocked(FallbackHero, false);
    }

    Stage = ERetroSawStage::Inactive;
    CurrentScores = 0;
    bHoldingBall = false;
    bHasKey = false;
    bFloorHatchOpen = false;
    bExitHatchOpen = false;
    bPlayerInside = false;
    FadePhase = EFadePhase::None;
    FadeTimer = 0.f;
    ScoreCooldown = 0.f;
    CeilingHatchAngle = 0.f;
    FloorHatchAngle = 0.f;
    ExitHatchAngle = 0.f;
    FeedbackTimer = 0.f;
    FeedbackCaption.Empty();
    bHasSavedReturn = false;

    if (FloorHatchMesh)
    {
        FloorHatchMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        FloorHatchMesh->SetRelativeLocationAndRotation(FloorHatchClosedLocal, FRotator::ZeroRotator);
    }
    if (CeilingHatchMesh)
    {
        CeilingHatchMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        CeilingHatchMesh->SetRelativeLocationAndRotation(CeilingHatchClosedLocal, FRotator::ZeroRotator);
    }
    if (ExitHatchMesh)
    {
        ExitHatchMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        ExitHatchMesh->SetRelativeLocationAndRotation(ExitHatchClosedLocal, FRotator::ZeroRotator);
    }
    if (KeyMesh)
    {
        KeyMesh->SetSimulatePhysics(false);
        KeyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        KeyMesh->SetVisibility(false, true);
        KeyMesh->SetRelativeLocationAndRotation(KeyDropLocal, FRotator::ZeroRotator);
    }
    if (KeyLight) KeyLight->SetIntensity(0.f);

    ResetBallPosition();
    ResetTablePosition();
    SetDirectorFade(0.f, FString());
}

void ARetroSawRoom::SetDirectorFade(float Alpha, const FString& Caption) const
{
    if (ARetroPuzzleDirector* Director = FindSawDirector(GetWorld()))
    {
        Director->ScreenFadeAlpha = FMath::Clamp(Alpha, 0.f, 1.f);
        Director->ScreenFadeCaption = Caption;
    }
}

void ARetroSawRoom::SetPlayerLocked(ARetroCharacter* Player, bool bLocked) const
{
    if (!Player) return;
    if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
    {
        PC->SetIgnoreMoveInput(bLocked);
        PC->SetIgnoreLookInput(bLocked);
        if (bLocked)
        {
            Player->ConsumeMovementInputVector();
            if (UCharacterMovementComponent* MoveComp = Player->GetCharacterMovement())
            {
                MoveComp->StopMovementImmediately();
            }
        }
    }
}

void ARetroSawRoom::ShowRoomBark(const FString& Speaker, const FString& Line, float Duration) const
{
    if (ARetroPuzzleDirector* Director = FindSawDirector(GetWorld()))
    {
        Director->SayBark(Speaker, Line, nullptr, Duration);
    }
}

void ARetroSawRoom::PlayRoomSound(USoundBase* Sound, const FVector& LocalOffset, bool bVoice) const
{
    if (!Sound) return;
    const float Vol = bVoice
        ? FRetroUserSettings::Get().GetEffectiveVoiceVolume()
        : FRetroUserSettings::Get().GetEffectiveSfxVolume();
    UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorTransform().TransformPosition(LocalOffset), Vol);
}

bool ARetroSawRoom::IsTableBlockingHatch() const
{
    if (!PhysicsTableMesh) return false;
    const FVector LocalTable = GetActorTransform().InverseTransformPosition(PhysicsTableMesh->GetComponentLocation());
    return FVector2D(LocalTable.X, LocalTable.Y).Size() < 78.f;
}

bool ARetroSawRoom::IsLookingNearComponent(const ARetroCharacter* Player, const USceneComponent* Comp, float MaxDist, float MinDot) const
{
    if (!Player || !Comp) return false;
    const APlayerController* PC = Cast<APlayerController>(Player->GetController());
    if (!PC) return false;
    FVector EyeLoc;
    FRotator EyeRot;
    PC->GetPlayerViewPoint(EyeLoc, EyeRot);
    const FVector Target = Comp->GetComponentLocation();
    const FVector ToTarget = Target - EyeLoc;
    const float Dist = ToTarget.Size();
    if (Dist > MaxDist) return false;
    if (Dist < 40.f) return true;
    const float Dot = FVector::DotProduct(EyeRot.Vector(), ToTarget / Dist);
    return Dot >= MinDot;
}

bool ARetroSawRoom::TryThrowOrShoot(ARetroCharacter* Player)
{
    if (!bPlayerInside || FadePhase != EFadePhase::None || !Player) return false;
    if (!bHoldingBall || !BasketballMesh) return false;

    APlayerController* PC = Cast<APlayerController>(Player->GetController());
    if (!PC) return false;

    FVector EyeLoc;
    FRotator EyeRot;
    PC->GetPlayerViewPoint(EyeLoc, EyeRot);
    const FVector Forward = EyeRot.Vector().GetSafeNormal();

    FVector LocalRelease = GetActorTransform().InverseTransformPosition(EyeLoc + Forward * 65.f);
    LocalRelease.X = FMath::Clamp(LocalRelease.X, -352.f, 352.f);
    LocalRelease.Y = FMath::Clamp(LocalRelease.Y, -352.f, 352.f);
    LocalRelease.Z = FMath::Clamp(LocalRelease.Z, 22.f, 355.f);

    bHoldingBall = false;
    Player->PlayHandGesture(true);

    BasketballMesh->SetWorldLocation(GetActorTransform().TransformPosition(LocalRelease), false, nullptr, ETeleportType::TeleportPhysics);
    BasketballMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    BasketballMesh->SetSimulatePhysics(true);
    BasketballMesh->WakeRigidBody();
    BasketballMesh->SetPhysicsLinearVelocity(Forward * 740.f + FVector(0.f, 0.f, 320.f));
    BasketballMesh->SetPhysicsAngularVelocityInDegrees(FVector::CrossProduct(Forward, FVector::UpVector) * 260.f);
    return true;
}

bool ARetroSawRoom::TryInteract(ARetroCharacter* Player)
{
    if (!bPlayerInside || FadePhase != EFadePhase::None || !Player) return false;

    // 1. Throwing a held basketball takes priority
    if (bHoldingBall)
    {
        return TryThrowOrShoot(Player);
    }

    // 2. Manual exit hatch in the vent maze
    if (!bExitHatchOpen && ExitHatchMesh && IsLookingNearComponent(Player, ExitHatchMesh, 220.f, 0.65f))
    {
        Player->PlayHandGesture(true);
        PlayRoomSound(HatchSound, ExitHatchClosedLocal);
        bExitHatchOpen = true;
        ExitHatchMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Stage = ERetroSawStage::ExitingToTrail;
        Player->SetCameraCrouchOffset(0.f);
        SetPlayerLocked(Player, true);
        FadePhase = EFadePhase::ExitFadeOut;
        FadeTimer = 0.f;
        SetDirectorFade(0.f, TEXT("Ты выбираешься из вентиляции обратно на тропу..."));
        return true;
    }

    // 3. Pickup dropped key
    if (!bHasKey && Stage == ERetroSawStage::KeyDropped && KeyMesh && KeyMesh->IsVisible() && IsLookingNearComponent(Player, KeyMesh, 240.f, 0.65f))
    {
        Player->PlayHandGesture(true);
        PlayRoomSound(KeyPickupSound, GetActorTransform().InverseTransformPosition(KeyMesh->GetComponentLocation()));
        bHasKey = true;
        KeyMesh->SetSimulatePhysics(false);
        KeyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        KeyMesh->SetVisibility(false, true);
        if (KeyLight) KeyLight->SetIntensity(0.f);
        Stage = ERetroSawStage::TableAndHatch;
        ShowRoomBark(TEXT("КЛЮЧ ПОДОБРАН"), TEXT("Теперь сдвинь стол с центрального люка и открой его ключом."), 4.0f);
        return true;
    }

    // 4. Floor hatch interaction
    if (!bFloorHatchOpen && FloorHatchMesh && IsLookingNearComponent(Player, FloorHatchMesh, 250.f, 0.55f))
    {
        if (IsTableBlockingHatch())
        {
            ShowRoomBark(TEXT("ЛЮК В ПОЛУ"), TEXT("Стол мешает — упрись и сдвинь его телом!"), 3.0f);
            return true;
        }
        if (!bHasKey)
        {
            ShowRoomBark(TEXT("ЛЮК В ПОЛУ"), TEXT("Заперто! Сначала попади мячом в кольцо и забери ключ."), 3.0f);
            return true;
        }
        Player->PlayHandGesture(true);
        PlayRoomSound(HatchSound, FloorHatchClosedLocal);
        bFloorHatchOpen = true;
        FloorHatchMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Stage = ERetroSawStage::VentMaze;
        ShowRoomBark(TEXT("ЛЮК ОТКРЫТ"), TEXT("Прыгай вниз в вентиляцию и найди выходной люк!"), 4.0f);
        return true;
    }

    // 5. Pickup basketball
    if (BasketballMesh && IsLookingNearComponent(Player, BasketballMesh, 240.f, 0.65f))
    {
        bHoldingBall = true;
        Player->PlayHandGesture(true);
        BasketballMesh->SetSimulatePhysics(false);
        BasketballMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return true;
    }

    return false;
}

FString ARetroSawRoom::GetActivePrompt(const ARetroCharacter* Player) const
{
    if (!bPlayerInside || FadePhase != EFadePhase::None || !Player) return FString();

    if (bHoldingBall)
    {
        return TEXT("[ЛКМ / E] Бросить мяч в кольцо");
    }
    if (!bExitHatchOpen && ExitHatchMesh && IsLookingNearComponent(Player, ExitHatchMesh, 220.f, 0.65f))
    {
        return TEXT("[E] Открыть выходной люк руками");
    }
    if (!bHasKey && Stage == ERetroSawStage::KeyDropped && KeyMesh && KeyMesh->IsVisible() && IsLookingNearComponent(Player, KeyMesh, 240.f, 0.65f))
    {
        return TEXT("[E] Подобрать ключ от люка");
    }
    if (!bFloorHatchOpen && FloorHatchMesh && IsLookingNearComponent(Player, FloorHatchMesh, 250.f, 0.55f))
    {
        if (IsTableBlockingHatch())
        {
            return TEXT("Стол мешает — сдвиньте его телом!");
        }
        if (!bHasKey)
        {
            return TEXT("Люк заперт — нужен ключ с потолка");
        }
        return TEXT("[E] Открыть люк ключом");
    }
    if (BasketballMesh && IsLookingNearComponent(Player, BasketballMesh, 240.f, 0.65f))
    {
        return TEXT("[E] Взять баскетбольный мяч");
    }
    return FString();
}

FString ARetroSawRoom::GetObjectiveHudText() const
{
    if (!bPlayerInside) return FString();
    switch (Stage)
    {
        case ERetroSawStage::Basketball:
            return FString::Printf(TEXT("Мяч в кольце: %d/%d  —  Забрось мяч, чтобы открыть люк на потолке."), CurrentScores, RequiredScores);
        case ERetroSawStage::KeyDropped:
            return TEXT("Люк на потолке открыт! Подбери упавший золотой ключ.");
        case ERetroSawStage::TableAndHatch:
            return IsTableBlockingHatch()
                ? TEXT("Сдвинь стол телом, чтобы освободить люк в полу.")
                : TEXT("Открой люк в полу ключом [E] и спускайся в вентиляцию.");
        case ERetroSawStage::VentMaze:
            return TEXT("Проберись по лабиринту вентиляции и открой выходной люк.");
        case ERetroSawStage::ExitingToTrail:
            return TEXT("Выход найден...");
        default:
            return FString();
    }
}

void ARetroSawRoom::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (FeedbackTimer > 0.f)
    {
        FeedbackTimer = FMath::Max(0.f, FeedbackTimer - DeltaSeconds);
        if (FeedbackTimer <= 0.f) FeedbackCaption.Empty();
    }

    UpdateFadeTransition(DeltaSeconds);
    UpdateHatchAnimations(DeltaSeconds);

    if (!bPlayerInside) return;

    // Subtle moody overhead bulb flicker
    if (OverheadLight)
    {
        FlickerTime += DeltaSeconds;
        const float Wave = 0.5f + 0.5f * FMath::Sin(FlickerTime * 3.1f);
        const float Glitch = (FMath::Sin(FlickerTime * 37.f) > 0.96f) ? -6.f : 0.f;
        OverheadLight->SetIntensity(FMath::Max(24.f, 34.f + Wave * 6.f + Glitch));
    }

    ARetroCharacter* Player = CachedPlayer.Get();
    if (!Player)
    {
        Player = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
        CachedPlayer = Player;
    }
    if (!Player) return;

    // Apply smooth crouched camera offset while inside the ventilation maze
    const FVector LocalPlayer = GetActorTransform().InverseTransformPosition(Player->GetActorLocation());
    Player->SetCameraCrouchOffset((LocalPlayer.Z < -40.f) ? -34.f : 0.f);

    if (FadePhase == EFadePhase::None)
    {
        UpdateTablePushAssist(Player);
        UpdateBasketballLogic(DeltaSeconds, Player);
    }

    // Safety rescue if key somehow escapes room bounds
    if (!bHasKey && Stage == ERetroSawStage::KeyDropped && KeyMesh && KeyMesh->IsVisible())
    {
        const FVector LocalKey = GetActorTransform().InverseTransformPosition(KeyMesh->GetComponentLocation());
        if (LocalKey.Z < -20.f || FMath::Abs(LocalKey.X) > 370.f || FMath::Abs(LocalKey.Y) > 370.f)
        {
            KeyMesh->SetWorldLocation(GetActorTransform().TransformPosition(FVector(-40.f, -90.f, 60.f)), false, nullptr, ETeleportType::TeleportPhysics);
            KeyMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
        }
    }
}

void ARetroSawRoom::UpdateFadeTransition(float DeltaSeconds)
{
    if (FadePhase == EFadePhase::None) return;

    FadeTimer += DeltaSeconds;
    constexpr float FadeDur = 0.7f;
    constexpr float HoldDur = 0.8f;

    ARetroCharacter* Player = CachedPlayer.Get();
    if (!Player)
    {
        Player = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
        CachedPlayer = Player;
    }

    switch (FadePhase)
    {
        case EFadePhase::EnterFadeOut:
        {
            const float Alpha = FMath::Clamp(FadeTimer / FadeDur, 0.f, 1.f);
            SetDirectorFade(Alpha, TEXT("Спустя пару минут..."));
            if (FadeTimer >= FadeDur)
            {
                FadePhase = EFadePhase::EnterHold;
                FadeTimer = 0.f;

                if (Player)
                {
                    const FVector SpawnWorld = GetActorTransform().TransformPosition(PlayerSpawnLocal);
                    const FVector LookWorld = GetActorTransform().TransformPosition(PlayerLookTargetLocal);
                    Player->SetActorLocation(SpawnWorld, false, nullptr, ETeleportType::TeleportPhysics);
                    if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
                    {
                        const FRotator LookRot = (LookWorld - (SpawnWorld + FVector(0.f, 0.f, 64.f))).Rotation();
                        PC->SetControlRotation(FRotator(LookRot.Pitch, LookRot.Yaw, 0.f));
                    }
                }
                bPlayerInside = true;
                Stage = ERetroSawStage::Basketball;
                StartTvMediaAndVoice();
            }
            break;
        }
        case EFadePhase::EnterHold:
        {
            SetDirectorFade(1.f, TEXT("Лаборант Глеб: «Три попадания в кольцо — и ты свободен!»"));
            if (FadeTimer >= HoldDur)
            {
                FadePhase = EFadePhase::EnterFadeIn;
                FadeTimer = 0.f;
                if (Player) SetPlayerLocked(Player, false);
            }
            break;
        }
        case EFadePhase::EnterFadeIn:
        {
            const float Alpha = 1.f - FMath::Clamp(FadeTimer / FadeDur, 0.f, 1.f);
            SetDirectorFade(Alpha, TEXT("Лаборант Глеб: «Три попадания в кольцо — и ты свободен!»"));
            if (FadeTimer >= FadeDur)
            {
                FadePhase = EFadePhase::None;
                FadeTimer = 0.f;
                SetDirectorFade(0.f, FString());
            }
            break;
        }
        case EFadePhase::ExitFadeOut:
        {
            const float Alpha = FMath::Clamp(FadeTimer / FadeDur, 0.f, 1.f);
            SetDirectorFade(Alpha, TEXT("Ты выбираешься из вентиляции обратно на тропу..."));
            if (FadeTimer >= FadeDur)
            {
                FadePhase = EFadePhase::ExitHold;
                FadeTimer = 0.f;
                StopTvMediaAndVoice();
                bPlayerInside = false;

                if (Player)
                {
                    Player->SetCameraCrouchOffset(0.f);
                    FVector ReturnLoc = SavedReturnLocation;
                    if (!bHasSavedReturn && GuideNpc)
                    {
                        const FVector BaseProbe = GuideNpc->GetActorLocation() - FVector(210.f, 0.f, 0.f);
                        FHitResult GroundHit;
                        FCollisionQueryParams Params(SCENE_QUERY_STAT(SawReturnTrace), false, Player);
                        Params.AddIgnoredActor(GuideNpc);
                        if (GetWorld()->LineTraceSingleByChannel(GroundHit, BaseProbe + FVector(0.f, 0.f, 250.f), BaseProbe - FVector(0.f, 0.f, 400.f), ECC_Pawn, Params))
                        {
                            ReturnLoc = GroundHit.ImpactPoint + FVector(0.f, 0.f, 98.f);
                        }
                        else
                        {
                            ReturnLoc = BaseProbe + FVector(0.f, 0.f, 98.f);
                        }
                    }
                    Player->SetActorLocation(ReturnLoc, false, nullptr, ETeleportType::TeleportPhysics);
                    if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
                    {
                        if (GuideNpc)
                        {
                            const FVector NpcLook = GuideNpc->GetActorLocation() + FVector(0.f, 0.f, 140.f);
                            const FRotator Aim = (NpcLook - (ReturnLoc + FVector(0.f, 0.f, 64.f))).Rotation();
                            PC->SetControlRotation(FRotator(FMath::ClampAngle(Aim.Pitch, -25.f, 25.f), Aim.Yaw, 0.f));
                        }
                        else if (bHasSavedReturn)
                        {
                            PC->SetControlRotation(SavedReturnRotation);
                        }
                    }
                }

                Stage = ERetroSawStage::Completed;
                if (GuideNpc)
                {
                    GuideNpc->FinishSawExperiment();
                }
            }
            break;
        }
        case EFadePhase::ExitHold:
        {
            SetDirectorFade(1.f, TEXT("Эксперимент завершён."));
            if (FadeTimer >= HoldDur)
            {
                FadePhase = EFadePhase::ExitFadeIn;
                FadeTimer = 0.f;
                if (Player) SetPlayerLocked(Player, false);
            }
            break;
        }
        case EFadePhase::ExitFadeIn:
        {
            const float Alpha = 1.f - FMath::Clamp(FadeTimer / FadeDur, 0.f, 1.f);
            SetDirectorFade(Alpha, TEXT("Эксперимент завершён."));
            if (FadeTimer >= FadeDur)
            {
                FadePhase = EFadePhase::None;
                FadeTimer = 0.f;
                SetDirectorFade(0.f, FString());
            }
            break;
        }
        default:
            break;
    }
}

void ARetroSawRoom::UpdateHatchAnimations(float DeltaSeconds)
{
    // Ceiling hatch swings downward around its +Y edge (local Y = -46, Z = 383)
    const float TargetCeil = (Stage >= ERetroSawStage::KeyDropped) ? -95.f : 0.f;
    if (CeilingHatchMesh && !FMath::IsNearlyEqual(CeilingHatchAngle, TargetCeil, 0.1f))
    {
        CeilingHatchAngle = FMath::FInterpTo(CeilingHatchAngle, TargetCeil, DeltaSeconds, 4.5f);
        const FVector HingeLocal(-40.f, -46.f, 383.f);
        const FVector OffsetFromHinge = CeilingHatchClosedLocal - HingeLocal;
        const FRotator Rot(0.f, 0.f, CeilingHatchAngle);
        CeilingHatchMesh->SetRelativeLocationAndRotation(HingeLocal + Rot.RotateVector(OffsetFromHinge), Rot);
    }

    // Floor hatch swings upward around its -X edge (local X = -70, Z = -4)
    const float TargetFloor = bFloorHatchOpen ? 95.f : 0.f;
    if (FloorHatchMesh && !FMath::IsNearlyEqual(FloorHatchAngle, TargetFloor, 0.1f))
    {
        FloorHatchAngle = FMath::FInterpTo(FloorHatchAngle, TargetFloor, DeltaSeconds, 4.0f);
        const FVector HingeLocal(-70.f, 0.f, -4.f);
        const FVector OffsetFromHinge = FloorHatchClosedLocal - HingeLocal;
        const FRotator Rot(FloorHatchAngle, 0.f, 0.f);
        FloorHatchMesh->SetRelativeLocationAndRotation(HingeLocal + Rot.RotateVector(OffsetFromHinge), Rot);
    }

    // Exit hatch swings outward (+Y) around its -X edge (local X = 564, Y = 396)
    const float TargetExit = bExitHatchOpen ? 95.f : 0.f;
    if (ExitHatchMesh && !FMath::IsNearlyEqual(ExitHatchAngle, TargetExit, 0.1f))
    {
        ExitHatchAngle = FMath::FInterpTo(ExitHatchAngle, TargetExit, DeltaSeconds, 4.5f);
        const FVector HingeLocal(564.f, 396.f, -109.f);
        const FVector OffsetFromHinge = ExitHatchClosedLocal - HingeLocal;
        const FRotator Rot(0.f, ExitHatchAngle, 0.f);
        ExitHatchMesh->SetRelativeLocationAndRotation(HingeLocal + Rot.RotateVector(OffsetFromHinge), Rot);
    }
}

void ARetroSawRoom::UpdateTablePushAssist(ARetroCharacter* Player)
{
    if (!PhysicsTableMesh || !Player) return;
    const FVector TableWorld = PhysicsTableMesh->GetComponentLocation();
    const FVector PlayerWorld = Player->GetActorLocation();
    FVector ToTable = TableWorld - PlayerWorld;
    const float Dz = FMath::Abs(ToTable.Z);
    ToTable.Z = 0.f;
    const float DistXY = ToTable.Size();
    if (DistXY > 1.f && DistXY < 125.f && Dz < 130.f)
    {
        const FVector PushDir = ToTable / DistXY;
        FVector PlayerVel = Player->GetVelocity();
        PlayerVel.Z = 0.f;
        const float PushSpeed = FVector::DotProduct(PlayerVel, PushDir);
        if (PushSpeed > 40.f)
        {
            PhysicsTableMesh->WakeRigidBody();
            const float Strength = FMath::Clamp(PushSpeed / 300.f, 0.4f, 1.35f);
            PhysicsTableMesh->AddForce(PushDir * (85000.f * Strength));
        }
    }
}

void ARetroSawRoom::UpdateBasketballLogic(float DeltaSeconds, ARetroCharacter* Player)
{
    if (!BasketballMesh || !Player) return;

    if (ScoreCooldown > 0.f)
    {
        ScoreCooldown = FMath::Max(0.f, ScoreCooldown - DeltaSeconds);
    }

    if (bHoldingBall)
    {
        if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
        {
            FVector EyeLoc;
            FRotator EyeRot;
            PC->GetPlayerViewPoint(EyeLoc, EyeRot);
            const FVector Forward = EyeRot.Vector();
            const FVector Right = FRotationMatrix(EyeRot).GetUnitAxis(EAxis::Y);
            const FVector Up = FRotationMatrix(EyeRot).GetUnitAxis(EAxis::Z);
            const FVector Target = EyeLoc + Forward * 92.f - Up * 22.f + Right * 14.f;
            BasketballMesh->SetWorldLocation(Target, false, nullptr, ETeleportType::TeleportPhysics);
        }
        return;
    }

    const FVector LocalBall = GetActorTransform().InverseTransformPosition(BasketballMesh->GetComponentLocation());
    const FVector BallVel = BasketballMesh->GetPhysicsLinearVelocity();

    // Auto-rescue ball if it falls out of bounds or below floor before hatch opens
    const bool bFellBelow = (!bFloorHatchOpen && LocalBall.Z < -10.f) || (LocalBall.Z < -260.f);
    const bool bOutsideRoom = FMath::Abs(LocalBall.X) > 375.f || FMath::Abs(LocalBall.Y) > 375.f || LocalBall.Z > 390.f;
    if (bFellBelow || bOutsideRoom)
    {
        ResetBallPosition();
        return;
    }

    // Score detection: ball passing downward through hoop trigger volume
    if (HoopScoreTrigger && ScoreCooldown <= 0.f && BallVel.Z < -15.f)
    {
        const FVector TrigLocal = HoopScoreTrigger->GetRelativeLocation();
        const FVector Diff = LocalBall - TrigLocal;
        const float DistXY = FVector2D(Diff.X, Diff.Y).Size();
        if (DistXY <= 26.f && FMath::Abs(Diff.Z) <= 22.f)
        {
            ScoreCooldown = 1.0f;
            ++CurrentScores;
            PlayRoomSound(ScoreSound, TrigLocal);

            if (Stage == ERetroSawStage::Basketball && CurrentScores >= RequiredScores)
            {
                Stage = ERetroSawStage::KeyDropped;
                PlayRoomSound(HatchSound, CeilingHatchClosedLocal);
                if (CeilingHatchMesh)
                {
                    CeilingHatchMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                }
                if (KeyMesh)
                {
                    KeyMesh->SetWorldLocationAndRotation(
                        GetActorTransform().TransformPosition(KeyDropLocal),
                        GetActorRotation(),
                        false,
                        nullptr,
                        ETeleportType::TeleportPhysics
                    );
                    KeyMesh->SetVisibility(true, true);
                    KeyMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
                    KeyMesh->SetSimulatePhysics(true);
                    KeyMesh->SetPhysicsLinearVelocity(FVector(0.f, 0.f, -30.f));
                    KeyMesh->SetPhysicsAngularVelocityInDegrees(FVector(120.f, 180.f, 90.f));
                }
                if (KeyLight) KeyLight->SetIntensity(18.f);
                ShowRoomBark(TEXT("ЭКСПЕРИМЕНТ"), TEXT("Отлично! Люк на потолке открылся — забери золотой ключ!"), 4.5f);
            }
            else if (Stage == ERetroSawStage::Basketball)
            {
                ShowRoomBark(
                    TEXT("ПОПАДАНИЕ!"),
                    FString::Printf(TEXT("Есть! Счёт: %d/%d"), CurrentScores, RequiredScores),
                    2.5f
                );
            }
        }
    }
}
