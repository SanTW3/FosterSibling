#include "RetroChamberPuzzle.h"
#include "RetroDialogue.h"
#include "RetroGameplay.h"
#include "RetroPauseMenu.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    constexpr float kPedestalXs[3] = { 105.f, 0.f, -105.f }; // Facing North (+Y): Blue Left, Red Center, Green Right
    constexpr float kPedestalY = 420.f;
    constexpr float kButtonTiltDeg = 28.f;
    constexpr float kButtonRestY = 414.4f;
    constexpr float kButtonRestZ = 122.6f;
    constexpr float kCountdownDurations[4] = { 0.85f, 0.85f, 0.85f, 0.80f };
}

ARetroChamberColorPuzzle::ARetroChamberColorPuzzle()
{
    PrimaryActorTick.bCanEverTick = true;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylMeshObj(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMeshObj(TEXT("/Engine/BasicShapes/Plane.Plane"));
    static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> KeyMeshObj(TEXT("/Game/RetroPrototype/SawRoom/SM_SawKey.SM_SawKey"));
    static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> PadlockMeshObj(TEXT("/Game/RetroPrototype/Materials/SM_TalkingPadlock.SM_TalkingPadlock"));
    static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> SecretDoorLeafObj(TEXT("/Game/RetroPrototype/ChamberPuzzle/SM_SecretDoorLeaf.SM_SecretDoorLeaf"));
    static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> ColorScreenFrameObj(TEXT("/Game/RetroPrototype/ChamberPuzzle/SM_ColorScreenFrame.SM_ColorScreenFrame"));
    static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> DoorHandleMeshObj(TEXT("/Game/RetroPrototype/ChamberPuzzle/SM_MedievalDoorHandle.SM_MedievalDoorHandle"));
    static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> LanternMeshObj(TEXT("/Game/RetroPrototype/Materials/SM_MedievalLantern.SM_MedievalLantern"));
    static ConstructorHelpers::FObjectFinderOptional<USoundBase> LeverSfxObj(TEXT("/Game/RetroPrototype/Audio/S_Lever.S_Lever"));
    ButtonSound = LeverSfxObj.Get();
    KeyPickupSound = LeverSfxObj.Get();

    UStaticMesh* CubeMesh = CubeMeshObj.Object;
    UStaticMesh* CylMesh = CylMeshObj.Object;

    // 1. Retractable North-wall Color Screen ("ЭКРАН С ЦВЕТАМИ")
    ScreenPivot = CreateDefaultSubobject<USceneComponent>(TEXT("ScreenPivot"));
    ScreenPivot->SetupAttachment(RootComponent);
    ScreenPivot->SetRelativeLocation(FVector(0.f, ScreenRetractedY, 232.f));

    ScreenFrame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ScreenFrame"));
    ScreenFrame->SetupAttachment(ScreenPivot);
    if (ColorScreenFrameObj.Succeeded())
    {
        ScreenFrame->SetStaticMesh(ColorScreenFrameObj.Get());
        ScreenFrame->SetRelativeLocation(FVector::ZeroVector);
        ScreenFrame->SetRelativeScale3D(FVector(1.f, 1.f, 1.f));
    }
    else
    {
        ScreenFrame->SetStaticMesh(CubeMesh);
        ScreenFrame->SetRelativeScale3D(FVector(3.64f, 0.16f, 1.52f));
    }
    ScreenFrame->SetCollisionProfileName(TEXT("BlockAll"));

    ScreenFace = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ScreenFace"));
    ScreenFace->SetupAttachment(ScreenPivot);
    ScreenFace->SetStaticMesh(CubeMesh);
    ScreenFace->SetRelativeLocation(FVector(0.f, -8.5f, 0.f));
    ScreenFace->SetRelativeScale3D(FVector(3.34f, 0.03f, 1.24f));
    ScreenFace->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    ScreenLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ScreenLight"));
    ScreenLight->SetupAttachment(ScreenPivot);
    ScreenLight->SetRelativeLocation(FVector(0.f, -44.f, 0.f));
    ScreenLight->SetUseInverseSquaredFalloff(false);
    ScreenLight->SetLightFalloffExponent(1.6f);
    ScreenLight->SetIntensity(0.f);
    ScreenLight->SetAttenuationRadius(520.f);
    ScreenLight->SetCastShadows(false);
    ScreenLight->SetVolumetricScatteringIntensity(0.f);

    // 2. Three slanted colored button pedestals beneath the screen (Blue, Red, Green)
    for (int32 i = 0; i < 3; ++i)
    {
        const float X = kPedestalXs[i];
        UStaticMeshComponent* Ped = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Pedestal_%d"), i));
        Ped->SetupAttachment(RootComponent);
        Ped->SetStaticMesh(CubeMesh);
        Ped->SetRelativeLocation(FVector(X, kPedestalY, 55.f));
        Ped->SetRelativeScale3D(FVector(0.34f, 0.28f, 1.10f));
        Ped->SetCollisionProfileName(TEXT("BlockAll"));
        PedestalMeshes.Add(Ped);

        // Stepped stone plinth base + forged iron mid-collar + brass slanted collar lip
        PedestalDecorMeshes.Add(MakeBox(*FString::Printf(TEXT("PedBase_%d"), i), RootComponent, FVector(X, kPedestalY, 7.f), FVector(0.46f, 0.40f, 0.14f), false));
        PedestalDecorMeshes.Add(MakeBox(*FString::Printf(TEXT("PedCollar_%d"), i), RootComponent, FVector(X, kPedestalY, 62.f), FVector(0.38f, 0.32f, 0.07f), false));
        UStaticMeshComponent* BrassLip = MakeBox(*FString::Printf(TEXT("PedBrassLip_%d"), i), RootComponent, FVector(X, kPedestalY, 110.f), FVector(0.45f, 0.47f, 0.06f), false);
        BrassLip->SetRelativeRotation(FRotator(0.f, 0.f, -kButtonTiltDeg));
        PedestalDecorMeshes.Add(BrassLip);

        UStaticMeshComponent* Trim = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("PedestalTrim_%d"), i));
        Trim->SetupAttachment(RootComponent);
        Trim->SetStaticMesh(CubeMesh);
        Trim->SetRelativeLocation(FVector(X, kPedestalY, 112.f));
        Trim->SetRelativeRotation(FRotator(0.f, 0.f, -kButtonTiltDeg));
        Trim->SetRelativeScale3D(FVector(0.42f, 0.44f, 0.18f));
        Trim->SetCollisionProfileName(TEXT("BlockAll"));
        PedestalTrimMeshes.Add(Trim);

        UStaticMeshComponent* Btn = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("ColorButton_%d"), i));
        Btn->SetupAttachment(RootComponent);
        Btn->SetStaticMesh(CubeMesh);
        Btn->SetRelativeLocation(FVector(X, kButtonRestY, kButtonRestZ));
        Btn->SetRelativeRotation(FRotator(0.f, 0.f, -kButtonTiltDeg));
        Btn->SetRelativeScale3D(FVector(0.26f, 0.26f, 0.09f));
        Btn->SetCollisionProfileName(TEXT("BlockAll"));
        ButtonMeshes.Add(Btn);

        UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("PedestalLight_%d"), i));
        Light->SetupAttachment(RootComponent);
        Light->SetRelativeLocation(FVector(X, kPedestalY - 16.f, 138.f));
        Light->SetLightColor(ColorToLinear(static_cast<ERetroPuzzleColor>(i)));
        Light->SetUseInverseSquaredFalloff(false);
        Light->SetLightFalloffExponent(1.8f);
        Light->SetIntensity(0.22f);
        Light->SetAttenuationRadius(120.f);
        Light->SetCastShadows(false);
        Light->SetVolumetricScatteringIntensity(0.f);
        PedestalLights.Add(Light);
    }

    // 3. GTA / Fortnite floating glowing spinning key drop
    KeyDropRoot = CreateDefaultSubobject<USceneComponent>(TEXT("KeyDropRoot"));
    KeyDropRoot->SetupAttachment(RootComponent);
    KeyDropRoot->SetRelativeLocation(KeyBaseLocation);

    KeyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DroppedKeyMesh"));
    KeyMesh->SetupAttachment(KeyDropRoot);
    KeyMesh->SetStaticMesh(KeyMeshObj.Succeeded() ? KeyMeshObj.Get() : CubeMesh);
    KeyMesh->SetRelativeScale3D(KeyMeshObj.Succeeded() ? FVector(2.2f, 2.2f, 2.2f) : FVector(0.4f, 0.12f, 0.12f));
    KeyMesh->SetRelativeRotation(FRotator(0.f, 90.f, 18.f));
    KeyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    KeyMesh->SetCastShadow(false);

    KeyBeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KeyLootBeam"));
    KeyBeamMesh->SetupAttachment(KeyDropRoot);
    KeyBeamMesh->SetStaticMesh(CylMesh);
    KeyBeamMesh->SetRelativeLocation(FVector(0.f, 0.f, 45.f));
    KeyBeamMesh->SetRelativeScale3D(FVector(0.24f, 0.24f, 2.60f));
    KeyBeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    KeyBeamMesh->SetCastShadow(false);

    KeyRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KeyFloorRing"));
    KeyRingMesh->SetupAttachment(KeyDropRoot);
    KeyRingMesh->SetStaticMesh(CylMesh);
    KeyRingMesh->SetRelativeLocation(FVector(0.f, 0.f, -82.f));
    KeyRingMesh->SetRelativeScale3D(FVector(0.95f, 0.95f, 0.025f));
    KeyRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    KeyRingMesh->SetCastShadow(false);

    KeyLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("KeyLight"));
    KeyLight->SetupAttachment(KeyDropRoot);
    KeyLight->SetRelativeLocation(FVector(0.f, 0.f, 15.f));
    KeyLight->SetUseInverseSquaredFalloff(false);
    KeyLight->SetLightFalloffExponent(1.8f);
    KeyLight->SetLightColor(FLinearColor(1.0f, 0.80f, 0.24f));
    KeyLight->SetIntensity(1.8f);
    KeyLight->SetAttenuationRadius(360.f);
    KeyLight->SetCastShadows(false);
    KeyLight->SetVolumetricScatteringIntensity(0.f);

    // 4. Deeply recessed medieval dungeon portal & 3D framed oak secret door (West wall X in [-640,-600], opening Y in [-110,+110], Z in [0,280])
    // 4a. Non-overlapping carved stone portal surround & recessed inner timber doorframe (NoCollision so walkable Y in [-98,+98] stays clear)
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretPortalSill"), RootComponent, FVector(-608.f, 0.f, 2.5f), FVector(0.56f, 2.16f, 0.05f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretPortalBaseL"), RootComponent, FVector(-596.f, 124.f, 14.f), FVector(0.52f, 0.38f, 0.28f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretPortalBaseR"), RootComponent, FVector(-596.f, -124.f, 14.f), FVector(0.52f, 0.38f, 0.28f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretPortalJambL"), RootComponent, FVector(-598.f, 124.f, 148.5f), FVector(0.44f, 0.30f, 2.41f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretPortalJambR"), RootComponent, FVector(-598.f, -124.f, 148.5f), FVector(0.44f, 0.30f, 2.41f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretPortalCapL"), RootComponent, FVector(-594.f, 124.f, 278.f), FVector(0.54f, 0.40f, 0.18f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretPortalCapR"), RootComponent, FVector(-594.f, -124.f, 278.f), FVector(0.54f, 0.40f, 0.18f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretPortalLintel"), RootComponent, FVector(-597.f, 0.f, 298.f), FVector(0.46f, 2.86f, 0.22f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretPortalKeystone"), RootComponent, FVector(-590.f, 0.f, 298.f), FVector(0.54f, 0.44f, 0.28f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretPortalClampL"), RootComponent, FVector(-589.f, 24.f, 298.f), FVector(0.56f, 0.045f, 0.24f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretPortalClampR"), RootComponent, FVector(-589.f, -24.f, 298.f), FVector(0.56f, 0.045f, 0.24f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretPortalCornice"), RootComponent, FVector(-592.f, 0.f, 313.f), FVector(0.56f, 3.04f, 0.08f), false));

    // Inner recessed dark oak doorframe + iron doorstop reveal (strictly trimmed so zero faces overlap)
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretFrameJambL"), RootComponent, FVector(-614.f, 105.f, 133.f), FVector(0.30f, 0.12f, 2.66f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretFrameJambR"), RootComponent, FVector(-614.f, -105.f, 133.f), FVector(0.30f, 0.12f, 2.66f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretFrameTop"), RootComponent, FVector(-614.f, 0.f, 273.f), FVector(0.30f, 2.22f, 0.14f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretFrameRimL"), RootComponent, FVector(-625.f, 101.f, 133.25f), FVector(0.06f, 0.05f, 2.665f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretFrameRimR"), RootComponent, FVector(-625.f, -101.f, 133.25f), FVector(0.06f, 0.05f, 2.665f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("SecretFrameRimTop"), RootComponent, FVector(-625.f, 0.f, 269.f), FVector(0.06f, 2.08f, 0.05f), false));

    // 4b. Single watertight UV-mapped 3D medieval plank & iron door leaf (recessed cleanly behind portal face)
    SecretDoorPivot = CreateDefaultSubobject<USceneComponent>(TEXT("SecretDoorPivot"));
    SecretDoorPivot->SetupAttachment(RootComponent);
    SecretDoorPivot->SetRelativeLocation(FVector(-632.f, -100.f, 136.f));

    SecretDoorPanel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SecretDoorPanel"));
    SecretDoorPanel->SetupAttachment(SecretDoorPivot);
    if (SecretDoorLeafObj.Succeeded())
    {
        SecretDoorPanel->SetStaticMesh(SecretDoorLeafObj.Get());
        SecretDoorPanel->SetRelativeLocation(FVector::ZeroVector);
        SecretDoorPanel->SetRelativeRotation(FRotator::ZeroRotator);
        SecretDoorPanel->SetRelativeScale3D(FVector(1.f, 1.f, 1.f));
    }
    else
    {
        SecretDoorPanel->SetStaticMesh(CubeMesh);
        SecretDoorPanel->SetRelativeLocation(FVector(0.f, 100.f, 0.f));
        SecretDoorPanel->SetRelativeScale3D(FVector(0.10f, 2.00f, 2.72f));
    }
    SecretDoorPanel->SetCollisionProfileName(TEXT("BlockAll"));

    // Sculpted 3D Gothic Ring-Pull Door Handle (mounted flush on latch stile below mid rail)
    SecretKeyholePlaque = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SecretKeyholePlaque"));
    SecretKeyholePlaque->SetupAttachment(SecretDoorPivot);
    SecretKeyholePlaque->SetStaticMesh(DoorHandleMeshObj.Succeeded() ? DoorHandleMeshObj.Get() : CubeMesh);
    SecretKeyholePlaque->SetRelativeLocation(FVector(9.6f, 180.f, -24.f));
    SecretKeyholePlaque->SetRelativeRotation(FRotator::ZeroRotator);
    SecretKeyholePlaque->SetRelativeScale3D(DoorHandleMeshObj.Succeeded() ? FVector(1.0f, 1.0f, 1.0f) : FVector(0.025f, 0.14f, 0.36f));
    SecretKeyholePlaque->SetCollisionProfileName(TEXT("BlockAll"));

    // Physical wrought-iron hanging lantern mounted flush on the projecting stone keystone (front face X=-563)
    SecretPortalLantern = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SecretPortalLantern"));
    SecretPortalLantern->SetupAttachment(RootComponent);
    if (LanternMeshObj.Succeeded())
    {
        SecretPortalLantern->SetStaticMesh(LanternMeshObj.Get());
    }
    SecretPortalLantern->SetRelativeLocation(FVector(-563.f, 0.f, 292.f));
    SecretPortalLantern->SetRelativeRotation(FRotator(0.f, -90.f, 0.f)); // +Y local -> +X world (out into chamber)
    SecretPortalLantern->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.0f));
    SecretPortalLantern->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SecretPortalLantern->SetCastShadow(false);

    // Warm flame light positioned directly inside the hanging lantern's glowing cage core (softened Mortal Shell balance)
    SecretPortalLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("SecretPortalLight"));
    SecretPortalLight->SetupAttachment(RootComponent);
    SecretPortalLight->SetRelativeLocation(FVector(-545.f, 0.f, 284.f));
    SecretPortalLight->SetIntensityUnits(ELightUnits::Candelas);
    SecretPortalLight->SetUseInverseSquaredFalloff(true);
    SecretPortalLight->SetLightColor(FLinearColor(1.0f, 0.83f, 0.66f));
    SecretPortalLight->SetIntensity(24.f);
    SecretPortalLight->SetAttenuationRadius(580.f);
    SecretPortalLight->SetSourceRadius(20.0f);
    SecretPortalLight->SetSoftSourceRadius(14.0f);
    SecretPortalLight->SetIndirectLightingIntensity(1.85f);
    SecretPortalLight->SetCastShadows(true);
    SecretPortalLight->SetVolumetricScatteringIntensity(0.f);

    // 5. Secret Easter Egg Room (X in [-1420, -640], Y in [-360, +360], Z in [0, 340])
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterFloor"), RootComponent, FVector(-1030.f, 0.f, -10.f), FVector(8.2f, 7.6f, 0.2f)));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterCeil"), RootComponent, FVector(-1030.f, 0.f, 350.f), FVector(8.2f, 7.6f, 0.2f)));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterWallWest"), RootComponent, FVector(-1430.f, 0.f, 170.f), FVector(0.24f, 7.6f, 3.6f)));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterWallNorth"), RootComponent, FVector(-1030.f, 370.f, 170.f), FVector(8.2f, 0.24f, 3.6f)));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterWallSouth"), RootComponent, FVector(-1030.f, -370.f, 170.f), FVector(8.2f, 0.24f, 3.6f)));

    // Royal Golden Padlock Trophy Shrine (multi-tier plinth + oak/iron core + brass cornice + crimson velvet cushion)
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterTrophyStep1"), RootComponent, FVector(-1120.f, 0.f, 8.f), FVector(1.54f, 1.54f, 0.16f)));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterTrophyStep2"), RootComponent, FVector(-1120.f, 0.f, 21.f), FVector(1.32f, 1.32f, 0.12f)));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterTrophyCore"), RootComponent, FVector(-1120.f, 0.f, 56.f), FVector(0.94f, 0.94f, 0.62f)));
    {
        const float POff[2] = { -46.f, 46.f };
        int32 PIdx = 0;
        for (int32 ix = 0; ix < 2; ++ix)
        {
            for (int32 iy = 0; iy < 2; ++iy)
            {
                SecretRoomMeshes.Add(MakeBox(
                    *FString::Printf(TEXT("EasterTrophyPillar_%d"), PIdx),
                    RootComponent,
                    FVector(-1120.f + POff[ix], POff[iy], 56.f),
                    FVector(0.14f, 0.14f, 0.64f),
                    false
                ));
                SecretRoomMeshes.Add(MakeBox(
                    *FString::Printf(TEXT("EasterTrophyStud_%d"), PIdx),
                    RootComponent,
                    FVector(-1120.f + POff[ix], POff[iy], 98.5f),
                    FVector(0.08f, 0.08f, 0.08f),
                    false
                ));
                ++PIdx;
            }
        }
    }
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterTrophyBandBot"), RootComponent, FVector(-1120.f, 0.f, 29.f), FVector(1.06f, 1.06f, 0.07f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterTrophyBandTop"), RootComponent, FVector(-1120.f, 0.f, 84.f), FVector(1.06f, 1.06f, 0.07f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterTrophyTrim"), RootComponent, FVector(-1120.f, 0.f, 91.f), FVector(1.18f, 1.18f, 0.09f)));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterTrophyCushion"), RootComponent, FVector(-1120.f, 0.f, 98.f), FVector(0.96f, 0.96f, 0.07f), false));

    TrophyPadlockMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EasterTrophyPadlock"));
    TrophyPadlockMesh->SetupAttachment(RootComponent);
    TrophyPadlockMesh->SetStaticMesh(PadlockMeshObj.Succeeded() ? PadlockMeshObj.Get() : CubeMesh);
    TrophyPadlockMesh->SetRelativeLocation(FVector(-1120.f, 0.f, 136.f));
    TrophyPadlockMesh->SetRelativeRotation(FRotator(0.f, 180.f, 0.f)); // Face +X toward the doorway
    TrophyPadlockMesh->SetRelativeScale3D(FVector(1.42f, 1.42f, 1.42f));
    TrophyPadlockMesh->SetCollisionProfileName(TEXT("BlockAll"));

    // 3 customizable picture frames on back wall (X=-1415), raised & widened for clear sightlines
    for (int32 i = 0; i < 3; ++i)
    {
        const float FY = -225.f + i * 225.f;
        UStaticMeshComponent* FrameBorder = MakeBox(*FString::Printf(TEXT("EasterFrameBorder_%d"), i), RootComponent, FVector(-1416.f, FY, 212.f), FVector(0.06f, 1.38f, 1.08f), false);
        SecretRoomMeshes.Add(FrameBorder);
        UStaticMeshComponent* FrameCanvas = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("EasterFrameCanvas_%d"), i));
        FrameCanvas->SetupAttachment(RootComponent);
        FrameCanvas->SetStaticMesh(CubeMesh);
        FrameCanvas->SetRelativeLocation(FVector(-1412.f, FY, 212.f));
        FrameCanvas->SetRelativeScale3D(FVector(0.03f, 1.22f, 0.92f));
        FrameCanvas->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        SecretRoomMeshes.Add(FrameCanvas);
    }

    // Secret Disco/Party Button pedestal (retro jewel button matching the main chamber)
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterBtnBase"), RootComponent, FVector(-960.f, -190.f, 7.f), FVector(0.54f, 0.54f, 0.14f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterBtnPedestal"), RootComponent, FVector(-960.f, -190.f, 52.f), FVector(0.40f, 0.40f, 1.04f)));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterBtnCollar"), RootComponent, FVector(-960.f, -190.f, 56.f), FVector(0.44f, 0.44f, 0.07f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterBtnBrass"), RootComponent, FVector(-960.f, -190.f, 101.f), FVector(0.49f, 0.49f, 0.05f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterBtnTrim"), RootComponent, FVector(-960.f, -190.f, 105.f), FVector(0.46f, 0.46f, 0.10f)));
    EasterButtonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EasterPartyButton"));
    EasterButtonMesh->SetupAttachment(RootComponent);
    EasterButtonMesh->SetStaticMesh(CubeMesh);
    EasterButtonMesh->SetRelativeLocation(FVector(-960.f, -190.f, 112.5f));
    EasterButtonMesh->SetRelativeScale3D(FVector(0.26f, 0.26f, 0.08f));
    EasterButtonMesh->SetCollisionProfileName(TEXT("BlockAll"));

    // Secret Padlock Diary lectern & medieval leather-bound tome
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterDiaryBase"), RootComponent, FVector(-960.f, 190.f, 7.f), FVector(0.58f, 0.66f, 0.14f), false));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterDiaryPedestal"), RootComponent, FVector(-960.f, 190.f, 52.f), FVector(0.44f, 0.52f, 1.04f)));
    SecretRoomMeshes.Add(MakeBox(TEXT("EasterDiaryCollar"), RootComponent, FVector(-960.f, 190.f, 56.f), FVector(0.48f, 0.56f, 0.07f), false));
    UStaticMeshComponent* DiaryDesk = MakeBox(TEXT("EasterDiaryDesk"), RootComponent, FVector(-960.f, 190.f, 106.f), FVector(0.54f, 0.64f, 0.07f), false);
    DiaryDesk->SetRelativeRotation(FRotator(-14.f, 0.f, 0.f));
    SecretRoomMeshes.Add(DiaryDesk);
    UStaticMeshComponent* DiaryLedge = MakeBox(TEXT("EasterDiaryLedge"), RootComponent, FVector(-934.f, 190.f, 102.5f), FVector(0.04f, 0.64f, 0.06f), false);
    DiaryLedge->SetRelativeRotation(FRotator(-14.f, 0.f, 0.f));
    SecretRoomMeshes.Add(DiaryLedge);

    EasterDiaryPivot = CreateDefaultSubobject<USceneComponent>(TEXT("EasterDiaryPivot"));
    EasterDiaryPivot->SetupAttachment(RootComponent);
    EasterDiaryPivot->SetRelativeLocation(FVector(-960.f, 190.f, 113.5f));
    EasterDiaryPivot->SetRelativeRotation(FRotator(-14.f, 0.f, 0.f));

    EasterDiaryMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EasterDiaryBook"));
    EasterDiaryMesh->SetupAttachment(EasterDiaryPivot);
    EasterDiaryMesh->SetStaticMesh(CubeMesh);
    EasterDiaryMesh->SetRelativeLocation(FVector(0.f, 0.f, 2.8f));
    EasterDiaryMesh->SetRelativeScale3D(FVector(0.40f, 0.30f, 0.016f));
    EasterDiaryMesh->SetCollisionProfileName(TEXT("BlockAll"));

    EasterBookMeshes.Add(MakeBox(TEXT("EasterBookBack"), EasterDiaryPivot, FVector(0.f, 0.f, -2.8f), FVector(0.40f, 0.30f, 0.016f), false));
    EasterBookMeshes.Add(MakeBox(TEXT("EasterBookPages"), EasterDiaryPivot, FVector(0.f, -1.0f, 0.f), FVector(0.36f, 0.27f, 0.048f), true));
    EasterBookMeshes.Add(MakeBox(TEXT("EasterBookSpine"), EasterDiaryPivot, FVector(0.f, 14.8f, 0.f), FVector(0.405f, 0.036f, 0.072f), false));
    {
        const float RibXs[4] = { -14.f, -5.f, 5.f, 14.f };
        for (int32 r = 0; r < 4; ++r)
        {
            EasterBookMeshes.Add(MakeBox(*FString::Printf(TEXT("EasterBookRib_%d"), r), EasterDiaryPivot, FVector(RibXs[r], 16.2f, 0.f), FVector(0.022f, 0.024f, 0.076f), false));
        }
        const float ClaspXs[2] = { -8.f, 8.f };
        for (int32 c = 0; c < 2; ++c)
        {
            EasterBookMeshes.Add(MakeBox(*FString::Printf(TEXT("EasterBookClasp_%d"), c), EasterDiaryPivot, FVector(ClaspXs[c], -14.8f, 0.f), FVector(0.038f, 0.025f, 0.068f), false));
        }
        const float CornerXs[2] = { -18.5f, 18.5f };
        const float CornerYs[2] = { -13.5f, 13.5f };
        int32 CIdx = 0;
        for (int32 ix = 0; ix < 2; ++ix)
        {
            for (int32 iy = 0; iy < 2; ++iy)
            {
                EasterBookMeshes.Add(MakeBox(*FString::Printf(TEXT("EasterBookCorner_%d"), CIdx++), EasterDiaryPivot, FVector(CornerXs[ix], CornerYs[iy], 3.1f), FVector(0.042f, 0.042f, 0.016f), false));
            }
        }
    }
    EasterBookMeshes.Add(MakeBox(TEXT("EasterBookRibbon"), EasterDiaryPivot, FVector(21.5f, -2.0f, -0.5f), FVector(0.08f, 0.028f, 0.008f), false));

    // Secret Room lighting (softened Mortal Shell balance inside hanging ceiling lantern + back shrine braziers)
    EasterLightMain = CreateDefaultSubobject<UPointLightComponent>(TEXT("EasterLightMain"));
    EasterLightMain->SetupAttachment(RootComponent);
    EasterLightMain->SetRelativeLocation(FVector(-940.f, 0.f, 252.f));
    EasterLightMain->SetIntensityUnits(ELightUnits::Candelas);
    EasterLightMain->SetUseInverseSquaredFalloff(true);
    EasterLightMain->SetLightColor(FLinearColor(1.0f, 0.80f, 0.56f));
    EasterLightMain->SetIntensity(39.f);
    EasterLightMain->SetAttenuationRadius(880.f);
    EasterLightMain->SetSourceRadius(18.f);
    EasterLightMain->SetSoftSourceRadius(13.f);
    EasterLightMain->SetIndirectLightingIntensity(1.75f);
    EasterLightMain->SetCastShadows(true);
    EasterLightMain->SetVolumetricScatteringIntensity(0.f);

    EasterLightAccent = CreateDefaultSubobject<UPointLightComponent>(TEXT("EasterLightAccent"));
    EasterLightAccent->SetupAttachment(RootComponent);
    EasterLightAccent->SetRelativeLocation(FVector(-1285.f, 0.f, 148.f));
    EasterLightAccent->SetIntensityUnits(ELightUnits::Candelas);
    EasterLightAccent->SetUseInverseSquaredFalloff(true);
    EasterLightAccent->SetLightColor(FLinearColor(1.0f, 0.72f, 0.46f));
    EasterLightAccent->SetIntensity(27.f);
    EasterLightAccent->SetAttenuationRadius(760.f);
    EasterLightAccent->SetSourceRadius(18.f);
    EasterLightAccent->SetSoftSourceRadius(12.f);
    EasterLightAccent->SetIndirectLightingIntensity(1.70f);
    EasterLightAccent->SetCastShadows(true);
    EasterLightAccent->SetVolumetricScatteringIntensity(0.f);

    // Bounded local PostProcess (Mortal Shell atmosphere for cave chamber, secret room, and stone corridor only)
    CavePostProcessBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("CavePostProcessBounds"));
    CavePostProcessBounds->SetupAttachment(RootComponent);
    CavePostProcessBounds->SetRelativeLocation(FVector(140.f, 0.f, 175.f));
    CavePostProcessBounds->InitBoxExtent(FVector(1620.f, 560.f, 240.f));
    CavePostProcessBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CavePostProcessBounds->SetGenerateOverlapEvents(false);

    CavePostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("CavePostProcess"));
    CavePostProcess->SetupAttachment(CavePostProcessBounds);
    CavePostProcess->bUnbound = false;
    CavePostProcess->bEnabled = true;
    CavePostProcess->Priority = 5.0f;
    CavePostProcess->BlendRadius = 240.f;
    CavePostProcess->BlendWeight = 1.0f;
    {
        FPostProcessSettings& PP = CavePostProcess->Settings;
        PP.bOverride_Sharpen = true;
        PP.Sharpen = 0.20f;
        PP.bOverride_VignetteIntensity = true;
        PP.VignetteIntensity = 0.30f;
        PP.bOverride_FilmGrainIntensity = true;
        PP.FilmGrainIntensity = 0.12f;
        PP.bOverride_SceneFringeIntensity = true;
        PP.SceneFringeIntensity = 0.0f;
        PP.bOverride_BloomIntensity = true;
        PP.BloomIntensity = 0.22f;
        PP.bOverride_BloomThreshold = true;
        PP.BloomThreshold = 1.35f;

        PP.bOverride_AmbientOcclusionIntensity = true;
        PP.AmbientOcclusionIntensity = 0.38f;
        PP.bOverride_AmbientOcclusionRadius = true;
        PP.AmbientOcclusionRadius = 120.f;
        PP.bOverride_AmbientOcclusionPower = true;
        PP.AmbientOcclusionPower = 1.35f;

        PP.bOverride_WhiteTemp = true;
        PP.WhiteTemp = 5350.f;
        PP.bOverride_WhiteTint = true;
        PP.WhiteTint = 0.01f;
        PP.bOverride_ColorSaturation = true;
        PP.ColorSaturation = FVector4(0.78f, 0.78f, 0.78f, 1.0f);
        PP.bOverride_ColorContrast = true;
        PP.ColorContrast = FVector4(0.98f, 0.98f, 0.98f, 1.0f);
        PP.bOverride_ColorGamma = true;
        PP.ColorGamma = FVector4(1.01f, 1.02f, 1.04f, 1.0f);
        PP.bOverride_ColorGainShadows = true;
        PP.ColorGainShadows = FVector4(0.94f, 0.97f, 1.05f, 1.0f);
        PP.bOverride_ColorOffsetShadows = true;
        PP.ColorOffsetShadows = FVector4(0.010f, 0.012f, 0.017f, 0.0f);
        PP.bOverride_FilmSlope = true;
        PP.FilmSlope = 0.84f;
        PP.bOverride_FilmToe = true;
        PP.FilmToe = 0.36f;
        PP.bOverride_FilmShoulder = true;
        PP.FilmShoulder = 0.30f;
        PP.bOverride_AutoExposureBias = true;
        PP.AutoExposureBias = 0.65f;
    }

    // Deity worship dialogue for the Golden Trophy Padlock
    TrophyDialogue = CreateDefaultSubobject<URetroDialogueComponent>(TEXT("TrophyDeityDialogue"));
    SetupTrophyDeityDialogue();
}

