#include "RetroBeatStation.h"
#include "RetroGameplay.h"
#include "RetroPauseMenu.h"
#include "RetroTrailNpc.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace BeatStationHelpers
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

ARetroBeatStation::ARetroBeatStation()
{
    PrimaryActorTick.bCanEverTick = true;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneAsset(TEXT("/Engine/BasicShapes/Plane.Plane"));

    UStaticMesh* CubeMesh = CubeAsset.Succeeded() ? CubeAsset.Object : nullptr;
    UStaticMesh* CylMesh = CylAsset.Succeeded() ? CylAsset.Object : nullptr;
    UStaticMesh* SphereMesh = SphereAsset.Succeeded() ? SphereAsset.Object : nullptr;
    UStaticMesh* PlaneMesh = PlaneAsset.Succeeded() ? PlaneAsset.Object : nullptr;

    // Pedestal body (95 x 125 x 96 cm, bottom at Z=0, top at Z=96).
    PedestalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PedestalMesh"));
    PedestalMesh->SetupAttachment(Root);
    PedestalMesh->SetRelativeLocation(FVector(0.f, 0.f, 48.f));
    PedestalMesh->SetRelativeScale3D(FVector(0.95f, 1.25f, 0.96f));
    if (CubeMesh) PedestalMesh->SetStaticMesh(CubeMesh);
    PedestalMesh->SetCollisionProfileName(TEXT("BlockAll"));

    // Trim cap (105 x 135 x 8 cm at Z=94).
    PedestalTrimCap = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PedestalTrimCap"));
    PedestalTrimCap->SetupAttachment(Root);
    PedestalTrimCap->SetRelativeLocation(FVector(0.f, 0.f, 94.f));
    PedestalTrimCap->SetRelativeScale3D(FVector(1.05f, 1.35f, 0.08f));
    if (CubeMesh) PedestalTrimCap->SetStaticMesh(CubeMesh);
    PedestalTrimCap->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // PC root mesh at top of pedestal (Z=96).
    PcMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PcMesh"));
    PcMesh->SetupAttachment(Root);
    PcMesh->SetRelativeLocation(FVector(0.f, 0.f, 96.f));
    PcMesh->SetCollisionProfileName(TEXT("BlockAll"));

    // Screen plane attached to PcMesh, facing +X:
    // FRotator(0, -90, 90) => XAxis = -Y (viewer right), YAxis = -Z (down), ZAxis = +X (normal toward player).
    PcScreenMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PcScreenMesh"));
    PcScreenMesh->SetupAttachment(PcMesh);
    PcScreenMesh->SetRelativeLocation(PcScreenOffset);
    PcScreenMesh->SetRelativeRotation(FRotator(0.f, -90.f, 90.f));
    PcScreenMesh->SetRelativeScale3D(FVector(PcScreenSize.X / 100.f, PcScreenSize.Y / 100.f, 1.0f));
    if (PlaneMesh) PcScreenMesh->SetStaticMesh(PlaneMesh);
    PcScreenMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PcScreenMesh->SetCastShadow(false);

    // Studio microphone stand at (35, 92, 0).
    MicMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MicMesh"));
    MicMesh->SetupAttachment(Root);
    MicMesh->SetRelativeLocation(MicBaseRelativeLocation);
    MicMesh->SetCollisionProfileName(TEXT("BlockAll"));

    // Helper for clean fallback geometry if custom Stage3 meshes are not yet imported.
    auto MakeFallbackPart = [&](const FName& Name, USceneComponent* Parent, UStaticMesh* Mesh, const FVector& Loc, const FVector& SizeCm, bool bCollide) -> UStaticMeshComponent*
    {
        UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(Parent);
        Part->SetRelativeLocation(Loc);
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

    // Fallback retro PC: monitor bezel, stand, desktop case box, and keyboard slab.
    FallbackPcParts.Add(MakeFallbackPart(TEXT("FallbackPcMonitor"), PcMesh, CubeMesh, FVector(-2.f, 0.f, 38.f), FVector(28.f, 44.f, 34.f), true));
    FallbackPcParts.Add(MakeFallbackPart(TEXT("FallbackPcNeck"), PcMesh, CubeMesh, FVector(-4.f, 0.f, 18.f), FVector(14.f, 18.f, 8.f), false));
    FallbackPcParts.Add(MakeFallbackPart(TEXT("FallbackPcCase"), PcMesh, CubeMesh, FVector(-6.f, 0.f, 7.f), FVector(38.f, 48.f, 14.f), true));
    FallbackPcParts.Add(MakeFallbackPart(TEXT("FallbackPcKeyboard"), PcMesh, CubeMesh, FVector(24.f, 0.f, 2.f), FVector(14.f, 38.f, 3.f), false));

    // Fallback studio mic: weighted base plate, vertical stand pole, and mic capsule sphere.
    FallbackMicParts.Add(MakeFallbackPart(TEXT("FallbackMicBase"), MicMesh, CylMesh, FVector(0.f, 0.f, 2.f), FVector(28.f, 28.f, 4.f), false));
    FallbackMicParts.Add(MakeFallbackPart(TEXT("FallbackMicStand"), MicMesh, CylMesh, FVector(0.f, 0.f, 76.f), FVector(4.f, 4.f, 148.f), true));
    FallbackMicParts.Add(MakeFallbackPart(TEXT("FallbackMicCapsule"), MicMesh, SphereMesh, FVector(4.f, 0.f, 152.f), FVector(10.f, 10.f, 16.f), false));

    // Studio beat lights (purple/magenta left, cyan/teal right, pulsing red REC light at mic).
    BeatLightL = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeatLightL"));
    BeatLightL->SetupAttachment(Root);
    BeatLightL->SetRelativeLocation(FVector(60.f, -70.f, 195.f));
    BeatLightL->SetIntensityUnits(ELightUnits::Candelas);
    BeatLightL->SetIntensity(12.f);
    BeatLightL->SetAttenuationRadius(520.f);
    BeatLightL->SetLightColor(FLinearColor(0.92f, 0.18f, 0.95f));
    BeatLightL->SetCastShadows(false);

    BeatLightR = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeatLightR"));
    BeatLightR->SetupAttachment(Root);
    BeatLightR->SetRelativeLocation(FVector(60.f, 70.f, 195.f));
    BeatLightR->SetIntensityUnits(ELightUnits::Candelas);
    BeatLightR->SetIntensity(12.f);
    BeatLightR->SetAttenuationRadius(520.f);
    BeatLightR->SetLightColor(FLinearColor(0.12f, 0.92f, 0.95f));
    BeatLightR->SetCastShadows(false);

    RecLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RecLight"));
    RecLight->SetupAttachment(Root);
    RecLight->SetRelativeLocation(FVector(35.f, 92.f, 168.f));
    RecLight->SetIntensityUnits(ELightUnits::Candelas);
    RecLight->SetIntensity(0.f);
    RecLight->SetAttenuationRadius(360.f);
    RecLight->SetLightColor(FLinearColor(1.0f, 0.08f, 0.06f));
    RecLight->SetCastShadows(false);
}

void ARetroBeatStation::BeginPlay()
{
    Super::BeginPlay();

    if (MicMesh)
    {
        MicBaseRelativeLocation = MicMesh->GetRelativeLocation();
    }

    if (PcScreenMesh)
    {
        PcScreenMesh->SetRelativeLocation(PcScreenOffset);
        PcScreenMesh->SetRelativeRotation(FRotator(0.f, -90.f, 90.f));
        PcScreenMesh->SetRelativeScale3D(FVector(PcScreenSize.X / 100.f, PcScreenSize.Y / 100.f, 1.0f));
    }

    LoadOptionalAssets();
    ApplyPedestalMaterials();
    ApplyScreenMaterial();
    UpdateScreenParams(0.f);

    if (!HostNpc)
    {
        for (TActorIterator<ARetroTrailNpc> It(GetWorld()); It; ++It)
        {
            if (It->Preset == ERetroNpcPreset::BeatmakerIgor)
            {
                HostNpc = *It;
                break;
            }
        }
    }
    if (HostNpc && !HostNpc->LinkedBeatStation)
    {
        HostNpc->LinkedBeatStation = this;
    }

    if (RecLight)
    {
        RecLight->SetIntensity(0.f);
    }
}

void ARetroBeatStation::EndPlay(const EEndPlayReason::Type Reason)
{
    StopAllBeatAudio();
    Super::EndPlay(Reason);
}

void ARetroBeatStation::LoadOptionalAssets()
{
    if (PcMesh && !PcMesh->GetStaticMesh())
    {
        if (UStaticMesh* CustomPc = BeatStationHelpers::TryLoadOptionalMesh(TEXT("/Game/RetroPrototype/Stage3/SM_BeatPc.SM_BeatPc")))
        {
            PcMesh->SetStaticMesh(CustomPc);
            SetFallbackPartsVisible(FallbackPcParts, false);
        }
        else
        {
            SetFallbackPartsVisible(FallbackPcParts, true);
        }
    }
    else if (PcMesh && PcMesh->GetStaticMesh())
    {
        SetFallbackPartsVisible(FallbackPcParts, false);
    }

    if (MicMesh && !MicMesh->GetStaticMesh())
    {
        if (UStaticMesh* CustomMic = BeatStationHelpers::TryLoadOptionalMesh(TEXT("/Game/RetroPrototype/Stage3/SM_StudioMic.SM_StudioMic")))
        {
            MicMesh->SetStaticMesh(CustomMic);
            SetFallbackPartsVisible(FallbackMicParts, false);
        }
        else
        {
            SetFallbackPartsVisible(FallbackMicParts, true);
        }
    }
    else if (MicMesh && MicMesh->GetStaticMesh())
    {
        SetFallbackPartsVisible(FallbackMicParts, false);
    }

    if (!ClickSound)
    {
        ClickSound = BeatStationHelpers::TryLoadOptionalSound(TEXT("/Game/RetroPrototype/Audio/S_LeverClick.S_LeverClick"));
    }
}

void ARetroBeatStation::ApplyPedestalMaterials()
{
    UMaterialInterface* BasicMat = BeatStationHelpers::TryLoadOptionalMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!BasicMat) return;

    // Warm dark wood pedestal with slightly darker stone/slate trim cap.
    BeatStationHelpers::TintMeshBasic(PedestalMesh, BasicMat, FLinearColor(0.20f, 0.12f, 0.07f));
    BeatStationHelpers::TintMeshBasic(PedestalTrimCap, BasicMat, FLinearColor(0.11f, 0.10f, 0.12f));

    // Tint fallback retro hardware so it looks intentional even without imported meshes.
    const FLinearColor RetroBeige(0.68f, 0.65f, 0.56f);
    const FLinearColor DarkSlate(0.14f, 0.14f, 0.16f);
    const FLinearColor MicMetal(0.22f, 0.22f, 0.25f);
    for (int32 i = 0; i < FallbackPcParts.Num(); ++i)
    {
        if (UStaticMeshComponent* Part = FallbackPcParts[i])
        {
            BeatStationHelpers::TintMeshBasic(Part, BasicMat, (i == 3) ? DarkSlate : RetroBeige);
        }
    }
    for (UStaticMeshComponent* Part : FallbackMicParts)
    {
        BeatStationHelpers::TintMeshBasic(Part, BasicMat, MicMetal);
    }
}

