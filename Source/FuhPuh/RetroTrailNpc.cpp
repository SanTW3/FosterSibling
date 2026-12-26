#include "RetroTrailNpc.h"
#include "RetroDialogue.h"
#include "RetroGameplay.h"
#include "RetroPauseMenu.h"
#include "RetroSawRoom.h"
#include "RetroShootingGallery.h"
#include "RetroBeatStation.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

ARetroTrailNpc::ARetroTrailNpc()
{
    PrimaryActorTick.bCanEverTick = true;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
    BodyMesh->SetupAttachment(Root);
    BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
    BodyMesh->SetRelativeScale3D(FVector(0.58f, 0.58f, 1.35f));

    HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
    HeadMesh->SetupAttachment(Root);
    HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, 162.f));
    HeadMesh->SetRelativeScale3D(FVector(0.42f, 0.42f, 0.46f));

    HatMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HatMesh"));
    HatMesh->SetupAttachment(Root);
    HatMesh->SetRelativeLocation(FVector(0.f, 0.f, 182.f));
    HatMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    HeldPropMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeldPropMesh"));
    HeldPropMesh->SetupAttachment(Root);
    HeldPropMesh->SetRelativeLocation(FVector(28.f, 22.f, 108.f));
    HeldPropMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    BloodPuddleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BloodPuddleMesh"));
    BloodPuddleMesh->SetupAttachment(Root);
    BloodPuddleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BloodPuddleMesh->SetCastShadow(false);
    BloodPuddleMesh->SetVisibility(false);
    BloodPuddleMesh->SetUsingAbsoluteLocation(true);
    BloodPuddleMesh->SetUsingAbsoluteRotation(true);
    BloodPuddleMesh->SetUsingAbsoluteScale(true);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneAsset(TEXT("/Engine/BasicShapes/Plane.Plane"));
    if (CylinderAsset.Succeeded()) BodyMesh->SetStaticMesh(CylinderAsset.Object);
    if (SphereAsset.Succeeded()) HeadMesh->SetStaticMesh(SphereAsset.Object);
    if (PlaneAsset.Succeeded()) BloodPuddleMesh->SetStaticMesh(PlaneAsset.Object);

    TrailBlocker = CreateDefaultSubobject<UBoxComponent>(TEXT("TrailBlocker"));
    TrailBlocker->SetupAttachment(Root);
    TrailBlocker->SetRelativeLocation(FVector(35.f, 0.f, 120.f));
    TrailBlocker->SetBoxExtent(FVector(35.f, 220.f, 140.f));
    TrailBlocker->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    TrailBlocker->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

    Dialogue = CreateDefaultSubobject<URetroDialogueComponent>(TEXT("Dialogue"));
}