UStaticMeshComponent* ARetroChamberColorPuzzle::MakeBox(const FName& Name, USceneComponent* Parent, const FVector& Loc, const FVector& Scale, bool bCollision)
{
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeObj(TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(Name);
    Comp->SetupAttachment(Parent);
    Comp->SetStaticMesh(CubeObj.Object);
    Comp->SetRelativeLocation(Loc);
    Comp->SetRelativeScale3D(Scale);
    if (bCollision)
    {
        Comp->SetCollisionProfileName(TEXT("BlockAll"));
    }
    else
    {
        Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    return Comp;
}

void ARetroChamberColorPuzzle::BeginPlay()
{
    Super::BeginPlay();
    // Ensure book cover stays attached to EasterDiaryPivot even on previously serialized map instances
    if (EasterDiaryMesh && EasterDiaryPivot && EasterDiaryMesh->GetAttachParent() != EasterDiaryPivot)
    {
        EasterDiaryMesh->AttachToComponent(EasterDiaryPivot, FAttachmentTransformRules::KeepRelativeTransform);
        EasterDiaryMesh->SetRelativeLocation(FVector(0.f, 0.f, 2.8f));
        EasterDiaryMesh->SetRelativeRotation(FRotator::ZeroRotator);
        EasterDiaryMesh->SetRelativeScale3D(FVector(0.40f, 0.30f, 0.016f));
    }
    // Ensure recessed secret door pivot, watertight SM_SecretDoorLeaf & non-overlapping portal/frame match clean layout on older L_Prototype instances
    if (SecretDoorPivot)
    {
        SecretDoorPivot->SetRelativeLocation(FVector(-632.f, -100.f, 136.f));
    }
    if (ScreenFrame)
    {
        if (UStaticMesh* FrameSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/SM_ColorScreenFrame.SM_ColorScreenFrame")))
        {
            ScreenFrame->SetStaticMesh(FrameSM);
            ScreenFrame->SetRelativeLocation(FVector::ZeroVector);
            ScreenFrame->SetRelativeRotation(FRotator::ZeroRotator);
            ScreenFrame->SetRelativeScale3D(FVector(1.f, 1.f, 1.f));
        }
    }
    if (SecretDoorPanel)
    {
        if (UStaticMesh* DoorLeafSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/SM_SecretDoorLeaf.SM_SecretDoorLeaf")))
        {
            SecretDoorPanel->SetStaticMesh(DoorLeafSM);
            SecretDoorPanel->SetRelativeLocation(FVector::ZeroVector);
            SecretDoorPanel->SetRelativeRotation(FRotator::ZeroRotator);
            SecretDoorPanel->SetRelativeScale3D(FVector(1.f, 1.f, 1.f));
        }
    }
    {
        TArray<UStaticMeshComponent*> AllComps;
        GetComponents<UStaticMeshComponent>(AllComps);
        for (UStaticMeshComponent* Comp : AllComps)
        {
            if (!Comp) continue;
            const FString N = Comp->GetName();
            if (N.StartsWith(TEXT("SecretDoorSeam")) || N.StartsWith(TEXT("SecretDoorStile")) || N.StartsWith(TEXT("SecretDoorRail"))
                || N.StartsWith(TEXT("SecretDoorStrap")) || N.StartsWith(TEXT("SecretDoorHingeBarrel")) || N.StartsWith(TEXT("SecretDoorRivet"))
                || N == TEXT("SecretDoorKick")
                || N.StartsWith(TEXT("ScreenIron")) || N.StartsWith(TEXT("ScreenBrass")) || N.StartsWith(TEXT("ScreenBoss")))
            {
                Comp->SetVisibility(false);
                Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            }
            else if (N == TEXT("SecretPortalSill")) { Comp->SetRelativeLocation(FVector(-608.f, 0.f, 2.5f)); Comp->SetRelativeScale3D(FVector(0.56f, 2.16f, 0.05f)); }
            else if (N == TEXT("SecretPortalBaseL")) { Comp->SetRelativeLocation(FVector(-596.f, 124.f, 14.f)); Comp->SetRelativeScale3D(FVector(0.52f, 0.38f, 0.28f)); }
            else if (N == TEXT("SecretPortalBaseR")) { Comp->SetRelativeLocation(FVector(-596.f, -124.f, 14.f)); Comp->SetRelativeScale3D(FVector(0.52f, 0.38f, 0.28f)); }
            else if (N == TEXT("SecretPortalJambL")) { Comp->SetRelativeLocation(FVector(-598.f, 124.f, 148.5f)); Comp->SetRelativeScale3D(FVector(0.44f, 0.30f, 2.41f)); }
            else if (N == TEXT("SecretPortalJambR")) { Comp->SetRelativeLocation(FVector(-598.f, -124.f, 148.5f)); Comp->SetRelativeScale3D(FVector(0.44f, 0.30f, 2.41f)); }
            else if (N == TEXT("SecretPortalCapL")) { Comp->SetRelativeLocation(FVector(-594.f, 124.f, 278.f)); Comp->SetRelativeScale3D(FVector(0.54f, 0.40f, 0.18f)); }
            else if (N == TEXT("SecretPortalCapR")) { Comp->SetRelativeLocation(FVector(-594.f, -124.f, 278.f)); Comp->SetRelativeScale3D(FVector(0.54f, 0.40f, 0.18f)); }
            else if (N == TEXT("SecretPortalLintel")) { Comp->SetRelativeLocation(FVector(-597.f, 0.f, 298.f)); Comp->SetRelativeScale3D(FVector(0.46f, 2.86f, 0.22f)); }
            else if (N == TEXT("SecretPortalKeystone")) { Comp->SetRelativeLocation(FVector(-590.f, 0.f, 298.f)); Comp->SetRelativeScale3D(FVector(0.54f, 0.44f, 0.28f)); }
            else if (N == TEXT("SecretPortalClampL")) { Comp->SetRelativeLocation(FVector(-589.f, 24.f, 298.f)); Comp->SetRelativeScale3D(FVector(0.56f, 0.045f, 0.24f)); }
            else if (N == TEXT("SecretPortalClampR")) { Comp->SetRelativeLocation(FVector(-589.f, -24.f, 298.f)); Comp->SetRelativeScale3D(FVector(0.56f, 0.045f, 0.24f)); }
            else if (N == TEXT("SecretPortalCornice")) { Comp->SetRelativeLocation(FVector(-592.f, 0.f, 313.f)); Comp->SetRelativeScale3D(FVector(0.56f, 3.04f, 0.08f)); }
            else if (N == TEXT("SecretFrameJambL")) { Comp->SetRelativeLocation(FVector(-614.f, 105.f, 133.f)); Comp->SetRelativeScale3D(FVector(0.30f, 0.12f, 2.66f)); }
            else if (N == TEXT("SecretFrameJambR")) { Comp->SetRelativeLocation(FVector(-614.f, -105.f, 133.f)); Comp->SetRelativeScale3D(FVector(0.30f, 0.12f, 2.66f)); }
            else if (N == TEXT("SecretFrameTop")) { Comp->SetRelativeLocation(FVector(-614.f, 0.f, 273.f)); Comp->SetRelativeScale3D(FVector(0.30f, 2.22f, 0.14f)); }
            else if (N == TEXT("SecretFrameRimL")) { Comp->SetRelativeLocation(FVector(-625.f, 101.f, 133.25f)); Comp->SetRelativeScale3D(FVector(0.06f, 0.05f, 2.665f)); }
            else if (N == TEXT("SecretFrameRimR")) { Comp->SetRelativeLocation(FVector(-625.f, -101.f, 133.25f)); Comp->SetRelativeScale3D(FVector(0.06f, 0.05f, 2.665f)); }
            else if (N == TEXT("SecretFrameRimTop")) { Comp->SetRelativeLocation(FVector(-625.f, 0.f, 269.f)); Comp->SetRelativeScale3D(FVector(0.06f, 2.08f, 0.05f)); }
        }
    }
    if (SecretKeyholePlaque)
    {
        if (UStaticMesh* HandleSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/SM_MedievalDoorHandle.SM_MedievalDoorHandle")))
        {
            SecretKeyholePlaque->SetStaticMesh(HandleSM);
        }
        SecretKeyholePlaque->SetRelativeLocation(FVector(9.6f, 180.f, -24.f));
        SecretKeyholePlaque->SetRelativeRotation(FRotator::ZeroRotator);
        SecretKeyholePlaque->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.0f));
    }
    // Sync softened Mortal Shell lights & bounded local PostProcess on previously serialized L_Prototype instances
    if (SecretPortalLight)
    {
        SecretPortalLight->SetIntensityUnits(ELightUnits::Candelas);
        SecretPortalLight->SetUseInverseSquaredFalloff(true);
        SecretPortalLight->SetLightColor(FLinearColor(1.0f, 0.83f, 0.66f));
        SecretPortalLight->SetIntensity(24.f);
        SecretPortalLight->SetSourceRadius(20.0f);
        SecretPortalLight->SetSoftSourceRadius(14.0f);
        SecretPortalLight->SetIndirectLightingIntensity(1.85f);
    }
    if (EasterLightMain)
    {
        EasterLightMain->SetIntensityUnits(ELightUnits::Candelas);
        EasterLightMain->SetUseInverseSquaredFalloff(true);
        EasterLightMain->SetLightColor(FLinearColor(1.0f, 0.80f, 0.56f));
        EasterLightMain->SetIntensity(39.f);
        EasterLightMain->SetSourceRadius(18.f);
        EasterLightMain->SetSoftSourceRadius(13.f);
        EasterLightMain->SetIndirectLightingIntensity(1.75f);
    }
    if (EasterLightAccent)
    {
        EasterLightAccent->SetIntensityUnits(ELightUnits::Candelas);
        EasterLightAccent->SetUseInverseSquaredFalloff(true);
        EasterLightAccent->SetLightColor(FLinearColor(1.0f, 0.72f, 0.46f));
        EasterLightAccent->SetIntensity(27.f);
        EasterLightAccent->SetSourceRadius(18.f);
        EasterLightAccent->SetSoftSourceRadius(12.f);
        EasterLightAccent->SetIndirectLightingIntensity(1.70f);
    }
    if (CavePostProcessBounds)
    {
        CavePostProcessBounds->SetRelativeLocation(FVector(140.f, 0.f, 175.f));
        CavePostProcessBounds->SetBoxExtent(FVector(1620.f, 560.f, 240.f));
        CavePostProcessBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    if (CavePostProcess)
    {
        CavePostProcess->bUnbound = false;
        CavePostProcess->bEnabled = true;
        CavePostProcess->Priority = 5.0f;
        CavePostProcess->BlendRadius = 240.f;
        CavePostProcess->BlendWeight = 1.0f;
        FPostProcessSettings& PP = CavePostProcess->Settings;
        PP.bOverride_Sharpen = true; PP.Sharpen = 0.20f;
        PP.bOverride_VignetteIntensity = true; PP.VignetteIntensity = 0.30f;
        PP.bOverride_FilmGrainIntensity = true; PP.FilmGrainIntensity = 0.12f;
        PP.bOverride_SceneFringeIntensity = true; PP.SceneFringeIntensity = 0.0f;
        PP.bOverride_BloomIntensity = true; PP.BloomIntensity = 0.22f;
        PP.bOverride_BloomThreshold = true; PP.BloomThreshold = 1.35f;
        PP.bOverride_AmbientOcclusionIntensity = true; PP.AmbientOcclusionIntensity = 0.38f;
        PP.bOverride_AmbientOcclusionRadius = true; PP.AmbientOcclusionRadius = 120.f;
        PP.bOverride_AmbientOcclusionPower = true; PP.AmbientOcclusionPower = 1.35f;
        PP.bOverride_WhiteTemp = true; PP.WhiteTemp = 5350.f;
        PP.bOverride_WhiteTint = true; PP.WhiteTint = 0.01f;
        PP.bOverride_ColorSaturation = true; PP.ColorSaturation = FVector4(0.78f, 0.78f, 0.78f, 1.0f);
        PP.bOverride_ColorContrast = true; PP.ColorContrast = FVector4(0.98f, 0.98f, 0.98f, 1.0f);
        PP.bOverride_ColorGamma = true; PP.ColorGamma = FVector4(1.01f, 1.02f, 1.04f, 1.0f);
        PP.bOverride_ColorGainShadows = true; PP.ColorGainShadows = FVector4(0.94f, 0.97f, 1.05f, 1.0f);
        PP.bOverride_ColorOffsetShadows = true; PP.ColorOffsetShadows = FVector4(0.010f, 0.012f, 0.017f, 0.0f);
        PP.bOverride_FilmSlope = true; PP.FilmSlope = 0.84f;
        PP.bOverride_FilmToe = true; PP.FilmToe = 0.36f;
        PP.bOverride_FilmShoulder = true; PP.FilmShoulder = 0.30f;
        PP.bOverride_AutoExposureBias = true; PP.AutoExposureBias = 0.65f;
    }
    if (TrophyDialogue)
    {
        TrophyDialogue->OnDialogueEvent.AddUniqueDynamic(this, &ARetroChamberColorPuzzle::OnTrophyDialogueEvent);
    }
    ApplyMaterials();
    CreateSecretRoomDecor();
    CreateInfernoVisuals();
    CreateBurnedBloodVisuals();
    ResetChamberPuzzle();
}

void ARetroChamberColorPuzzle::SetupTrophyDeityDialogue()
{
    if (!TrophyDialogue) return;
    TrophyDialogue->SpeakerName = FText::FromString(TEXT("ЗОЛОТОЙ ЗАМОК ВСЕДЕРЖИТЕЛЬ"));
    TrophyDialogue->InteractionPrompt = FText::FromString(TEXT("[E] Вознести молитву Золотому Замку"));
    TrophyDialogue->StartNodeIndex = 0;
    TrophyDialogue->RepeatNodeIndex = 4;
    TrophyDialogue->Nodes.Empty();

    auto AddNode = [&](const TCHAR* Line, std::initializer_list<std::tuple<const TCHAR*, int32, FName>> ChoiceDefs)
    {
        FRetroDialogueNode Node;
        Node.Line = FText::FromString(Line);
        for (const auto& Def : ChoiceDefs)
        {
            FRetroDialogueChoice C;
            C.Label = FText::FromString(std::get<0>(Def));
            C.NextNodeIndex = std::get<1>(Def);
            C.EventTag = std::get<2>(Def);
            Node.Choices.Add(C);
        }
        TrophyDialogue->Nodes.Add(Node);
    };

    // 0: Intro
    AddNode(
        TEXT("Смертный... Ты сокрушил мою бренную бронзовую оболочку и теперь стоишь пред ликом Вечного Золотого Замка. Преклони колени и молви, зачем пришёл."),
        {
            { TEXT("О великий Замок! Даруй мне благословение на путь сквозь туман."), 1, TEXT("DeityBlessing") },
            { TEXT("О всевидящий! Поведай тайну лесной тропы и того, что ждёт впереди."), 2, NAME_None },
            { TEXT("Ты великолепен. Можно я просто повосхищаюсь твоим сиянием?"), 3, NAME_None },
        }
    );
    // 1: Blessing
    AddNode(
        TEXT("Я благословляю тебя, Игорь! Отныне ни одна кривая дверь не посмеет заскрипеть пред тобой, а злые духи тумана позавидуют твоему вкусу. Ступай с гордой осанкой."),
        {
            { TEXT("Благодарю тебя, о лучезарный!"), INDEX_NONE, NAME_None },
        }
    );
    // 2: Prophecy
    AddNode(
        TEXT("Слушай же пророчество: на тропе встретишь ты спорщиков, дуэлянта, странный эксперимент, турник, тир и студию битов. А в конце — замок злого Егора и сломанный клапан старика. Не сходи с фонарей!"),
        {
            { TEXT("Внемлю тебе, великий оракул. Иду вершить судьбу!"), INDEX_NONE, NAME_None },
        }
    );
    // 3: Praise / Forbidden button warning
    AddNode(
        TEXT("Наконец-то смертный с хорошим зрением! Даже после кончины я остаюсь самой стильной железякой в этой пещере. Только, ради святой бронзы, НЕ НАЖИМАЙ розовую кнопку напротив — она не для смертных!"),
        {
            { TEXT("Обещаю не трогать... наверное, повелитель!"), INDEX_NONE, NAME_None },
        }
    );
    // 4: Repeat
    AddNode(
        TEXT("Снова явился пред моим сияющим ликом, смертный? Чего жаждет твоя душа на сей раз?"),
        {
            { TEXT("Благослови меня снова, о Золотой!"), 1, TEXT("DeityBlessing") },
            { TEXT("Напомни своё великое пророчество о тропе."), 2, NAME_None },
            { TEXT("Просто пришёл полюбоваться твоим божественным блеском."), 3, NAME_None },
        }
    );
    // 5: Wrathful Cursed Inferno node
    AddNode(
        TEXT("ТЫ РАЗБУДИЛ ДРЕВНИЙ ОГОНЬ, БЕЗУМЕЦ!! СМОТРИ, ЧТО ТЫ НАТВОРИЛ — У МЕНЯ ГЛАЗА ЗАКАТИЛИСЬ, КАРТИНЫ ПЫЛАЮТ, ПОЗОЛОТА ТЕЧЁТ!! ПРОКЛИНАЮ ТЕБЯ, ИГОРЬ!!"),
        {
            { TEXT("О великий Замок, пощади! Сейчас потушу!"), INDEX_NONE, NAME_None },
            { TEXT("Да ладно тебе, уютненько же, тепло!"), INDEX_NONE, NAME_None },
        }
    );
    // 6: Burned & Bloody Aftermath node
    AddNode(
        TEXT("...ты ушёл... и оставил нас гореть... Огонь погас, но пепел и кровь остались навсегда... И посмотри на дверь, Игорь... твой бронзовый страж пытался выползти..."),
        {
            { TEXT("Мне... мне пора уходить отсюда..."), INDEX_NONE, NAME_None },
        }
    );
}

void ARetroChamberColorPuzzle::OnTrophyDialogueEvent(FName EventTag)
{
    if (EventTag == TEXT("DeityBlessing"))
    {
        TrophyBlessingFlash = 1.6f;
        if (KeyPickupSound)
        {
            UGameplayStatics::PlaySound2D(this, KeyPickupSound, 0.90f * FRetroUserSettings::Get().GetEffectiveSfxVolume(), 1.25f);
        }
    }
}

void ARetroChamberColorPuzzle::ApplyMaterials()
{
    UMaterialInterface* StoneMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/Materials/M_V2_MossStone.M_V2_MossStone"));
    UMaterialInterface* IronMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/Materials/M_Iron.M_Iron"));
    UMaterialInterface* ForgedIronMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/Materials/M_PadlockShackle.M_PadlockShackle"));
    UMaterialInterface* BrassMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/Materials/M_PadlockBrass.M_PadlockBrass"));
    UMaterialInterface* OakMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/Materials/M_V2_CarvedOak.M_V2_CarvedOak"));
    UMaterialInterface* GoldMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/Materials/M_V2_TarnishedGold.M_V2_TarnishedGold"));
    UMaterialInterface* PaperMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/Materials/M_Paper.M_Paper"));

    UMaterialInterface* ScreenBaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_ColorScreen.M_ColorScreen"));
    UMaterialInterface* RetroBtnMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_RetroButton.M_RetroButton"));
    UMaterialInterface* BeamMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_KeyBeam.M_KeyBeam"));
    UMaterialInterface* RingMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_KeyRing.M_KeyRing"));
    UMaterialInterface* GoldLootMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_GoldLoot.M_GoldLoot"));
    UMaterialInterface* TrophyFaceMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_TrophyPadlockFace.M_TrophyPadlockFace"));
    UMaterialInterface* FrameMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_EasterFrame.M_EasterFrame"));
    UMaterialInterface* FrameMat0 = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_EasterFrame_0.M_EasterFrame_0"));
    UMaterialInterface* FrameMat1 = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_EasterFrame_1.M_EasterFrame_1"));
    UMaterialInterface* FrameMat2 = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_EasterFrame_2.M_EasterFrame_2"));
    UMaterialInterface* BookCoverMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_RetroBookCover.M_RetroBookCover"));
    UMaterialInterface* BookLeatherMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_RetroBookLeather.M_RetroBookLeather"));
    UMaterialInterface* BookPagesMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_RetroBookPages.M_RetroBookPages"));
    UMaterialInterface* VelvetMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_RetroVelvet.M_RetroVelvet"));
    UMaterialInterface* KeyholeMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_RetroKeyholePlate.M_RetroKeyholePlate"));
    UMaterialInterface* KeyholeVoidMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_KeyholeVoid.M_KeyholeVoid"));
    UMaterialInterface* DoorWoodMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_SecretDoorWood.M_SecretDoorWood"));
    UMaterialInterface* DoorIronMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_SecretDoorIron.M_SecretDoorIron"));
    UMaterialInterface* FrameOakMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_SecretFrameOak.M_SecretFrameOak"));
    UMaterialInterface* PortalStoneMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_SecretPortalStone.M_SecretPortalStone"));

    UMaterialInterface* ButtonMatToUse = RetroBtnMat ? RetroBtnMat : ScreenBaseMat;
    UMaterialInterface* AnyIron = ForgedIronMat ? ForgedIronMat : IronMat;
    UMaterialInterface* AnyBrass = BrassMat ? BrassMat : GoldMat;
    UMaterialInterface* AnyGold = GoldLootMat ? GoldLootMat : GoldMat;

    // 1. Populate dynamic button MIDs in fixed 0=Blue, 1=Red, 2=Green order
    ButtonMIDs.Empty();
    for (int32 i = 0; i < 3; ++i)
    {
        if (ButtonMeshes.IsValidIndex(i) && ButtonMeshes[i] && ButtonMatToUse)
        {
            ButtonMeshes[i]->SetMaterial(0, ButtonMatToUse);
            UMaterialInstanceDynamic* MID = ButtonMeshes[i]->CreateDynamicMaterialInstance(0, ButtonMatToUse);
            const FLinearColor Col = ColorToLinear(static_cast<ERetroPuzzleColor>(i));
            MID->SetVectorParameterValue(TEXT("ScreenColor"), Col);
            MID->SetScalarParameterValue(TEXT("ScreenGlow"), 0.55f);
            ButtonMIDs.Add(MID);
        }
    }

    // 2. Assign materials across ALL live StaticMeshComponents (avoids stale serialized TArray gaps in L_Prototype)
    TrophyFaceMID = nullptr;
    EasterButtonMID = nullptr;
    EasterFrameMIDs.Init(nullptr, 3);
    TArray<UStaticMeshComponent*> AllMeshes;
    GetComponents<UStaticMeshComponent>(AllMeshes);
    for (UStaticMeshComponent* Comp : AllMeshes)
    {
        if (!Comp) continue;
        const FString N = Comp->GetName();

        if (Comp == ScreenFrame)
        {
            if (Comp->GetNumMaterials() >= 3)
            {
                if (DoorWoodMat || OakMat) Comp->SetMaterial(0, DoorWoodMat ? DoorWoodMat : OakMat);
                if (DoorIronMat || AnyIron) Comp->SetMaterial(1, DoorIronMat ? DoorIronMat : AnyIron);
                if (AnyBrass) Comp->SetMaterial(2, AnyBrass);
            }
            else if (DoorIronMat || AnyIron)
            {
                Comp->SetMaterial(0, DoorIronMat ? DoorIronMat : AnyIron);
            }
        }
        else if (N.StartsWith(TEXT("ScreenBrass")))
        {
            if (AnyBrass) Comp->SetMaterial(0, AnyBrass);
        }
        else if (N.StartsWith(TEXT("ScreenIron")) || N.StartsWith(TEXT("ScreenBoss")))
        {
            if (AnyIron) Comp->SetMaterial(0, AnyIron);
        }
        else if (Comp == ScreenFace)
        {
            if (ScreenBaseMat)
            {
                Comp->SetMaterial(0, ScreenBaseMat);
                ScreenMID = Comp->CreateDynamicMaterialInstance(0, ScreenBaseMat);
            }
        }
        else if (N.StartsWith(TEXT("Pedestal_")) || N.StartsWith(TEXT("PedBase_")))
        {
            if (StoneMat) Comp->SetMaterial(0, StoneMat);
        }
        else if (N.StartsWith(TEXT("PedestalTrim_")) || N.StartsWith(TEXT("PedCollar_")))
        {
            if (AnyIron) Comp->SetMaterial(0, AnyIron);
        }
        else if (N.StartsWith(TEXT("PedBrassLip_")))
        {
            if (AnyBrass) Comp->SetMaterial(0, AnyBrass);
        }
        else if (Comp == KeyMesh)
        {
            if (GoldLootMat) Comp->SetMaterial(0, GoldLootMat);
        }
        else if (Comp == KeyRingMesh)
        {
            if (RingMat || BeamMat) Comp->SetMaterial(0, RingMat ? RingMat : BeamMat);
        }
        else if (Comp == KeyBeamMesh)
        {
            if (BeamMat) Comp->SetMaterial(0, BeamMat);
        }
        else if (Comp == SecretDoorPanel)
        {
            if (Comp->GetNumMaterials() >= 3)
            {
                if (DoorWoodMat || OakMat) Comp->SetMaterial(0, DoorWoodMat ? DoorWoodMat : OakMat);
                if (DoorIronMat || AnyIron) Comp->SetMaterial(1, DoorIronMat ? DoorIronMat : AnyIron);
                if (AnyBrass) Comp->SetMaterial(2, AnyBrass);
            }
            else if (DoorWoodMat || OakMat)
            {
                Comp->SetMaterial(0, DoorWoodMat ? DoorWoodMat : OakMat);
            }
        }
        else if (N.StartsWith(TEXT("SecretFrame")) && !N.StartsWith(TEXT("SecretFrameRim")))
        {
            if (FrameOakMat || DoorWoodMat || OakMat) Comp->SetMaterial(0, FrameOakMat ? FrameOakMat : (DoorWoodMat ? DoorWoodMat : OakMat));
        }
        else if (Comp == SecretKeyholePlaque)
        {
            if (Comp->GetNumMaterials() >= 3)
            {
                if (DoorIronMat || AnyIron) Comp->SetMaterial(0, DoorIronMat ? DoorIronMat : AnyIron);
                if (AnyBrass) Comp->SetMaterial(1, AnyBrass);
                if (KeyholeVoidMat || DoorIronMat || AnyIron) Comp->SetMaterial(2, KeyholeVoidMat ? KeyholeVoidMat : (DoorIronMat ? DoorIronMat : AnyIron));
            }
            else if (KeyholeMat || DoorIronMat || AnyIron)
            {
                Comp->SetMaterial(0, KeyholeMat ? KeyholeMat : (DoorIronMat ? DoorIronMat : AnyIron));
            }
        }
        else if (N.StartsWith(TEXT("SecretPortalClamp")) || N.StartsWith(TEXT("SecretFrameRim")))
        {
            if (DoorIronMat || AnyIron) Comp->SetMaterial(0, DoorIronMat ? DoorIronMat : AnyIron);
        }
        else if (Comp == SecretPortalLantern)
        {
            // Keep SM_MedievalLantern's own M_Iron cage and animated glowing M_Flame core materials intact
            continue;
        }
        else if (N.StartsWith(TEXT("SecretPortal")))
        {
            if (PortalStoneMat || StoneMat) Comp->SetMaterial(0, PortalStoneMat ? PortalStoneMat : StoneMat);
        }
        else if (Comp == TrophyPadlockMesh)
        {
            const int32 NumMats = Comp->GetNumMaterials();
            for (int32 idx = 0; idx < NumMats; ++idx)
            {
                if (idx == 0 && TrophyFaceMat)
                {
                    Comp->SetMaterial(0, TrophyFaceMat);
                    TrophyFaceMID = Comp->CreateDynamicMaterialInstance(0, TrophyFaceMat);
                    if (TrophyFaceMID)
                    {
                        TrophyFaceMID->SetScalarParameterValue(TEXT("TileOffsetU"), 0.f);
                        TrophyFaceMID->SetScalarParameterValue(TEXT("TileOffsetV"), 0.f);
                        TrophyFaceMID->SetScalarParameterValue(TEXT("CurseGlow"), 0.f);
                    }
                }
                else if (AnyGold)
                {
                    Comp->SetMaterial(idx, AnyGold);
                }
            }
        }
        else if (Comp == EasterButtonMesh)
        {
            if (ButtonMatToUse)
            {
                Comp->SetMaterial(0, ButtonMatToUse);
                EasterButtonMID = Comp->CreateDynamicMaterialInstance(0, ButtonMatToUse);
                if (EasterButtonMID)
                {
                    EasterButtonMID->SetVectorParameterValue(TEXT("ScreenColor"), FLinearColor(0.88f, 0.18f, 0.72f));
                    EasterButtonMID->SetScalarParameterValue(TEXT("ScreenGlow"), 1.65f);
                }
            }
        }
        else if (Comp == EasterDiaryMesh)
        {
            if (BookCoverMat || BookLeatherMat || OakMat)
                Comp->SetMaterial(0, BookCoverMat ? BookCoverMat : (BookLeatherMat ? BookLeatherMat : OakMat));
        }
        else if (N.StartsWith(TEXT("EasterBook")))
        {
            if (N.Contains(TEXT("Pages")) && (BookPagesMat || PaperMat))
                Comp->SetMaterial(0, BookPagesMat ? BookPagesMat : PaperMat);
            else if ((N.Contains(TEXT("Rib")) || N.Contains(TEXT("Clasp")) || N.Contains(TEXT("Corner"))) && AnyBrass)
                Comp->SetMaterial(0, AnyBrass);
            else if (N.Contains(TEXT("Ribbon")) && (VelvetMat || OakMat))
                Comp->SetMaterial(0, VelvetMat ? VelvetMat : OakMat);
            else if (BookLeatherMat || OakMat)
                Comp->SetMaterial(0, BookLeatherMat ? BookLeatherMat : OakMat);
        }
        else if (N.StartsWith(TEXT("Easter")))
        {
            if (N.Contains(TEXT("Band")) || N.Contains(TEXT("Pillar")) || N.Contains(TEXT("Collar")) || N.Contains(TEXT("BtnTrim")))
            {
                if (AnyIron) Comp->SetMaterial(0, AnyIron);
            }
            else if (N.Contains(TEXT("TrophyCore")) || N.Contains(TEXT("DiaryDesk")))
            {
                if (OakMat) Comp->SetMaterial(0, OakMat);
            }
            else if (N.Contains(TEXT("TrophyCushion")))
            {
                if (VelvetMat || OakMat) Comp->SetMaterial(0, VelvetMat ? VelvetMat : OakMat);
            }
            else if (N.Contains(TEXT("TrophyStud")))
            {
                if (AnyGold) Comp->SetMaterial(0, AnyGold);
            }
            else if (N.Contains(TEXT("TrophyTrim")) || N.Contains(TEXT("FrameBorder")) || N.Contains(TEXT("BtnBrass")) || N.Contains(TEXT("DiaryLedge")))
            {
                if (AnyBrass) Comp->SetMaterial(0, AnyBrass);
            }
            else if (N.Contains(TEXT("FrameCanvas")))
            {
                int32 FrameIdx = INDEX_NONE;
                UMaterialInterface* ChosenFrame = FrameMat ? FrameMat : PaperMat;
                if (N == TEXT("EasterFrameCanvas_0") && FrameMat0) { ChosenFrame = FrameMat0; FrameIdx = 0; }
                else if (N == TEXT("EasterFrameCanvas_1") && FrameMat1) { ChosenFrame = FrameMat1; FrameIdx = 1; }
                else if (N == TEXT("EasterFrameCanvas_2") && FrameMat2) { ChosenFrame = FrameMat2; FrameIdx = 2; }
                if (ChosenFrame)
                {
                    Comp->SetMaterial(0, ChosenFrame);
                    if (FrameIdx >= 0 && FrameIdx < 3)
                    {
                        UMaterialInstanceDynamic* FMID = Comp->CreateDynamicMaterialInstance(0, ChosenFrame);
                        if (FMID)
                        {
                            FMID->SetScalarParameterValue(TEXT("TileOffsetU"), 0.f);
                            FMID->SetScalarParameterValue(TEXT("TileOffsetV"), 0.f);
                            FMID->SetScalarParameterValue(TEXT("CurseGlow"), 0.f);
                        }
                        EasterFrameMIDs[FrameIdx] = FMID;
                    }
                }
            }
            else if (StoneMat)
            {
                Comp->SetMaterial(0, StoneMat);
            }
        }
    }
}

FLinearColor ARetroChamberColorPuzzle::ColorToLinear(ERetroPuzzleColor Color)
{
    switch (Color)
    {
        case ERetroPuzzleColor::Blue:  return FLinearColor(0.12f, 0.36f, 0.90f);
        case ERetroPuzzleColor::Red:   return FLinearColor(0.90f, 0.16f, 0.10f);
        case ERetroPuzzleColor::Green: return FLinearColor(0.16f, 0.78f, 0.24f);
        default:                       return FLinearColor::White;
    }
}

FString ARetroChamberColorPuzzle::ColorToRussian(ERetroPuzzleColor Color)
{
    switch (Color)
    {
        case ERetroPuzzleColor::Blue:  return TEXT("СИНИЙ");
        case ERetroPuzzleColor::Red:   return TEXT("КРАСНЫЙ");
        case ERetroPuzzleColor::Green: return TEXT("ЗЕЛЁНЫЙ");
        default:                       return TEXT("ЦВЕТ");
    }
}

void ARetroChamberColorPuzzle::SetScreenColor(const FLinearColor& Color, float GlowStrength, float LightIntensity)
{
    if (ScreenMID)
    {
        ScreenMID->SetVectorParameterValue(TEXT("ScreenColor"), Color);
        ScreenMID->SetScalarParameterValue(TEXT("ScreenGlow"), GlowStrength);
    }
    if (ScreenLight)
    {
        ScreenLight->SetLightColor(Color);
        ScreenLight->SetIntensity(LightIntensity);
    }
}

void ARetroChamberColorPuzzle::GenerateSequence(int32 Length)
{
    CurrentSequence.Empty();
    Length = FMath::Clamp(Length, 2, 5);
    for (int32 i = 0; i < Length; ++i)
    {
        int32 Pick = FMath::RandRange(0, 2);
        // Avoid 3 identical colors in a row so sequences feel interesting and fair.
        if (i >= 2
            && static_cast<int32>(CurrentSequence[i - 1]) == Pick
            && static_cast<int32>(CurrentSequence[i - 2]) == Pick)
        {
            Pick = (Pick + FMath::RandRange(1, 2)) % 3;
        }
        CurrentSequence.Add(static_cast<ERetroPuzzleColor>(Pick));
    }
}

void ARetroChamberColorPuzzle::StartColorPuzzle()
{
    if (PuzzleState == ERetroColorPuzzleState::Solved) return;
    bSuppressScreenAfterSolve = false;
    CurrentRound = 1;
    InputIndex = 0;
    GenerateSequence(Round1Length);
    PuzzleState = ERetroColorPuzzleState::Extending;
    StateTimer = 0.f;
    CountdownStep = 0;
    CountdownStepElapsed = 0.f;
    if (auto* Dir = FindDirector())
    {
        Dir->Objective = TEXT("Запомни порядок цветов на экране и повтори на тумбах.");
        Dir->SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("Выдвигаю экран! Готовься..."), nullptr, 2.4f);
    }
}

void ARetroChamberColorPuzzle::ReplayCurrentSequence()
{
    if (PuzzleState == ERetroColorPuzzleState::Solved || PuzzleState == ERetroColorPuzzleState::Idle) return;
    InputIndex = 0;
    BeginCountdown();
}

void ARetroChamberColorPuzzle::BeginCountdown()
{
    PuzzleState = ERetroColorPuzzleState::Countdown;
    CountdownStep = 0;
    CountdownStepElapsed = 0.f;
    ApplyCountdownStepVisual(0);
}

void ARetroChamberColorPuzzle::ApplyCountdownStepVisual(int32 Step)
{
    static const float Pitches[4] = { 0.85f, 1.00f, 1.15f, 1.45f };
    static const FLinearColor Colors[4] = {
        FLinearColor(0.18f, 0.62f, 1.00f), // 3 - Blue
        FLinearColor(1.00f, 0.72f, 0.16f), // 2 - Amber
        FLinearColor(1.00f, 0.20f, 0.16f), // 1 - Red
        FLinearColor(0.18f, 1.00f, 0.36f)  // СТАРТ! - Green
    };
    const int32 Clamped = FMath::Clamp(Step, 0, 3);
    SetScreenColor(Colors[Clamped], 1.9f, 1.8f);
    if (ButtonSound)
    {
        UGameplayStatics::PlaySound2D(this, ButtonSound, 0.75f * FRetroUserSettings::Get().GetEffectiveSfxVolume(), Pitches[Clamped]);
    }
}

bool ARetroChamberColorPuzzle::GetCountdownVisual(FString& OutText, float& OutProgress, FLinearColor& OutColor) const
{
    if (PuzzleState != ERetroColorPuzzleState::Countdown || CountdownStep < 0 || CountdownStep > 3)
    {
        return false;
    }
    static const TCHAR* Labels[4] = { TEXT("3"), TEXT("2"), TEXT("1"), TEXT("СТАРТ!") };
    static const FLinearColor Colors[4] = {
        FLinearColor(0.28f, 0.72f, 1.00f, 1.f),
        FLinearColor(1.00f, 0.82f, 0.24f, 1.f),
        FLinearColor(1.00f, 0.26f, 0.20f, 1.f),
        FLinearColor(0.24f, 1.00f, 0.42f, 1.f)
    };
    OutText = Labels[CountdownStep];
    OutProgress = FMath::Clamp(CountdownStepElapsed / kCountdownDurations[CountdownStep], 0.f, 1.f);
    OutColor = Colors[CountdownStep];
    return true;
}

void ARetroChamberColorPuzzle::BeginSequencePlayback()
{
    PuzzleState = ERetroColorPuzzleState::ShowingSequence;
    PlaybackIndex = 0;
    bShowingGap = false;
    StateTimer = StepLitDuration;
    if (CurrentSequence.IsValidIndex(0))
    {
        PlayColorCue(CurrentSequence[0]);
    }
}

void ARetroChamberColorPuzzle::PlayColorCue(ERetroPuzzleColor Color)
{
    const FLinearColor Lin = ColorToLinear(Color);
    SetScreenColor(Lin, 2.4f, 2.2f);
    const int32 BtnIdx = static_cast<int32>(Color);
    if (ButtonMIDs.IsValidIndex(BtnIdx) && ButtonMIDs[BtnIdx])
    {
        ButtonMIDs[BtnIdx]->SetScalarParameterValue(TEXT("ScreenGlow"), 2.2f);
    }

    USoundBase* Clip = nullptr;
    switch (Color)
    {
        case ERetroPuzzleColor::Blue:  Clip = VoiceColorBlue; break;
        case ERetroPuzzleColor::Red:   Clip = VoiceColorRed; break;
        case ERetroPuzzleColor::Green: Clip = VoiceColorGreen; break;
    }

    if (auto* Dir = FindDirector())
    {
        Dir->SayBark(
            TEXT("ВОРЧЛИВЫЙ ЗАМОК"),
            FString::Printf(TEXT("Раунд %d/2 — %s! (%d/%d)"), CurrentRound, *ColorToRussian(Color), PlaybackIndex + 1, CurrentSequence.Num()),
            Clip,
            StepLitDuration + 0.2f
        );
    }
}

void ARetroChamberColorPuzzle::ForceMarkSolved(bool bKeepScreenRetracted)
{
    PuzzleState = ERetroColorPuzzleState::Solved;
    if (bKeepScreenRetracted)
    {
        bSuppressScreenAfterSolve = true;
        SetScreenColor(FLinearColor(0.18f, 0.16f, 0.14f), 0.15f, 0.f);
    }
    else
    {
        bSuppressScreenAfterSolve = false;
        ScreenExtendAlpha = 1.f;
        if (ScreenPivot) ScreenPivot->SetRelativeLocation(FVector(0.f, ScreenExtendedY, 232.f));
        SetScreenColor(FLinearColor(0.16f, 0.78f, 0.24f), 1.5f, 1.3f);
    }
}

void ARetroChamberColorPuzzle::SetKeyDropVisible(bool bVisible)
{
    if (!KeyDropRoot) return;
    KeyDropRoot->SetVisibility(bVisible, true);
    if (KeyMesh) KeyMesh->SetVisibility(bVisible);
    if (KeyBeamMesh) KeyBeamMesh->SetVisibility(bVisible);
    if (KeyRingMesh) KeyRingMesh->SetVisibility(bVisible);
    if (KeyLight) KeyLight->SetVisibility(bVisible);
}

void ARetroChamberColorPuzzle::SpawnDroppedKey(const FVector& WorldOrigin, const FVector& StartLoc)
{
    KeySpawnStartLoc = StartLoc;
    KeyBaseLocation = WorldOrigin;
    if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
    {
        if (FVector::Dist2D(Pawn->GetActorLocation(), KeyBaseLocation) < 120.f)
        {
            const float SideSign = (Pawn->GetActorLocation().Y >= 0.f) ? -1.f : 1.f;
            KeyBaseLocation = FVector(510.f, SideSign * 85.f, WorldOrigin.Z);
        }
    }
    KeyAnimTime = 0.f;
    bKeyAutoPickupArmed = false;
    bKeyDropped = true;
    bHasSecretKey = false;
    if (KeyDropRoot) KeyDropRoot->SetWorldLocation(KeySpawnStartLoc);
    SetKeyDropVisible(true);
}

void ARetroChamberColorPuzzle::PickupSecretKey(ARetroCharacter* Hero)
{
    if (!bKeyDropped || bHasSecretKey) return;
    bHasSecretKey = true;
    bKeyDropped = false;
    SetKeyDropVisible(false);
    if (Hero) Hero->PlayHandGesture(false);
    if (KeyPickupSound) UGameplayStatics::PlaySound2D(this, KeyPickupSound, 0.85f * FRetroUserSettings::Get().GetEffectiveSfxVolume());
    if (auto* Dir = FindDirector())
    {
        Dir->Objective = TEXT("Ключ подобран! Проверь дверь напротив выхода (или иди в лес).");
        Dir->SayBark(TEXT("КЛЮЧ ОТ ТАЙНИКА"), TEXT("Опа! Золотой ключ! Похоже, он от двери напротив выхода!"), nullptr, 4.5f);
    }
}

void ARetroChamberColorPuzzle::SetEasterDiaryOpen(bool bOpen)
{
    bEasterDiaryOpen = bOpen;
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        auto* Dir = FindDirector();
        const bool bOtherLock = Dir && (Dir->NoteOpen || Dir->IsDialogueOpen() || Dir->Dead || Dir->Finished);
        if (!bOtherLock)
        {
            PC->SetIgnoreMoveInput(bOpen);
            PC->SetIgnoreLookInput(bOpen);
        }
    }
}

void ARetroChamberColorPuzzle::CreateInfernoVisuals()
{
    if (InfernoFlameMeshes.Num() > 0) return;

    UStaticMesh* PlaneMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
    UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    UMaterialInterface* FireMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_EasterHellfire.M_EasterHellfire"));
    UMaterialInterface* EmberBaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_RetroButton.M_RetroButton"));
    if (!EmberBaseMat) EmberBaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_ColorScreen.M_ColorScreen"));

    if (!EasterFireLight)
    {
        EasterFireLight = NewObject<UPointLightComponent>(this, TEXT("EasterFireLight"));
        EasterFireLight->SetupAttachment(RootComponent);
        EasterFireLight->SetRelativeLocation(FVector(-1120.f, 0.f, 175.f));
        EasterFireLight->SetUseInverseSquaredFalloff(false);
        EasterFireLight->SetLightFalloffExponent(1.35f);
        EasterFireLight->SetLightColor(FLinearColor(1.0f, 0.30f, 0.05f));
        EasterFireLight->SetIntensity(0.f);
        EasterFireLight->SetAttenuationRadius(1150.f);
        EasterFireLight->SetCastShadows(false);
        EasterFireLight->SetVolumetricScatteringIntensity(0.f);
        EasterFireLight->RegisterComponent();
    }

    struct FFireClusterDef
    {
        FVector Pos;
        float WidthScale;
        float HeightScale;
        float Yaw;
    };
    const TArray<FFireClusterDef> Clusters = {
        // 4 corners around the Trophy Shrine plinth
        { FVector(-1045.f, -72.f, 65.f), 0.95f, 1.35f, 20.f },
        { FVector(-1045.f,  72.f, 65.f), 0.95f, 1.35f, -20.f },
        { FVector(-1195.f, -72.f, 75.f), 1.10f, 1.55f, 40.f },
        { FVector(-1195.f,  72.f, 75.f), 1.10f, 1.55f, -40.f },
        // 2 roaring tall plumes flanking behind the Golden Padlock (kept clear of its face)
        { FVector(-1225.f, -110.f, 118.f), 1.45f, 2.40f, 15.f },
        { FVector(-1225.f,  110.f, 118.f), 1.45f, 2.40f, -15.f },
        // West back wall fires between/outside the 3 paintings (low-mid so faces stay fully visible)
        { FVector(-1382.f, -315.f, 88.f), 1.15f, 1.80f, 5.f },
        { FVector(-1382.f, -112.f, 68.f), 0.92f, 1.35f, -10.f },
        { FVector(-1382.f,  112.f, 68.f), 0.92f, 1.35f, 10.f },
        { FVector(-1382.f,  315.f, 88.f), 1.15f, 1.80f, -5.f },
        // Low licks directly under the 3 paintings
        { FVector(-1385.f, -225.f, 48.f), 1.15f, 0.95f, 0.f },
        { FVector(-1385.f,    0.f, 48.f), 1.15f, 0.95f, 0.f },
        { FVector(-1385.f,  225.f, 48.f), 1.15f, 0.95f, 0.f },
        // North wall fires
        { FVector(-820.f,  330.f, 92.f), 1.30f, 1.85f, 0.f },
        { FVector(-1040.f, 330.f, 102.f), 1.40f, 2.05f, 12.f },
        { FVector(-1260.f, 330.f, 96.f), 1.35f, 1.95f, -12.f },
        // South wall fires
        { FVector(-820.f,  -330.f, 92.f), 1.30f, 1.85f, 0.f },
        { FVector(-1040.f, -330.f, 102.f), 1.40f, 2.05f, -12.f },
        { FVector(-1260.f, -330.f, 96.f), 1.35f, 1.95f, 12.f },
        // Around the cursed button pedestal & diary lectern
        { FVector(-960.f, -190.f, 68.f), 0.95f, 1.40f, 35.f },
        { FVector(-960.f,  190.f, 68.f), 0.95f, 1.40f, -35.f },
        // Flanking the doorway inside the secret room
        { FVector(-705.f, -155.f, 82.f), 1.10f, 1.65f, 25.f },
        { FVector(-705.f,  155.f, 82.f), 1.10f, 1.65f, -25.f },
    };

    if (PlaneMesh && FireMat)
    {
        for (int32 c = 0; c < Clusters.Num(); ++c)
        {
            const FFireClusterDef& Def = Clusters[c];
            for (int32 p = 0; p < 2; ++p)
            {
                const FName CompName(*FString::Printf(TEXT("InfernoFlame_%d_%d"), c, p));
                UStaticMeshComponent* Flame = NewObject<UStaticMeshComponent>(this, CompName);
                Flame->SetupAttachment(RootComponent);
                Flame->SetStaticMesh(PlaneMesh);
                Flame->SetRelativeLocation(Def.Pos);
                // Pitch 90 stands the XY plane upright; Roll 90 or Yaw adjusts orientation (verified in GPU preview)
                Flame->SetRelativeRotation(FRotator(0.f, Def.Yaw + p * 90.f, 90.f));
                const FVector BaseScale(Def.WidthScale, Def.HeightScale, 1.0f);
                Flame->SetRelativeScale3D(BaseScale);
                Flame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Flame->SetCastShadow(false);
                Flame->SetVisibility(false);
                UMaterialInstanceDynamic* FireMID = Flame->CreateDynamicMaterialInstance(0, FireMat);
                if (FireMID)
                {
                    FireMID->SetScalarParameterValue(TEXT("FirePhase"), c * 1.37f + p * 2.13f);
                }
                Flame->RegisterComponent();
                InfernoFlameMeshes.Add(Flame);
                InfernoFlameBaseLocs.Add(Def.Pos);
                InfernoFlameBaseScales.Add(BaseScale);
            }
        }
    }

    if (CubeMesh && EmberBaseMat)
    {
        UMaterialInstanceDynamic* EmberMID = UMaterialInstanceDynamic::Create(EmberBaseMat, this);
        if (EmberMID)
        {
            EmberMID->SetVectorParameterValue(TEXT("ScreenColor"), FLinearColor(1.0f, 0.42f, 0.06f));
            EmberMID->SetScalarParameterValue(TEXT("ScreenGlow"), 3.4f);
        }
        FRandomStream Rng(13379);
        for (int32 e = 0; e < 18; ++e)
        {
            const FVector Seed(
                Rng.FRandRange(-1375.f, -700.f),
                Rng.FRandRange(-320.f, 320.f),
                Rng.FRandRange(0.f, 315.f)
            );
            const FName CompName(*FString::Printf(TEXT("InfernoEmber_%d"), e));
            UStaticMeshComponent* Ember = NewObject<UStaticMeshComponent>(this, CompName);
            Ember->SetupAttachment(RootComponent);
            Ember->SetStaticMesh(CubeMesh);
            Ember->SetRelativeLocation(FVector(Seed.X, Seed.Y, 15.f + Seed.Z));
            const float Esc = Rng.FRandRange(0.032f, 0.058f);
            Ember->SetRelativeScale3D(FVector(Esc, Esc, Esc * 1.5f));
            Ember->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Ember->SetCastShadow(false);
            Ember->SetVisibility(false);
            if (EmberMID) Ember->SetMaterial(0, EmberMID);
            Ember->RegisterComponent();
            InfernoEmberMeshes.Add(Ember);
            InfernoEmberSeeds.Add(Seed);
        }
    }
}

void ARetroChamberColorPuzzle::CreateSecretRoomDecor()
{
    if (SecretRoomDecorMeshes.Num() > 0) return;
    UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* PlaneMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
    UStaticMesh* CeilLanternSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/SM_CeilingLantern.SM_CeilingLantern"));
    UStaticMesh* BrazierSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/SM_FloorBrazier.SM_FloorBrazier"));
    UStaticMesh* ChestSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/SM_IronChest.SM_IronChest"));
    UStaticMesh* BannerSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/SM_GothicBanner.SM_GothicBanner"));
    UStaticMesh* BarrelSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/SM_WoodenBarrel.SM_WoodenBarrel"));
    UStaticMesh* CrateSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/SM_DungeonCrate.SM_DungeonCrate"));

    UMaterialInterface* StoneMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_SecretPortalStone.M_SecretPortalStone"));
    UMaterialInterface* CarpetMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_AgedCarpet.M_AgedCarpet"));

    auto SpawnDecor = [&](const FName& Name, UStaticMesh* SM, const FVector& Loc, const FRotator& Rot, const FVector& Scale, bool bCastShadow = true, UMaterialInterface* MatOverride = nullptr, bool bCollision = false) -> UStaticMeshComponent*
    {
        if (!SM) return nullptr;
        UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, Name);
        Comp->SetupAttachment(RootComponent);
        Comp->SetStaticMesh(SM);
        Comp->SetRelativeLocationAndRotation(Loc, Rot);
        Comp->SetRelativeScale3D(Scale);
        if (bCollision)
        {
            Comp->SetCollisionProfileName(TEXT("BlockAll"));
        }
        else
        {
            Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
        Comp->SetCastShadow(bCastShadow);
        if (MatOverride) Comp->SetMaterial(0, MatOverride);
        Comp->RegisterComponent();
        SecretRoomDecorMeshes.Add(Comp);
        return Comp;
    };

    // Task 1: Visible light fixtures aligned directly with EasterLightMain & EasterLightAccent
    if (UStaticMeshComponent* L = SpawnDecor(TEXT("EasterDecor_CeilLantern"), CeilLanternSM, FVector(-940.f, 0.f, 355.f), FRotator::ZeroRotator, FVector(1.25f, 1.25f, 1.25f), false))
        SecretRoomFlameFixtures.Add(L);
    if (UStaticMeshComponent* B0 = SpawnDecor(TEXT("EasterDecor_BrazierL"), BrazierSM, FVector(-1335.f, -128.f, 0.f), FRotator::ZeroRotator, FVector(1.28f, 1.28f, 1.28f), false, nullptr, true))
        SecretRoomFlameFixtures.Add(B0);
    if (UStaticMeshComponent* B1 = SpawnDecor(TEXT("EasterDecor_BrazierR"), BrazierSM, FVector(-1335.f, 128.f, 0.f), FRotator::ZeroRotator, FVector(1.28f, 1.28f, 1.28f), false, nullptr, true))
        SecretRoomFlameFixtures.Add(B1);

    // Task 2: Continuous stone skirting baseboards, ceiling cornice & 4 corner pilasters (eliminates bare floor/wall seams)
    SpawnDecor(TEXT("EasterTrim_SkirtW"), CubeMesh, FVector(-1414.f, 0.f, 9.f), FRotator::ZeroRotator, FVector(0.12f, 7.20f, 0.18f), false, StoneMat);
    SpawnDecor(TEXT("EasterTrim_SkirtN"), CubeMesh, FVector(-1030.f, 354.f, 9.f), FRotator::ZeroRotator, FVector(7.80f, 0.12f, 0.18f), false, StoneMat);
    SpawnDecor(TEXT("EasterTrim_SkirtS"), CubeMesh, FVector(-1030.f, -354.f, 9.f), FRotator::ZeroRotator, FVector(7.80f, 0.12f, 0.18f), false, StoneMat);
    SpawnDecor(TEXT("EasterTrim_SkirtEN"), CubeMesh, FVector(-646.f, 236.f, 9.f), FRotator::ZeroRotator, FVector(0.12f, 2.48f, 0.18f), false, StoneMat);
    SpawnDecor(TEXT("EasterTrim_SkirtES"), CubeMesh, FVector(-646.f, -236.f, 9.f), FRotator::ZeroRotator, FVector(0.12f, 2.48f, 0.18f), false, StoneMat);

    SpawnDecor(TEXT("EasterTrim_CornW"), CubeMesh, FVector(-1414.f, 0.f, 333.f), FRotator::ZeroRotator, FVector(0.14f, 7.20f, 0.14f), false, StoneMat);
    SpawnDecor(TEXT("EasterTrim_CornN"), CubeMesh, FVector(-1030.f, 354.f, 333.f), FRotator::ZeroRotator, FVector(7.80f, 0.14f, 0.14f), false, StoneMat);
    SpawnDecor(TEXT("EasterTrim_CornS"), CubeMesh, FVector(-1030.f, -354.f, 333.f), FRotator::ZeroRotator, FVector(7.80f, 0.14f, 0.14f), false, StoneMat);
    SpawnDecor(TEXT("EasterTrim_CornE"), CubeMesh, FVector(-646.f, 0.f, 333.f), FRotator::ZeroRotator, FVector(0.14f, 7.20f, 0.14f), false, StoneMat);

    SpawnDecor(TEXT("EasterTrim_PilasterNW"), CubeMesh, FVector(-1412.f, 352.f, 170.f), FRotator::ZeroRotator, FVector(0.24f, 0.24f, 3.40f), false, StoneMat);
    SpawnDecor(TEXT("EasterTrim_PilasterSW"), CubeMesh, FVector(-1412.f, -352.f, 170.f), FRotator::ZeroRotator, FVector(0.24f, 0.24f, 3.40f), false, StoneMat);
    SpawnDecor(TEXT("EasterTrim_PilasterNE"), CubeMesh, FVector(-648.f, 352.f, 170.f), FRotator::ZeroRotator, FVector(0.24f, 0.24f, 3.40f), false, StoneMat);
    SpawnDecor(TEXT("EasterTrim_PilasterSE"), CubeMesh, FVector(-648.f, -352.f, 170.f), FRotator::ZeroRotator, FVector(0.24f, 0.24f, 3.40f), false, StoneMat);

    // Task 3: Secret Room furniture & woven crimson carpet runner
    SpawnDecor(TEXT("EasterDecor_ChestSW"), ChestSM, FVector(-1335.f, -275.f, 0.f), FRotator(0.f, 35.f, 0.f), FVector(1.40f, 1.40f, 1.40f), true, nullptr, true);
    SpawnDecor(TEXT("EasterDecor_ChestNW"), ChestSM, FVector(-1335.f, 275.f, 0.f), FRotator(0.f, -35.f, 0.f), FVector(1.40f, 1.40f, 1.40f), true, nullptr, true);
    SpawnDecor(TEXT("EasterDecor_BannerN"), BannerSM, FVector(-1120.f, 354.f, 282.f), FRotator(0.f, -90.f, 0.f), FVector(1.30f, 1.30f, 1.30f));
    SpawnDecor(TEXT("EasterDecor_BannerS"), BannerSM, FVector(-1120.f, -354.f, 282.f), FRotator(0.f, 90.f, 0.f), FVector(1.30f, 1.30f, 1.30f));
    SpawnDecor(TEXT("EasterDecor_BarrelSE"), BarrelSM, FVector(-725.f, -280.f, 0.f), FRotator::ZeroRotator, FVector(1.32f, 1.32f, 1.32f), true, nullptr, true);
    SpawnDecor(TEXT("EasterDecor_CrateNE"), CrateSM, FVector(-725.f, 280.f, 0.f), FRotator(0.f, 18.f, 0.f), FVector(1.32f, 1.32f, 1.32f), true, nullptr, true);
    SpawnDecor(TEXT("EasterDecor_Carpet"), PlaneMesh, FVector(-842.f, 0.f, 0.55f), FRotator::ZeroRotator, FVector(3.85f, 1.30f, 1.f), false, CarpetMat);
}

void ARetroChamberColorPuzzle::CreateBurnedBloodVisuals()
{
    if (BurnedBloodMeshes.Num() > 0) return;
    UStaticMesh* PlaneMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
    UMaterialInterface* PuddleMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/Duel/M_BloodPuddle.M_BloodPuddle"));
    UMaterialInterface* WallMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_BloodWallSplatter.M_BloodWallSplatter"));
    if (!PlaneMesh) return;

    auto SpawnDecalPlane = [&](const FName& Name, UMaterialInterface* Mat, const FVector& Loc, const FRotator& Rot, const FVector& Scale)
    {
        if (!Mat) return;
        UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, Name);
        Comp->SetupAttachment(RootComponent);
        Comp->SetStaticMesh(PlaneMesh);
        Comp->SetRelativeLocationAndRotation(Loc, Rot);
        Comp->SetRelativeScale3D(Scale);
        Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Comp->SetCastShadow(false);
        Comp->SetMaterial(0, Mat);
        Comp->SetVisibility(false);
        Comp->RegisterComponent();
        BurnedBloodMeshes.Add(Comp);
    };

    // 8 floor blood pools across the Secret Room
    SpawnDecalPlane(TEXT("BurnedBloodFloor_0"), PuddleMat, FVector(-1010.f, -25.f, 0.90f), FRotator(0.f, 15.f, 0.f), FVector(1.30f, 1.15f, 1.f));
    SpawnDecalPlane(TEXT("BurnedBloodFloor_1"), PuddleMat, FVector(-1120.f, -110.f, 0.90f), FRotator(0.f, 80.f, 0.f), FVector(1.05f, 0.95f, 1.f));
    SpawnDecalPlane(TEXT("BurnedBloodFloor_2"), PuddleMat, FVector(-1120.f, 110.f, 0.90f), FRotator(0.f, -45.f, 0.f), FVector(1.10f, 1.00f, 1.f));
    SpawnDecalPlane(TEXT("BurnedBloodFloor_3"), PuddleMat, FVector(-1350.f, -220.f, 0.90f), FRotator(0.f, 25.f, 0.f), FVector(1.05f, 1.05f, 1.f));
    SpawnDecalPlane(TEXT("BurnedBloodFloor_4"), PuddleMat, FVector(-1350.f, 0.f, 0.90f), FRotator(0.f, -15.f, 0.f), FVector(1.25f, 1.10f, 1.f));
    SpawnDecalPlane(TEXT("BurnedBloodFloor_5"), PuddleMat, FVector(-1350.f, 220.f, 0.90f), FRotator(0.f, 60.f, 0.f), FVector(1.05f, 1.05f, 1.f));
    SpawnDecalPlane(TEXT("BurnedBloodFloor_6"), PuddleMat, FVector(-940.f, -175.f, 0.90f), FRotator(0.f, 110.f, 0.f), FVector(0.95f, 0.85f, 1.f));
    SpawnDecalPlane(TEXT("BurnedBloodFloor_7"), PuddleMat, FVector(-760.f, 20.f, 0.90f), FRotator(0.f, -70.f, 0.f), FVector(1.15f, 1.00f, 1.f));

    // 7 wall blood splatters with vertical drips running downward (Roll=90 matches verified M_EasterHellfire orientation)
    SpawnDecalPlane(TEXT("BurnedBloodWall_W0"), WallMat, FVector(-1415.5f, -225.f, 128.f), FRotator(0.f, 90.f, 90.f), FVector(1.20f, 1.15f, 1.f));
    SpawnDecalPlane(TEXT("BurnedBloodWall_W1"), WallMat, FVector(-1415.5f, 0.f, 128.f), FRotator(0.f, 90.f, 90.f), FVector(1.25f, 1.20f, 1.f));
    SpawnDecalPlane(TEXT("BurnedBloodWall_W2"), WallMat, FVector(-1415.5f, 225.f, 128.f), FRotator(0.f, 90.f, 90.f), FVector(1.20f, 1.15f, 1.f));
    SpawnDecalPlane(TEXT("BurnedBloodWall_N0"), WallMat, FVector(-920.f, 355.5f, 155.f), FRotator(0.f, 0.f, 90.f), FVector(1.35f, 1.40f, 1.f));
    SpawnDecalPlane(TEXT("BurnedBloodWall_N1"), WallMat, FVector(-1240.f, 355.5f, 155.f), FRotator(0.f, 0.f, 90.f), FVector(1.30f, 1.35f, 1.f));
    SpawnDecalPlane(TEXT("BurnedBloodWall_S0"), WallMat, FVector(-920.f, -355.5f, 155.f), FRotator(0.f, 180.f, 90.f), FVector(1.35f, 1.40f, 1.f));
    SpawnDecalPlane(TEXT("BurnedBloodWall_S1"), WallMat, FVector(-1240.f, -355.5f, 155.f), FRotator(0.f, 180.f, 90.f), FVector(1.30f, 1.35f, 1.f));
}

void ARetroChamberColorPuzzle::ApplySecretRoomBurnedAftermath()
{
    if (bSecretRoomBurnedOut) return;
    bSecretRoomBurnedOut = true;
    bEasterDiscoActive = false;
    InfernoAlpha = 0.f;
    CurseBarkCooldown = 0.f;

    for (UStaticMeshComponent* Flame : InfernoFlameMeshes)
    {
        if (Flame) Flame->SetVisibility(false);
    }
    for (UStaticMeshComponent* Ember : InfernoEmberMeshes)
    {
        if (Ember) Ember->SetVisibility(false);
    }

    UMaterialInterface* CharredStone = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_CharredStone.M_CharredStone"));
    UMaterialInterface* CharredWood = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_CharredWood.M_CharredWood"));
    UMaterialInterface* CharredGold = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_CharredGold.M_CharredGold"));
    UMaterialInterface* BurnedFace = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_TrophyPadlockFace_Burned.M_TrophyPadlockFace_Burned"));
    UMaterialInterface* BurnedArt0 = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_EasterFrame_0_Burned.M_EasterFrame_0_Burned"));
    UMaterialInterface* BurnedArt1 = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_EasterFrame_1_Burned.M_EasterFrame_1_Burned"));
    UMaterialInterface* BurnedArt2 = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_EasterFrame_2_Burned.M_EasterFrame_2_Burned"));

    TArray<UStaticMeshComponent*> AllMeshes;
    GetComponents<UStaticMeshComponent>(AllMeshes);
    for (UStaticMeshComponent* Comp : AllMeshes)
    {
        if (!Comp) continue;
        const FString N = Comp->GetName();

        if (Comp == TrophyPadlockMesh)
        {
            const int32 NumMats = Comp->GetNumMaterials();
            for (int32 idx = 0; idx < NumMats; ++idx)
            {
                if (idx == 0 && BurnedFace) Comp->SetMaterial(0, BurnedFace);
                else if (CharredGold) Comp->SetMaterial(idx, CharredGold);
            }
            Comp->SetRelativeLocation(FVector(-1120.f, 4.f, 132.f));
            Comp->SetRelativeRotation(FRotator(14.f, 168.f, -11.f));
        }
        else if (N == TEXT("EasterFrameCanvas_0") && BurnedArt0)
        {
            Comp->SetMaterial(0, BurnedArt0);
        }
        else if (N == TEXT("EasterFrameCanvas_1") && BurnedArt1)
        {
            Comp->SetMaterial(0, BurnedArt1);
        }
        else if (N == TEXT("EasterFrameCanvas_2") && BurnedArt2)
        {
            Comp->SetMaterial(0, BurnedArt2);
        }
        else if (Comp == EasterButtonMesh)
        {
            if (EasterButtonMID)
            {
                EasterButtonMID->SetVectorParameterValue(TEXT("ScreenColor"), FLinearColor(0.05f, 0.03f, 0.03f));
                EasterButtonMID->SetScalarParameterValue(TEXT("ScreenGlow"), 0.04f);
            }
        }
        else if (N == TEXT("EasterTrophyCore") || N == TEXT("EasterDiaryDesk") || Comp == EasterDiaryMesh || N.StartsWith(TEXT("EasterBook")) || N == TEXT("EasterTrophyCushion"))
        {
            if (CharredWood) Comp->SetMaterial(0, CharredWood);
        }
        else if (N.StartsWith(TEXT("EasterFrameBorder")) || N == TEXT("EasterTrophyTrim") || N.StartsWith(TEXT("EasterTrophyBand"))
              || N.StartsWith(TEXT("EasterTrophyPillar")) || N.StartsWith(TEXT("EasterTrophyStud"))
              || N == TEXT("EasterBtnCollar") || N == TEXT("EasterBtnBrass") || N == TEXT("EasterBtnTrim")
              || N == TEXT("EasterDiaryCollar") || N == TEXT("EasterDiaryLedge"))
        {
            if (CharredGold) Comp->SetMaterial(0, CharredGold);
        }
        else if (N == TEXT("EasterFloor") || N == TEXT("EasterCeil") || N.StartsWith(TEXT("EasterWall"))
              || N.StartsWith(TEXT("EasterTrophyStep")) || N == TEXT("EasterBtnBase") || N == TEXT("EasterBtnPedestal")
              || N == TEXT("EasterDiaryBase") || N == TEXT("EasterDiaryPedestal"))
        {
            if (CharredStone) Comp->SetMaterial(0, CharredStone);
        }
    }

    for (UStaticMeshComponent* FlameFix : SecretRoomFlameFixtures)
    {
        if (FlameFix && FlameFix->GetNumMaterials() >= 3 && CharredGold)
        {
            FlameFix->SetMaterial(2, CharredGold);
        }
    }
    for (UStaticMeshComponent* Decor : SecretRoomDecorMeshes)
    {
        if (!Decor) continue;
        const FString DN = Decor->GetName();
        if (DN.StartsWith(TEXT("EasterTrim_")))
        {
            if (CharredStone) Decor->SetMaterial(0, CharredStone);
        }
        else if (DN.Contains(TEXT("Carpet")) || DN.Contains(TEXT("Banner")))
        {
            if (CharredWood) Decor->SetMaterial(0, CharredWood);
        }
        else if (DN.Contains(TEXT("Chest")) || DN.Contains(TEXT("Barrel")) || DN.Contains(TEXT("Crate")))
        {
            if (CharredWood) Decor->SetMaterial(0, CharredWood);
            if (Decor->GetNumMaterials() >= 2 && CharredGold) Decor->SetMaterial(1, CharredGold);
        }
    }

    for (UStaticMeshComponent* BM : BurnedBloodMeshes)
    {
        if (BM) BM->SetVisibility(true);
    }

    if (EasterLightMain)
    {
        EasterLightMain->SetLightColor(FLinearColor(0.68f, 0.58f, 0.54f));
        EasterLightMain->SetIntensity(34.f);
    }
    if (EasterLightAccent)
    {
        EasterLightAccent->SetLightColor(FLinearColor(0.85f, 0.14f, 0.10f));
        EasterLightAccent->SetIntensity(24.f);
    }
    if (EasterFireLight)
    {
        EasterFireLight->SetLightColor(FLinearColor(0.75f, 0.16f, 0.08f));
        EasterFireLight->SetIntensity(2.2f);
    }
}

void ARetroChamberColorPuzzle::ApplyEyeRollAndCurseMaterials(int32 RollFrame, float CurseGlow)
{
    const int32 ClampedFrame = FMath::Clamp(RollFrame, 0, 3);
    const float U = (ClampedFrame % 2) * 0.5f;
    const float V = (ClampedFrame / 2) * 0.5f;

    if (TrophyFaceMID)
    {
        if (ClampedFrame != LastAppliedRollFrame)
        {
            TrophyFaceMID->SetScalarParameterValue(TEXT("TileOffsetU"), U);
            TrophyFaceMID->SetScalarParameterValue(TEXT("TileOffsetV"), V);
        }
        TrophyFaceMID->SetScalarParameterValue(TEXT("CurseGlow"), CurseGlow);
    }
    for (UMaterialInstanceDynamic* FMID : EasterFrameMIDs)
    {
        if (!FMID) continue;
        if (ClampedFrame != LastAppliedRollFrame)
        {
            FMID->SetScalarParameterValue(TEXT("TileOffsetU"), U);
            FMID->SetScalarParameterValue(TEXT("TileOffsetV"), V);
        }
        FMID->SetScalarParameterValue(TEXT("CurseGlow"), CurseGlow);
    }
    LastAppliedRollFrame = ClampedFrame;
}

void ARetroChamberColorPuzzle::SpeakNextPadlockCurse(bool bImmediate)
{
    static const TCHAR* CurseLines[] = {
        TEXT("ТЫ НАЖАЛ ЗАПРЕТНУЮ КНОПКУ, БЕЗУМЕЦ!! СМОТРИ, ВСЁ ПЫЛАЕТ!! ПРОКЛИНАЮ ТЕБЯ, ИГОРЬ!!"),
        TEXT("ДА ЗАСОХНЕТ ТВОЙ ЧАЙ И ОТКЛЕЯТСЯ ВСЕ ОБОИ В ПЕЩЕРЕ!! ВЫКЛЮЧИ ЭТОТ АД!!"),
        TEXT("У МЕНЯ ГЛАЗА ЗАКАТИЛИСЬ, ПОЗОЛОТА ПЛАВИТСЯ, КАРТИНЫ ГОРЯТ!! ПОЩАДЫ НЕ ЖДИ!!"),
        TEXT("ПРОКЛИНАЮ ТЕБЯ ВЕЧНЫМ СКРИПОМ ДВЕРНЫХ ПЕТЕЛЬ И ТЁПЛОЙ ПОДУШКОЙ С ОБЕИХ СТОРОН!!"),
        TEXT("ДА БУДЕТ В КАЖДОМ ТВОЁМ СУНДУКЕ ПО ОДНОМУ РЖАВОМУ ГВОЗДЮ, СМЕРТНЫЙ!!"),
        TEXT("О, ВЕЛИКОЕ ПЛАМЯ, ИСПЕПЕЛИ ЕГО ПРИЧЁСКУ... НУ ХОТЯ БЫ ЧУТЬ-ЧУТЬ!! ЖМИ ОБРАТНО!!"),
        TEXT("Я НЕ ШУЧУ, ИГОРЬ!! МОЙ НАЛОГ НА ОТОПЛЕНИЕ ТОЛЬКО ЧТО ВЗЛЕТЕЛ В ТЫСЯЧУ РАЗ!!"),
    };
    constexpr int32 NumLines = UE_ARRAY_COUNT(CurseLines);
    const int32 Idx = CurseLineIndex % NumLines;
    ++CurseLineIndex;
    const float Shake = bImmediate ? 5.6f : FMath::Min(6.2f, 4.5f + Idx * 0.28f);
    if (auto* Dir = FindDirector())
    {
        Dir->SayBark(TEXT("ПРОКЛЯТЫЙ ЗОЛОТОЙ ЗАМОК"), CurseLines[Idx], nullptr, 4.1f, Shake);
    }
    if (!bImmediate && ButtonSound)
    {
        UGameplayStatics::PlaySound2D(this, ButtonSound, 0.45f * FRetroUserSettings::Get().GetEffectiveSfxVolume(), FMath::FRandRange(0.50f, 0.66f));
    }
    CurseBarkCooldown = 4.4f;
}

void ARetroChamberColorPuzzle::ResetChamberPuzzle()
{
    PuzzleState = ERetroColorPuzzleState::Idle;
    CurrentRound = 1;
    InputIndex = 0;
    PlaybackIndex = 0;
    StateTimer = 0.f;
    bShowingGap = false;
    FlashTimer = 0.f;
    ScreenExtendAlpha = 0.f;
    CountdownStep = 0;
    CountdownStepElapsed = 0.f;
    CurrentSequence.Empty();
    bKeyDropped = false;
    bKeyAutoPickupArmed = false;
    bHasSecretKey = false;
    bSecretDoorOpen = false;
    bEasterDiaryOpen = false;
    bEasterDiscoActive = false;
    bInfernoEverTriggered = false;
    bSecretRoomBurnedOut = false;
    bNoticedBurnedSecretRoom = false;
    bSuppressScreenAfterSolve = false;
    SecretDoorAngle = 0.f;
    EasterDiscoTime = 0.f;
    InfernoAlpha = 0.f;
    CurseBarkCooldown = 0.f;
    CurseLineIndex = 0;
    LastAppliedRollFrame = -1;
    TrophyBlessingFlash = 0.f;
    for (int32 i = 0; i < 3; ++i) ButtonPressAlpha[i] = 0.f;
    if (TrophyDialogue) TrophyDialogue->StartNodeIndex = 0;

    if (TrophyPadlockMesh)
    {
        TrophyPadlockMesh->SetRelativeLocation(FVector(-1120.f, 0.f, 136.f));
        TrophyPadlockMesh->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
    }
    for (UStaticMeshComponent* Flame : InfernoFlameMeshes)
    {
        if (Flame) Flame->SetVisibility(false);
    }
    for (UStaticMeshComponent* Ember : InfernoEmberMeshes)
    {
        if (Ember) Ember->SetVisibility(false);
    }
    for (UStaticMeshComponent* BM : BurnedBloodMeshes)
    {
        if (BM) BM->SetVisibility(false);
    }
    if (EasterFireLight) EasterFireLight->SetIntensity(0.f);
    if (EasterButtonMID)
    {
        EasterButtonMID->SetVectorParameterValue(TEXT("ScreenColor"), FLinearColor(0.88f, 0.18f, 0.72f));
        EasterButtonMID->SetScalarParameterValue(TEXT("ScreenGlow"), 1.65f);
    }
    ApplyEyeRollAndCurseMaterials(0, 0.f);

    if (ScreenPivot) ScreenPivot->SetRelativeLocation(FVector(0.f, ScreenRetractedY, 232.f));
    SetScreenColor(FLinearColor(0.24f, 0.22f, 0.20f), 0.26f, 0.35f);
    SetKeyDropVisible(false);
    if (SecretDoorPivot) SecretDoorPivot->SetRelativeRotation(FRotator::ZeroRotator);
    if (EasterLightMain)
    {
        EasterLightMain->SetLightColor(FLinearColor(1.0f, 0.80f, 0.56f));
        EasterLightMain->SetIntensity(39.f);
    }
    if (EasterLightAccent)
    {
        EasterLightAccent->SetLightColor(FLinearColor(1.0f, 0.72f, 0.46f));
        EasterLightAccent->SetIntensity(27.f);
    }
    UMaterialInterface* LanternFlameMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/Materials/M_Flame.M_Flame"));
    UMaterialInterface* BrazierFlameMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_BrazierFlame.M_BrazierFlame"));
    for (UStaticMeshComponent* FlameFix : SecretRoomFlameFixtures)
    {
        if (!FlameFix || FlameFix->GetNumMaterials() < 3) continue;
        const bool bIsBrazier = FlameFix->GetName().Contains(TEXT("Brazier"));
        if (UMaterialInterface* UseMat = (bIsBrazier && BrazierFlameMat) ? BrazierFlameMat : LanternFlameMat)
            FlameFix->SetMaterial(2, UseMat);
    }
}

ERetroPuzzleColor ARetroChamberColorPuzzle::GetCurrentExpectedColor() const
{
    if (CurrentSequence.IsValidIndex(InputIndex))
    {
        return CurrentSequence[InputIndex];
    }
    return ERetroPuzzleColor::Blue;
}

bool ARetroChamberColorPuzzle::PressColorButton(ERetroPuzzleColor Color, ARetroCharacter* Hero)
{
    const int32 BtnIdx = static_cast<int32>(Color);
    if (BtnIdx >= 0 && BtnIdx < 3) ButtonPressAlpha[BtnIdx] = 1.f;
    if (Hero) Hero->PlayHandGesture(false);
    if (ButtonSound) UGameplayStatics::PlaySound2D(this, ButtonSound, 0.65f * FRetroUserSettings::Get().GetEffectiveSfxVolume());

    if (PuzzleState != ERetroColorPuzzleState::WaitingForInput)
    {
        if (PuzzleState == ERetroColorPuzzleState::Idle)
        {
            if (auto* Dir = FindDirector())
            {
                Dir->SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("Сначала подойди ко мне и начни тест — экран ещё не выдвинут!"), nullptr, 3.4f);
            }
        }
        return true;
    }

    const FLinearColor PressedCol = ColorToLinear(Color);
    SetScreenColor(PressedCol, 2.1f, 1.7f);
    FlashTimer = 0.28f;

    if (CurrentSequence.IsValidIndex(InputIndex) && CurrentSequence[InputIndex] == Color)
    {
        ++InputIndex;

        if (InputIndex >= CurrentSequence.Num())
        {
            if (CurrentRound == 1)
            {
                CurrentRound = 2;
                InputIndex = 0;
                PuzzleState = ERetroColorPuzzleState::RoundClearPause;
                StateTimer = 1.7f;
                SetScreenColor(FLinearColor(0.16f, 0.78f, 0.24f), 2.2f, 2.0f);
                if (auto* Dir = FindDirector())
                {
                    Dir->SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("Ого, не облажался! Второй раунд — уже 5 цветов!"), VoiceRound1Clear, 2.8f);
                }
            }
            else
            {
                PuzzleState = ERetroColorPuzzleState::Solved;
                SetScreenColor(FLinearColor(0.16f, 0.78f, 0.24f), 2.2f, 2.0f);
                if (auto* Dir = FindDirector())
                {
                    Dir->OnColorPuzzleSolved();
                }
            }
        }
        return true;
    }
    else
    {
        // Mistake -> flash red and replay the current round
        InputIndex = 0;
        PuzzleState = ERetroColorPuzzleState::ErrorPause;
        StateTimer = 1.65f;
        SetScreenColor(FLinearColor(0.90f, 0.12f, 0.08f), 2.4f, 2.2f);
        if (auto* Dir = FindDirector())
        {
            Dir->SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("Мимо! Ха-ха, память как у рыбки! Показываю ещё раз!"), VoiceWrongColor, 3.0f);
        }
        return true;
    }
}

