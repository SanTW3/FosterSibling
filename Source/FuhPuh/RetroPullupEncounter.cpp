#include "RetroPullupEncounter.h"
#include "RetroDialogue.h"
#include "RetroGameplay.h"
#include "RetroPauseMenu.h"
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
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace PullupHelpers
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

    UMaterialInterface* TryLoadBasicMaterial()
    {
        const FString PackageName(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
        if (!FPackageName::DoesPackageExist(PackageName)) return nullptr;
        return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    }

    void TintMesh(UStaticMeshComponent* Comp, UMaterialInterface* BaseMat, const FLinearColor& Color)
    {
        if (!Comp || !BaseMat || !Comp->GetStaticMesh()) return;
        if (UMaterialInstanceDynamic* MID = Comp->CreateDynamicMaterialInstance(0, BaseMat))
        {
            MID->SetVectorParameterValue(TEXT("Color"), Color);
        }
    }

    ARetroPuzzleDirector* FindPullupDirector(UWorld* World)
    {
        if (!World) return nullptr;
        for (TActorIterator<ARetroPuzzleDirector> It(World); It; ++It)
        {
            return *It;
        }
        return nullptr;
    }
}

ARetroPullupEncounter::ARetroPullupEncounter()
{
    PrimaryActorTick.bCanEverTick = true;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    UStaticMesh* CubeMesh = CubeAsset.Succeeded() ? CubeAsset.Object : nullptr;
    UStaticMesh* CylMesh = CylAsset.Succeeded() ? CylAsset.Object : nullptr;
    UStaticMesh* SphereMesh = SphereAsset.Succeeded() ? SphereAsset.Object : nullptr;

    BarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BarMesh"));
    BarMesh->SetupAttachment(Root);
    BarMesh->SetCollisionProfileName(TEXT("BlockAll"));

    auto MakeFallbackPart = [&](const FName& Name, USceneComponent* Parent, UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale, bool bCollide)
    {
        UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(Parent);
        Part->SetRelativeLocation(Loc);
        Part->SetRelativeRotation(Rot);
        Part->SetRelativeScale3D(Scale);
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

    // Fallback pull-up bar: two vertical steel pillars + horizontal cylinder crossbar at Z = 235 cm along Y.
    FallbackBarParts.Add(MakeFallbackPart(TEXT("FallbackPillarL"), Root, CubeMesh, FVector(0.f, -92.f, 120.f), FRotator::ZeroRotator, FVector(0.14f, 0.14f, 2.40f), true));
    FallbackBarParts.Add(MakeFallbackPart(TEXT("FallbackPillarR"), Root, CubeMesh, FVector(0.f, 92.f, 120.f), FRotator::ZeroRotator, FVector(0.14f, 0.14f, 2.40f), true));
    FallbackBarParts.Add(MakeFallbackPart(TEXT("FallbackCrossbar"), Root, CylMesh, FVector(0.f, 0.f, 235.f), FRotator(0.f, 0.f, 90.f), FVector(0.07f, 0.07f, 1.92f), true));

    // Trail blocker stops pawn passage until completed while allowing Visibility traces for interaction/dialogue.
    TrailBlocker = CreateDefaultSubobject<UBoxComponent>(TEXT("TrailBlocker"));
    TrailBlocker->SetupAttachment(Root);
    TrailBlocker->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
    TrailBlocker->SetBoxExtent(FVector(50.f, 360.f, 160.f));
    TrailBlocker->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    TrailBlocker->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

    // PS1 Duo actors (hidden until IntroFlyIn)
    FriendAMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FriendAMesh"));
    FriendAMesh->SetupAttachment(Root);
    FriendAMesh->SetRelativeLocation(FVector(75.f, -145.f, 700.f));
    FriendAMesh->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
    FriendAMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FriendAMesh->SetVisibility(false);

    FallbackFriendAParts.Add(MakeFallbackPart(TEXT("FriendAFallbackBody"), FriendAMesh, CylMesh, FVector(0.f, 0.f, 68.f), FRotator::ZeroRotator, FVector(0.55f, 0.55f, 1.32f), false));
    FallbackFriendAParts.Add(MakeFallbackPart(TEXT("FriendAFallbackHead"), FriendAMesh, SphereMesh, FVector(0.f, 0.f, 158.f), FRotator::ZeroRotator, FVector(0.42f, 0.42f, 0.46f), false));
    SetFallbackPartsVisible(FallbackFriendAParts, false);

    EgorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EgorMesh"));
    EgorMesh->SetupAttachment(Root);
    EgorMesh->SetRelativeLocation(FVector(75.f, 145.f, 700.f));
    EgorMesh->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
    EgorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    EgorMesh->SetVisibility(false);

    FallbackEgorParts.Add(MakeFallbackPart(TEXT("EgorFallbackBody"), EgorMesh, CylMesh, FVector(0.f, 0.f, 72.f), FRotator::ZeroRotator, FVector(0.58f, 0.58f, 1.40f), false));
    FallbackEgorParts.Add(MakeFallbackPart(TEXT("EgorFallbackHead"), EgorMesh, SphereMesh, FVector(0.f, 0.f, 166.f), FRotator::ZeroRotator, FVector(0.44f, 0.44f, 0.48f), false));
    SetFallbackPartsVisible(FallbackEgorParts, false);

    auto MakeConcertSpot = [&](const FName& Name, const FVector& Loc, const FLinearColor& Color)
    {
        USpotLightComponent* Spot = CreateDefaultSubobject<USpotLightComponent>(Name);
        Spot->SetupAttachment(Root);
        Spot->SetRelativeLocation(Loc);
        Spot->SetRelativeRotation((FVector(0.f, 0.f, 120.f) - Loc).Rotation());
        Spot->SetIntensityUnits(ELightUnits::Candelas);
        Spot->SetIntensity(0.f);
        Spot->SetAttenuationRadius(1150.f);
        Spot->SetInnerConeAngle(16.f);
        Spot->SetOuterConeAngle(32.f);
        Spot->SetLightColor(Color);
        Spot->SetCastShadows(false);
        return Spot;
    };

    SpotMagenta = MakeConcertSpot(TEXT("SpotMagenta"), FVector(-140.f, -240.f, 560.f), FLinearColor(0.95f, 0.14f, 0.85f));
    SpotCyan = MakeConcertSpot(TEXT("SpotCyan"), FVector(-140.f, 240.f, 560.f), FLinearColor(0.10f, 0.88f, 1.0f));
    SpotGold = MakeConcertSpot(TEXT("SpotGold"), FVector(180.f, 0.f, 580.f), FLinearColor(1.0f, 0.82f, 0.24f));

    ConcertFillLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ConcertFillLight"));
    ConcertFillLight->SetupAttachment(Root);
    ConcertFillLight->SetRelativeLocation(FVector(-30.f, 0.f, 320.f));
    ConcertFillLight->SetIntensityUnits(ELightUnits::Candelas);
    ConcertFillLight->SetIntensity(0.f);
    ConcertFillLight->SetAttenuationRadius(900.f);
    ConcertFillLight->SetLightColor(FLinearColor(0.85f, 0.72f, 1.0f));
    ConcertFillLight->SetCastShadows(false);

    // Hanging grip hands & dynamic arms attached directly to the crossbar grips at (0, +/-30, 235).
    auto MakeGripPart = [&](const FName& Name, UStaticMesh* Mesh, const FVector& Loc, const FVector& Scale)
    {
        UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(Root);
        Part->SetRelativeLocation(Loc);
        Part->SetRelativeScale3D(Scale);
        if (Mesh) Part->SetStaticMesh(Mesh);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(false);
        Part->SetVisibility(false);
        return Part;
    };
    GripHandL = MakeGripPart(TEXT("GripHandL"), SphereMesh, FVector(0.f, -30.f, 235.f), FVector(0.09f, 0.11f, 0.09f));
    GripHandR = MakeGripPart(TEXT("GripHandR"), SphereMesh, FVector(0.f, 30.f, 235.f), FVector(0.09f, 0.11f, 0.09f));
    GripArmL = MakeGripPart(TEXT("GripArmL"), CylMesh, FVector(-18.f, -27.f, 190.f), FVector(0.085f, 0.085f, 0.90f));
    GripArmR = MakeGripPart(TEXT("GripArmR"), CylMesh, FVector(-18.f, 27.f, 190.f), FVector(0.085f, 0.085f, 0.90f));

    Dialogue = CreateDefaultSubobject<URetroDialogueComponent>(TEXT("Dialogue"));
}

void ARetroPullupEncounter::BeginPlay()
{
    Super::BeginPlay();

    LoadOptionalAssets();

    if (Dialogue)
    {
        Dialogue->OnDialogueEvent.AddDynamic(this, &ARetroPullupEncounter::HandleDialogueEvent);
        if (Dialogue->Nodes.Num() == 0)
        {
            SetupIntroDialogue();
        }
    }

    if (!RepSound)
    {
        RepSound = PullupHelpers::TryLoadOptionalSound(TEXT("/Game/RetroPrototype/Audio/S_LeverClick.S_LeverClick"));
    }

    const bool bSmokeTest = FParse::Param(FCommandLine::Get(), TEXT("RetroSmokeTest"));
    if (TrailBlocker)
    {
        if (bCompleted || bSmokeTest)
        {
            TrailBlocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
        else
        {
            TrailBlocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        }
    }

    SetSpotlightsMode(false, bCompleted);
}

void ARetroPullupEncounter::EndPlay(const EEndPlayReason::Type Reason)
{
    SetGripHandsVisible(false);
    UnlockPlayerIfNeeded(nullptr);
    Super::EndPlay(Reason);
}

void ARetroPullupEncounter::LoadOptionalAssets()
{
    UMaterialInterface* BasicMat = PullupHelpers::TryLoadBasicMaterial();

    // Tint clenched grip hands (skin) and dynamic forearms (dark sleeve).
    PullupHelpers::TintMesh(GripHandL, BasicMat, FLinearColor(0.84f, 0.66f, 0.52f));
    PullupHelpers::TintMesh(GripHandR, BasicMat, FLinearColor(0.84f, 0.66f, 0.52f));
    PullupHelpers::TintMesh(GripArmL, BasicMat, FLinearColor(0.22f, 0.25f, 0.30f));
    PullupHelpers::TintMesh(GripArmR, BasicMat, FLinearColor(0.22f, 0.25f, 0.30f));

    if (UStaticMesh* LoadedBar = PullupHelpers::TryLoadOptionalMesh(TEXT("/Game/RetroPrototype/Stage2/SM_PullupBar.SM_PullupBar")))
    {
        BarMesh->SetStaticMesh(LoadedBar);
        bUsingCustomBar = true;
        SetFallbackPartsVisible(FallbackBarParts, false);
    }
    else
    {
        bUsingCustomBar = false;
        SetFallbackPartsVisible(FallbackBarParts, true);
        for (int32 i = 0; i < FallbackBarParts.Num(); ++i)
        {
            const FLinearColor Color = (i == 2) ? FLinearColor(0.75f, 0.78f, 0.82f) : FLinearColor(0.18f, 0.22f, 0.28f);
            PullupHelpers::TintMesh(FallbackBarParts[i], BasicMat, Color);
        }
    }

    if (UStaticMesh* LoadedFriendA = PullupHelpers::TryLoadOptionalMesh(TEXT("/Game/RetroPrototype/Stage2/SM_Ps1FriendA.SM_Ps1FriendA")))
    {
        FriendAMesh->SetStaticMesh(LoadedFriendA);
        bUsingCustomFriendA = true;
        SetFallbackPartsVisible(FallbackFriendAParts, false);
    }
    else
    {
        bUsingCustomFriendA = false;
        for (int32 i = 0; i < FallbackFriendAParts.Num(); ++i)
        {
            const FLinearColor Color = (i == 0) ? FLinearColor(0.20f, 0.62f, 0.88f) : FLinearColor(0.92f, 0.76f, 0.62f);
            PullupHelpers::TintMesh(FallbackFriendAParts[i], BasicMat, Color);
        }
    }

    if (UStaticMesh* LoadedEgor = PullupHelpers::TryLoadOptionalMesh(TEXT("/Game/RetroPrototype/Stage2/SM_Ps1Egor.SM_Ps1Egor")))
    {
        EgorMesh->SetStaticMesh(LoadedEgor);
        bUsingCustomEgor = true;
        SetFallbackPartsVisible(FallbackEgorParts, false);
    }
    else
    {
        bUsingCustomEgor = false;
        for (int32 i = 0; i < FallbackEgorParts.Num(); ++i)
        {
            const FLinearColor Color = (i == 0) ? FLinearColor(0.86f, 0.26f, 0.42f) : FLinearColor(0.90f, 0.74f, 0.60f);
            PullupHelpers::TintMesh(FallbackEgorParts[i], BasicMat, Color);
        }
    }
}

void ARetroPullupEncounter::SetFallbackPartsVisible(TArray<TObjectPtr<UStaticMeshComponent>>& Parts, bool bVisible)
{
    for (UStaticMeshComponent* Part : Parts)
    {
        if (!Part) continue;
        Part->SetVisibility(bVisible);
        if (Part->GetName().StartsWith(TEXT("Fallback")))
        {
            Part->SetCollisionEnabled(bVisible ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
        }
    }
}

void ARetroPullupEncounter::SetupIntroDialogue()
{
    if (!Dialogue) return;

    Dialogue->SpeakerName = FText::FromString(TEXT("Я (PS1)"));
    Dialogue->InteractionPrompt = FText::FromString(TEXT("[E] Поговорить у турника"));
    Dialogue->bPlayVoiceAtActorLocation = true;
    Dialogue->StartNodeIndex = 0;
    Dialogue->RepeatNodeIndex = 0;

    FRetroDialogueNode N0;
    N0.Speaker = FText::FromString(TEXT("Я (PS1)"));
    N0.Line = FText::FromString(FString::Printf(TEXT("Опа, здорова! Мы только что материализовались с неба в лучшем качестве 1998 года. Дальше без %d честных подтягиваний не пустим!"), RequiredReps));
    N0.Choices = {
        { FText::FromString(TEXT("Ну раз сам Егор прилетел — запрыгиваю на турник!")), INDEX_NONE, FName("StartPullups") },
        { FText::FromString(TEXT("Подождите, почему вы такие угловатые?")), 1, NAME_None },
        { FText::FromString(TEXT("Сколько раз надо подтянуться?")), 2, NAME_None }
    };

    FRetroDialogueNode N1;
    N1.Speaker = FText::FromString(TEXT("Егор (PS1)"));
    N1.Line = FText::FromString(TEXT("Экономия полигонов ради святого духа воркаута! Меньше вершин — мощнее бицепс. Залезай давай, прожекторы уже греются!"));
    N1.Choices = {
        { FText::FromString(TEXT("Ладно, погнали подтягиваться!")), INDEX_NONE, FName("StartPullups") },
        { FText::FromString(TEXT("Напомни, сколько раз?")), 2, NAME_None }
    };

    FRetroDialogueNode N2;
    N2.Speaker = FText::FromString(TEXT("Я (PS1)"));
    N2.Line = FText::FromString(FString::Printf(TEXT("Всего %d раз! Хватайся и жми ПРОБЕЛ, ЛКМ или E — только не расслабляйся, гравитация сегодня злая."), RequiredReps));
    N2.Choices = {
        { FText::FromString(FString::Printf(TEXT("Погнали! (%d подтягиваний)"), RequiredReps)), INDEX_NONE, FName("StartPullups") },
        { FText::FromString(TEXT("Дай секунду собраться с духом.")), INDEX_NONE, NAME_None }
    };

    FRetroDialogueNode N3;
    N3.Speaker = FText::FromString(TEXT("Егор (PS1)"));
    N3.Line = FText::FromString(TEXT("Красава! Настоящий чемпион эпохи PlayStation 1! Проходи, турник тебя благословляет."));
    N3.NextNodeIndex = INDEX_NONE;

    Dialogue->Nodes = { N0, N1, N2, N3 };
}

void ARetroPullupEncounter::HandleDialogueEvent(FName EventTag)
{
    if (EventTag != FName("StartPullups")) return;
    if (bCompleted || Stage == ERetroPullupStage::Hanging) return;

    if (ARetroPuzzleDirector* Director = PullupHelpers::FindPullupDirector(GetWorld()))
    {
        Director->CloseDialogue();
    }

    if (ARetroCharacter* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        BeginHanging(Hero);
    }
}

void ARetroPullupEncounter::StartIntroFlyIn()
{
    if (bEncounterTriggered || bCompleted) return;
    bEncounterTriggered = true;
    Stage = ERetroPullupStage::IntroFlyIn;
    IntroElapsed = 0.f;
    LightTime = 0.f;
    BobTime = 0.f;
    bMovingDuoAside = false;

    FriendACurrentLocal = FVector(FriendALandingLocal.X, FriendALandingLocal.Y, 700.f);
    EgorCurrentLocal = FVector(EgorLandingLocal.X, EgorLandingLocal.Y, 700.f);

    if (FriendAMesh)
    {
        FriendAMesh->SetRelativeLocation(FriendACurrentLocal);
        FriendAMesh->SetVisibility(true);
        if (!bUsingCustomFriendA) SetFallbackPartsVisible(FallbackFriendAParts, true);
    }
    if (EgorMesh)
    {
        EgorMesh->SetRelativeLocation(EgorCurrentLocal);
        EgorMesh->SetVisibility(true);
        if (!bUsingCustomEgor) SetFallbackPartsVisible(FallbackEgorParts, true);
    }

    SetSpotlightsMode(true, false);
    PlayPullupSound(ConcertIntroSound, false);
}

void ARetroPullupEncounter::BeginHanging(ARetroCharacter* Player)
{
    if (!Player || bCompleted) return;

    CachedPlayer = Player;
    Stage = ERetroPullupStage::Hanging;
    RepProgress = 0.f;
    CurrentReps = 0;

    if (TrailBlocker)
    {
        // Disable blocker while hanging so player capsule at X = -28 has zero overlap jitter.
        TrailBlocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    const FVector HangWorldPos = GetActorTransform().TransformPosition(FVector(-38.f, 0.f, 106.f));
    const FRotator HangWorldRot(0.f, GetActorRotation().Yaw, 0.f);
    Player->SetActorLocationAndRotation(HangWorldPos, HangWorldRot, false, nullptr, ETeleportType::TeleportPhysics);
    Player->ConsumeMovementInputVector();
    if (UCharacterMovementComponent* MoveComp = Player->GetCharacterMovement())
    {
        MoveComp->StopMovementImmediately();
        // Freeze walking/jumping while hanging so SpaceBar only drives pull-up clicks.
        MoveComp->SetMovementMode(MOVE_None);
    }

    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        PC->SetControlRotation(FRotator(22.f, HangWorldRot.Yaw, 0.f));
        PC->SetIgnoreMoveInput(true);
        bPlayerMoveLocked = true;
    }

    // Hide camera-attached hand gesture meshes; use bar-clamped grip hands + dynamic arms instead.
    if (Player->Arms) Player->Arms->SetVisibility(false);
    if (Player->LeftArm) Player->LeftArm->SetVisibility(false);
    Player->SetCameraCrouchOffset(0.f);
    SetGripHandsVisible(true);
    UpdateGripArms(106.f + 64.f);
    ShowBark(TEXT("Я (PS1)"), FString::Printf(TEXT("Погнали! Жми ПРОБЕЛ, ЛКМ или E — сделай %d подтягиваний!"), RequiredReps), 4.0f);
}

void ARetroPullupEncounter::CompleteEncounter(ARetroCharacter* Player)
{
    if (bCompleted) return;
    bCompleted = true;
    Stage = ERetroPullupStage::Completed;
    RepProgress = 0.f;
    bMovingDuoAside = true;

    PlayPullupSound(SuccessSound, false);
    PlayPullupSound(DialogueVoiceWin, true);

    SetGripHandsVisible(false);
    const FVector SafeWorldPos = GetActorTransform().TransformPosition(FVector(-140.f, 0.f, 98.f));
    if (Player)
    {
        Player->SetCameraCrouchOffset(0.f);
        Player->SetActorLocation(SafeWorldPos, false, nullptr, ETeleportType::TeleportPhysics);
    }
    UnlockPlayerIfNeeded(Player);

    if (TrailBlocker)
    {
        TrailBlocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    if (Dialogue && Dialogue->Nodes.IsValidIndex(3))
    {
        Dialogue->StartNodeIndex = 3;
        Dialogue->RepeatNodeIndex = 3;
    }

    SetSpotlightsMode(false, true);

    ShowBark(TEXT("ЕГОР (PS1)"), TEXT("ВОТ ЭТО МОЩЬ! Все двенадцать! Турник тебя признал, проходи дальше!"), 5.0f);

    if (ARetroPuzzleDirector* Director = PullupHelpers::FindPullupDirector(GetWorld()))
    {
        Director->Objective = TEXT("Турник пройден! Иди дальше по тропе.");
    }
}

void ARetroPullupEncounter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    LightTime += DeltaSeconds;
    BobTime += DeltaSeconds;

    if (CheerTimer > 0.f)
    {
        CheerTimer = FMath::Max(0.f, CheerTimer - DeltaSeconds);
    }

    if (Stage == ERetroPullupStage::Inactive && !bCompleted && !bEncounterTriggered)
    {
        if (ARetroCharacter* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
        {
            ARetroPuzzleDirector* Director = PullupHelpers::FindPullupDirector(GetWorld());
            const bool bDirectorBusy = Director && (Director->Dead || Director->Finished || Director->IsDialogueOpen());
            if (!bDirectorBusy && FVector::Dist2D(Hero->GetActorLocation(), GetActorLocation()) <= 750.f)
            {
                StartIntroFlyIn();
            }
        }
    }
    else if (Stage == ERetroPullupStage::IntroFlyIn)
    {
        constexpr float FlyDuration = 1.1f;
        IntroElapsed += DeltaSeconds;
        const float T = FMath::Clamp(IntroElapsed / FlyDuration, 0.f, 1.f);

        float HeightZ = 0.f;
        if (T < 0.78f)
        {
            const float DropAlpha = FMath::InterpEaseIn(0.f, 1.f, T / 0.78f, 2.2f);
            HeightZ = FMath::Lerp(700.f, 0.f, DropAlpha);
        }
        else
        {
            const float BounceAlpha = (T - 0.78f) / 0.22f;
            HeightZ = FMath::Sin(BounceAlpha * PI) * 32.f;
        }

        const float SpinYaw = 180.f + (1.f - T) * 720.f;
        FriendACurrentLocal = FVector(FriendALandingLocal.X, FriendALandingLocal.Y, HeightZ);
        EgorCurrentLocal = FVector(EgorLandingLocal.X, EgorLandingLocal.Y, HeightZ);

        if (FriendAMesh)
        {
            FriendAMesh->SetRelativeLocation(FriendACurrentLocal);
            FriendAMesh->SetRelativeRotation(FRotator(0.f, SpinYaw, 0.f));
        }
        if (EgorMesh)
        {
            EgorMesh->SetRelativeLocation(EgorCurrentLocal);
            EgorMesh->SetRelativeRotation(FRotator(0.f, -SpinYaw + 360.f, 0.f));
        }

        if (IntroElapsed >= FlyDuration)
        {
            Stage = ERetroPullupStage::ReadyToHang;
            FriendACurrentLocal = FriendALandingLocal;
            EgorCurrentLocal = EgorLandingLocal;
            if (FriendAMesh)
            {
                FriendAMesh->SetRelativeLocation(FriendACurrentLocal);
                FriendAMesh->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
            }
            if (EgorMesh)
            {
                EgorMesh->SetRelativeLocation(EgorCurrentLocal);
                EgorMesh->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
            }

            PlayPullupSound(DialogueVoiceIntro, true);
            if (ARetroPuzzleDirector* Director = PullupHelpers::FindPullupDirector(GetWorld()))
            {
                if (Dialogue && !Director->IsDialogueOpen() && !Director->Dead && !Director->Finished)
                {
                    Director->StartDialogue(Dialogue, 0);
                }
            }
        }
    }
    else if (Stage == ERetroPullupStage::Hanging)
    {
        RepProgress = FMath::Clamp(RepProgress - DecayRate * DeltaSeconds, 0.f, 1.f);
        const float CamOffset = RepProgress * 58.f;
        if (ARetroCharacter* Hero = CachedPlayer.IsValid() ? CachedPlayer.Get() : Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
        {
            Hero->SetCameraCrouchOffset(CamOffset);
            if (Hero->Arms && Hero->Arms->IsVisible()) Hero->Arms->SetVisibility(false);
            if (Hero->LeftArm && Hero->LeftArm->IsVisible()) Hero->LeftArm->SetVisibility(false);
        }
        UpdateGripArms(106.f + 64.f + CamOffset);
    }

    if (Stage != ERetroPullupStage::Inactive && Stage != ERetroPullupStage::IntroFlyIn)
    {
        UpdateDuoTransforms(DeltaSeconds);
    }

    UpdateConcertLights(DeltaSeconds);
}

void ARetroPullupEncounter::UpdateDuoTransforms(float DeltaSeconds)
{
    const FVector TargetA = bMovingDuoAside ? FriendAAsideLocal : FriendALandingLocal;
    const FVector TargetB = bMovingDuoAside ? EgorAsideLocal : EgorLandingLocal;

    FriendACurrentLocal = FMath::VInterpTo(FriendACurrentLocal, TargetA, DeltaSeconds, 3.2f);
    EgorCurrentLocal = FMath::VInterpTo(EgorCurrentLocal, TargetB, DeltaSeconds, 3.2f);

    const float CheerHop = (CheerTimer > 0.f) ? FMath::Sin((CheerTimer / 0.48f) * PI) * 42.f : 0.f;
    const float IdleBobA = FMath::Sin(BobTime * 3.8f) * 6.f;
    const float IdleBobB = FMath::Sin(BobTime * 3.8f + 1.4f) * 6.f;

    if (FriendAMesh)
    {
        FriendAMesh->SetRelativeLocation(FriendACurrentLocal + FVector(0.f, 0.f, IdleBobA + CheerHop));
        FriendAMesh->SetRelativeRotation(FRotator(0.f, 180.f + FMath::Sin(BobTime * 1.9f) * 6.f, FMath::Sin(BobTime * 3.2f) * 3.f));
    }
    if (EgorMesh)
    {
        EgorMesh->SetRelativeLocation(EgorCurrentLocal + FVector(0.f, 0.f, IdleBobB + CheerHop));
        EgorMesh->SetRelativeRotation(FRotator(0.f, 180.f + FMath::Sin(BobTime * 1.7f + 0.8f) * 6.f, FMath::Sin(BobTime * 3.0f + 1.2f) * 3.f));
    }
}

void ARetroPullupEncounter::UpdateConcertLights(float DeltaSeconds)
{
    (void)DeltaSeconds;
    const bool bConcert = (Stage == ERetroPullupStage::IntroFlyIn || Stage == ERetroPullupStage::ReadyToHang || Stage == ERetroPullupStage::Hanging);
    if (!bConcert) return;

    auto AimSpot = [](USpotLightComponent* Spot, const FVector& TargetLocal)
    {
        if (!Spot) return;
        const FVector Origin = Spot->GetRelativeLocation();
        Spot->SetRelativeRotation((TargetLocal - Origin).Rotation());
    };

    const float T = LightTime;
    AimSpot(SpotMagenta, FVector(FMath::Sin(T * 1.9f) * 90.f, FMath::Cos(T * 1.4f) * 185.f, 110.f + FMath::Sin(T * 2.7f) * 60.f));
    AimSpot(SpotCyan, FVector(FMath::Cos(T * 1.6f) * 95.f, FMath::Sin(T * 1.8f) * 195.f, 120.f + FMath::Cos(T * 2.3f) * 65.f));
    AimSpot(SpotGold, FVector(FMath::Sin(T * 1.1f) * 60.f, FMath::Sin(T * 2.2f) * 140.f, 150.f + FMath::Cos(T * 1.5f) * 50.f));

    if (SpotMagenta) SpotMagenta->SetIntensity(200.f + 40.f * FMath::Sin(T * 5.2f));
    if (SpotCyan) SpotCyan->SetIntensity(210.f + 45.f * FMath::Cos(T * 4.7f));
    if (SpotGold) SpotGold->SetIntensity(190.f + 35.f * FMath::Sin(T * 3.9f + 1.1f));
}

void ARetroPullupEncounter::SetSpotlightsMode(bool bActive, bool bVictory)
{
    if (bActive)
    {
        if (SpotMagenta) SpotMagenta->SetIntensity(220.f);
        if (SpotCyan) SpotCyan->SetIntensity(220.f);
        if (SpotGold) SpotGold->SetIntensity(200.f);
        if (ConcertFillLight)
        {
            ConcertFillLight->SetLightColor(FLinearColor(0.86f, 0.72f, 1.0f));
            ConcertFillLight->SetIntensity(45.f);
        }
    }
    else if (bVictory)
    {
        if (SpotMagenta) { SpotMagenta->SetIntensity(26.f); SpotMagenta->SetLightColor(FLinearColor(1.0f, 0.84f, 0.56f)); }
        if (SpotCyan) { SpotCyan->SetIntensity(26.f); SpotCyan->SetLightColor(FLinearColor(1.0f, 0.88f, 0.64f)); }
        if (SpotGold) { SpotGold->SetIntensity(32.f); SpotGold->SetLightColor(FLinearColor(1.0f, 0.84f, 0.45f)); }
        if (ConcertFillLight)
        {
            ConcertFillLight->SetLightColor(FLinearColor(1.0f, 0.88f, 0.68f));
            ConcertFillLight->SetIntensity(14.f);
        }
    }
    else
    {
        if (SpotMagenta) { SpotMagenta->SetIntensity(0.f); SpotMagenta->SetLightColor(FLinearColor(0.95f, 0.14f, 0.85f)); }
        if (SpotCyan) { SpotCyan->SetIntensity(0.f); SpotCyan->SetLightColor(FLinearColor(0.10f, 0.88f, 1.0f)); }
        if (SpotGold) { SpotGold->SetIntensity(0.f); SpotGold->SetLightColor(FLinearColor(1.0f, 0.82f, 0.24f)); }
        if (ConcertFillLight) ConcertFillLight->SetIntensity(0.f);
    }
}

bool ARetroPullupEncounter::TryInteract(ARetroCharacter* Player)
{
    if (!Player || bCompleted) return false;

    if (Stage == ERetroPullupStage::Hanging)
    {
        return TryPullClick(Player);
    }

    if (Stage == ERetroPullupStage::ReadyToHang)
    {
        if (FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) <= 360.f)
        {
            BeginHanging(Player);
            return true;
        }
    }

    return false;
}

bool ARetroPullupEncounter::TryPullClick(ARetroCharacter* Player)
{
    if (Stage != ERetroPullupStage::Hanging || bCompleted) return false;

    RepProgress += ClickGain;
    // Arms stay locked to the crossbar grips instead of floating camera-attached gestures.

    if (RepProgress >= 1.0f)
    {
        RepProgress = 0.20f;
        ++CurrentReps;
        CheerTimer = 0.48f;
        PlayPullupSound(RepSound, false);

        if (CurrentReps == 1)
        {
            ShowBark(TEXT("Я (PS1)"), TEXT("О! Первое пошло! Так держать!"), 2.8f);
        }
        else if (CurrentReps == 4)
        {
            ShowBark(TEXT("Егор (PS1)"), TEXT("Четыре! Полигоны аж дрожат от восторга!"), 2.8f);
        }
        else if (CurrentReps == 8)
        {
            ShowBark(TEXT("Я (PS1)"), TEXT("Восемь! Ещё чуток — и весь лес аплодирует!"), 2.8f);
        }
        else if (CurrentReps == RequiredReps - 1)
        {
            ShowBark(TEXT("Егор (PS1)"), TEXT("ПОСЛЕДНЕЕ! ЖМИ, НЕ СДАВАЙСЯ!"), 2.8f);
        }

        if (CurrentReps >= RequiredReps)
        {
            CompleteEncounter(Player ? Player : CachedPlayer.Get());
        }
    }

    return true;
}

void ARetroPullupEncounter::ResetEncounter()
{
    SetGripHandsVisible(false);
    UnlockPlayerIfNeeded(nullptr);

    Stage = ERetroPullupStage::Inactive;
    CurrentReps = 0;
    RepProgress = 0.f;
    bCompleted = false;
    bEncounterTriggered = false;
    bMovingDuoAside = false;
    IntroElapsed = 0.f;
    CheerTimer = 0.f;

    FriendACurrentLocal = FVector(FriendALandingLocal.X, FriendALandingLocal.Y, 700.f);
    EgorCurrentLocal = FVector(EgorLandingLocal.X, EgorLandingLocal.Y, 700.f);

    if (FriendAMesh)
    {
        FriendAMesh->SetRelativeLocation(FriendACurrentLocal);
        FriendAMesh->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
        FriendAMesh->SetVisibility(false);
    }
    if (EgorMesh)
    {
        EgorMesh->SetRelativeLocation(EgorCurrentLocal);
        EgorMesh->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
        EgorMesh->SetVisibility(false);
    }
    SetFallbackPartsVisible(FallbackFriendAParts, false);
    SetFallbackPartsVisible(FallbackEgorParts, false);

    if (Dialogue)
    {
        Dialogue->StartNodeIndex = 0;
        Dialogue->RepeatNodeIndex = 0;
    }

    const bool bSmokeTest = FParse::Param(FCommandLine::Get(), TEXT("RetroSmokeTest"));
    if (TrailBlocker)
    {
        TrailBlocker->SetCollisionEnabled(bSmokeTest ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
    }

    SetSpotlightsMode(false, false);
}

FString ARetroPullupEncounter::GetActivePrompt(const ARetroCharacter* Player) const
{
    if (bCompleted) return FString();
    if (Stage == ERetroPullupStage::Hanging)
    {
        return FString::Printf(TEXT("[ПРОБЕЛ / ЛКМ / E] Подтянуться! (%d / %d)"), CurrentReps, RequiredReps);
    }
    if (Stage == ERetroPullupStage::ReadyToHang && Player && FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) <= 360.f)
    {
        return FString::Printf(TEXT("[E] Запрыгнуть на турник (%d подтягиваний)"), RequiredReps);
    }
    return FString();
}

FString ARetroPullupEncounter::GetObjectiveHudText() const
{
    return FString::Printf(TEXT("Подтягивания: %d/%d"), CurrentReps, RequiredReps);
}

float ARetroPullupEncounter::GetHudProgress() const
{
    if (Stage == ERetroPullupStage::Hanging)
    {
        return FMath::Clamp(RepProgress, 0.f, 1.f);
    }
    return RequiredReps > 0 ? FMath::Clamp(static_cast<float>(CurrentReps) / static_cast<float>(RequiredReps), 0.f, 1.f) : 0.f;
}

void ARetroPullupEncounter::SetGripHandsVisible(bool bVisible)
{
    if (GripHandL) GripHandL->SetVisibility(bVisible);
    if (GripHandR) GripHandR->SetVisibility(bVisible);
    if (GripArmL) GripArmL->SetVisibility(bVisible);
    if (GripArmR) GripArmR->SetVisibility(bVisible);
}

void ARetroPullupEncounter::UpdateGripArms(float CurrentCameraLocalZ)
{
    auto PositionArm = [](UStaticMeshComponent* Arm, const FVector& Shoulder, const FVector& Hand)
    {
        if (!Arm) return;
        const FVector Delta = Hand - Shoulder;
        const float Dist = FMath::Max(1.f, Delta.Size());
        const FVector Mid = (Shoulder + Hand) * 0.5f;
        Arm->SetRelativeLocation(Mid);
        Arm->SetRelativeRotation(FRotationMatrix::MakeFromZ(Delta.GetSafeNormal()).Rotator());
        Arm->SetRelativeScale3D(FVector(0.085f, 0.085f, Dist / 100.f));
    };

    const FVector ShoulderL(-36.f, -24.f, CurrentCameraLocalZ - 26.f);
    const FVector ShoulderR(-36.f,  24.f, CurrentCameraLocalZ - 26.f);
    const FVector HandL(0.f, -30.f, 235.f);
    const FVector HandR(0.f,  30.f, 235.f);

    if (GripHandL) GripHandL->SetRelativeLocation(HandL);
    if (GripHandR) GripHandR->SetRelativeLocation(HandR);
    PositionArm(GripArmL, ShoulderL, HandL);
    PositionArm(GripArmR, ShoulderR, HandR);
}

void ARetroPullupEncounter::UnlockPlayerIfNeeded(ARetroCharacter* ExplicitPlayer)
{
    ARetroCharacter* Hero = ExplicitPlayer ? ExplicitPlayer : CachedPlayer.Get();
    if (Hero)
    {
        Hero->SetCameraCrouchOffset(0.f);
        if (UCharacterMovementComponent* MoveComp = Hero->GetCharacterMovement())
        {
            if (MoveComp->MovementMode == MOVE_None)
            {
                MoveComp->SetMovementMode(MOVE_Walking);
            }
        }
    }
    if (bPlayerMoveLocked)
    {
        if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
        {
            PC->SetIgnoreMoveInput(false);
        }
        bPlayerMoveLocked = false;
    }
    CachedPlayer.Reset();
}

void ARetroPullupEncounter::ShowBark(const FString& Speaker, const FString& Line, float Duration) const
{
    if (ARetroPuzzleDirector* Director = PullupHelpers::FindPullupDirector(GetWorld()))
    {
        Director->SayBark(Speaker, Line, nullptr, Duration);
    }
}

void ARetroPullupEncounter::PlayPullupSound(USoundBase* Sound, bool bVoice) const
{
    if (!Sound) return;
    const FRetroUserSettings& Settings = FRetroUserSettings::Get();
    const float Vol = bVoice ? Settings.GetEffectiveVoiceVolume() : Settings.GetEffectiveSfxVolume();
    UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation(), Vol);
}