void ARetroBeatStation::ApplyScreenMaterial()
{
    if (!PcScreenMesh) return;

    if (UMaterialInterface* BeatMat = BeatStationHelpers::TryLoadOptionalMaterial(TEXT("/Game/RetroPrototype/Stage3/M_BeatScreen.M_BeatScreen")))
    {
        ScreenMID = UMaterialInstanceDynamic::Create(BeatMat, this);
        if (ScreenMID)
        {
            PcScreenMesh->SetMaterial(0, ScreenMID);
            bScreenUsesBeatMaterial = true;
            return;
        }
    }

    bScreenUsesBeatMaterial = false;
    if (UMaterialInterface* BasicMat = BeatStationHelpers::TryLoadOptionalMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
    {
        ScreenMID = UMaterialInstanceDynamic::Create(BasicMat, this);
        if (ScreenMID)
        {
            PcScreenMesh->SetMaterial(0, ScreenMID);
        }
    }
}

void ARetroBeatStation::UpdateScreenParams(float RecordingFlag)
{
    if (!ScreenMID) return;

    if (bScreenUsesBeatMaterial)
    {
        ScreenMID->SetScalarParameterValue(TEXT("ActiveLayers"), static_cast<float>(ActiveLayers));
        ScreenMID->SetScalarParameterValue(TEXT("Recording"), RecordingFlag);
        ScreenMID->SetScalarParameterValue(TEXT("Pulse"), PulseValue);
    }
    else
    {
        FLinearColor ScreenColor(0.05f, 0.08f, 0.14f);
        if (RecordingFlag > 0.5f)
        {
            ScreenColor = FLinearColor(0.55f + 0.45f * PulseValue, 0.06f, 0.06f);
        }
        else if (ActiveLayers > 0)
        {
            const float Ratio = static_cast<float>(ActiveLayers) / static_cast<float>(MaxBeatLayers);
            ScreenColor = FLinearColor(
                FMath::Lerp(0.08f, 0.55f, Ratio) * (0.75f + 0.25f * PulseValue),
                FMath::Lerp(0.18f, 0.85f, Ratio) * (0.75f + 0.25f * PulseValue),
                FMath::Lerp(0.28f, 0.92f, Ratio)
            );
        }
        ScreenMID->SetVectorParameterValue(TEXT("Color"), ScreenColor);
    }
}

void ARetroBeatStation::SetFallbackPartsVisible(TArray<TObjectPtr<UStaticMeshComponent>>& Parts, bool bVisible)
{
    for (UStaticMeshComponent* Part : Parts)
    {
        if (!Part) continue;
        Part->SetVisibility(bVisible);
        Part->SetCollisionEnabled(bVisible ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    }
}

void ARetroBeatStation::EnsureLoopAudioComponents()
{
    const FVector SoundLoc = PcMesh ? PcMesh->GetComponentLocation() : GetActorLocation();

    if (BeatLayerComps.Num() < MaxBeatLayers)
    {
        BeatLayerComps.SetNum(MaxBeatLayers);
    }

    for (int32 i = 0; i < MaxBeatLayers; ++i)
    {
        if (!BeatLayerComps[i] && BeatLayerSounds.IsValidIndex(i) && BeatLayerSounds[i])
        {
            UAudioComponent* Comp = NewObject<UAudioComponent>(this);
            Comp->bAutoActivate = false;
            Comp->bAutoDestroy = false;
            Comp->SetSound(BeatLayerSounds[i]);
            Comp->SetWorldLocation(SoundLoc);
            Comp->RegisterComponent();
            BeatLayerComps[i] = Comp;
        }
    }

    if (!FullBeatLoopComp && FullBeatLoopSound)
    {
        UAudioComponent* Comp = NewObject<UAudioComponent>(this);
        Comp->bAutoActivate = false;
        Comp->bAutoDestroy = false;
        Comp->SetSound(FullBeatLoopSound);
        Comp->SetWorldLocation(SoundLoc);
        Comp->RegisterComponent();
        FullBeatLoopComp = Comp;
    }
}

void ARetroBeatStation::StartLayerAudio(int32 LayerIdx)
{
    EnsureLoopAudioComponents();
    UpdateBeatAudioVolumes();

    if (BeatLayerComps.IsValidIndex(LayerIdx) && BeatLayerComps[LayerIdx])
    {
        if (!BeatLayerComps[LayerIdx]->IsPlaying())
        {
            BeatLayerComps[LayerIdx]->Play();
        }
    }

    if (FullBeatLoopComp && !FullBeatLoopComp->IsPlaying())
    {
        FullBeatLoopComp->Play();
    }
}

void ARetroBeatStation::UpdateBeatAudioVolumes()
{
    if (UGameplayStatics::IsGamePaused(this)) return;

    const float MusicVol = FRetroUserSettings::Get().GetEffectiveMusicVolume();
    const float AmbianceScale = bCompleted ? 0.38f : 1.0f;

    for (int32 i = 0; i < BeatLayerComps.Num(); ++i)
    {
        if (UAudioComponent* Comp = BeatLayerComps[i])
        {
            const float LayerGain = (i < ActiveLayers) ? 1.0f : 0.0f;
            Comp->SetVolumeMultiplier(MusicVol * LayerGain * AmbianceScale);
        }
    }

    if (FullBeatLoopComp)
    {
        const float FullGain = static_cast<float>(ActiveLayers) / static_cast<float>(MaxBeatLayers);
        FullBeatLoopComp->SetVolumeMultiplier(MusicVol * FullGain * AmbianceScale);
    }
}

void ARetroBeatStation::StopAllBeatAudio()
{
    for (UAudioComponent* Comp : BeatLayerComps)
    {
        if (IsValid(Comp))
        {
            Comp->Stop();
        }
    }
    if (IsValid(FullBeatLoopComp))
    {
        FullBeatLoopComp->Stop();
    }
    if (IsValid(ActiveFreestyleVoiceComp))
    {
        ActiveFreestyleVoiceComp->Stop();
        ActiveFreestyleVoiceComp->DestroyComponent();
        ActiveFreestyleVoiceComp = nullptr;
    }
}

bool ARetroBeatStation::HasAnyAssignedLoopAudioForActiveLayers() const
{
    if (FullBeatLoopSound != nullptr) return true;
    const int32 Limit = FMath::Min(ActiveLayers, BeatLayerSounds.Num());
    for (int32 i = 0; i < Limit; ++i)
    {
        if (BeatLayerSounds[i] != nullptr)
        {
            return true;
        }
    }
    return false;
}

void ARetroBeatStation::EmitFallbackBeatClick(int32 BeatIndex)
{
    if (!ClickSound) return;
    const float MusicVol = FRetroUserSettings::Get().GetEffectiveMusicVolume();
    if (MusicVol <= KINDA_SMALL_NUMBER) return;

    const bool bDownbeat = (BeatIndex % 4 == 0);
    const float LayerBoost = 0.22f + 0.14f * static_cast<float>(ActiveLayers);
    const float Vol = FMath::Clamp(MusicVol * LayerBoost * (bDownbeat ? 1.0f : 0.62f), 0.f, 0.85f);
    const float Pitch = bDownbeat ? 0.90f : (1.05f + 0.06f * static_cast<float>(ActiveLayers % 3));
    const FVector Loc = PcMesh ? PcMesh->GetComponentLocation() : GetActorLocation();

    UGameplayStatics::PlaySoundAtLocation(this, ClickSound, Loc, Vol, Pitch);
}

void ARetroBeatStation::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const float BeatsPerSec = FMath::Max(40.f, BeatBpm) / 60.f;
    BeatClock += DeltaSeconds * BeatsPerSec;

    const int32 QuarterBeat = FMath::FloorToInt(BeatClock);
    const float BeatFrac = BeatClock - static_cast<float>(QuarterBeat);
    // Sharp attack, smooth exponential decay for snappy beat-synced pulsing.
    PulseValue = FMath::Exp(-BeatFrac * 4.5f);

    if (QuarterBeat != LastQuarterBeat)
    {
        LastQuarterBeat = QuarterBeat;
        if (ActiveLayers > 0 && !bCompleted && !HasAnyAssignedLoopAudioForActiveLayers())
        {
            EmitFallbackBeatClick(QuarterBeat);
        }
    }

    LightFlash = FMath::Max(0.f, LightFlash - DeltaSeconds * 3.0f);

    // Keep beat loop audio volumes synced with MusicVolume & pause/completion ambiance state.
    if (ActiveLayers > 0)
    {
        UpdateBeatAudioVolumes();
    }

    // Update studio lights (magenta left, cyan right).
    const float LayerIntensity = static_cast<float>(ActiveLayers) / static_cast<float>(MaxBeatLayers);
    const float BaseGlow = bCompleted ? 16.f : (8.f + 42.f * LayerIntensity);
    const float PulseGlow = (ActiveLayers > 0 ? (bCompleted ? 14.f : 38.f) * LayerIntensity : 5.f) * PulseValue;
    const float FlashGlow = 65.f * LightFlash;
    if (BeatLightL)
    {
        BeatLightL->SetIntensity(BaseGlow + PulseGlow + FlashGlow);
    }
    if (BeatLightR)
    {
        const float AltPulse = FMath::Exp(-FMath::Fmod(BeatFrac + 0.5f, 1.0f) * 4.5f);
        BeatLightR->SetIntensity(BaseGlow + (ActiveLayers > 0 ? (bCompleted ? 14.f : 38.f) * LayerIntensity : 5.f) * AltPulse + FlashGlow);
    }

    // Handle active freestyle recording.
    float RecordingFlag = 0.f;
    if (Stage == ERetroBeatStage::RecordingFreestyle)
    {
        RecordingFlag = 1.f;
        FreestyleTimer += DeltaSeconds;

        // Bob the studio mic to the BPM while recording.
        if (MicMesh)
        {
            const float BobZ = 3.5f * PulseValue;
            MicMesh->SetRelativeLocation(MicBaseRelativeLocation + FVector(0.f, 0.f, BobZ));
        }

        // Pulsing bright red recording light.
        if (RecLight)
        {
            const float RedPulse = 0.45f + 0.55f * FMath::Abs(FMath::Sin(FreestyleTimer * 7.5f));
            RecLight->SetIntensity(45.f + 65.f * RedPulse);
        }

        // Cycle 4 funny Russian freestyle lines evenly across FreestyleDuration.
        static const TCHAR* FreestyleLines[4] = {
            TEXT("Йоу, зашёл я в лес, вокруг туман и ёлки — но мой флоу горячей, чем у деда иголки!"),
            TEXT("С замком я поспорил, он стал мне как брат — Семён уронил свою шляпу в закат!"),
            TEXT("На турнике висел, в тире бил по мишеням — вот Игорь и рулит жирнейшим звучаньем!"),
            TEXT("Бас качает лес, просыпайтесь, берлоги! Дай пройти легенде по главной дороге!")
        };
        const float NormProgress = GetRecordingProgress();
        const int32 DesiredLineIdx = FMath::Clamp(FMath::FloorToInt(NormProgress * 4.f), 0, 3);
        if (DesiredLineIdx != CurrentFreestyleLineIdx)
        {
            CurrentFreestyleLineIdx = DesiredLineIdx;
            const float LineDur = FMath::Max(1.4f, FreestyleDuration * 0.28f);
            ShowBark(TEXT("ИГОРЬ — ФРИСТАЙЛ"), FreestyleLines[DesiredLineIdx], LineDur);
        }

        if (FreestyleTimer >= FreestyleDuration)
        {
            Stage = ERetroBeatStage::IgorEvaluating;
            EvalTimer = 2.8f;
            RecordingFlag = 0.f;

            if (RecLight)
            {
                RecLight->SetIntensity(0.f);
            }
            if (MicMesh)
            {
                MicMesh->SetRelativeLocation(MicBaseRelativeLocation);
            }
            if (IsValid(ActiveFreestyleVoiceComp))
            {
                ActiveFreestyleVoiceComp->Stop();
                ActiveFreestyleVoiceComp->DestroyComponent();
                ActiveFreestyleVoiceComp = nullptr;
            }

            if (!HostNpc)
            {
                for (TActorIterator<ARetroTrailNpc> It(GetWorld()); It; ++It)
                {
                    if (It->Preset == ERetroNpcPreset::BeatmakerIgor)
                    {
                        HostNpc = *It;
                        break;
                    }
                }
            }

            USoundBase* ReviewClip = IgorReviewVoice ? IgorReviewVoice.Get() : (HostNpc ? HostNpc->IgorReviewVoice.Get() : nullptr);
            if (ReviewClip)
            {
                const FVector VoiceLoc = HostNpc ? HostNpc->GetActorLocation() : GetActorLocation();
                UGameplayStatics::PlaySoundAtLocation(this, ReviewClip, VoiceLoc, FRetroUserSettings::Get().GetEffectiveVoiceVolume());
            }

            ShowBark(
                TEXT("ПРОДЮСЕР СЛАВИК"),
                TEXT("Йоу, Игорь, это чистая платина! Флоу такой, что даже туман в лесу поредел! Проходи, легенда!"),
                5.5f
            );
        }
    }
    else if (Stage == ERetroBeatStage::IgorEvaluating)
    {
        if (RecLight)
        {
            RecLight->SetIntensity(0.f);
        }

        EvalTimer -= DeltaSeconds;
        if (EvalTimer <= 0.f)
        {
            EvalTimer = 0.f;
            Stage = ERetroBeatStage::Completed;
            bCompleted = true;
            UpdateBeatAudioVolumes();

            if (!HostNpc)
            {
                for (TActorIterator<ARetroTrailNpc> It(GetWorld()); It; ++It)
                {
                    if (It->Preset == ERetroNpcPreset::BeatmakerIgor)
                    {
                        HostNpc = *It;
                        break;
                    }
                }
            }
            if (HostNpc)
            {
                // Voiceover and review bark were already triggered at the start of IgorEvaluating.
                HostNpc->FinishBeatmakerEncounter(false);
            }
        }
    }
    else if (RecLight)
    {
        RecLight->SetIntensity(0.f);
    }

    UpdateScreenParams(RecordingFlag);
}

bool ARetroBeatStation::IsPlayerInRange(const ARetroCharacter* Player) const
{
    if (!Player) return false;
    return FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) <= InteractRadiusCm;
}