ARetroPuzzleDirector* ARetroChamberColorPuzzle::FindDirector() const
{
    if (!GetWorld()) return nullptr;
    for (TActorIterator<ARetroPuzzleDirector> It(GetWorld()); It; ++It) return *It;
    return nullptr;
}

AActor* ARetroChamberColorPuzzle::TracePlayerLook(ARetroCharacter* Hero, UPrimitiveComponent*& OutHitComp) const
{
    OutHitComp = nullptr;
    if (!Hero || !GetWorld()) return nullptr;
    APlayerController* PC = Cast<APlayerController>(Hero->GetController());
    if (!PC) return nullptr;
    FVector Eye;
    FRotator Look;
    PC->GetPlayerViewPoint(Eye, Look);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChamberPuzzleTrace), false, Hero);
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Look.Vector() * InteractionDistance, ECC_Visibility, Query))
    {
        return nullptr;
    }
    OutHitComp = Hit.GetComponent();
    return Hit.GetActor();
}

int32 ARetroChamberColorPuzzle::GetButtonIndexForComponent(const UPrimitiveComponent* Comp) const
{
    if (!Comp) return INDEX_NONE;
    for (int32 i = 0; i < 3; ++i)
    {
        if (ButtonMeshes.IsValidIndex(i) && ButtonMeshes[i] == Comp) return i;
        if (PedestalMeshes.IsValidIndex(i) && PedestalMeshes[i] == Comp) return i;
        if (PedestalTrimMeshes.IsValidIndex(i) && PedestalTrimMeshes[i] == Comp) return i;
    }
    return INDEX_NONE;
}