void ARetroTrailNpc::BeginPlay()
{
    Super::BeginPlay();
    InitialLocation = GetActorLocation();
    BaseLocation = InitialLocation;
    TargetLocation = InitialLocation;

    DuelReactionWindow = FRetroUserSettings::Get().DuelWindowSeconds;

    if (!GunshotSound)
    {
        GunshotSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/RetroPrototype/Audio/S_ThreeKnocks.S_ThreeKnocks"));
    }

    if (Dialogue)
    {
        Dialogue->OnDialogueEvent.AddDynamic(this, &ARetroTrailNpc::HandleDialogueEvent);
        if (Dialogue->Nodes.Num() == 0)
        {
            if (Preset == ERetroNpcPreset::ConfusionDialogue)
            {
                SetupConfusionDialoguePreset();
            }
            else if (Preset == ERetroNpcPreset::PistolDuel)
            {
                SetupPistolDuelPreset();
            }
            else if (Preset == ERetroNpcPreset::SawExperiment)
            {
                SetupSawExperimentPreset();
            }
            else if (Preset == ERetroNpcPreset::ShootingGallery)
            {
                SetupShootingGalleryPreset();
            }
            else if (Preset == ERetroNpcPreset::BeatmakerIgor)
            {
                SetupBeatmakerIgorPreset();
            }
        }
    }

    if (Preset == ERetroNpcPreset::SawExperiment)
    {
        if (!LinkedSawRoom)
        {
            LinkedSawRoom = Cast<ARetroSawRoom>(UGameplayStatics::GetActorOfClass(this, ARetroSawRoom::StaticClass()));
        }
        if (LinkedSawRoom && !LinkedSawRoom->GuideNpc)
        {
            LinkedSawRoom->GuideNpc = this;
        }
    }
    else if (Preset == ERetroNpcPreset::ShootingGallery)
    {
        if (!LinkedGallery)
        {
            LinkedGallery = Cast<ARetroShootingGallery>(UGameplayStatics::GetActorOfClass(this, ARetroShootingGallery::StaticClass()));
        }
        if (LinkedGallery && !LinkedGallery->HostNpc)
        {
            LinkedGallery->HostNpc = this;
        }
    }
    else if (Preset == ERetroNpcPreset::BeatmakerIgor)
    {
        if (!LinkedBeatStation)
        {
            LinkedBeatStation = Cast<ARetroBeatStation>(UGameplayStatics::GetActorOfClass(this, ARetroBeatStation::StaticClass()));
        }
        if (LinkedBeatStation && !LinkedBeatStation->HostNpc)
        {
            LinkedBeatStation->HostNpc = this;
        }
    }

    const bool bSmokeTest = FParse::Param(FCommandLine::Get(), TEXT("RetroSmokeTest"));
    if (TrailBlocker)
    {
        // Keep TrailBlocker locked to the NPC's initial trail orientation so bFacePlayer never swings it into the player.
        TrailBlocker->SetUsingAbsoluteRotation(true);
        TrailBlocker->SetWorldRotation(GetActorRotation());
        if (!bBlockTrailUntilCompleted || bEncounterCompleted || bSmokeTest)
        {
            TrailBlocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
        else
        {
            TrailBlocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        }
    }
}

void ARetroTrailNpc::EndPlay(const EEndPlayReason::Type Reason)
{
    if (bDuelInputLocked)
    {
        if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
        {
            PC->SetIgnoreMoveInput(false);
        }
        bDuelInputLocked = false;
    }
    if (HidePistolRemain > 0.f || IsDuelActive())
    {
        if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
        {
            Hero->SetDuelPistolVisible(false);
        }
        HidePistolRemain = 0.f;
    }
    Super::EndPlay(Reason);
}

bool ARetroTrailNpc::IsDuelActive() const
{
    return DuelState == ERetroDuelState::Ready
        || DuelState == ERetroDuelState::Draw
        || DuelState == ERetroDuelState::FalseStart
        || DuelState == ERetroDuelState::Lost;
}

void ARetroTrailNpc::BeginDuelRound()
{
    DuelState = ERetroDuelState::Ready;
    DuelDelay = FMath::FRandRange(2.0f, 4.2f);
    DuelTimer = 0.f;
    DuelBannerTitle = TEXT("ГОТОВЬСЯ...");
    DuelBannerSubtitle = TEXT("Жди сигнала «ОГОНЬ!» — потом жми ЛКМ или E");
}

void ARetroTrailNpc::OnPlayerDuelShot()
{
    if (DuelState == ERetroDuelState::Ready)
    {
        DuelState = ERetroDuelState::FalseStart;
        DuelTimer = 0.f;
        DuelBannerTitle = TEXT("ФАЛЬСТАРТ!");
        DuelBannerSubtitle = TEXT("Слишком рано! Не стреляй до сигнала «ОГОНЬ!»");
        return;
    }

    if (DuelState == ERetroDuelState::Lost)
    {
        BeginDuelRound();
        return;
    }

    if (DuelState == ERetroDuelState::Draw)
    {
        DuelReactionTime = DuelTimer;
        DuelState = ERetroDuelState::Won;
        DuelBannerTitle.Empty();
        DuelBannerSubtitle.Empty();

        if (GunshotSound)
        {
            const float SfxVol = FRetroUserSettings::Get().GetEffectiveSfxVolume();
            if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
            {
                UGameplayStatics::PlaySoundAtLocation(this, GunshotSound, Pawn->GetActorLocation(), SfxVol);
            }
            else
            {
                UGameplayStatics::PlaySound2D(this, GunshotSound, SfxVol);
            }
        }

        if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
        {
            Hero->TriggerDuelPistolRecoil();
        }

        if (ScreamSound)
        {
            UGameplayStatics::PlaySoundAtLocation(this, ScreamSound, GetActorLocation(), FRetroUserSettings::Get().GetEffectiveVoiceVolume());
        }

        for (TActorIterator<ARetroPuzzleDirector> It(GetWorld()); It; ++It)
        {
            // ScreamSound was already played spatially above; pass nullptr to avoid double playback.
            It->SayBark(
                TEXT("БЛАГОРОДНЫЙ СЕМЁН"),
                TEXT("ААААААААА! МОЯ ШЛЯПА! МАМОЧКИ, ОН СТРЕЛЯЕТ! ПРОХОДИ, ТОЛЬКО НЕ ДОБИВАЙ!"),
                nullptr,
                5.5f
            );
            break;
        }

        // Collapse dramatically onto the forest floor, roll sideways off the trail, and expand a blood puddle.
        bDuelCollapsed = true;
        CollapseElapsed = 0.f;
        PuddleProgress = 0.f;
        ScreamPanicRemain = 0.f;
        bMovingAside = false;
        HidePistolRemain = 0.4f;

        FallOrigin = GetActorLocation();
        FallBaseYawRot = FRotator(0.f, GetActorRotation().Yaw, 0.f);
        RollRightDir = FallBaseYawRot.RotateVector(FVector(0.f, 1.f, 0.f)).GetSafeNormal();

        // Let the player walk freely past the fallen duelist while keeping Visibility trace for [E] dialogue.
        if (BodyMesh) BodyMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
        if (HeadMesh) HeadMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

        // Knock his hat dramatically off to the side on the dirt.
        if (HatMesh && HatMesh->GetStaticMesh())
        {
            HatMesh->SetUsingAbsoluteLocation(true);
            HatMesh->SetUsingAbsoluteRotation(true);
            HatMesh->SetWorldLocation(FallOrigin - RollRightDir * 55.f + FVector(0.f, 0.f, 2.f));
            HatMesh->SetWorldRotation(FRotator(28.f, FallBaseYawRot.Yaw + 38.f, -42.f));
        }

        // Reveal the expanding glossy crimson blood puddle flat beneath his fall/roll area.
        if (BloodPuddleMesh)
        {
            if (UMaterialInterface* BloodMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/Duel/M_BloodPuddle.M_BloodPuddle")))
            {
                BloodPuddleMesh->SetMaterial(0, BloodMat);
            }
            PuddleWorldLoc = FallOrigin + RollRightDir * 35.f + FVector(0.f, 0.f, 1.8f);
            BloodPuddleMesh->SetWorldLocation(PuddleWorldLoc);
            BloodPuddleMesh->SetWorldRotation(FRotator(0.f, FallBaseYawRot.Yaw, 0.f));
            BloodPuddleMesh->SetWorldScale3D(FVector(0.08f, 0.08f, 1.0f));
            BloodPuddleMesh->SetVisibility(true);
        }

        if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
        {
            PC->SetIgnoreMoveInput(false);
        }
        bDuelInputLocked = false;

        CompleteEncounter();
    }
}

void ARetroTrailNpc::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    switch (DuelState)
    {
        case ERetroDuelState::Ready:
            DuelTimer += DeltaSeconds;
            if (DuelTimer >= DuelDelay)
            {
                DuelState = ERetroDuelState::Draw;
                DuelTimer = 0.f;
                DuelBannerTitle = TEXT("ОГОНЬ!");
                DuelBannerSubtitle = TEXT("СТРЕЛЯЙ СЕЙЧАС! [ЛКМ / E]");
            }
            break;
        case ERetroDuelState::Draw:
            DuelTimer += DeltaSeconds;
            if (DuelTimer > DuelReactionWindow)
            {
                DuelState = ERetroDuelState::Lost;
                DuelTimer = 0.f;
                DuelBannerTitle = TEXT("СЕМЁН ОПЕРЕДИЛ ТЕБЯ!");
                DuelBannerSubtitle = TEXT("Нажми ЛКМ или E, чтобы взять реванш");
                if (GunshotSound)
                {
                    UGameplayStatics::PlaySoundAtLocation(this, GunshotSound, GetActorLocation(), FRetroUserSettings::Get().GetEffectiveSfxVolume());
                }
            }
            break;
        case ERetroDuelState::FalseStart:
            DuelTimer += DeltaSeconds;
            if (DuelTimer >= 1.6f)
            {
                BeginDuelRound();
            }
            break;
        default:
            break;
    }

    if (HidePistolRemain > 0.f)
    {
        HidePistolRemain = FMath::Max(0.f, HidePistolRemain - DeltaSeconds);
        if (HidePistolRemain <= 0.f)
        {
            if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
            {
                Hero->SetDuelPistolVisible(false);
            }
        }
    }

    if (bDuelCollapsed)
    {
        CollapseElapsed += DeltaSeconds;

        // Smoothly expand the glossy crimson blood puddle over ~3.2 seconds.
        if (BloodPuddleMesh && PuddleProgress < 1.f)
        {
            PuddleProgress = FMath::Clamp(CollapseElapsed / 3.2f, 0.f, 1.f);
            const float SmoothPool = FMath::InterpEaseOut(0.f, 1.f, PuddleProgress, 2.0f);
            const float SX = FMath::Lerp(0.08f, 2.45f, SmoothPool);
            const float SY = FMath::Lerp(0.08f, 2.20f, SmoothPool);
            BloodPuddleMesh->SetWorldLocation(PuddleWorldLoc);
            BloodPuddleMesh->SetWorldScale3D(FVector(SX, SY, 1.0f));
        }

        constexpr float FallDuration = 0.45f;
        const FVector ForwardDir = FallBaseYawRot.Vector().GetSafeNormal();
        const FQuat BaseYawQ = FallBaseYawRot.Quaternion();

        if (CollapseElapsed <= FallDuration)
        {
            // Phase 1: tip dramatically onto his back on the forest floor.
            const float Alpha = FMath::InterpEaseIn(0.f, 1.f, CollapseElapsed / FallDuration, 2.2f);
            const FQuat TipQ(FVector(0.f, 1.f, 0.f), FMath::DegreesToRadians(-90.f * Alpha));
            SetActorLocation(FallOrigin - ForwardDir * (20.f * Alpha) + FVector(0.f, 0.f, 29.f * Alpha));
            SetActorRotation(BaseYawQ * TipQ);
        }
        else
        {
            // Phase 2: roll frantically back and forth sideways off the center of the trail, then sprawl motionless.
            const float RollTime = FMath::Min(CollapseElapsed - FallDuration, CollapseRollDuration - FallDuration);
            const float RollLen = CollapseRollDuration - FallDuration;
            const float Norm = FMath::Clamp(RollTime / RollLen, 0.f, 1.f);
            const float Drift = FMath::SmoothStep(0.f, 1.f, Norm) * 135.f;
            const float WiggleEnv = (CollapseElapsed < CollapseRollDuration) ? (1.f - 0.55f * Norm) : 0.f;
            const float Wiggle = FMath::Sin(RollTime * 5.2f) * 52.f * WiggleEnv;
            const float LateralDist = Drift + Wiggle;
            const float RollBounce = (CollapseElapsed < CollapseRollDuration)
                ? FMath::Abs(FMath::Sin(RollTime * 10.4f)) * 5.f * (1.f - Norm)
                : 0.f;

            const FQuat TipQ(FVector(0.f, 1.f, 0.f), FMath::DegreesToRadians(-90.f));
            const float RollDeg = (LateralDist / 29.f) * (180.f / PI);
            const FQuat SpinQ(FVector(0.f, 0.f, 1.f), FMath::DegreesToRadians(RollDeg));

            SetActorLocation(FallOrigin - ForwardDir * 20.f + RollRightDir * LateralDist + FVector(0.f, 0.f, 29.f + RollBounce));
            SetActorRotation(BaseYawQ * TipQ * SpinQ);
        }
        return;
    }

    if (bMovingAside)
    {
        BaseLocation = FMath::VInterpTo(BaseLocation, TargetLocation, DeltaSeconds, 3.5f);
        if (FVector::DistSquared(BaseLocation, TargetLocation) < 4.f)
        {
            BaseLocation = TargetLocation;
            bMovingAside = false;
        }
    }

    if (ScreamPanicRemain > 0.f)
    {
        ScreamPanicRemain = FMath::Max(0.f, ScreamPanicRemain - DeltaSeconds);
        const float HopZ = FMath::Abs(FMath::Sin(ScreamPanicRemain * 18.f)) * 42.f;
        SetActorLocation(BaseLocation + FVector(0.f, 0.f, HopZ));
        FRotator SpinRot = GetActorRotation();
        SpinRot.Yaw += DeltaSeconds * 780.f;
        SetActorRotation(SpinRot);
    }
    else
    {
        const FVector Cur = GetActorLocation();
        if (bMovingAside || FVector::DistSquared(Cur, BaseLocation) > 0.25f)
        {
            const float SettledZ = FMath::FInterpTo(Cur.Z, BaseLocation.Z, DeltaSeconds, 10.f);
            SetActorLocation(FVector(BaseLocation.X, BaseLocation.Y, SettledZ));
        }

        if (bFacePlayer)
        {
            if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
            {
                FVector Dir = Pawn->GetActorLocation() - GetActorLocation();
                Dir.Z = 0.f;
                if (!Dir.IsNearlyZero())
                {
                    const FRotator Desired = Dir.Rotation();
                    const FRotator Smoothed = FMath::RInterpTo(GetActorRotation(), FRotator(0.f, Desired.Yaw, 0.f), DeltaSeconds, 6.f);
                    SetActorRotation(Smoothed);
                }
            }
        }
    }
}

void ARetroTrailNpc::HandleDialogueEvent(FName EventTag)
{
    if (EventTag == FName("CompleteEncounter"))
    {
        CompleteEncounter();
    }
    else if (EventTag == FName("StartSawExperiment"))
    {
        if (bEncounterCompleted) return;

        for (TActorIterator<ARetroPuzzleDirector> It(GetWorld()); It; ++It)
        {
            It->CloseDialogue();
            break;
        }

        if (!LinkedSawRoom)
        {
            LinkedSawRoom = Cast<ARetroSawRoom>(UGameplayStatics::GetActorOfClass(this, ARetroSawRoom::StaticClass()));
        }
        if (LinkedSawRoom)
        {
            if (!LinkedSawRoom->GuideNpc) LinkedSawRoom->GuideNpc = this;
            if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
            {
                LinkedSawRoom->StartEncounter(Hero);
            }
        }
    }
    else if (EventTag == FName("StartShootingGallery"))
    {
        if (bEncounterCompleted) return;

        for (TActorIterator<ARetroPuzzleDirector> It(GetWorld()); It; ++It)
        {
            It->CloseDialogue();
            break;
        }

        if (!LinkedGallery)
        {
            LinkedGallery = Cast<ARetroShootingGallery>(UGameplayStatics::GetActorOfClass(this, ARetroShootingGallery::StaticClass()));
        }
        if (LinkedGallery)
        {
            if (!LinkedGallery->HostNpc) LinkedGallery->HostNpc = this;
            if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
            {
                LinkedGallery->StartShooting(Hero);
            }
        }
    }
    else if (EventTag == FName("StartDuel"))
    {
        if (bEncounterCompleted || IsDuelActive()) return;

        for (TActorIterator<ARetroPuzzleDirector> It(GetWorld()); It; ++It)
        {
            It->CloseDialogue();
            break;
        }

        if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
        {
            PC->SetIgnoreMoveInput(true);
            bDuelInputLocked = true;
            if (APawn* Pawn = PC->GetPawn())
            {
                Pawn->ConsumeMovementInputVector();
                if (auto* Char = Cast<ACharacter>(Pawn))
                {
                    if (auto* MoveComp = Char->GetCharacterMovement())
                    {
                        MoveComp->StopMovementImmediately();
                    }
                }
                FVector EyeLoc;
                FRotator EyeRot;
                PC->GetPlayerViewPoint(EyeLoc, EyeRot);
                const FVector AimTarget = GetActorLocation() + FVector(0.f, 0.f, 130.f);
                const FRotator AimRot = (AimTarget - EyeLoc).Rotation();
                PC->SetControlRotation(FRotator(FMath::ClampAngle(AimRot.Pitch, -45.f, 45.f), AimRot.Yaw, 0.f));
            }
        }

        if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
        {
            Hero->SetDuelPistolVisible(true);
        }

        BeginDuelRound();
    }
}

void ARetroTrailNpc::CompleteEncounter()
{
    if (bEncounterCompleted) return;
    bEncounterCompleted = true;

    if (TrailBlocker)
    {
        TrailBlocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    if (!bDuelCollapsed)
    {
        TargetLocation = InitialLocation + GetActorRotation().RotateVector(StepAsideOffset);
        bMovingAside = true;
    }

    if (!CompletedObjective.IsEmpty())
    {
        for (TActorIterator<ARetroPuzzleDirector> It(GetWorld()); It; ++It)
        {
            It->Objective = CompletedObjective.ToString();
            break;
        }
    }

    OnEncounterCompleted.Broadcast(this);
}

void ARetroTrailNpc::ResetNpc()
{
    bEncounterCompleted = false;
    bMovingAside = false;
    BaseLocation = InitialLocation;
    TargetLocation = InitialLocation;
    SetActorLocation(InitialLocation);

    if (bDuelCollapsed)
    {
        bDuelCollapsed = false;
        CollapseElapsed = 0.f;
        PuddleProgress = 0.f;
        if (BloodPuddleMesh) BloodPuddleMesh->SetVisibility(false);
        if (BodyMesh) BodyMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
        if (HeadMesh) HeadMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
    }

    DuelState = ERetroDuelState::Inactive;
    DuelBannerTitle.Empty();
    DuelBannerSubtitle.Empty();

    if (Dialogue)
    {
        Dialogue->StartNodeIndex = 0;
        if (Preset == ERetroNpcPreset::SawExperiment || Preset == ERetroNpcPreset::ShootingGallery || Preset == ERetroNpcPreset::BeatmakerIgor)
        {
            Dialogue->RepeatNodeIndex = 0;
        }
    }

    if (Preset == ERetroNpcPreset::SawExperiment || Preset == ERetroNpcPreset::ShootingGallery || Preset == ERetroNpcPreset::BeatmakerIgor)
    {
        bBlockTrailUntilCompleted = true;
    }

    const bool bSmokeTest = FParse::Param(FCommandLine::Get(), TEXT("RetroSmokeTest"));
    if (TrailBlocker)
    {
        if (bBlockTrailUntilCompleted && !bSmokeTest)
        {
            TrailBlocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        }
        else
        {
            TrailBlocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
    }
}

void ARetroTrailNpc::FinishSawExperiment()
{
    bBlockTrailUntilCompleted = false;
    if (TrailBlocker)
    {
        TrailBlocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    if (Dialogue && Dialogue->Nodes.IsValidIndex(3))
    {
        Dialogue->StartNodeIndex = 3;
        Dialogue->RepeatNodeIndex = 3;
    }

    if (ThankYouVoice)
    {
        UGameplayStatics::PlaySoundAtLocation(
            this,
            ThankYouVoice,
            GetActorLocation(),
            FRetroUserSettings::Get().GetEffectiveVoiceVolume()
        );
    }

    for (TActorIterator<ARetroPuzzleDirector> It(GetWorld()); It; ++It)
    {
        // Pass nullptr for VoiceClip since ThankYouVoice is already played spatially above.
        It->SayBark(
            TEXT("ЛАБОРАНТ ГЛЕБ"),
            TEXT("Огромное спасибо за участие в эксперименте! Данные потрясающие. Проходи смело дальше!"),
            nullptr,
            5.5f
        );
        break;
    }

    CompleteEncounter();
}

void ARetroTrailNpc::FinishShootingGallery()
{
    bBlockTrailUntilCompleted = false;
    if (TrailBlocker)
    {
        TrailBlocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    if (Dialogue && Dialogue->Nodes.IsValidIndex(3))
    {
        Dialogue->StartNodeIndex = 3;
        Dialogue->RepeatNodeIndex = 3;
    }

    if (GalleryWinVoice)
    {
        UGameplayStatics::PlaySoundAtLocation(
            this,
            GalleryWinVoice,
            GetActorLocation(),
            FRetroUserSettings::Get().GetEffectiveVoiceVolume()
        );
    }

    for (TActorIterator<ARetroPuzzleDirector> It(GetWorld()); It; ++It)
    {
        // Pass nullptr for VoiceClip since GalleryWinVoice is already played spatially above.
        It->SayBark(
            TEXT("СМОТРИТЕЛЬ ФЕДЯ"),
            TEXT("Вот это глаз-алмаз! Все восемь мишеней в полёте! Проходи смело, меткий гражданин!"),
            nullptr,
            5.5f
        );
        break;
    }

    CompleteEncounter();
}

void ARetroTrailNpc::FinishBeatmakerEncounter(bool bPlayVoice)
{
    bBlockTrailUntilCompleted = false;
    if (TrailBlocker)
    {
        TrailBlocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    if (Dialogue && Dialogue->Nodes.IsValidIndex(2))
    {
        Dialogue->StartNodeIndex = 2;
        Dialogue->RepeatNodeIndex = 2;
    }

    if (bPlayVoice)
    {
        if (IgorReviewVoice)
        {
            UGameplayStatics::PlaySoundAtLocation(
                this,
                IgorReviewVoice,
                GetActorLocation(),
                FRetroUserSettings::Get().GetEffectiveVoiceVolume()
            );
        }

        for (TActorIterator<ARetroPuzzleDirector> It(GetWorld()); It; ++It)
        {
            // Pass nullptr for VoiceClip since IgorReviewVoice is already played spatially above.
            It->SayBark(
                TEXT("ПРОДЮСЕР СЛАВИК"),
                TEXT("Йоу, Игорь, это чистая платина! Флоу такой, что даже туман в лесу поредел! Проходи, легенда!"),
                nullptr,
                5.5f
            );
            break;
        }
    }

    CompleteEncounter();
}

void ARetroTrailNpc::SetupConfusionDialoguePreset()
{
    if (!Dialogue) return;

    Dialogue->SpeakerName = FText::FromString(TEXT("Ефим — сторож тропы"));
    Dialogue->InteractionPrompt = FText::FromString(TEXT("[E] Поговорить — Ефим"));
    Dialogue->bPlayVoiceAtActorLocation = true;
    Dialogue->StartNodeIndex = 0;
    Dialogue->RepeatNodeIndex = 8;

    if (CompletedObjective.IsEmpty())
    {
        CompletedObjective = FText::FromString(TEXT("Ефим пропустил тебя. Иди дальше по лесной тропе."));
    }

    // Node 0: Intro — absurd gatekeeping
    FRetroDialogueNode N0;
    N0.Line = FText::FromString(TEXT("Стой! Дальше проход закрыт. У меня тут официальный перерыв на размышления о смысле пней."));
    N0.Choices = {
        { FText::FromString(TEXT("Меня старик прислал чинить поломку, иначе туман всё накроет!")), 1, NAME_None },
        { FText::FromString(TEXT("Какие ещё пни? Отойди по-хорошему!")), 2, NAME_None },
        { FText::FromString(TEXT("Пожалей меня, брат... я сегодня такое пережил...")), 3, NAME_None }
    };

    // Node 1: Logical argument -> absurd deflection
    FRetroDialogueNode N1;
    N1.Line = FText::FromString(TEXT("Ой, да каждый второй тут «от старика». Вчера белка пробегала — тоже кричала, что по срочному делу. А справка от белки у тебя есть?"));
    N1.Choices = {
        { FText::FromString(TEXT("Какая справка?! Я человек, а не белка!")), 4, NAME_None },
        { FText::FromString(TEXT("Нету справки... я даже не завтракал, меня дверной замок обхамил!")), 5, NAME_None },
        { FText::FromString(TEXT("Давай я просто тебя обойду?")), 2, NAME_None }
    };

    // Node 2: Threat/pushy -> stubborn loop
    FRetroDialogueNode N2;
    N2.Line = FText::FromString(TEXT("Ого, какой дерзкий! Нет уж, с таким тоном я вообще второй перерыв открою. Подумай над своим поведением и попробуй ещё раз."));
    N2.NextNodeIndex = 0;

    // Node 3: First pity attempt -> he's skeptical, push harder!
    FRetroDialogueNode N3;
    N3.Line = FText::FromString(TEXT("Прям «такое»? Ну давай, удиви меня. Только без вранья — я насквозь вижу, когда человек просто хочет пройти по моей любимой кочке."));
    N3.Choices = {
        { FText::FromString(TEXT("Меня в подвале запер говорящий замок и заставил дёргать ржавые рычаги!")), 5, NAME_None },
        { FText::FromString(TEXT("У меня просто лапки замёрзли, пропусти по-братски.")), 4, NAME_None },
        { FText::FromString(TEXT("Ладно, забудь, ты сам какой-то странный.")), 2, NAME_None }
    };

    // Node 4: Absurd confusion loop
    FRetroDialogueNode N4;
    N4.Line = FText::FromString(TEXT("Подожди... если ты не белка, но у тебя замёрзли лапки, значит ты... утка? Уткам по вторникам вообще вход только с батоном!"));
    N4.Choices = {
        { FText::FromString(TEXT("Я не утка! Я просто устал, хочу починить штуку и пойти домой спать...")), 6, NAME_None },
        { FText::FromString(TEXT("Сегодня вообще-то не вторник!")), 2, NAME_None },
        { FText::FromString(TEXT("Кря. Дай пройти, пожалуйста.")), 5, NAME_None }
    };

    // Node 5: Getting sympathetic — one final absurd sob push seals the deal!
    FRetroDialogueNode N5;
    N5.Line = FText::FromString(TEXT("Хм... говорящий замок, говоришь? Знаю этого нахала, он и мне как-то нахамил. Но всё равно, почему я должен тебя жалеть?"));
    N5.Choices = {
        { FText::FromString(TEXT("Потому что если я не успею, дед напишет мне ещё три сообщения капсом...")), 7, FName("CompleteEncounter") },
        { FText::FromString(TEXT("Потому что я сильнее тебя!")), 2, NAME_None },
        { FText::FromString(TEXT("А потому что я заблужусь в тумане и буду сниться тебе в кошмарах.")), 6, NAME_None }
    };

    // Node 6: Almost there — final pity clinch
    FRetroDialogueNode N6;
    N6.Line = FText::FromString(TEXT("Ох... знаешь, у меня аж в глазу защипало. Или это мошка залетела. Скажи честно — тебе правда так тяжко?"));
    N6.Choices = {
        { FText::FromString(TEXT("Хуже некуда. Даже замок на двери ржал надо мной. Пусти, а?")), 7, FName("CompleteEncounter") },
        { FText::FromString(TEXT("Да нормально всё, я прикалываюсь.")), 2, NAME_None }
    };

    // Node 7: Victory! Efim takes pity and steps aside
    FRetroDialogueNode N7;
    N7.Line = FText::FromString(TEXT("Да что ж за жизнь-то такая... Всё, всё, не плачь! Проходи, бедолага. Только осторожнее там дальше — народ на тропе сегодня совсем дикий."));
    N7.NextNodeIndex = INDEX_NONE;

    // Node 8: Repeat line after he already stepped aside
    FRetroDialogueNode N8;
    N8.Line = FText::FromString(TEXT("Я ж тебя уже пропустил! Иди давай, пока дед снова капсом не написал."));
    N8.NextNodeIndex = INDEX_NONE;

    Dialogue->Nodes = { N0, N1, N2, N3, N4, N5, N6, N7, N8 };
}

void ARetroTrailNpc::SetupPistolDuelPreset()
{
    if (!Dialogue) return;

    Dialogue->SpeakerName = FText::FromString(TEXT("Благородный Семён"));
    Dialogue->InteractionPrompt = FText::FromString(TEXT("[E] Поговорить — Семён"));
    Dialogue->bPlayVoiceAtActorLocation = true;
    Dialogue->StartNodeIndex = 0;
    Dialogue->RepeatNodeIndex = 5;

    if (CompletedObjective.IsEmpty())
    {
        CompletedObjective = FText::FromString(TEXT("Семён накричался и пропустил тебя. Иди дальше по тропе."));
    }

    // Node 0: Intro — dramatic hat/twig accusation
    FRetroDialogueNode N0;
    N0.Line = FText::FromString(TEXT("Стой, негодяй! Ты только что косо посмотрел на мою великолепную шляпу... и, кажется, наступил на мою любимую ветку! Это оскорбление чести!"));
    N0.Choices = {
        { FText::FromString(TEXT("Я готов к благородной дуэли! Доставай пистолет!")), INDEX_NONE, FName("StartDuel") },
        { FText::FromString(TEXT("Случайно вышло... но ладно, стреляемся, раз ты такой обидчивый.")), INDEX_NONE, FName("StartDuel") },
        { FText::FromString(TEXT("Какая дуэль? Я просто иду мимо!")), 1, NAME_None }
    };

    // Node 1: Refusal loop 1
    FRetroDialogueNode N1;
    N1.Line = FText::FromString(TEXT("Мимо?! В моём лесу мимо ходят только белки и трусы! Моя шляпа требует сатисфакции. Не увиливай!"));
    N1.Choices = {
        { FText::FromString(TEXT("Ладно, уговорил. По рукам — дуэль!")), INDEX_NONE, FName("StartDuel") },
        { FText::FromString(TEXT("Серьёзно, из-за ветки и шляпы?!")), 2, NAME_None },
        { FText::FromString(TEXT("Я вообще боюсь громких звуков...")), 3, NAME_None }
    };

    // Node 2: Absurd pride about the twig and heirloom hat
    FRetroDialogueNode N2;
    N2.Line = FText::FromString(TEXT("Эту ветку мне подарил сам дятел! А шляпа вообще фамильная — с ней дед трижды побеждал ежа! Выбора нет, сударь: пистолеты!"));
    N2.Choices = {
        { FText::FromString(TEXT("За такую шляпу грех не постреляться. К барьеру!")), INDEX_NONE, FName("StartDuel") },
        { FText::FromString(TEXT("Ну всё, ты сам напросился. Начинаем!")), INDEX_NONE, FName("StartDuel") },
        { FText::FromString(TEXT("Может, всё-таки разойдёмся миром?")), 4, NAME_None }
    };

    // Node 3: Teasing cowardice
    FRetroDialogueNode N3;
    N3.Line = FText::FromString(TEXT("Ой, да не бойся, я буду стрелять благородно — почти не глядя! Ну, или немного с криком... Короче, бери пистолет!"));
    N3.Choices = {
        { FText::FromString(TEXT("Хорошо, сдаюсь. Давай свою дуэль.")), INDEX_NONE, FName("StartDuel") },
        { FText::FromString(TEXT("Звучит подозрительно... но я согласен!")), INDEX_NONE, FName("StartDuel") },
        { FText::FromString(TEXT("Ни за что!")), 1, NAME_None }
    };

    // Node 4: Loop back to start
    FRetroDialogueNode N4;
    N4.Line = FText::FromString(TEXT("Миром? Ха! Вот когда моя шляпа получит извинения свинцом... в смысле, дуэльным этикетом — тогда и пойдёшь. Так что?"));
    N4.Choices = {
        { FText::FromString(TEXT("Ладно, вставай на позицию!")), INDEX_NONE, FName("StartDuel") },
        { FText::FromString(TEXT("Пожалуй, проще стрельнуть, чем спорить.")), INDEX_NONE, FName("StartDuel") },
        { FText::FromString(TEXT("Подумаю ещё секунду.")), 0, NAME_None }
    };

    // Node 5: Repeat node after player wins the duel
    FRetroDialogueNode N5;
    N5.Line = FText::FromString(TEXT("П-проходи, пожалуйста... только пистолет убери! И шляпу мою больше не пугай, она у меня впечатлительная..."));
    N5.NextNodeIndex = INDEX_NONE;

    Dialogue->Nodes = { N0, N1, N2, N3, N4, N5 };
}

void ARetroTrailNpc::SetupSawExperimentPreset()
{
    if (!Dialogue) return;

    Dialogue->SpeakerName = FText::FromString(TEXT("Лаборант Глеб"));
    Dialogue->InteractionPrompt = FText::FromString(TEXT("[E] Поговорить — Глеб"));
    Dialogue->bPlayVoiceAtActorLocation = true;
    Dialogue->StartNodeIndex = 0;
    Dialogue->RepeatNodeIndex = 0;

    if (CompletedObjective.IsEmpty())
    {
        CompletedObjective = FText::FromString(TEXT("Глеб поблагодарил тебя и пропустил дальше. Иди по лесной тропе."));
    }

    // Node 0: Friendly/slightly eerie lab assistant inviting player to a "небольшой научный эксперимент"
    FRetroDialogueNode N0;
    N0.Line = FText::FromString(TEXT("Ага, доброволец! Проход дальше временно закрыт на замеры. Не хочешь поучаствовать в небольшом научном эксперименте? Делов на пару минут — пара бросков мячом и прогулка по вентиляции."));
    N0.Choices = {
        { FText::FromString(TEXT("Ладно, давай свой эксперимент. Пошли.")), INDEX_NONE, FName("StartSawExperiment") },
        { FText::FromString(TEXT("Вентиляция?.. А это вообще безопасно?")), 1, NAME_None },
        { FText::FromString(TEXT("Некогда мне, пусти просто дальше!")), 2, NAME_None }
    };

    // Node 1: Absurd safety reassurance
    FRetroDialogueNode N1;
    N1.Line = FText::FromString(TEXT("Полностью безопасно! Ну, почти. Вчера лампочку в подвале поменяли, а стол над люком даже не кусается. Ну что, записываю тебя в журнал?"));
    N1.Choices = {
        { FText::FromString(TEXT("Уговорил. Веди в подвал.")), INDEX_NONE, FName("StartSawExperiment") },
        { FText::FromString(TEXT("Звучит сомнительно. Я лучше откажусь.")), 2, NAME_None }
    };

    // Node 2: Polite refusal loop
    FRetroDialogueNode N2;
    N2.Line = FText::FromString(TEXT("Понимаю, дела срочные... но без одного испытуемого кафедра мне тропу не откроет. Подумай — это правда быстро, а потом сразу пропущу!"));
    N2.Choices = {
        { FText::FromString(TEXT("Ладно, будь по-твоему. Начинаем эксперимент.")), INDEX_NONE, FName("StartSawExperiment") },
        { FText::FromString(TEXT("Дай ещё раз послушаю, что там надо делать.")), 0, NAME_None }
    };

    // Node 3: Repeat line after completing the Saw Room experiment
    FRetroDialogueNode N3;
    N3.Line = FText::FromString(TEXT("Огромное спасибо за участие в эксперименте! Данные просто потрясающие. Проходи смело дальше по тропе!"));
    N3.NextNodeIndex = INDEX_NONE;

    Dialogue->Nodes = { N0, N1, N2, N3 };
}

void ARetroTrailNpc::SetupShootingGalleryPreset()
{
    if (!Dialogue) return;

    Dialogue->SpeakerName = FText::FromString(TEXT("Смотритель тира Федя"));
    Dialogue->InteractionPrompt = FText::FromString(TEXT("[E] Поговорить — Федя"));
    Dialogue->bPlayVoiceAtActorLocation = true;
    Dialogue->StartNodeIndex = 0;
    Dialogue->RepeatNodeIndex = 0;

    if (CompletedObjective.IsEmpty())
    {
        CompletedObjective = FText::FromString(TEXT("Тир пройден! Федя пропустил тебя дальше по тропе."));
    }

    // Node 0: Cheerful Shurik/Operation-Y style carnival barker intro
    FRetroDialogueNode N0;
    N0.Line = FText::FromString(TEXT("Эге-гей, гражданин прохожий! Тир на профилактику не закрываем, зато тропу без меткого выстрела не отдаём! Выбьешь 8 мишеней — пропущу хоть с музыкой!"));
    N0.Choices = {
        { FText::FromString(TEXT("Давай ружьё! Сейчас покажу класс.")), INDEX_NONE, FName("StartShootingGallery") },
        { FText::FromString(TEXT("А при чём тут тир? Мне срочно надо!")), 1, NAME_None },
        { FText::FromString(TEXT("Мишени там точно не живые?")), 2, NAME_None }
    };

    // Node 1: Operation-Y humor
    FRetroDialogueNode N1;
    N1.Line = FText::FromString(TEXT("Эх, молодёжь! В операции «Ы» и то время на подготовку находили! Берём винтовочку, восемь раз — бац-бац — и свободен как птица."));
    N1.Choices = {
        { FText::FromString(TEXT("Ладно, погнали стрелять!")), INDEX_NONE, FName("StartShootingGallery") },
        { FText::FromString(TEXT("Дай секунду собраться.")), INDEX_NONE, NAME_None }
    };

    // Node 2: Reassurance about the moving photo targets
    FRetroDialogueNode N2;
    N2.Line = FText::FromString(TEXT("Не живые, но очень фотогеничные! Надёжно сидят на рельсах, никуда не убегут — только кругом катаются. Попробуешь?"));
    N2.Choices = {
        { FText::FromString(TEXT("Уговорил, к прилавку!")), INDEX_NONE, FName("StartShootingGallery") },
        { FText::FromString(TEXT("Напомни правила ещё раз.")), 0, NAME_None }
    };

    // Node 3: Repeat line after completing the shooting gallery
    FRetroDialogueNode N3;
    N3.Line = FText::FromString(TEXT("Вот это глаз-алмаз! Прямо как в лучшем санатории! Иди смело дальше по тропе, меткий ты наш!"));
    N3.NextNodeIndex = INDEX_NONE;

    Dialogue->Nodes = { N0, N1, N2, N3 };
}

void ARetroTrailNpc::SetupBeatmakerIgorPreset()
{
    if (!Dialogue) return;

    Dialogue->SpeakerName = FText::FromString(TEXT("Продюсер Славик"));
    Dialogue->InteractionPrompt = FText::FromString(TEXT("[E] Поговорить — Продюсер Славик"));
    Dialogue->bPlayVoiceAtActorLocation = true;
    Dialogue->StartNodeIndex = 0;
    Dialogue->RepeatNodeIndex = 0;

    if (CompletedObjective.IsEmpty())
    {
        CompletedObjective = FText::FromString(TEXT("Славик в восторге от фристайла Игоря! Иди дальше по лесной тропе."));
    }

    // Node 0: Relaxed beatmaker intro explaining the pedestal PC (4 layers) + mic freestyle.
    FRetroDialogueNode N0;
    N0.Line = FText::FromString(TEXT("Йоу, Игорь, тормозни! Без свежего дропа дальше по тропе не пускаю — такие правила студии. Подходи к компу на пьедестале, докинь все четыре слоя в бит, а потом жми [E] у микрофона и запиши фристайл!"));
    N0.Choices = {
        { FText::FromString(TEXT("Понял, сейчас соберу бит и зачитаю!")), INDEX_NONE, NAME_None },
        { FText::FromString(TEXT("Зачем тебе фристайл посреди леса?")), 1, NAME_None }
    };

    // Node 1: Light humorous justification
    FRetroDialogueNode N1;
    N1.Line = FText::FromString(TEXT("А ты пробовал качать сосны тишиной? Вот и я нет! Короче, нажимай [E] на компе — ударные, бас, мелодия, хэты — и давай к микрофону. Верю в твой флоу!"));
    N1.Choices = {
        { FText::FromString(TEXT("Ладно, иду к пьедесталу!")), INDEX_NONE, NAME_None },
        { FText::FromString(TEXT("Повтори ещё раз, что нужно сделать.")), 0, NAME_None }
    };

    // Node 2: Repeat congratulatory line after completing the beatmaker encounter
    FRetroDialogueNode N2;
    N2.Line = FText::FromString(TEXT("Йоу, Игорь, легенда! Твой трек до сих пор качает весь лес! Проходи смело дальше, только не забудь меня, когда на обложку попадёшь!"));
    N2.NextNodeIndex = INDEX_NONE;

    Dialogue->Nodes = { N0, N1, N2 };
}