const TCHAR* ARetroBeatStation::GetLayerDisplayName(int32 LayerIndex)
{
    switch (LayerIndex)
    {
        case 0: return TEXT("Ударные");
        case 1: return TEXT("Бас 808");
        case 2: return TEXT("Синт-мелодия");
        case 3: return TEXT("Хай-хэты и FX");
        default: return TEXT("Эффект");
    }
}

bool ARetroBeatStation::TryInteract(ARetroCharacter* Player)
{
    if (!Player || bCompleted) return false;

    if (IsRecordingOrEvaluating())
    {
        // Consume interact presses during recording/evaluation so NPC dialogue cannot pop over it.
        return true;
    }

    if (!IsPlayerInRange(Player)) return false;

    if (ActiveLayers < MaxBeatLayers)
    {
        Player->PlayHandGesture(false);

        if (ClickSound)
        {
            const FVector ClickLoc = PcMesh ? PcMesh->GetComponentLocation() : GetActorLocation();
            UGameplayStatics::PlaySoundAtLocation(this, ClickSound, ClickLoc, FRetroUserSettings::Get().GetEffectiveSfxVolume());
        }

        const int32 AddedLayerIdx = ActiveLayers;
        ActiveLayers = FMath::Min(MaxBeatLayers, ActiveLayers + 1);
        Stage = (ActiveLayers >= MaxBeatLayers) ? ERetroBeatStage::ReadyForFreestyle : ERetroBeatStage::BuildingBeat;
        LightFlash = 1.0f;

        StartLayerAudio(AddedLayerIdx);

        switch (ActiveLayers)
        {
            case 1:
                ShowBark(TEXT("ПРОДЮСЕР СЛАВИК"), TEXT("О, кик снэр пошёл! У меня уже шея сама кивает!"), 4.2f);
                break;
            case 2:
                ShowBark(TEXT("ПРОДЮСЕР СЛАВИК"), TEXT("Ух, 808-й жир! Аж шишки с ёлок посыпались!"), 4.2f);
                break;
            case 3:
                ShowBark(TEXT("ПРОДЮСЕР СЛАВИК"), TEXT("Мелодия огонь, чисто чарт лесной чащи!"), 4.2f);
                break;
            case 4:
                ShowBark(TEXT("ПРОДЮСЕР СЛАВИК"), TEXT("Фулл бит готов! Подходи к микрофону — жми [E] и пиши фристайл!"), 5.0f);
                break;
            default:
                break;
        }
        return true;
    }

    if (Stage == ERetroBeatStage::ReadyForFreestyle)
    {
        Stage = ERetroBeatStage::RecordingFreestyle;
        FreestyleTimer = 0.f;
        CurrentFreestyleLineIdx = -1;
        Player->PlayHandGesture(false);

        if (FreestyleVoice)
        {
            const FVector MicLoc = MicMesh ? MicMesh->GetComponentLocation() : GetActorLocation();
            if (IsValid(ActiveFreestyleVoiceComp))
            {
                ActiveFreestyleVoiceComp->Stop();
                ActiveFreestyleVoiceComp->DestroyComponent();
                ActiveFreestyleVoiceComp = nullptr;
            }
            ActiveFreestyleVoiceComp = UGameplayStatics::SpawnSoundAtLocation(
                this,
                FreestyleVoice,
                MicLoc,
                FRotator::ZeroRotator,
                FRetroUserSettings::Get().GetEffectiveVoiceVolume()
            );
        }

        // Line 0 will be triggered on the immediate next Tick.
        return true;
    }

    return false;
}