bool ARetroChamberColorPuzzle::IsDiaryComponent(const UPrimitiveComponent* Comp) const
{
    return Comp && (Comp == EasterDiaryMesh || Comp->GetName().StartsWith(TEXT("EasterBook")));
}

FString ARetroChamberColorPuzzle::GetActivePrompt(ARetroCharacter* Hero) const
{
    if (bEasterDiaryOpen) return TEXT("[E] Закрыть дневник Замка");
    if (!Hero) return FString();

    if (bKeyDropped && KeyAnimTime >= 0.55f && FVector::Dist(Hero->GetActorLocation(), KeyBaseLocation) < 220.f)
    {
        return TEXT("[E] Подобрать золотой ключ от тайника");
    }

    UPrimitiveComponent* HitComp = nullptr;
    AActor* HitActor = TracePlayerLook(Hero, HitComp);
    if (HitActor != this || !HitComp) return FString();

    const int32 BtnIdx = GetButtonIndexForComponent(HitComp);
    if (BtnIdx != INDEX_NONE)
    {
        if (PuzzleState == ERetroColorPuzzleState::Solved) return TEXT("Головоломка пройдена");
        return FString::Printf(TEXT("[E] Нажать кнопку: %s"), *ColorToRussian(static_cast<ERetroPuzzleColor>(BtnIdx)));
    }
    if (HitComp == SecretDoorPanel || HitComp == SecretKeyholePlaque)
    {
        if (bSecretDoorOpen) return TEXT("Тайный проход открыт");
        if (bHasSecretKey) return TEXT("[E] Открыть тайную дверь золотым ключом");
        return TEXT("Тайная дверь заперта. Нужен золотой ключ.");
    }
    if (HitComp == EasterButtonMesh)
    {
        if (bSecretRoomBurnedOut) return TEXT("Кнопка сгорела дотла");
        return bEasterDiscoActive ? TEXT("[E] ПОТУШИТЬ АД (выключить кнопку)") : TEXT("[E] Нажать запретную кнопку");
    }
    if (IsDiaryComponent(HitComp))
    {
        if (bSecretRoomBurnedOut) return TEXT("Дневник сгорел дотла");
        return TEXT("[E] Прочитать тайный дневник Замка");
    }
    if (HitComp == TrophyPadlockMesh)
    {
        if (bSecretRoomBurnedOut) return TEXT("[E] Осмотреть обгоревший Золотой Замок");
        return bEasterDiscoActive ? TEXT("[E] Умолять разгневанного Золотого Замка") : TEXT("[E] Вознести молитву Золотому Замку");
    }
    return FString();
}