void ARetroBeatStation::ResetStation()
{
    StopAllBeatAudio();

    Stage = ERetroBeatStage::WaitingForBeat;
    ActiveLayers = 0;
    FreestyleTimer = 0.f;
    EvalTimer = 0.f;
    bCompleted = false;
    BeatClock = 0.f;
    LastQuarterBeat = -1;
    PulseValue = 0.f;
    LightFlash = 0.f;
    CurrentFreestyleLineIdx = -1;

    if (MicMesh)
    {
        MicMesh->SetRelativeLocation(MicBaseRelativeLocation);
    }
    if (RecLight)
    {
        RecLight->SetIntensity(0.f);
    }

    UpdateScreenParams(0.f);
}

FString ARetroBeatStation::GetActivePrompt(const ARetroCharacter* Player) const
{
    if (bCompleted) return FString();

    if (Stage == ERetroBeatStage::RecordingFreestyle)
    {
        return TEXT("Говори в микрофон — идёт запись фристайла...");
    }
    if (Stage == ERetroBeatStage::IgorEvaluating)
    {
        return TEXT("Славик оценивает твой фристайл...");
    }

    if (!IsPlayerInRange(Player)) return FString();

    if (ActiveLayers < MaxBeatLayers)
    {
        return FString::Printf(TEXT("[E] Добавить в бит: %s (%d/%d)"), GetLayerDisplayName(ActiveLayers), ActiveLayers, MaxBeatLayers);
    }
    if (Stage == ERetroBeatStage::ReadyForFreestyle)
    {
        return TEXT("[E] Записать фристайл под бит");
    }
    return FString();
}