UPrimitiveComponent* ARetroChamberColorPuzzle::GetHoveredHighlightComponent(ARetroCharacter* Hero) const
{
    if (!Hero || bEasterDiaryOpen) return nullptr;
    if (bKeyDropped && FVector::Dist(Hero->GetActorLocation(), KeyBaseLocation) < 220.f)
    {
        return KeyMesh;
    }
    UPrimitiveComponent* HitComp = nullptr;
    AActor* HitActor = TracePlayerLook(Hero, HitComp);
    if (HitActor != this || !HitComp) return nullptr;

    const int32 BtnIdx = GetButtonIndexForComponent(HitComp);
    if (BtnIdx != INDEX_NONE && PuzzleState != ERetroColorPuzzleState::Solved)
    {
        return ButtonMeshes.IsValidIndex(BtnIdx) ? ButtonMeshes[BtnIdx].Get() : HitComp;
    }
    if ((HitComp == SecretDoorPanel || HitComp == SecretKeyholePlaque) && !bSecretDoorOpen)
    {
        return SecretDoorPanel;
    }
    if (HitComp == EasterButtonMesh) return bSecretRoomBurnedOut ? nullptr : EasterButtonMesh;
    if (IsDiaryComponent(HitComp)) return bSecretRoomBurnedOut ? nullptr : EasterDiaryMesh;
    if (HitComp == TrophyPadlockMesh) return TrophyPadlockMesh;
    return nullptr;
}