FString ARetroBeatStation::GetObjectiveHudText() const
{
    switch (Stage)
    {
        case ERetroBeatStage::WaitingForBeat:
            return TEXT("Бит: 0/4 — добавь дорожки на компе на пьедестале.");
        case ERetroBeatStage::BuildingBeat:
            return FString::Printf(TEXT("Бит: %d/4 — следующий слой: %s."), ActiveLayers, GetLayerDisplayName(ActiveLayers));
        case ERetroBeatStage::ReadyForFreestyle:
            return TEXT("Бит готов (4/4)! Жми [E] у микрофона и запиши фристайл.");
        case ERetroBeatStage::RecordingFreestyle:
            return FString::Printf(TEXT("Запись фристайла: %.1f / %.1f с"), FMath::Min(FreestyleTimer, FreestyleDuration), FreestyleDuration);
        case ERetroBeatStage::IgorEvaluating:
            return TEXT("Славик оценивает твой фристайл...");
        case ERetroBeatStage::Completed:
            return TEXT("Трек записан! Славик пропустил тебя дальше по тропе.");
        default:
            return FString();
    }
}

float ARetroBeatStation::GetRecordingProgress() const
{
    if (FreestyleDuration <= KINDA_SMALL_NUMBER) return 0.f;
    return FMath::Clamp(FreestyleTimer / FreestyleDuration, 0.f, 1.f);
}

void ARetroBeatStation::ShowBark(const FString& Speaker, const FString& Line, float Duration) const
{
    if (ARetroPuzzleDirector* Director = BeatStationHelpers::FindDirector(GetWorld()))
    {
        Director->SayBark(Speaker, Line, nullptr, Duration);
    }
}