bool ARetroChamberColorPuzzle::TryInteract(ARetroCharacter* Hero)
{
    if (bEasterDiaryOpen)
    {
        if (Hero) Hero->PlayHandGesture(true);
        SetEasterDiaryOpen(false);
        return true;
    }
    if (!Hero) return false;

    if (bKeyDropped && KeyAnimTime >= 0.55f && FVector::Dist2D(Hero->GetActorLocation(), KeyBaseLocation) < 165.f)
    {
        PickupSecretKey(Hero);
        return true;
    }

    UPrimitiveComponent* HitComp = nullptr;
    AActor* HitActor = TracePlayerLook(Hero, HitComp);
    if (HitActor != this || !HitComp) return false;

    const int32 BtnIdx = GetButtonIndexForComponent(HitComp);
    if (BtnIdx != INDEX_NONE)
    {
        return PressColorButton(static_cast<ERetroPuzzleColor>(BtnIdx), Hero);
    }
    if (HitComp == SecretDoorPanel || HitComp == SecretKeyholePlaque)
    {
        if (bSecretDoorOpen) return true;
        if (bHasSecretKey)
        {
            bSecretDoorOpen = true;
            Hero->PlayHandGesture(false);
            if (ButtonSound) UGameplayStatics::PlaySound2D(this, ButtonSound, 0.85f * FRetroUserSettings::Get().GetEffectiveSfxVolume());
            if (auto* Dir = FindDirector())
            {
                Dir->Objective = TEXT("Ты открыл тайную комнату! Осмотрись внутри.");
                Dir->SayBark(TEXT("ТАЙНИК"), TEXT("Добро пожаловать в личную комнату-пасхалку Замка!"), VoiceSecretRoom, 4.5f);
            }
            return true;
        }
        if (auto* Dir = FindDirector())
        {
            Dir->SayBark(TEXT("ТАЙНАЯ ДВЕРЬ"), TEXT("Заперто намертво. Здесь явно нужен какой-то золотой ключ..."), nullptr, 3.5f);
        }
        return true;
    }
    if (HitComp == EasterButtonMesh)
    {
        if (bSecretRoomBurnedOut)
        {
            Hero->PlayHandGesture(false);
            if (ButtonSound) UGameplayStatics::PlaySound2D(this, ButtonSound, 0.50f * FRetroUserSettings::Get().GetEffectiveSfxVolume(), 0.45f);
            if (auto* Dir = FindDirector())
            {
                Dir->SayBark(TEXT("СГОРЕВШАЯ КНОПКА"), TEXT("От кнопки осталась только чёрная зола и запёкшаяся кровь."), nullptr, 3.8f, 0.0f);
            }
            return true;
        }
        bEasterDiscoActive = !bEasterDiscoActive;
        if (bEasterDiscoActive) bInfernoEverTriggered = true;
        Hero->PlayHandGesture(false);
        CurseLineIndex = 0;
        CurseBarkCooldown = 0.f;
        if (ButtonSound)
        {
            UGameplayStatics::PlaySound2D(this, ButtonSound, 0.90f * FRetroUserSettings::Get().GetEffectiveSfxVolume(), bEasterDiscoActive ? 0.55f : 1.15f);
        }
        if (bEasterDiscoActive)
        {
            SpeakNextPadlockCurse(true);
        }
        else if (auto* Dir = FindDirector())
        {
            Dir->SayBark(
                TEXT("ЗОЛОТОЙ ЗАМОК ВСЕДЕРЖИТЕЛЬ"),
                TEXT("Фух... потушил. Ещё раз нажмёшь — превращу тебя в дверную ручку, смертный."),
                nullptr,
                4.0f,
                0.0f
            );
        }
        return true;
    }
    if (IsDiaryComponent(HitComp))
    {
        if (bSecretRoomBurnedOut)
        {
            Hero->PlayHandGesture(false);
            if (ButtonSound) UGameplayStatics::PlaySound2D(this, ButtonSound, 0.48f * FRetroUserSettings::Get().GetEffectiveSfxVolume(), 0.45f);
            if (auto* Dir = FindDirector())
            {
                Dir->SayBark(TEXT("СГОРЕВШИЙ ДНЕВНИК"), TEXT("Страницы рассыпались в чёрный пепел. Читать больше нечего."), nullptr, 3.8f, 0.0f);
            }
            return true;
        }
        Hero->PlayHandGesture(true);
        SetEasterDiaryOpen(true);
        return true;
    }
    if (HitComp == TrophyPadlockMesh)
    {
        Hero->PlayHandGesture(false);
        if (auto* Dir = FindDirector())
        {
            if (TrophyDialogue)
            {
                if (bSecretRoomBurnedOut)
                {
                    Dir->StartDialogue(TrophyDialogue, 6);
                }
                else if (bEasterDiscoActive)
                {
                    Dir->StartDialogue(TrophyDialogue, 5);
                }
                else
                {
                    Dir->StartDialogue(TrophyDialogue);
                }
            }
            else
            {
                Dir->SayBark(TEXT("ЗОЛОТОЙ ЗАМОК ВСЕДЕРЖИТЕЛЬ"), TEXT("Даже после кончины я остаюсь самой стильной железякой в пещере."), nullptr, 4.0f);
            }
        }
        return true;
    }
    return false;
}

void ARetroChamberColorPuzzle::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    // Subtle organic oil-lantern flicker for the West secret doorway lantern while indoors
    if (SecretPortalLight)
    {
        if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0); Pawn && Pawn->GetActorLocation().X < 2100.f)
        {
            const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
            const float Flicker = 1.0f + 0.055f * FMath::Sin(T * 6.7f + 1.3f) + 0.030f * FMath::Cos(T * 13.1f + 0.4f);
            SecretPortalLight->SetIntensity(32.f * Flicker);
            const float WarmShift = 0.76f + 0.03f * FMath::Sin(T * 8.3f);
            SecretPortalLight->SetLightColor(FLinearColor(1.0f, WarmShift, 0.50f));
        }
    }

    // 1. Slide screen smoothly out of / into North wall (stays retracted if killed without starting puzzle)
    const float TargetExtend = (PuzzleState == ERetroColorPuzzleState::Idle || bSuppressScreenAfterSolve) ? 0.f : 1.f;
    ScreenExtendAlpha = FMath::FInterpTo(ScreenExtendAlpha, TargetExtend, DeltaSeconds, 3.2f);
    if (ScreenPivot)
    {
        const float CurY = FMath::Lerp(ScreenRetractedY, ScreenExtendedY, ScreenExtendAlpha);
        ScreenPivot->SetRelativeLocation(FVector(0.f, CurY, 232.f));
    }

    // 2. Slanted button press spring animation along surface normal + idle glow restore
    const FVector PressDir(0.f, FMath::Sin(FMath::DegreesToRadians(kButtonTiltDeg)), -FMath::Cos(FMath::DegreesToRadians(kButtonTiltDeg)));
    for (int32 i = 0; i < 3; ++i)
    {
        if (ButtonPressAlpha[i] > 0.f)
        {
            ButtonPressAlpha[i] = FMath::Max(0.f, ButtonPressAlpha[i] - DeltaSeconds * 4.2f);
        }
        if (ButtonMeshes.IsValidIndex(i) && ButtonMeshes[i])
        {
            ButtonMeshes[i]->SetRelativeLocation(FVector(kPedestalXs[i], kButtonRestY, kButtonRestZ) + PressDir * (ButtonPressAlpha[i] * 4.5f));
        }
        if (ButtonMIDs.IsValidIndex(i) && ButtonMIDs[i] && PuzzleState != ERetroColorPuzzleState::ShowingSequence)
        {
            const float Glow = FMath::Lerp(0.55f, 2.2f, ButtonPressAlpha[i]);
            ButtonMIDs[i]->SetScalarParameterValue(TEXT("ScreenGlow"), Glow);
        }
    }

    // 3. Puzzle state machine
    switch (PuzzleState)
    {
        case ERetroColorPuzzleState::Extending:
            if (ScreenExtendAlpha > 0.94f)
            {
                BeginCountdown();
            }
            break;

        case ERetroColorPuzzleState::Countdown:
            CountdownStepElapsed += DeltaSeconds;
            if (CountdownStepElapsed >= kCountdownDurations[FMath::Clamp(CountdownStep, 0, 3)])
            {
                ++CountdownStep;
                CountdownStepElapsed = 0.f;
                if (CountdownStep > 3)
                {
                    BeginSequencePlayback();
                }
                else
                {
                    ApplyCountdownStepVisual(CountdownStep);
                }
            }
            break;

        case ERetroColorPuzzleState::ShowingSequence:
            StateTimer -= DeltaSeconds;
            if (StateTimer <= 0.f)
            {
                if (!bShowingGap)
                {
                    bShowingGap = true;
                    StateTimer = StepGapDuration;
                    SetScreenColor(FLinearColor(0.24f, 0.22f, 0.20f), 0.26f, 0.35f);
                    for (int32 i = 0; i < 3; ++i)
                    {
                        if (ButtonMIDs.IsValidIndex(i) && ButtonMIDs[i])
                            ButtonMIDs[i]->SetScalarParameterValue(TEXT("ScreenGlow"), 0.55f);
                    }
                }
                else
                {
                    bShowingGap = false;
                    ++PlaybackIndex;
                    if (PlaybackIndex >= CurrentSequence.Num())
                    {
                        PuzzleState = ERetroColorPuzzleState::WaitingForInput;
                        SetScreenColor(FLinearColor(0.28f, 0.26f, 0.24f), 0.34f, 0.45f);
                        if (auto* Dir = FindDirector())
                        {
                            Dir->SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("Твоя очередь! Жми тумбы в том же порядке!"), nullptr, 3.2f);
                        }
                    }
                    else
                    {
                        StateTimer = StepLitDuration;
                        PlayColorCue(CurrentSequence[PlaybackIndex]);
                    }
                }
            }
            break;

        case ERetroColorPuzzleState::WaitingForInput:
            if (FlashTimer > 0.f)
            {
                FlashTimer -= DeltaSeconds;
                if (FlashTimer <= 0.f)
                {
                    SetScreenColor(FLinearColor(0.28f, 0.26f, 0.24f), 0.34f, 0.45f);
                }
            }
            break;

        case ERetroColorPuzzleState::RoundClearPause:
            StateTimer -= DeltaSeconds;
            if (StateTimer <= 0.f)
            {
                GenerateSequence(Round2Length);
                BeginSequencePlayback();
            }
            break;

        case ERetroColorPuzzleState::ErrorPause:
            StateTimer -= DeltaSeconds;
            if (StateTimer <= 0.f)
            {
                BeginSequencePlayback();
            }
            break;

        default:
            break;
    }

    // 4. GTA / Fortnite floating glowing spinning key drop with visible pop-out arc + guarded auto pickup
    if (bKeyDropped && KeyDropRoot)
    {
        KeyAnimTime += DeltaSeconds;
        constexpr float PopDuration = 0.55f;
        const float DropT = FMath::Clamp(KeyAnimTime / PopDuration, 0.f, 1.f);
        const float ArcZ = FMath::Sin(DropT * PI) * 52.f;
        const float BobZ = (DropT >= 1.f) ? (FMath::Sin((KeyAnimTime - PopDuration) * 2.8f) * 14.f) : 0.f;
        const FVector CurWorldLoc = FMath::Lerp(KeySpawnStartLoc, KeyBaseLocation, DropT) + FVector(0.f, 0.f, ArcZ + BobZ);
        KeyDropRoot->SetWorldLocation(CurWorldLoc);

        if (KeyMesh)
        {
            const float SpinDeg = (DropT < 1.f) ? (KeyAnimTime * 260.f) : (PopDuration * 260.f + (KeyAnimTime - PopDuration) * 110.f);
            KeyMesh->SetRelativeRotation(FRotator(0.f, SpinDeg, 18.f));
        }
        if (KeyRingMesh)
        {
            const float Pulse = 0.90f + 0.16f * FMath::Sin(KeyAnimTime * 4.5f);
            KeyRingMesh->SetRelativeLocation(FVector(0.f, 0.f, 3.f - CurWorldLoc.Z));
            KeyRingMesh->SetRelativeScale3D(FVector(Pulse, Pulse, 0.02f));
        }
        if (KeyBeamMesh)
        {
            KeyBeamMesh->SetRelativeLocation(FVector(0.f, 0.f, 137.f - CurWorldLoc.Z));
        }
        if (KeyLight)
        {
            KeyLight->SetIntensity(1.5f + 0.5f * FMath::Sin(KeyAnimTime * 4.5f));
        }
        if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
        {
            const float Dist2D = FVector::Dist2D(Pawn->GetActorLocation(), KeyBaseLocation);
            if (!bKeyAutoPickupArmed)
            {
                if (KeyAnimTime >= KeyPickupCooldown && Dist2D > KeyPickupRadius + 35.f)
                {
                    bKeyAutoPickupArmed = true;
                }
            }
            else if (Dist2D < KeyPickupRadius)
            {
                PickupSecretKey(Cast<ARetroCharacter>(Pawn));
            }
        }
    }

    // 5. Secret door smooth swing open (positive Yaw swings inward into the Secret Room)
    if (bSecretDoorOpen && SecretDoorPivot)
    {
        SecretDoorAngle = FMath::FInterpTo(SecretDoorAngle, 96.f, DeltaSeconds, 2.2f);
        SecretDoorPivot->SetRelativeRotation(FRotator(0.f, SecretDoorAngle, 0.f));
    }

    // 6. Cursed Inferno & post-exit burned/bloody aftermath
    if (bInfernoEverTriggered && !bSecretRoomBurnedOut)
    {
        if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0); Pawn && Pawn->GetActorLocation().X > 1850.f)
        {
            ApplySecretRoomBurnedAftermath();
        }
    }
    if (bSecretRoomBurnedOut)
    {
        if (!bNoticedBurnedSecretRoom)
        {
            APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
            ARetroPuzzleDirector* Dir = FindDirector();
            if (Pawn && Dir && Pawn->GetActorLocation().X < -640.f && !Dir->IsDialogueOpen() && !Dir->NoteOpen && !Dir->Dead && !Dir->Finished)
            {
                bNoticedBurnedSecretRoom = true;
                Dir->SayBark(TEXT("ОБГОРЕВШИЙ ЗОЛОТОЙ ЗАМОК"), TEXT("...огонь погас... остались только пепел и кровь..."), nullptr, 4.8f, 1.5f);
            }
        }
        return;
    }
    if (TrophyBlessingFlash > 0.f)
    {
        TrophyBlessingFlash = FMath::Max(0.f, TrophyBlessingFlash - DeltaSeconds);
    }
    const float BlessingAlpha = FMath::Clamp(TrophyBlessingFlash / 1.6f, 0.f, 1.f);
    const float TargetInferno = bEasterDiscoActive ? 1.f : 0.f;
    InfernoAlpha = FMath::FInterpConstantTo(InfernoAlpha, TargetInferno, DeltaSeconds, 2.1f);
    const int32 RollFrame = FMath::Clamp(FMath::RoundToInt(InfernoAlpha * 3.f), 0, 3);
    ApplyEyeRollAndCurseMaterials(RollFrame, InfernoAlpha);

    if (InfernoAlpha > 0.01f)
    {
        EasterDiscoTime += DeltaSeconds;
        const float T = EasterDiscoTime;
        const float Flicker = 0.85f + 0.15f * FMath::Sin(T * 19.3f) + 0.09f * FMath::Cos(T * 31.7f);

        for (int32 i = 0; i < InfernoFlameMeshes.Num(); ++i)
        {
            UStaticMeshComponent* Flame = InfernoFlameMeshes[i];
            if (!Flame) continue;
            Flame->SetVisibility(true);
            const float LocalFlick = 0.88f + 0.22f * FMath::Sin(T * 11.4f + i * 1.73f);
            const float WidthFlick = 0.94f + 0.10f * FMath::Cos(T * 9.1f + i * 2.19f);
            const FVector& BaseS = InfernoFlameBaseScales[i];
            const FVector& BaseL = InfernoFlameBaseLocs[i];
            const float Sy = BaseS.Y * InfernoAlpha * LocalFlick;
            Flame->SetRelativeScale3D(FVector(BaseS.X * InfernoAlpha * WidthFlick, Sy, 1.f));
            // Keep bottom planted as flames grow up from floor
            const float HalfGrowZ = (Sy - BaseS.Y) * 50.f;
            Flame->SetRelativeLocation(BaseL + FVector(0.f, 0.f, HalfGrowZ));
        }
        for (int32 e = 0; e < InfernoEmberMeshes.Num(); ++e)
        {
            UStaticMeshComponent* Ember = InfernoEmberMeshes[e];
            if (!Ember) continue;
            Ember->SetVisibility(true);
            const FVector& Seed = InfernoEmberSeeds[e];
            const float RiseZ = FMath::Fmod(Seed.Z + T * (78.f + (e % 5) * 18.f), 315.f);
            const float DriftX = FMath::Sin(T * 2.4f + e * 1.3f) * 18.f * InfernoAlpha;
            const float DriftY = FMath::Cos(T * 2.9f + e * 1.9f) * 18.f * InfernoAlpha;
            Ember->SetRelativeLocation(FVector(Seed.X + DriftX, Seed.Y + DriftY, 15.f + RiseZ));
        }
        if (TrophyPadlockMesh)
        {
            const float HoverZ = InfernoAlpha * (20.f + FMath::Sin(T * 5.0f) * 5.f);
            const float TremY = FMath::Sin(T * 52.f) * 2.6f * InfernoAlpha;
            const float TremZ = FMath::Cos(T * 67.f) * 1.8f * InfernoAlpha;
            const float TremRoll = FMath::Sin(T * 48.f) * 5.5f * InfernoAlpha;
            const float TremPitch = FMath::Cos(T * 41.f) * 3.8f * InfernoAlpha;
            TrophyPadlockMesh->SetRelativeLocation(FVector(-1120.f, TremY, 136.f + HoverZ + TremZ));
            TrophyPadlockMesh->SetRelativeRotation(FRotator(TremPitch, 180.f, TremRoll));
        }
        if (EasterLightMain)
        {
            EasterLightMain->SetLightColor(FMath::Lerp(FLinearColor(1.0f, 0.80f, 0.56f), FLinearColor(1.0f, 0.28f, 0.04f), InfernoAlpha));
            EasterLightMain->SetIntensity(FMath::Lerp(39.f, 92.f * Flicker, InfernoAlpha));
        }
        if (EasterLightAccent)
        {
            EasterLightAccent->SetLightColor(FMath::Lerp(FLinearColor(1.0f, 0.72f, 0.46f), FLinearColor(1.0f, 0.14f, 0.02f), InfernoAlpha));
            EasterLightAccent->SetIntensity(FMath::Lerp(27.f, 78.f * Flicker, InfernoAlpha));
        }
        if (EasterFireLight)
        {
            EasterFireLight->SetLightColor(FLinearColor(1.0f, 0.32f + 0.10f * FMath::Sin(T * 17.f), 0.05f));
            EasterFireLight->SetIntensity(6.5f * InfernoAlpha * Flicker);
        }
        if (EasterButtonMID)
        {
            const float BtnPulse = 1.6f + 1.2f * (0.5f + 0.5f * FMath::Sin(T * 12.f));
            EasterButtonMID->SetVectorParameterValue(TEXT("ScreenColor"), FLinearColor(1.0f, 0.12f, 0.04f));
            EasterButtonMID->SetScalarParameterValue(TEXT("ScreenGlow"), BtnPulse);
        }
        if (bEasterDiscoActive && !bEasterDiaryOpen)
        {
            APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
            ARetroPuzzleDirector* Dir = FindDirector();
            if (Pawn && Dir && Pawn->GetActorLocation().X < -560.f && !Dir->IsDialogueOpen() && !Dir->NoteOpen && !Dir->Dead && !Dir->Finished)
            {
                CurseBarkCooldown -= DeltaSeconds;
                if (CurseBarkCooldown <= 0.f)
                {
                    SpeakNextPadlockCurse(false);
                }
            }
        }
    }
    else
    {
        for (UStaticMeshComponent* Flame : InfernoFlameMeshes)
        {
            if (Flame && Flame->IsVisible()) Flame->SetVisibility(false);
        }
        for (UStaticMeshComponent* Ember : InfernoEmberMeshes)
        {
            if (Ember && Ember->IsVisible()) Ember->SetVisibility(false);
        }
        if (EasterFireLight && EasterFireLight->Intensity > 0.f) EasterFireLight->SetIntensity(0.f);
        if (TrophyPadlockMesh)
        {
            TrophyPadlockMesh->SetRelativeLocation(FVector(-1120.f, 0.f, 136.f));
            TrophyPadlockMesh->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
        }
        if (EasterButtonMID)
        {
            EasterButtonMID->SetVectorParameterValue(TEXT("ScreenColor"), FLinearColor(0.88f, 0.18f, 0.72f));
            EasterButtonMID->SetScalarParameterValue(TEXT("ScreenGlow"), 1.65f);
        }
        if (EasterLightMain && EasterLightAccent)
        {
            const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
            const float MainFlick = 1.0f + 0.055f * FMath::Sin(T * 6.3f) + 0.025f * FMath::Cos(T * 12.7f);
            const float BrazFlick = 1.0f + 0.095f * FMath::Sin(T * 8.4f + 1.1f) + 0.040f * FMath::Cos(T * 17.2f);
            EasterLightMain->SetLightColor(FLinearColor(1.0f, 0.80f, 0.56f));
            EasterLightMain->SetIntensity(FMath::Lerp(39.f * MainFlick, 80.f, BlessingAlpha));
            EasterLightAccent->SetLightColor(FMath::Lerp(FLinearColor(1.0f, 0.72f, 0.46f), FLinearColor(1.0f, 0.86f, 0.35f), BlessingAlpha));
            EasterLightAccent->SetIntensity(FMath::Lerp(27.f * BrazFlick, 58.f, BlessingAlpha));
        }
    }
}
