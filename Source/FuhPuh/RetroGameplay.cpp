#include "RetroGameplay.h"
#include "RetroAdminPanel.h"
#include "RetroBeatStation.h"
#include "RetroChamberPuzzle.h"
#include "RetroDialogue.h"
#include "RetroFinaleCastle.h"
#include "RetroPauseMenu.h"
#include "RetroPullupEncounter.h"
#include "RetroSawRoom.h"
#include "RetroShootingGallery.h"
#include "RetroSmokeTest.h"
#include "RetroTrailNpc.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "CanvasItem.h"
#include "Fonts/SlateFontInfo.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWeakWidget.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/PointLight.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

static ARetroPuzzleDirector* FindDirector(UWorld* World)
{
    for (TActorIterator<ARetroPuzzleDirector> It(World); It; ++It) return *It;
    return nullptr;
}

static ARetroChamberColorPuzzle* FindChamberPuzzle(UWorld* World)
{
    if (!World) return nullptr;
    for (TActorIterator<ARetroChamberColorPuzzle> It(World); It; ++It) return *It;
    return nullptr;
}

static ARetroTrailNpc* FindActiveDuelNpc(UWorld* World)
{
    if (!World) return nullptr;
    for (TActorIterator<ARetroTrailNpc> It(World); It; ++It)
    {
        if (It->IsDuelActive()) return *It;
    }
    return nullptr;
}

static ARetroSawRoom* FindActiveSawRoom(UWorld* World)
{
    if (!World) return nullptr;
    for (TActorIterator<ARetroSawRoom> It(World); It; ++It)
    {
        if (It->IsPlayerInside()) return *It;
    }
    return nullptr;
}

static ARetroPullupEncounter* FindHangingPullup(UWorld* World)
{
    if (!World) return nullptr;
    for (TActorIterator<ARetroPullupEncounter> It(World); It; ++It)
    {
        if (It->IsPlayerHanging()) return *It;
    }
    return nullptr;
}

static ARetroPullupEncounter* FindNearbyPullup(UWorld* World, const ARetroCharacter* Player)
{
    if (!World || !Player) return nullptr;
    for (TActorIterator<ARetroPullupEncounter> It(World); It; ++It)
    {
        if (!It->GetActivePrompt(Player).IsEmpty()) return *It;
    }
    return nullptr;
}

static ARetroShootingGallery* FindActiveGallery(UWorld* World)
{
    if (!World) return nullptr;
    for (TActorIterator<ARetroShootingGallery> It(World); It; ++It)
    {
        if (It->IsPlayerAtCounter()) return *It;
    }
    return nullptr;
}

static ARetroShootingGallery* FindNearbyGallery(UWorld* World, const ARetroCharacter* Player)
{
    if (!World || !Player) return nullptr;
    for (TActorIterator<ARetroShootingGallery> It(World); It; ++It)
    {
        if (!It->GetActivePrompt(Player).IsEmpty()) return *It;
    }
    return nullptr;
}

static ARetroBeatStation* FindActiveBeatStation(UWorld* World)
{
    if (!World) return nullptr;
    for (TActorIterator<ARetroBeatStation> It(World); It; ++It)
    {
        if (It->IsRecordingOrEvaluating()) return *It;
    }
    return nullptr;
}

static ARetroBeatStation* FindNearbyBeatStation(UWorld* World, const ARetroCharacter* Player)
{
    if (!World || !Player) return nullptr;
    for (TActorIterator<ARetroBeatStation> It(World); It; ++It)
    {
        if (!It->GetActivePrompt(Player).IsEmpty()) return *It;
    }
    return nullptr;
}

static ARetroFinaleCastle* FindActiveFinaleCastle(UWorld* World, const ARetroCharacter* Player)
{
    if (!World) return nullptr;
    for (TActorIterator<ARetroFinaleCastle> It(World); It; ++It)
    {
        if (It->Stage != ERetroFinaleStage::Idle || (Player && It->IsPlayerInsideCastle(Player)))
        {
            return *It;
        }
    }
    return nullptr;
}

static ARetroFinaleCastle* FindNearbyFinaleCastle(UWorld* World, const ARetroCharacter* Player)
{
    if (!World || !Player) return nullptr;
    for (TActorIterator<ARetroFinaleCastle> It(World); It; ++It)
    {
        if (!It->GetActivePrompt(Player).IsEmpty()) return *It;
    }
    return nullptr;
}

void URetroInteractionComponent::Interact()
{
    if (IsValid(Director)) Director->HandleInteraction(Kind);
}

ARetroCharacter::ARetroCharacter()
{
    GetCapsuleComponent()->InitCapsuleSize(34.f, 96.f);
    PrimaryActorTick.bCanEverTick = true;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0,0,64));
    Camera->bUsePawnControlRotation = true;
    Camera->FieldOfView = 90.f;
    Camera->SetEnableFirstPersonScale(true);
    Camera->SetFirstPersonScale(.3f);
    Arms = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FirstPersonArms"));
    Arms->SetupAttachment(Camera);
    Arms->SetRelativeRotation(FRotator(0,-90,0));
    Arms->SetOnlyOwnerSee(true);
    Arms->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Arms->SetCastShadow(false);
    Arms->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> ArmsAsset(TEXT("/Game/RetroPrototype/Hero/SM_StickArmRight.SM_StickArmRight"));
    if (ArmsAsset.Succeeded()) Arms->SetStaticMesh(ArmsAsset.Object);
    Arms->SetVisibility(false);
    LeftArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftSleeveArm"));
    LeftArm->SetupAttachment(Camera);
    LeftArm->SetRelativeRotation(FRotator(0,-90,0));
    LeftArm->SetOnlyOwnerSee(true);
    LeftArm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LeftArm->SetCastShadow(false);
    LeftArm->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    LeftArm->SetVisibility(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> LeftAsset(TEXT("/Game/RetroPrototype/Hero/SM_StickArmLeft.SM_StickArmLeft"));
    if (LeftAsset.Succeeded()) LeftArm->SetStaticMesh(LeftAsset.Object);
    DuelPistolMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DuelPistolMesh"));
    DuelPistolMesh->SetupAttachment(Camera);
    DuelPistolMesh->SetRelativeLocation(PistolBaseLocation);
    DuelPistolMesh->SetRelativeRotation(PistolBaseRotation);
    DuelPistolMesh->SetOnlyOwnerSee(true);
    DuelPistolMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DuelPistolMesh->SetCastShadow(false);
    DuelPistolMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    DuelPistolMesh->SetVisibility(false);
    GalleryRifleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GalleryRifleMesh"));
    GalleryRifleMesh->SetupAttachment(Camera);
    GalleryRifleMesh->SetRelativeLocation(RifleBaseLocation);
    GalleryRifleMesh->SetRelativeRotation(RifleBaseRotation);
    GalleryRifleMesh->SetOnlyOwnerSee(true);
    GalleryRifleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GalleryRifleMesh->SetCastShadow(false);
    GalleryRifleMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    GalleryRifleMesh->SetVisibility(false);
    GetMesh()->SetVisibility(false);
    GetMesh()->SetHiddenInGame(true);
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    bUseControllerRotationYaw = true;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->MaxWalkSpeed = 420.f;
    GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
    GetCharacterMovement()->JumpZVelocity = 420.f;
    MovementContext = CreateDefaultSubobject<UInputMappingContext>(TEXT("NativeMovement"));
    ForwardAction = CreateDefaultSubobject<UInputAction>(TEXT("Forward"));
    RightAction = CreateDefaultSubobject<UInputAction>(TEXT("Right"));
    YawAction = CreateDefaultSubobject<UInputAction>(TEXT("Yaw"));
    PitchAction = CreateDefaultSubobject<UInputAction>(TEXT("Pitch"));
    for (UInputAction* Action : { ForwardAction.Get(), RightAction.Get(), YawAction.Get(), PitchAction.Get() })
        Action->ValueType = EInputActionValueType::Axis1D;
    MovementContext->MapKey(ForwardAction, EKeys::W);
    MovementContext->MapKey(ForwardAction, EKeys::S).Modifiers.Add(CreateDefaultSubobject<UInputModifierNegate>(TEXT("Backward")));
    MovementContext->MapKey(RightAction, EKeys::D);
    MovementContext->MapKey(RightAction, EKeys::A).Modifiers.Add(CreateDefaultSubobject<UInputModifierNegate>(TEXT("Left")));
    MovementContext->MapKey(YawAction, EKeys::MouseX);
    MovementContext->MapKey(PitchAction, EKeys::MouseY).Modifiers.Add(CreateDefaultSubobject<UInputModifierNegate>(TEXT("InvertMouseY")));
}

void ARetroCharacter::PlayHandGesture(bool BothHands)
{
    HandGestureTime = 0.f;
    BothHandsGesture = BothHands;
    Arms->SetRelativeLocation(FVector(0,0,-28));
    LeftArm->SetRelativeLocation(FVector(0,0,-28));
    Arms->SetVisibility(true);
    LeftArm->SetVisibility(BothHands);
}
void ARetroCharacter::SetDuelPistolVisible(bool bVisible)
{
    if (!DuelPistolMesh) return;
    if (bVisible)
    {
        if (!DuelPistolMesh->GetStaticMesh())
        {
            if (UStaticMesh* LoadedPistolMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/RetroPrototype/Duel/SM_DuelPistol.SM_DuelPistol")))
            {
                DuelPistolMesh->SetStaticMesh(LoadedPistolMesh);
            }
        }
        // Hide hand gesture meshes and gallery rifle so they don't overlap the duel pistol.
        HandGestureTime = 1.f;
        if (Arms) Arms->SetVisibility(false);
        if (LeftArm) LeftArm->SetVisibility(false);
        if (GalleryRifleMesh) GalleryRifleMesh->SetVisibility(false);
        DuelPistolMesh->SetRelativeLocation(PistolBaseLocation);
        DuelPistolMesh->SetRelativeRotation(PistolBaseRotation);
        PistolRecoil = 0.f;
    }
    DuelPistolMesh->SetVisibility(bVisible);
}
void ARetroCharacter::TriggerDuelPistolRecoil()
{
    PistolRecoil = 1.f;
}
void ARetroCharacter::SetGalleryRifleVisible(bool bVisible)
{
    if (!GalleryRifleMesh) return;
    if (bVisible)
    {
        if (!GalleryRifleMesh->GetStaticMesh())
        {
            const FString RiflePkg(TEXT("/Game/RetroPrototype/Stage2/SM_GalleryRifle"));
            if (FPackageName::DoesPackageExist(RiflePkg))
            {
                if (UStaticMesh* LoadedRifle = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/RetroPrototype/Stage2/SM_GalleryRifle.SM_GalleryRifle")))
                {
                    GalleryRifleMesh->SetStaticMesh(LoadedRifle);
                    GalleryRifleMesh->SetRelativeScale3D(FVector(1.f));
                }
            }
            if (!GalleryRifleMesh->GetStaticMesh())
            {
                // Clean stretched-cube fallback rifle when SM_GalleryRifle is not yet imported.
                if (UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
                {
                    GalleryRifleMesh->SetStaticMesh(CubeMesh);
                    GalleryRifleMesh->SetRelativeScale3D(FVector(0.72f, 0.045f, 0.055f));
                }
            }
        }
        // Hide hand gestures and duel pistol so meshes do not overlap.
        HandGestureTime = 1.f;
        if (Arms) Arms->SetVisibility(false);
        if (LeftArm) LeftArm->SetVisibility(false);
        if (DuelPistolMesh) DuelPistolMesh->SetVisibility(false);
        GalleryRifleMesh->SetRelativeLocation(RifleBaseLocation);
        GalleryRifleMesh->SetRelativeRotation(RifleBaseRotation);
        RifleRecoil = 0.f;
    }
    GalleryRifleMesh->SetVisibility(bVisible);
}
void ARetroCharacter::TriggerGalleryRifleRecoil()
{
    RifleRecoil = 1.f;
}
void ARetroCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    constexpr float Duration = .85f;
    if (HandGestureTime < Duration)
    {
        HandGestureTime += DeltaSeconds;
        const float T = FMath::Clamp(HandGestureTime/Duration,0.f,1.f);
        const float Lift = FMath::Sin(PI*T);
        // Brief reach/pick-up gesture. Both meshes stay below the frame at each end.
        Arms->SetRelativeLocation(FVector(12.f*Lift,-4.f*Lift,-28.f+34.f*Lift));
        LeftArm->SetRelativeLocation(FVector(8.f*Lift,3.f*Lift,-28.f+31.f*Lift));
        if (HandGestureTime >= Duration)
        {
            Arms->SetVisibility(false);
            LeftArm->SetVisibility(false);
        }
    }
    if (DuelPistolMesh && PistolRecoil > 0.f)
    {
        PistolRecoil = FMath::Max(0.f, PistolRecoil - DeltaSeconds * 4.5f);
        const float Kick = FMath::Sin(FMath::Min(1.f, PistolRecoil) * PI * 0.5f);
        DuelPistolMesh->SetRelativeLocation(PistolBaseLocation + FVector(-14.f * Kick, 0.f, 4.f * Kick));
        DuelPistolMesh->SetRelativeRotation(PistolBaseRotation + FRotator(24.f * Kick, 0.f, 0.f));
    }
    if (GalleryRifleMesh && RifleRecoil > 0.f)
    {
        RifleRecoil = FMath::Max(0.f, RifleRecoil - DeltaSeconds * 5.2f);
        const float Kick = FMath::Sin(FMath::Min(1.f, RifleRecoil) * PI * 0.5f);
        GalleryRifleMesh->SetRelativeLocation(RifleBaseLocation + FVector(-10.f * Kick, 0.f, 2.5f * Kick));
        GalleryRifleMesh->SetRelativeRotation(RifleBaseRotation + FRotator(14.f * Kick, 0.f, 0.f));
    }
    if (Camera && !FMath::IsNearlyEqual(CurrentCameraCrouchOffset, CameraCrouchOffset, 0.05f))
    {
        CurrentCameraCrouchOffset = FMath::FInterpTo(CurrentCameraCrouchOffset, CameraCrouchOffset, DeltaSeconds, 8.f);
        Camera->SetRelativeLocation(FVector(0.f, 0.f, 64.f + CurrentCameraCrouchOffset));
    }
    if (Camera && !FMath::IsNearlyEqual(CurrentCameraCrouchOffset, CameraCrouchOffset))
    {
        CurrentCameraCrouchOffset = CameraCrouchOffset;
        Camera->SetRelativeLocation(FVector(0.f, 0.f, 64.f + CurrentCameraCrouchOffset));
    }
    if (bAdminNoclip)
    {
        if (auto* PC = Cast<APlayerController>(Controller))
        {
            if (PC->IsInputKeyDown(EKeys::SpaceBar)) AddMovementInput(FVector::UpVector, 1.f);
            if (PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::C)) AddMovementInput(FVector::UpVector, -1.f);
        }
    }
}

void ARetroCharacter::SetAdminSpeedMultiplier(float Mult)
{
    AdminSpeedMultiplier = FMath::Clamp(Mult, 1.f, 8.f);
    if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
    {
        MoveComp->MaxWalkSpeed = 420.f * AdminSpeedMultiplier;
        MoveComp->MaxFlySpeed = 650.f * AdminSpeedMultiplier;
    }
}

void ARetroCharacter::SetAdminNoclip(bool bEnable)
{
    bAdminNoclip = bEnable;
    if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
    {
        if (bEnable)
        {
            MoveComp->MaxFlySpeed = 650.f * AdminSpeedMultiplier;
            MoveComp->BrakingDecelerationFlying = 2400.f;
            MoveComp->SetMovementMode(MOVE_Flying);
        }
        else
        {
            MoveComp->StopMovementImmediately();
            MoveComp->SetMovementMode(MOVE_Walking);
        }
    }
    if (UCapsuleComponent* Cap = GetCapsuleComponent())
    {
        Cap->SetCollisionEnabled(bEnable ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
    }
}

void ARetroCharacter::PawnClientRestart()
{
    Super::PawnClientRestart();
    if (APlayerController* PC = Cast<APlayerController>(Controller))
        if (ULocalPlayer* LP = PC->GetLocalPlayer())
            if (auto* Input = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
            {
                Input->RemoveMappingContext(MovementContext);
                Input->AddMappingContext(MovementContext, 0);
            }
    if (Camera)
    {
        if (UMaterialInterface* OutlineMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/Materials/M_PP_InteractOutline.M_PP_InteractOutline")))
        {
            bool bAlreadyAdded = false;
            for (const FWeightedBlendable& B : Camera->PostProcessSettings.WeightedBlendables.Array)
            {
                if (B.Object == OutlineMat) { bAlreadyAdded = true; break; }
            }
            if (!bAlreadyAdded)
            {
                Camera->PostProcessSettings.WeightedBlendables.Array.Add(FWeightedBlendable(1.0f, OutlineMat));
            }
        }
    }
}

void ARetroCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    if (APlayerController* PC = Cast<APlayerController>(Controller))
        if (ULocalPlayer* LP = PC->GetLocalPlayer())
            if (auto* Input = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()) Input->RemoveMappingContext(MovementContext);
    Super::EndPlay(Reason);
}

void ARetroCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    if (auto* Enhanced = Cast<UEnhancedInputComponent>(Input))
    {
        Enhanced->BindAction(ForwardAction, ETriggerEvent::Triggered, this, &ARetroCharacter::Forward);
        Enhanced->BindAction(RightAction, ETriggerEvent::Triggered, this, &ARetroCharacter::Right);
        Enhanced->BindAction(YawAction, ETriggerEvent::Triggered, this, &ARetroCharacter::LookYaw);
        Enhanced->BindAction(PitchAction, ETriggerEvent::Triggered, this, &ARetroCharacter::LookPitch);
    }
    Input->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ACharacter::Jump);
    Input->BindKey(EKeys::SpaceBar, IE_Released, this, &ACharacter::StopJumping);
}
void ARetroCharacter::Forward(const FInputActionValue& Value)
{
    if (bAdminNoclip)
    {
        AddMovementInput(GetControlRotation().Vector(), Value.Get<float>());
    }
    else
    {
        AddMovementInput(FRotationMatrix(FRotator(0,GetControlRotation().Yaw,0)).GetUnitAxis(EAxis::X), Value.Get<float>());
    }
}
void ARetroCharacter::Right(const FInputActionValue& Value) { AddMovementInput(FRotationMatrix(FRotator(0,GetControlRotation().Yaw,0)).GetUnitAxis(EAxis::Y), Value.Get<float>()); }
void ARetroCharacter::LookYaw(const FInputActionValue& Value) { AddControllerYawInput(Value.Get<float>() * FRetroUserSettings::Get().MouseSensitivity); }
void ARetroCharacter::LookPitch(const FInputActionValue& Value)
{
    const FRetroUserSettings& S = FRetroUserSettings::Get();
    AddControllerPitchInput(Value.Get<float>() * S.MouseSensitivity * (S.bInvertMouseY ? -1.f : 1.f));
}

void ARetroPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (IsLocalController())
    {
        SetInputMode(FInputModeGameOnly());
        bShowMouseCursor = false;
        FRetroUserSettings::Get().ApplyToWorld(GetWorld(), false);
    }
}
void ARetroPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    SetAdminPanelOpen(false);
    SetPauseMenuOpen(false);
    Super::EndPlay(Reason);
}
void ARetroPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    RebindPlayerKeys();
}
void ARetroPlayerController::RebindPlayerKeys()
{
    if (!InputComponent) return;
    InputComponent->KeyBindings.Empty();
    const FRetroUserSettings& S = FRetroUserSettings::Get();

    const FKey InteractKey = S.KeyInteract.IsValid() ? S.KeyInteract : EKeys::E;
    const FKey RestartKey  = S.KeyRestart.IsValid()  ? S.KeyRestart  : EKeys::R;
    const FKey PauseAltKey = S.KeyPauseAlt.IsValid() ? S.KeyPauseAlt : EKeys::P;

    InputComponent->BindKey(InteractKey, IE_Pressed, this, &ARetroPlayerController::Interact);
    InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ARetroPlayerController::FireDuelShot);
    FInputKeyBinding& SpacePullBind = InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ARetroPlayerController::PullupClick);
    SpacePullBind.bConsumeInput = false;
    InputComponent->BindKey(RestartKey, IE_Pressed, this, &ARetroPlayerController::Restart);

    FInputKeyBinding& EscBind = InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ARetroPlayerController::TogglePauseMenu);
    EscBind.bExecuteWhenPaused = true;
    if (PauseAltKey != EKeys::Escape)
    {
        FInputKeyBinding& AltBind = InputComponent->BindKey(PauseAltKey, IE_Pressed, this, &ARetroPlayerController::TogglePauseMenu);
        AltBind.bExecuteWhenPaused = true;
    }

    FInputKeyBinding& AdminF4Bind = InputComponent->BindKey(EKeys::F4, IE_Pressed, this, &ARetroPlayerController::ToggleAdminPanel);
    AdminF4Bind.bExecuteWhenPaused = true;
    FInputKeyBinding& AdminInsBind = InputComponent->BindKey(EKeys::Insert, IE_Pressed, this, &ARetroPlayerController::ToggleAdminPanel);
    AdminInsBind.bExecuteWhenPaused = true;

    InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ARetroPlayerController::ChooseDialogue1);
    InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ARetroPlayerController::ChooseDialogue2);
    InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ARetroPlayerController::ChooseDialogue3);
    InputComponent->BindKey(EKeys::NumPadOne, IE_Pressed, this, &ARetroPlayerController::ChooseDialogue1);
    InputComponent->BindKey(EKeys::NumPadTwo, IE_Pressed, this, &ARetroPlayerController::ChooseDialogue2);
    InputComponent->BindKey(EKeys::NumPadThree, IE_Pressed, this, &ARetroPlayerController::ChooseDialogue3);
}
void ARetroPlayerController::TogglePauseMenu()
{
    if (bAdminPanelOpen)
    {
        SetAdminPanelOpen(false);
        return;
    }
    SetPauseMenuOpen(!bPauseMenuOpen);
}
void ARetroPlayerController::SetPauseMenuOpen(bool bOpen)
{
    if (bPauseMenuOpen == bOpen) return;
    if (bOpen && bAdminPanelOpen)
    {
        SetAdminPanelOpen(false);
    }
    bPauseMenuOpen = bOpen;

    if (bOpen)
    {
        // Mark audio components bIsUISound=true and duck/muffle BEFORE SetPause(true) so sound never stops.
        FRetroUserSettings::Get().ApplyAudioState(GetWorld(), true);
        if (GEngine && GEngine->GameViewport)
        {
            PauseMenuWidget = SNew(SRetroPauseMenu)
                .OwnerPC(this)
                .OnResume(FSimpleDelegate::CreateUObject(this, &ARetroPlayerController::TogglePauseMenu))
                .OnRestart(FSimpleDelegate::CreateUObject(this, &ARetroPlayerController::Restart))
                .OnQuit(FSimpleDelegate::CreateUObject(this, &ARetroPlayerController::LeaveGame))
                .OnOpenAdmin(FSimpleDelegate::CreateUObject(this, &ARetroPlayerController::ToggleAdminPanel));
            GEngine->GameViewport->AddViewportWidgetContent(PauseMenuWidget.ToSharedRef(), 100);
        }
        SetPause(true);
        bShowMouseCursor = true;
        FInputModeGameAndUI Mode;
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        Mode.SetHideCursorDuringCapture(false);
        SetInputMode(Mode);
    }
    else
    {
        if (PauseMenuWidget.IsValid() && GEngine && GEngine->GameViewport)
        {
            GEngine->GameViewport->RemoveViewportWidgetContent(PauseMenuWidget.ToSharedRef());
        }
        PauseMenuWidget.Reset();
        SetPause(false);
        FRetroUserSettings::Get().ApplyAudioState(GetWorld(), false);
        bShowMouseCursor = false;
        SetInputMode(FInputModeGameOnly());
    }
}
void ARetroPlayerController::ToggleAdminPanel()
{
    SetAdminPanelOpen(!bAdminPanelOpen);
}
void ARetroPlayerController::SetAdminPanelOpen(bool bOpen)
{
    if (bAdminPanelOpen == bOpen) return;
    if (bOpen && bPauseMenuOpen)
    {
        SetPauseMenuOpen(false);
    }
    bAdminPanelOpen = bOpen;

    if (bOpen)
    {
        if (GEngine && GEngine->GameViewport)
        {
            AdminPanelWidget = SNew(SRetroAdminPanel)
                .OwnerPC(this)
                .OnClose(FSimpleDelegate::CreateUObject(this, &ARetroPlayerController::ToggleAdminPanel));
            GEngine->GameViewport->AddViewportWidgetContent(AdminPanelWidget.ToSharedRef(), 120);
        }
        SetIgnoreMoveInput(true);
        SetIgnoreLookInput(true);
        bShowMouseCursor = true;
        FInputModeGameAndUI Mode;
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        Mode.SetHideCursorDuringCapture(false);
        Mode.SetWidgetToFocus(AdminPanelWidget);
        SetInputMode(Mode);
    }
    else
    {
        if (AdminPanelWidget.IsValid() && GEngine && GEngine->GameViewport)
        {
            GEngine->GameViewport->RemoveViewportWidgetContent(AdminPanelWidget.ToSharedRef());
        }
        AdminPanelWidget.Reset();
        if (!bPauseMenuOpen)
        {
            ARetroPuzzleDirector* Director = FindDirector(GetWorld());
            const bool bDirectorLocked = Director && (Director->NoteOpen || Director->IsDialogueOpen() || Director->Dead || Director->Finished);
            if (!bDirectorLocked)
            {
                SetIgnoreMoveInput(false);
                SetIgnoreLookInput(false);
            }
            bShowMouseCursor = false;
            SetInputMode(FInputModeGameOnly());
        }
    }
}
void ARetroPlayerController::Interact()
{
    if (bPauseMenuOpen) return;
    if (ARetroTrailNpc* DuelNpc = FindActiveDuelNpc(GetWorld()))
    {
        DuelNpc->OnPlayerDuelShot();
        return;
    }
    auto* Director = FindDirector(GetWorld());
    if (!Director || !Director->IsDialogueOpen())
    {
        ARetroCharacter* Hero = Cast<ARetroCharacter>(GetPawn());
        if (ARetroPullupEncounter* HangingPullup = FindHangingPullup(GetWorld()))
        {
            HangingPullup->TryPullClick(Hero);
            return;
        }
        if (ARetroShootingGallery* ActiveGallery = FindActiveGallery(GetWorld()))
        {
            ActiveGallery->TryInteract(Hero);
            return;
        }
        if (ARetroBeatStation* ActiveBeat = FindActiveBeatStation(GetWorld()))
        {
            ActiveBeat->TryInteract(Hero);
            return;
        }
        if (ARetroSawRoom* SawRoom = FindActiveSawRoom(GetWorld()))
        {
            if (SawRoom->TryInteract(Hero))
            {
                return;
            }
        }
        for (TActorIterator<ARetroPullupEncounter> It(GetWorld()); It; ++It)
        {
            if (It->TryInteract(Hero))
            {
                return;
            }
        }
        for (TActorIterator<ARetroShootingGallery> It(GetWorld()); It; ++It)
        {
            if (It->TryInteract(Hero))
            {
                return;
            }
        }
        for (TActorIterator<ARetroFinaleCastle> It(GetWorld()); It; ++It)
        {
            if (It->TryInteract(Hero))
            {
                return;
            }
        }
        if (ARetroChamberColorPuzzle* ChamberPuzzle = FindChamberPuzzle(GetWorld()))
        {
            if (ChamberPuzzle->TryInteract(Hero))
            {
                return;
            }
        }
        // Let direct dialogue gaze (e.g. looking straight at Igor) open dialogue instead of triggering the pedestal behind/beside him.
        if (!Director || !Director->TraceDialogue())
        {
            for (TActorIterator<ARetroBeatStation> It(GetWorld()); It; ++It)
            {
                if (It->TryInteract(Hero))
                {
                    return;
                }
            }
        }
    }
    if (Director) Director->Interact();
}
void ARetroPlayerController::FireDuelShot()
{
    if (bPauseMenuOpen) return;
    if (ARetroTrailNpc* DuelNpc = FindActiveDuelNpc(GetWorld()))
    {
        DuelNpc->OnPlayerDuelShot();
        return;
    }
    auto* Director = FindDirector(GetWorld());
    if (!Director || !Director->IsDialogueOpen())
    {
        ARetroCharacter* Hero = Cast<ARetroCharacter>(GetPawn());
        if (ARetroPullupEncounter* HangingPullup = FindHangingPullup(GetWorld()))
        {
            HangingPullup->TryPullClick(Hero);
            return;
        }
        if (ARetroShootingGallery* ActiveGallery = FindActiveGallery(GetWorld()))
        {
            ActiveGallery->TryFireShot(Hero);
            return;
        }
        if (ARetroSawRoom* SawRoom = FindActiveSawRoom(GetWorld()))
        {
            SawRoom->TryThrowOrShoot(Hero);
        }
    }
}
void ARetroPlayerController::PullupClick()
{
    if (bPauseMenuOpen) return;
    auto* Director = FindDirector(GetWorld());
    if (Director && Director->IsDialogueOpen()) return;
    if (ARetroPullupEncounter* HangingPullup = FindHangingPullup(GetWorld()))
    {
        HangingPullup->TryPullClick(Cast<ARetroCharacter>(GetPawn()));
    }
}
void ARetroPlayerController::ChooseDialogue1() { if (bPauseMenuOpen) return; if (auto* Director = FindDirector(GetWorld())) Director->ChooseDialogueOption(0); }
void ARetroPlayerController::ChooseDialogue2() { if (bPauseMenuOpen) return; if (auto* Director = FindDirector(GetWorld())) Director->ChooseDialogueOption(1); }
void ARetroPlayerController::ChooseDialogue3() { if (bPauseMenuOpen) return; if (auto* Director = FindDirector(GetWorld())) Director->ChooseDialogueOption(2); }
void ARetroPlayerController::Restart()
{
    SetPauseMenuOpen(false);
    for (TActorIterator<ARetroSawRoom> It(GetWorld()); It; ++It)
    {
        It->ResetEncounter();
    }
    for (TActorIterator<ARetroPullupEncounter> It(GetWorld()); It; ++It)
    {
        It->ResetEncounter();
    }
    for (TActorIterator<ARetroShootingGallery> It(GetWorld()); It; ++It)
    {
        It->ResetGallery();
    }
    for (TActorIterator<ARetroBeatStation> It(GetWorld()); It; ++It)
    {
        It->ResetStation();
    }
    for (TActorIterator<ARetroFinaleCastle> It(GetWorld()); It; ++It)
    {
        It->ResetFinale();
    }
    for (TActorIterator<ARetroChamberColorPuzzle> It(GetWorld()); It; ++It)
    {
        It->ResetChamberPuzzle();
    }
    // Remove the PIE prefix; works in editor and packaged games, including renamed maps.
    UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}
void ARetroPlayerController::LeaveGame()
{
    SetPauseMenuOpen(false);
    UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

ARetroPuzzleDirector::ARetroPuzzleDirector()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    static ConstructorHelpers::FObjectFinder<USoundBase> LeverAsset(TEXT("/Game/RetroPrototype/Audio/S_Lever.S_Lever"));
    static ConstructorHelpers::FObjectFinder<USoundBase> KnockAsset(TEXT("/Game/RetroPrototype/Audio/S_ThreeKnocks.S_ThreeKnocks"));
    LeverSound = LeverAsset.Object;
    KnockSound = KnockAsset.Object;
}
void ARetroPuzzleDirector::RegisterInteraction(AActor* Actor, ERetroInteraction Kind)
{
    if (!IsValid(Actor)) return;
    auto* Component = Actor->FindComponentByClass<URetroInteractionComponent>();
    if (!Component)
    {
        Component = NewObject<URetroInteractionComponent>(Actor);
        Actor->AddInstanceComponent(Component);
        Component->RegisterComponent();
    }
    Component->Kind = Kind;
    Component->Director = this;
}
void ARetroPuzzleDirector::BeginPlay()
{
    Super::BeginPlay();
    RegisterInteraction(Note, ERetroInteraction::Note);
    RegisterInteraction(LeverSun, ERetroInteraction::Sun);
    RegisterInteraction(LeverMoon, ERetroInteraction::Moon);
    RegisterInteraction(LeverEye, ERetroInteraction::Eye);
    RegisterInteraction(Door, ERetroInteraction::Gate);
    if (Door)
    {
        ClosedDoorLocation = Door->GetActorLocation();
        ClosedDoorRotation = Door->GetActorRotation();
        CurrentDoorAngle = 0.f;
        SetupGateSpiritDialogue();
        SetupTalkingPadlock();
    }
    CreatePadlockBloodTrail();
    CollectCaveFlameLights();
    SunIndicatorLight = CreateLeverIndicator(LeverSun, FLinearColor(1.0f, 0.72f, 0.18f));
    MoonIndicatorLight = CreateLeverIndicator(LeverMoon, FLinearColor(0.32f, 0.62f, 1.0f));
    EyeIndicatorLight = CreateLeverIndicator(LeverEye, FLinearColor(0.35f, 1.0f, 0.45f));
    RefreshLeverIndicators();
    if (Apparition) { Apparition->SetActorHiddenInGame(true); Apparition->SetActorEnableCollision(false); }
    for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It)
    {
        if (auto* Comp = It->GetComponent())
        {
            ForestFog = Comp;
            BaseFogDensity = FMath::Clamp(Comp->FogDensity, 0.35f, 0.85f);
            BaseFogHeightFalloff = 0.015f;
            BaseFogStartDistance = 320.f;
            BaseVolumetricStartDistance = 240.f;
            BaseFogMaxOpacity = 0.995f;
            BaseVolumetricExtinctionScale = 1.0f;
            BaseFogColor = FLinearColor(0.80f, 0.86f, 0.88f, 1.f);
            Comp->SetFogDensity(BaseFogDensity);
            Comp->SetFogHeightFalloff(BaseFogHeightFalloff);
            Comp->SetStartDistance(BaseFogStartDistance);
            Comp->SetFogMaxOpacity(BaseFogMaxOpacity);
            Comp->SetVolumetricFog(false);
            Comp->SetVolumetricFogEmissive(FLinearColor::Black);
            Comp->SetFogInscatteringColor(BaseFogColor);
            Comp->MarkRenderStateDirty();
            break;
        }
    }
    Objective = TEXT("Прочитай письмо на столе и договорись с ворчливым замком на двери.");
    FRetroUserSettings::Get().ApplyAudioState(GetWorld(), false);
}
void ARetroPuzzleDirector::CollectCaveFlameLights()
{
    CaveFlameLights.Reset();
    int32 Idx = 0;
    for (TActorIterator<APointLight> It(GetWorld()); It; ++It)
    {
        APointLight* PL = *It;
        if (!IsValid(PL)) continue;
        const FVector Loc = PL->GetActorLocation();
        if (Loc.X >= 1850.f || Loc.Z <= -200.f) continue;
        UPointLightComponent* Comp = PL->PointLightComponent;
        if (!IsValid(Comp) || Comp->Mobility != EComponentMobility::Movable || Comp->Intensity <= 0.5f) continue;
        const FString Name = PL->GetName();
        if (Name.Contains(TEXT("Easter"))) continue;

        FCaveFlameLight Entry;
        Entry.Comp = Comp;
        Entry.BaseLoc = Loc;
        Entry.BaseIntensity = Comp->Intensity;
        Entry.BaseColor = Comp->GetLightColor();
        Entry.Phase = Idx * 2.17f + 0.5f;
        Entry.bIsTorch = (Loc.X < 500.f && FMath::Abs(Loc.Y) > 350.f);
        CaveFlameLights.Add(Entry);
        ++Idx;
    }
}
void ARetroPuzzleDirector::UpdateCaveFlameFlicker(float DeltaSeconds)
{
    if (CaveFlameLights.Num() == 0) return;
    APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
    if (!Pawn || Pawn->GetActorLocation().X >= 2100.f) return;
    const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    for (FCaveFlameLight& Entry : CaveFlameLights)
    {
        UPointLightComponent* Comp = Entry.Comp.Get();
        if (!IsValid(Comp)) continue;
        const float P = Entry.Phase;
        if (Entry.bIsTorch)
        {
            const float Flick = 1.0f
                + 0.090f * FMath::Sin(T * 7.8f + P)
                + 0.045f * FMath::Sin(T * 16.3f + P * 1.9f)
                + 0.025f * FMath::Cos(T * 27.1f + P * 0.7f);
            Comp->SetIntensity(Entry.BaseIntensity * Flick);
            const float Tint = FMath::Clamp(Entry.BaseColor.G + 0.045f * FMath::Sin(T * 11.2f + P), 0.f, 1.f);
            Comp->SetLightColor(FLinearColor(Entry.BaseColor.R, Tint, Entry.BaseColor.B));
            const FVector Sway(
                FMath::Sin(T * 9.3f + P) * 1.4f,
                FMath::Cos(T * 7.1f + P * 1.4f) * 1.2f,
                FMath::Sin(T * 13.7f + P * 0.6f) * 1.1f
            );
            Comp->GetOwner()->SetActorLocation(Entry.BaseLoc + Sway);
        }
        else
        {
            const float Flick = 1.0f
                + 0.045f * FMath::Sin(T * 5.9f + P)
                + 0.022f * FMath::Cos(T * 12.4f + P * 1.5f);
            Comp->SetIntensity(Entry.BaseIntensity * Flick);
            const float Tint = FMath::Clamp(Entry.BaseColor.G + 0.025f * FMath::Sin(T * 6.8f + P), 0.f, 1.f);
            Comp->SetLightColor(FLinearColor(Entry.BaseColor.R, Tint, Entry.BaseColor.B));
        }
    }
}
URetroInteractionComponent* ARetroPuzzleDirector::TraceInteraction() const
{
    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC || !PC->GetPawn()) return nullptr;
    FVector Eye; FRotator Look;
    PC->GetPlayerViewPoint(Eye, Look);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(RetroInteraction), false, PC->GetPawn());
    Query.AddIgnoredActor(this);
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Look.Vector()*InteractionDistance, ECC_Visibility, Query)) return nullptr;
    for (AActor* Actor = Hit.GetActor(); IsValid(Actor); Actor = Actor->GetAttachParentActor())
        if (auto* Component = Actor->FindComponentByClass<URetroInteractionComponent>()) return Component;
    return nullptr;
}
URetroDialogueComponent* ARetroPuzzleDirector::TraceDialogue() const
{
    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC || !PC->GetPawn()) return nullptr;
    FVector Eye; FRotator Look;
    PC->GetPlayerViewPoint(Eye, Look);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(RetroDialogue), false, PC->GetPawn());
    Query.AddIgnoredActor(this);
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Look.Vector()*InteractionDistance, ECC_Visibility, Query)) return nullptr;
    for (AActor* Actor = Hit.GetActor(); IsValid(Actor); Actor = Actor->GetAttachParentActor())
    {
        if (Cast<ARetroChamberColorPuzzle>(Actor)) continue;
        if (auto* Component = Actor->FindComponentByClass<URetroDialogueComponent>()) return Component;
    }
    return nullptr;
}
const FRetroDialogueNode* ARetroPuzzleDirector::GetActiveDialogueNode() const
{
    return IsValid(ActiveDialogue) ? ActiveDialogue->GetNode(ActiveDialogueNodeIndex) : nullptr;
}
bool ARetroPuzzleDirector::IsVoicePlaying() const
{
    return IsValid(ActiveVoiceComponent) && ActiveVoiceComponent->IsPlaying();
}
void ARetroPuzzleDirector::SetPlayerInputLocked(bool Locked)
{
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        PC->SetIgnoreMoveInput(Locked);
        PC->SetIgnoreLookInput(Locked);
        if (Locked && PC->GetPawn()) PC->GetPawn()->ConsumeMovementInputVector();
        if (Locked) if (auto* Character = Cast<ACharacter>(PC->GetPawn())) Character->GetCharacterMovement()->StopMovementImmediately();
    }
}
void ARetroPuzzleDirector::StopActiveVoice()
{
    if (IsValid(ActiveVoiceComponent))
    {
        ActiveVoiceComponent->Stop();
        ActiveVoiceComponent->DestroyComponent();
    }
    ActiveVoiceComponent = nullptr;
}
void ARetroPuzzleDirector::EnterDialogueNode(int32 NodeIndex)
{
    StopActiveVoice();
    if (!IsValid(ActiveDialogue)) { CloseDialogue(); return; }
    const FRetroDialogueNode* Node = ActiveDialogue->GetNode(NodeIndex);
    if (!Node) { CloseDialogue(); return; }
    ActiveDialogueNodeIndex = NodeIndex;
    if (ActiveDialogue->GetOwner() == Door)
    {
        const float EstimatedDuration = FMath::Clamp(Node->Line.ToString().Len() * 0.048f, 1.4f, 6.0f);
        PadlockTalkRemain = EstimatedDuration;
    }
    if (Node->VoiceClip)
    {
        const float ScaledVol = Node->VoiceVolume * FRetroUserSettings::Get().GetEffectiveVoiceVolume();
        if (ActiveDialogue->bPlayVoiceAtActorLocation && ActiveDialogue->GetOwner())
        {
            ActiveVoiceComponent = UGameplayStatics::SpawnSoundAtLocation(this, Node->VoiceClip, ActiveDialogue->GetOwner()->GetActorLocation(), FRotator::ZeroRotator, ScaledVol);
        }
        else
        {
            ActiveVoiceComponent = UGameplayStatics::SpawnSound2D(this, Node->VoiceClip, ScaledVol);
        }
        if (ActiveVoiceComponent) ActiveVoiceComponent->SetUISound(true);
    }
    if (!Node->EventTag.IsNone())
    {
        ActiveDialogue->OnDialogueEvent.Broadcast(Node->EventTag);
    }
}
bool ARetroPuzzleDirector::StartDialogue(URetroDialogueComponent* Dialogue, int32 NodeIndex)
{
    if (!IsValid(Dialogue) || Dead || Finished) return false;
    const int32 StartIdx = (NodeIndex >= 0) ? NodeIndex : Dialogue->StartNodeIndex;
    if (!Dialogue->GetNode(StartIdx)) return false;
    SetNoteOpen(false);
    CloseDialogue();
    ActiveDialogue = Dialogue;
    SetPlayerInputLocked(true);
    ActiveDialogue->OnDialogueStarted.Broadcast(ActiveDialogue);
    EnterDialogueNode(StartIdx);
    return true;
}
void ARetroPuzzleDirector::AdvanceDialogue()
{
    const FRetroDialogueNode* Node = GetActiveDialogueNode();
    if (!Node) { CloseDialogue(); return; }
    // When choices exist, player picks with 1 / 2 / 3 rather than skipping via E.
    if (Node->Choices.Num() > 0) return;
    if (Node->NextNodeIndex != INDEX_NONE) EnterDialogueNode(Node->NextNodeIndex);
    else CloseDialogue();
}
void ARetroPuzzleDirector::ChooseDialogueOption(int32 ChoiceIndex)
{
    const FRetroDialogueNode* Node = GetActiveDialogueNode();
    if (!Node || !Node->Choices.IsValidIndex(ChoiceIndex)) return;
    const FRetroDialogueChoice Choice = Node->Choices[ChoiceIndex];
    URetroDialogueComponent* Comp = ActiveDialogue;
    if (!Choice.EventTag.IsNone() && IsValid(Comp))
    {
        Comp->OnDialogueEvent.Broadcast(Choice.EventTag);
    }
    // Event handler may have closed or switched dialogue; only advance if still on the same dialogue.
    if (ActiveDialogue != Comp) return;
    if (Choice.NextNodeIndex != INDEX_NONE) EnterDialogueNode(Choice.NextNodeIndex);
    else CloseDialogue();
}
void ARetroPuzzleDirector::CloseDialogue()
{
    StopActiveVoice();
    PadlockTalkRemain = 0.f;
    if (!ActiveDialogue && ActiveDialogueNodeIndex == INDEX_NONE) return;
    URetroDialogueComponent* FinishedComp = ActiveDialogue;
    ActiveDialogue = nullptr;
    ActiveDialogueNodeIndex = INDEX_NONE;
    if (!NoteOpen && !Dead) SetPlayerInputLocked(false);
    if (IsValid(FinishedComp))
    {
        if (FinishedComp->RepeatNodeIndex >= 0 && FinishedComp->Nodes.IsValidIndex(FinishedComp->RepeatNodeIndex))
        {
            FinishedComp->StartNodeIndex = FinishedComp->RepeatNodeIndex;
        }
        FinishedComp->OnDialogueEnded.Broadcast(FinishedComp);
    }
}
void ARetroPuzzleDirector::UpdateFogBoundary(float DeltaSeconds)
{
    if (!EnableFogBoundary && !bMistCleared) return;
    if (bMistCleared)
    {
        MistClearAlpha = FMath::FInterpTo(MistClearAlpha, 1.f, DeltaSeconds, 0.65f);
        FogDanger = 0.f;
        OffTrailFogAlpha = 0.f;
        if (IsValid(ForestFog))
        {
            const float ClearScale = 1.f - 0.96f * MistClearAlpha;
            const FLinearColor ClearAirColor(0.58f, 0.68f, 0.72f, 1.f);
            const FLinearColor BaseEmissive = FLinearColor(0.82f, 0.88f, 0.90f) * MilkyFogEmissiveStrength;
            ForestFog->SetFogDensity(BaseFogDensity * ClearScale);
            ForestFog->SetFogHeightFalloff(BaseFogHeightFalloff);
            ForestFog->SetStartDistance(FMath::Lerp(BaseFogStartDistance, 25000.f, MistClearAlpha));
            ForestFog->SetVolumetricFogStartDistance(FMath::Lerp(BaseVolumetricStartDistance, 25000.f, MistClearAlpha));
            ForestFog->SetFogMaxOpacity(1.0f);
            ForestFog->SetVolumetricFogExtinctionScale(BaseVolumetricExtinctionScale * ClearScale);
            ForestFog->SetVolumetricFogEmissive(BaseEmissive * (1.f - MistClearAlpha));
            ForestFog->SetFogInscatteringColor(FMath::Lerp(BaseFogColor, ClearAirColor, MistClearAlpha));
            ForestFog->MarkRenderStateDirty();
        }
        return;
    }
    float TargetDanger = Dead ? 1.f : 0.f;
    float TargetOffTrail = 0.f;
    float OutdoorAlpha = 1.f;
    bool bUnderground = false;
    if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
    {
        const FVector Pos = Pawn->GetActorLocation();
        if (Pos.Z < -400.f)
        {
            bUnderground = true;
            OutdoorAlpha = 0.f;
            TargetDanger = 0.f;
            TargetOffTrail = 0.f;
        }
        else
        {
            // Keep the starting chamber and stone corridor completely fog-free; blend milky mist in as player exits the cave.
            OutdoorAlpha = FMath::SmoothStep(1550.f, 2250.f, static_cast<float>(Pos.X));
            if (Pos.X > 2100.f)
            {
                const float TrailCenterY = (Pos.X > 1900.f) ? 320.f * FMath::Sin((Pos.X - 1900.f) / 1150.f) : 0.f;
                float DistToSafe = FMath::Abs(static_cast<float>(Pos.Y) - TrailCenterY);

                // Off-trail lantern-warded encounter clearings
                const float GalleryDist = FVector::Dist2D(Pos, FVector(10000.f, 640.f, 0.f));
                if (GalleryDist < 460.f) DistToSafe = FMath::Min(DistToSafe, 0.f);
                else DistToSafe = FMath::Min(DistToSafe, GalleryDist - 460.f);

                const float BeatDist = FVector::Dist2D(Pos, FVector(11700.f, -12.f, 0.f));
                if (BeatDist < 360.f) DistToSafe = FMath::Min(DistToSafe, 0.f);
                else DistToSafe = FMath::Min(DistToSafe, BeatDist - 360.f);

                const float CastleDist = FVector::Dist2D(Pos, FVector(13900.f, -271.f, 0.f));
                if (CastleDist < 980.f) DistToSafe = FMath::Min(DistToSafe, 0.f);
                else DistToSafe = FMath::Min(DistToSafe, CastleDist - 980.f);

                TargetOffTrail = FMath::SmoothStep(260.f, 920.f, DistToSafe);
            }
            if (!Dead && !bAdminIgnoreFog)
            {
                const float ExcessX = FMath::Max(0.f, Pos.X - FogStartX) / FMath::Max(1.f, FogLethalX - FogStartX);
                const float ExcessY = FMath::Max(0.f, FMath::Abs(Pos.Y) - FogStartY) / FMath::Max(1.f, FogLethalY - FogStartY);
                TargetDanger = FMath::Clamp(FMath::Max(ExcessX, ExcessY), 0.f, 1.f);
            }
            else if (bAdminIgnoreFog && !Dead)
            {
                TargetDanger = 0.f;
            }
        }
    }
    FogDanger = bUnderground ? 0.f : FMath::FInterpTo(FogDanger, TargetDanger, DeltaSeconds, 2.5f);
    OffTrailFogAlpha = bUnderground ? 0.f : FMath::FInterpTo(OffTrailFogAlpha, TargetOffTrail, DeltaSeconds, 2.2f);
    if (IsValid(ForestFog))
    {
        if (bUnderground)
        {
            // Force forest fog completely off inside the underground Saw Room and vent maze.
            ForestFog->SetFogDensity(0.f);
            ForestFog->SetVolumetricFogExtinctionScale(0.f);
            ForestFog->SetVolumetricFogEmissive(FLinearColor::Black);
            ForestFog->SetStartDistance(50000.f);
            ForestFog->SetVolumetricFogStartDistance(50000.f);
            ForestFog->MarkRenderStateDirty();
        }
        else
        {
            const float Curved = FogDanger * FogDanger;
            const float TrailToWoodsDensity = FMath::Lerp(BaseFogDensity, OffTrailFogDensity, OffTrailFogAlpha);
            const float TargetDensity = FMath::Lerp(TrailToWoodsDensity, MaxFogDensity, Curved);
            const float TargetFalloff = FMath::Lerp(BaseFogHeightFalloff, MinFogHeightFalloff, FMath::Max(OffTrailFogAlpha * 0.65f, FogDanger));
            const float TrailToWoodsStart = FMath::Lerp(BaseFogStartDistance, 55.f, OffTrailFogAlpha);
            const float TargetStart = FMath::Lerp(TrailToWoodsStart, 0.f, FMath::Clamp(FogDanger * 1.6f, 0.f, 1.f));
            const float MilkyFactor = FMath::Max(OffTrailFogAlpha, FogDanger);

            // Indoors: push fog start past the corridor (1950 cm) so interior rooms stay crystal-clear
            // while the forest beyond the cave mouth displays thick cool-milky mist.
            ForestFog->SetFogDensity(FMath::Lerp(BaseFogDensity * 0.65f, TargetDensity, OutdoorAlpha));
            ForestFog->SetFogHeightFalloff(FMath::Lerp(BaseFogHeightFalloff, TargetFalloff, OutdoorAlpha));
            ForestFog->SetStartDistance(FMath::Lerp(1950.f, TargetStart, OutdoorAlpha));
            ForestFog->SetFogMaxOpacity(BaseFogMaxOpacity);
            ForestFog->SetVolumetricFog(false);
            ForestFog->SetVolumetricFogEmissive(FLinearColor::Black);
            ForestFog->SetFogInscatteringColor(FMath::Lerp(BaseFogColor, LethalFogColor, MilkyFactor));
            ForestFog->MarkRenderStateDirty();
        }
    }
    if (!bUnderground && !Dead && !bAdminIgnoreFog && TargetDanger >= 1.f) TriggerFogDeath();
}
void ARetroPuzzleDirector::ClearForestMist()
{
    bMistCleared = true;
    FogDanger = 0.f;
}
void ARetroPuzzleDirector::TriggerVictoryEnding()
{
    if (Finished) return;
    SetNoteOpen(false);
    CloseDialogue();
    bMistCleared = true;
    FogDanger = 0.f;
    Finished = true;
    Objective = TEXT("Клапан починен, туман рассеивается. Дело сделано!");
    SetPlayerInputLocked(true);
}
void ARetroPuzzleDirector::RestartPuzzle()
{
    bMistCleared = false;
    MistClearAlpha = 0.f;
    bPadlockKilled = false;
    bPadlockCrawled = false;
    bNoticedPadlockCrawl = false;
    for (UStaticMeshComponent* BM : PadlockBloodMeshes)
    {
        if (BM) BM->SetVisibility(false);
    }
    PadlockPokeCount = 0;
    PadlockHopAlpha = 0.f;
    PadlockPanicTremble = 0.f;
    BarkShakeIntensity = 0.f;
    PadlockDeathAnimAlpha = 0.f;
    ScreenFadeAlpha = 0.f;
    ScreenFadeCaption.Empty();
    for (TActorIterator<ARetroChamberColorPuzzle> It(GetWorld()); It; ++It)
    {
        It->ResetChamberPuzzle();
    }
    for (TActorIterator<ARetroSawRoom> It(GetWorld()); It; ++It)
    {
        It->ResetEncounter();
    }
    for (TActorIterator<ARetroPullupEncounter> It(GetWorld()); It; ++It)
    {
        It->ResetEncounter();
    }
    for (TActorIterator<ARetroShootingGallery> It(GetWorld()); It; ++It)
    {
        It->ResetGallery();
    }
    for (TActorIterator<ARetroBeatStation> It(GetWorld()); It; ++It)
    {
        It->ResetStation();
    }
    for (TActorIterator<ARetroFinaleCastle> It(GetWorld()); It; ++It)
    {
        It->ResetFinale();
    }
    for (TActorIterator<ARetroTrailNpc> It(GetWorld()); It; ++It)
    {
        It->ResetNpc();
    }
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        if (auto* RetroPC = Cast<ARetroPlayerController>(PC))
        {
            RetroPC->Restart();
        }
    }
}
void ARetroPuzzleDirector::TriggerFogDeath()
{
    if (Dead) return;
    SetNoteOpen(false);
    CloseDialogue();
    Dead = true;
    FogDanger = 1.f;
    Objective = TEXT("Ты зашёл слишком далеко в туман.");
    SetPlayerInputLocked(true);
    if (KnockSound) UGameplayStatics::PlaySound2D(this, KnockSound, 0.65f * FRetroUserSettings::Get().GetEffectiveSfxVolume());
}
void ARetroPuzzleDirector::SetupGateSpiritDialogue()
{
    if (!IsValid(Door)) return;
    auto* Dlg = Door->FindComponentByClass<URetroDialogueComponent>();
    if (!Dlg)
    {
        Dlg = NewObject<URetroDialogueComponent>(Door);
        Door->AddInstanceComponent(Dlg);
        Dlg->RegisterComponent();
    }
    if (Dlg->Nodes.Num() > 0) return; // Respect custom editor/Blueprint dialogue if already authored.

    Dlg->SpeakerName = FText::FromString(TEXT("Ворчливый замок"));
    Dlg->InteractionPrompt = FText::FromString(TEXT("[E] Поговорить с замком"));
    Dlg->bPlayVoiceAtActorLocation = true;
    Dlg->RepeatNodeIndex = 2;
    Dlg->OnDialogueEvent.RemoveDynamic(this, &ARetroPuzzleDirector::OnGateDialogueEvent);
    Dlg->OnDialogueEvent.AddDynamic(this, &ARetroPuzzleDirector::OnGateDialogueEvent);

    FRetroDialogueNode N0;
    N0.Line = FText::FromString(TEXT("Эй! Руки прочь! Хочешь в лес — проходи мой тест на память: я выдвину экран и назову цвета, а ты повторишь на тумбах!"));
    N0.Choices = {
        { FText::FromString(TEXT("Ладно, выдвигай экран — погнали!")), INDEX_NONE, FName("StartColorPuzzle") },
        { FText::FromString(TEXT("Как это работает?")), 1, NAME_None },
        { FText::FromString(TEXT("Убить замок нахуй")), INDEX_NONE, FName("KillPadlock") }
    };

    FRetroDialogueNode N1;
    N1.Line = FText::FromString(TEXT("Выдвинется экран и покажет порядок цветов: Синий, Красный, Зелёный. Повтори на тумбах снизу — 2 раунда и я откроюсь!"));
    N1.Choices = {
        { FText::FromString(TEXT("Давай, запускай!")), INDEX_NONE, FName("StartColorPuzzle") },
        { FText::FromString(TEXT("Убить замок нахуй")), INDEX_NONE, FName("KillPadlock") }
    };

    FRetroDialogueNode N2;
    N2.Line = FText::FromString(TEXT("Ну что, забыл уже? Смотри на экран и жми Синий, Красный, Зелёный в том же порядке!"));
    N2.Choices = {
        { FText::FromString(TEXT("Повтори цвета ещё раз!")), INDEX_NONE, FName("ReplayColorPuzzle") },
        { FText::FromString(TEXT("Всё помню, иду жать.")), INDEX_NONE, NAME_None },
        { FText::FromString(TEXT("Убить замок нахуй")), INDEX_NONE, FName("KillPadlock") }
    };

    Dlg->Nodes = { N0, N1, N2 };
}
void ARetroPuzzleDirector::OnGateDialogueEvent(FName EventTag)
{
    if (EventTag == FName("StartColorPuzzle"))
    {
        CloseDialogue();
        if (ARetroChamberColorPuzzle* CP = FindChamberPuzzle(GetWorld()))
        {
            CP->StartColorPuzzle();
        }
    }
    else if (EventTag == FName("ReplayColorPuzzle"))
    {
        CloseDialogue();
        if (ARetroChamberColorPuzzle* CP = FindChamberPuzzle(GetWorld()))
        {
            CP->ReplayCurrentSequence();
        }
    }
    else if (EventTag == FName("KillPadlock"))
    {
        KillPadlock();
    }
}
void ARetroPuzzleDirector::OnColorPuzzleSolved()
{
    if (Solved) return;
    Solved = true;
    Objective = TEXT("Дверь открыта. Выходи на лесную тропу.");
    SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("Погоди... у тебя правда хорошая память?! Ладно, открываюсь!"), VoiceSolved, 5.0f);
    GetWorldTimerManager().SetTimer(ScareTimer, this, &ARetroPuzzleDirector::PlayScare, ScareDelay, false);
}
void ARetroPuzzleDirector::KillPadlock()
{
    if (bPadlockKilled) return;
    CloseDialogue();
    SetNoteOpen(false);
    bPadlockKilled = true;
    Solved = true;
    PadlockDeathAnimAlpha = 0.f;
    PadlockHopAlpha = 0.f;
    PadlockPanicTremble = 0.f;
    if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        Hero->PlayHandGesture(false);
    }
    if (KnockSound)
    {
        UGameplayStatics::PlaySound2D(this, KnockSound, 1.0f * FRetroUserSettings::Get().GetEffectiveSfxVolume());
    }
    FVector KeyStartLoc(565.f, 0.f, 135.f);
    if (IsValid(PadlockActor))
    {
        KeyStartLoc = PadlockActor->GetActorLocation();
        PadlockActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
        PadlockDeadStartWorldLoc = KeyStartLoc;
        PadlockDeadStartWorldRot = PadlockActor->GetActorRotation();
        PadlockDeadWorldLoc = FVector(445.f, -32.f, 16.f);
        PadlockDeadWorldRot = FRotator(86.f, 25.f, 18.f);
    }
    if (IsValid(PadlockFaceMID))
    {
        PadlockFaceMID->SetScalarParameterValue(TEXT("FrameIndex"), 3.0f); // Shocked open-mouth dead face
        PadlockFaceMID->SetScalarParameterValue(TEXT("PupilOffsetU"), 0.f);
        PadlockFaceMID->SetScalarParameterValue(TEXT("PupilOffsetV"), 0.f);
    }
    if (ARetroChamberColorPuzzle* CP = FindChamberPuzzle(GetWorld()))
    {
        CP->ForceMarkSolved(true);
        CP->SpawnDroppedKey(FVector(485.f, 0.f, 92.f), KeyStartLoc);
    }
    Objective = TEXT("Замок повержен! Подбери светящийся ключ или выходи в лес.");
    SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("АААА! ЗА ЧТО?! Я ЖЕ ПРОСТО ЦВЕТА ЛЮБИЛ!.. *хрясь*"), nullptr, 4.5f);
    GetWorldTimerManager().SetTimer(ScareTimer, this, &ARetroPuzzleDirector::PlayScare, ScareDelay, false);
}
void ARetroPuzzleDirector::CreatePadlockBloodTrail()
{
    if (PadlockBloodMeshes.Num() > 0) return;
    UStaticMesh* PlaneMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
    UMaterialInterface* TrailMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/M_BloodCrawlTrail.M_BloodCrawlTrail"));
    UMaterialInterface* PuddleMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RetroPrototype/Duel/M_BloodPuddle.M_BloodPuddle"));
    if (!PlaneMesh) return;

    auto SpawnFloorBlood = [&](const FName& Name, UMaterialInterface* Mat, const FVector& Loc, const FRotator& Rot, const FVector& Scale)
    {
        if (!Mat) return;
        UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, Name);
        Comp->SetupAttachment(RootComponent);
        Comp->SetStaticMesh(PlaneMesh);
        Comp->SetWorldLocationAndRotation(Loc, Rot);
        Comp->SetWorldScale3D(Scale);
        Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Comp->SetCastShadow(false);
        Comp->SetMaterial(0, Mat);
        Comp->SetVisibility(false);
        Comp->RegisterComponent();
        PadlockBloodMeshes.Add(Comp);
    };

    const float YawDeg = FMath::RadiansToDegrees(FMath::Atan2(66.f, 193.f));
    SpawnFloorBlood(TEXT("PadlockBloodTrailMain"), TrailMat, FVector(541.5f, 1.0f, 0.85f), FRotator(0.f, YawDeg, 0.f), FVector(2.08f, 0.92f, 1.f));
    SpawnFloorBlood(TEXT("PadlockBloodPoolStart"), PuddleMat, FVector(445.f, -32.f, 0.90f), FRotator(0.f, 12.f, 0.f), FVector(0.65f, 0.65f, 1.f));
    SpawnFloorBlood(TEXT("PadlockBloodPoolMid"), PuddleMat, FVector(540.f, 0.f, 0.90f), FRotator(0.f, -35.f, 0.f), FVector(0.55f, 0.55f, 1.f));
    SpawnFloorBlood(TEXT("PadlockBloodPoolEnd"), PuddleMat, FVector(638.f, 34.f, 0.95f), FRotator(0.f, 40.f, 0.f), FVector(1.05f, 1.05f, 1.f));
}
void ARetroPuzzleDirector::ApplyPadlockCrawlAftermath()
{
    if (bPadlockCrawled || !bPadlockKilled) return;
    bPadlockCrawled = true;
    PadlockDeadWorldLoc = FVector(638.f, 34.f, 16.f);
    PadlockDeadWorldRot = FRotator(88.f, 165.f, -12.f);
    PadlockDeadStartWorldLoc = PadlockDeadWorldLoc;
    PadlockDeadStartWorldRot = PadlockDeadWorldRot;
    PadlockDeathAnimAlpha = 1.f;
    if (IsValid(PadlockActor))
    {
        PadlockActor->SetActorLocationAndRotation(PadlockDeadWorldLoc, PadlockDeadWorldRot);
        PadlockActor->SetActorEnableCollision(false);
    }
    for (UStaticMeshComponent* BM : PadlockBloodMeshes)
    {
        if (BM) BM->SetVisibility(true);
    }
}
void ARetroPuzzleDirector::PokeSolvedPadlock()
{
    if (bPadlockKilled || !Solved || !IsValid(PadlockActor)) return;
    ++PadlockPokeCount;
    if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        Hero->PlayHandGesture(false);
    }
    PadlockHopAlpha = 1.0f;
    PadlockHopDir = (PadlockPokeCount % 2 == 0) ? 1.f : -1.f;
    PadlockTalkRemain = 3.0f;
    USoundBase* Sfx = KnockSound ? KnockSound : LeverSound;
    if (Sfx)
    {
        UGameplayStatics::PlaySound2D(this, Sfx, 0.85f * FRetroUserSettings::Get().GetEffectiveSfxVolume(), 1.0f + PadlockPokeCount * 0.08f);
    }
    switch (PadlockPokeCount)
    {
        case 1:
            PadlockPanicTremble = 0.0f;
            SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("Эй! Дверь уже открыта, чего ты в меня тыкаешь?!"), nullptr, 4.0f, 0.0f);
            break;
        case 2:
            PadlockPanicTremble = 0.0f;
            SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("Ай! Хватит меня трогать, я же тебя пропустил — иди в лес!"), nullptr, 4.0f, 0.0f);
            break;
        case 3:
            PadlockPanicTremble = 0.25f;
            SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("Прекрати! Больно же! У меня дужка сейчас треснет, остановись!"), nullptr, 4.2f, 1.3f);
            break;
        case 4:
            PadlockPanicTremble = 0.60f;
            SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("ПОЖАЛУЙСТА, ХВАТИТ!! ОСТАНОВИСЬ!! Я ЖЕ ПРОСТО ЗАМОК!!"), nullptr, 4.5f, 3.2f);
            break;
        case 5:
            PadlockPanicTremble = 1.00f;
            SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("НЕЕЕТ!! СТОЙ!! ПОЩАДИИИИ!! ЕЩЁ РАЗ И Я УМРУ!!"), nullptr, 4.8f, 6.2f);
            break;
        default:
            KillPadlock();
            SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("АААААА!! ВСЁ... Я УМЕР!! ТЫ МОНСТР, ИГОРЬ!! *хрясь*"), nullptr, 5.0f, 5.5f);
            break;
    }
}
void ARetroPuzzleDirector::SetupTalkingPadlock()
{
    auto TryBindPadlock = [this](AActor* Candidate) -> bool
    {
        if (!IsValid(Candidate)) return false;
        if (auto* SMC = Candidate->FindComponentByClass<UStaticMeshComponent>())
        {
            const TArray<FName> SlotNames = SMC->GetMaterialSlotNames();
            const int32 NumMats = SMC->GetNumMaterials();
            for (int32 Idx = 0; Idx < NumMats; ++Idx)
            {
                const FName SlotName = SlotNames.IsValidIndex(Idx) ? SlotNames[Idx] : NAME_None;
                UMaterialInterface* Mat = SMC->GetMaterial(Idx);
                if (SlotName.ToString().Contains(TEXT("PadlockFace")) || (Mat && Mat->GetName().Contains(TEXT("PadlockFace"))))
                {
                    PadlockActor = Candidate;
                    PadlockFaceMID = SMC->CreateDynamicMaterialInstance(Idx, Mat);
                    if (PadlockFaceMID)
                    {
                        PadlockFaceMID->SetScalarParameterValue(TEXT("FrameIndex"), 4.0f);
                        PadlockFaceMID->SetScalarParameterValue(TEXT("PupilOffsetU"), 0.0f);
                        PadlockFaceMID->SetScalarParameterValue(TEXT("PupilOffsetV"), 0.0f);
                    }
                    if (USceneComponent* Root = Candidate->GetRootComponent())
                    {
                        PadlockBaseRelativeLocation = Root->GetRelativeLocation();
                        PadlockBaseRelativeRotation = Root->GetRelativeRotation();
                    }
                    CurrentPadlockFrame = 4;
                    return true;
                }
            }
        }
        return false;
    };

    if (IsValid(Door))
    {
        TArray<AActor*> Attached;
        Door->GetAttachedActors(Attached);
        for (AActor* Child : Attached)
        {
            if (TryBindPadlock(Child)) return;
        }
    }
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        if (TryBindPadlock(*It)) return;
    }
}
void ARetroPuzzleDirector::UpdateTalkingPadlock(float DeltaSeconds)
{
    if (!IsValid(PadlockFaceMID)) return;

    if (bPadlockKilled)
    {
        if (IsValid(PadlockActor))
        {
            PadlockDeathAnimAlpha = FMath::Min(1.f, PadlockDeathAnimAlpha + DeltaSeconds * 2.4f);
            const float ArcZ = FMath::Sin(PadlockDeathAnimAlpha * PI) * 48.f;
            const FVector CurLoc = FMath::Lerp(PadlockDeadStartWorldLoc, PadlockDeadWorldLoc, PadlockDeathAnimAlpha) + FVector(0.f, 0.f, ArcZ);
            const FRotator CurRot = FMath::Lerp(PadlockDeadStartWorldRot, PadlockDeadWorldRot, PadlockDeathAnimAlpha);
            PadlockActor->SetActorLocationAndRotation(CurLoc, CurRot);
        }
        if (CurrentPadlockFrame != 3)
        {
            CurrentPadlockFrame = 3;
            PadlockFaceMID->SetScalarParameterValue(TEXT("FrameIndex"), 3.0f);
        }
        return;
    }

    if (PadlockTalkRemain > 0.f)
    {
        PadlockTalkRemain = FMath::Max(0.f, PadlockTalkRemain - DeltaSeconds);
    }
    if (PadlockHopAlpha > 0.f)
    {
        PadlockHopAlpha = FMath::Max(0.f, PadlockHopAlpha - DeltaSeconds * 2.95f);
    }

    const bool bDoorDialogueActive = IsDialogueOpen() && IsValid(ActiveDialogue) && ActiveDialogue->GetOwner() == Door;
    const bool bTalking = (bDoorDialogueActive && (PadlockTalkRemain > 0.f || IsVoicePlaying()))
        || (BarkTimeRemaining > 0.f && (BarkSpeaker.Contains(TEXT("Замок")) || BarkSpeaker.Contains(TEXT("ЗАМОК")) || BarkSpeaker.Contains(TEXT("Gate Lock"))));

    int32 TargetFrame = 4; // Idle smug sparkle face (last frame)
    if (PadlockHopAlpha > 0.35f)
    {
        TargetFrame = 3; // Shocked gasp when poked
    }
    else if (bTalking)
    {
        static const int32 TalkSeq[] = { 0, 1, 2, 1, 3, 2, 0, 2 };
        constexpr int32 SeqLen = UE_ARRAY_COUNT(TalkSeq);
        const float PanicRate = (PadlockPokeCount >= 4) ? 1.45f : 1.0f;
        PadlockTalkTimer += DeltaSeconds * FMath::Max(1.0f, PadlockTalkFps) * PanicRate;
        const int32 Step = static_cast<int32>(FMath::FloorToInt(PadlockTalkTimer)) % SeqLen;
        TargetFrame = TalkSeq[Step];
    }
    else
    {
        PadlockTalkTimer = 0.f;
    }

    if (TargetFrame != CurrentPadlockFrame)
    {
        CurrentPadlockFrame = TargetFrame;
        PadlockFaceMID->SetScalarParameterValue(TEXT("FrameIndex"), static_cast<float>(TargetFrame));
    }

    if (IsValid(PadlockActor) && PadlockActor->GetRootComponent())
    {
        USceneComponent* Root = PadlockActor->GetRootComponent();
        if (bTalking || PadlockHopAlpha > 0.f || PadlockPanicTremble > 0.f)
        {
            FVector Offset = FVector::ZeroVector;
            FRotator RotOffset = FRotator::ZeroRotator;
            if (bTalking)
            {
                const float T = PadlockTalkTimer;
                Offset.Z += FMath::Abs(FMath::Sin(T * 1.15f)) * 1.8f;
                RotOffset.Roll += FMath::Sin(T * 1.35f) * 3.5f;
            }
            if (PadlockHopAlpha > 0.f)
            {
                const float HopProgress = 1.f - PadlockHopAlpha;
                const float HopArc = FMath::Sin(HopProgress * PI);
                Offset.Z += (16.f + PadlockPokeCount * 2.5f) * HopArc;
                Offset.X += -5.f * HopArc;
                RotOffset.Roll += PadlockHopDir * (14.f + PadlockPokeCount * 2.5f) * HopArc;
                RotOffset.Pitch += -10.f * HopArc;
            }
            if (PadlockPanicTremble > 0.f)
            {
                const float Now = GetWorld()->GetTimeSeconds();
                Offset.Y += FMath::Sin(Now * 62.f) * 1.8f * PadlockPanicTremble;
                Offset.Z += FMath::Cos(Now * 77.f) * 1.4f * PadlockPanicTremble;
                RotOffset.Roll += FMath::Sin(Now * 69.f) * 4.5f * PadlockPanicTremble;
            }
            Root->SetRelativeLocation(PadlockBaseRelativeLocation + Offset);
            Root->SetRelativeRotation(PadlockBaseRelativeRotation + RotOffset);
        }
        else
        {
            Root->SetRelativeLocation(FMath::VInterpTo(Root->GetRelativeLocation(), PadlockBaseRelativeLocation, DeltaSeconds, 12.f));
            Root->SetRelativeRotation(FMath::RInterpTo(Root->GetRelativeRotation(), PadlockBaseRelativeRotation, DeltaSeconds, 12.f));
        }
    }

    // Track player camera with padlock pupils
    float TargetPupilU = 0.f;
    float TargetPupilV = 0.f;
    if (IsValid(PadlockActor))
    {
        if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
        {
            FVector EyeLoc;
            FRotator EyeRot;
            PC->GetPlayerViewPoint(EyeLoc, EyeRot);
            const FVector WorldDir = EyeLoc - PadlockActor->GetActorLocation();
            const FVector LocalDir = PadlockActor->GetActorTransform().InverseTransformVectorNoScale(WorldDir);
            const float ForwardDist = -LocalDir.X; // Padlock front face points along local -X
            if (ForwardDist > 5.f)
            {
                const float YawAngle = FMath::Atan2(LocalDir.Y, ForwardDist);
                const float PitchAngle = FMath::Atan2(LocalDir.Z, FMath::Sqrt(ForwardDist * ForwardDist + LocalDir.Y * LocalDir.Y));
                TargetPupilU = FMath::Clamp(YawAngle / (PI * 0.36f), -1.f, 1.f) * 0.046f;
                TargetPupilV = FMath::Clamp(-PitchAngle / (PI * 0.32f), -1.f, 1.f) * 0.052f;
            }
        }
    }
    PadlockPupilU = FMath::FInterpTo(PadlockPupilU, TargetPupilU, DeltaSeconds, 10.f);
    PadlockPupilV = FMath::FInterpTo(PadlockPupilV, TargetPupilV, DeltaSeconds, 10.f);
    PadlockFaceMID->SetScalarParameterValue(TEXT("PupilOffsetU"), PadlockPupilU);
    PadlockFaceMID->SetScalarParameterValue(TEXT("PupilOffsetV"), PadlockPupilV);
}
UPointLightComponent* ARetroPuzzleDirector::CreateLeverIndicator(AActor* Lever, FLinearColor Color)
{
    if (!IsValid(Lever)) return nullptr;
    auto* Light = NewObject<UPointLightComponent>(Lever);
    Light->SetupAttachment(Lever->GetRootComponent());
    Light->SetRelativeLocation(FVector(0.f, 0.f, 55.f));
    Light->SetLightColor(Color);
    Light->SetIntensity(0.25f);
    Light->SetAttenuationRadius(190.f);
    Light->SetCastShadows(false);
    Light->SetVolumetricScatteringIntensity(0.f);
    Lever->AddInstanceComponent(Light);
    Light->RegisterComponent();
    return Light;
}
void ARetroPuzzleDirector::RefreshLeverIndicators()
{
    if (IsValid(SunIndicatorLight))  SunIndicatorLight->SetIntensity(SunOn ? 7.5f : 0.25f);
    if (IsValid(MoonIndicatorLight)) MoonIndicatorLight->SetIntensity(MoonOn ? 7.5f : 0.25f);
    if (IsValid(EyeIndicatorLight))  EyeIndicatorLight->SetIntensity(EyeOn ? 7.5f : 0.25f);
}
void ARetroPuzzleDirector::SayBark(const FString& Speaker, const FString& Line, USoundBase* VoiceClip, float Duration, float ShakeIntensity)
{
    BarkSpeaker = Speaker;
    BarkLine = Line;
    BarkTimeRemaining = Duration;
    BarkShakeIntensity = FMath::Max(0.f, ShakeIntensity);
    if (!IsDialogueOpen() && VoiceClip)
    {
        StopActiveVoice();
        ActiveVoiceComponent = UGameplayStatics::SpawnSound2D(this, VoiceClip, FRetroUserSettings::Get().GetEffectiveVoiceVolume());
        if (ActiveVoiceComponent) ActiveVoiceComponent->SetUISound(true);
    }
}
void ARetroPuzzleDirector::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (BarkTimeRemaining > 0.f)
    {
        BarkTimeRemaining = FMath::Max(0.f, BarkTimeRemaining - DeltaSeconds);
        if (BarkTimeRemaining <= 0.f) { BarkSpeaker.Empty(); BarkLine.Empty(); BarkShakeIntensity = 0.f; }
    }
    if (Solved && Door)
    {
        if (bSwingDoorSideways)
        {
            CurrentDoorAngle = FMath::FInterpTo(CurrentDoorAngle, DoorSwingAngle, DeltaSeconds, DoorSpeed);
            const FVector HingeOffset(0.f, -DoorHalfWidth, 0.f);
            const FVector HingeWorld = ClosedDoorLocation + ClosedDoorRotation.RotateVector(HingeOffset);
            const FRotator NewRot = ClosedDoorRotation + FRotator(0.f, CurrentDoorAngle, 0.f);
            const FVector NewLoc = HingeWorld - NewRot.RotateVector(HingeOffset);
            Door->SetActorLocationAndRotation(NewLoc, NewRot);
        }
        else
        {
            Door->SetActorLocation(FMath::VInterpTo(Door->GetActorLocation(), ClosedDoorLocation+DoorTravel, DeltaSeconds, DoorSpeed));
        }
    }
    UpdateTalkingPadlock(DeltaSeconds);
    UpdateCaveFlameFlicker(DeltaSeconds);
    UpdateFogBoundary(DeltaSeconds);
    if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
    {
        const float PX = Pawn->GetActorLocation().X;
        if (bPadlockKilled && !bPadlockCrawled && PX > 1850.f)
        {
            ApplyPadlockCrawlAftermath();
        }
        if (bPadlockCrawled && !bNoticedPadlockCrawl && PX < 780.f && !IsDialogueOpen() && !NoteOpen && !Dead && !Finished)
        {
            bNoticedPadlockCrawl = true;
            SayBark(TEXT("ИГОРЬ"), TEXT("Погоди... замок же лежал дальше в комнате... он что, полз к двери?!"), nullptr, 4.8f, 0.8f);
        }
    }
    if (EndAtExit && Solved && !Finished && !Dead)
        if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this,0); Pawn && Pawn->GetActorLocation().X > ExitX)
        {
            SetNoteOpen(false);
            Finished = true;
            Objective = TEXT("Ты добрался до конца лесной тропы.");
        }
    if (Solved && !Finished && !Dead)
        if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this,0); Pawn && Pawn->GetActorLocation().X > 2050.f && Objective.Contains(TEXT("Дверь открыта")))
            Objective = TEXT("Иди по лесной тропе и посмотри, кто ждёт впереди.");
    Prompt.Empty();
    auto FinishPrompt = [this]() { UpdateHoverHighlight(); };
    if (Finished || Dead || IsDialogueOpen()) { FinishPrompt(); return; }
    if (NoteOpen) { Prompt = TEXT("[E] Закрыть письмо"); FinishPrompt(); return; }
    if (ARetroChamberColorPuzzle* CP = FindChamberPuzzle(GetWorld()))
    {
        if (CP->IsEasterDiaryOpen())
        {
            Prompt = TEXT("[E] Закрыть дневник Замка");
            FinishPrompt();
            return;
        }
    }
    if (ARetroPullupEncounter* HangingPullup = FindHangingPullup(GetWorld()))
    {
        if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
        {
            Prompt = HangingPullup->GetActivePrompt(Hero);
        }
        FinishPrompt();
        return;
    }
    if (ARetroShootingGallery* ActiveGallery = FindActiveGallery(GetWorld()))
    {
        if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
        {
            Prompt = ActiveGallery->GetActivePrompt(Hero);
        }
        FinishPrompt();
        return;
    }
    if (ARetroBeatStation* ActiveBeat = FindActiveBeatStation(GetWorld()))
    {
        if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
        {
            Prompt = ActiveBeat->GetActivePrompt(Hero);
        }
        FinishPrompt();
        return;
    }
    if (ARetroSawRoom* SawRoom = FindActiveSawRoom(GetWorld()))
    {
        if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
        {
            Prompt = SawRoom->GetActivePrompt(Hero);
        }
        FinishPrompt();
        return;
    }
    if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        if (ARetroFinaleCastle* ActiveCastle = FindActiveFinaleCastle(GetWorld(), Hero); ActiveCastle && ActiveCastle->IsFinaleSequenceActive())
        {
            FinishPrompt();
            return;
        }
    }
    if (FogDanger > 0.15f)
    {
        Prompt = TEXT("Туман слишком густой... возвращайся на тропу!");
        FinishPrompt();
        return;
    }
    if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        if (ARetroFinaleCastle* NearbyCastle = FindNearbyFinaleCastle(GetWorld(), Hero))
        {
            Prompt = NearbyCastle->GetActivePrompt(Hero);
            FinishPrompt();
            return;
        }
    }
    if (auto* Dialogue = TraceDialogue())
    {
        if (!Cast<ARetroFinaleCastle>(Dialogue->GetOwner()))
        {
            if (Dialogue->GetOwner() == Door && Solved)
            {
                if (!bPadlockKilled && IsValid(PadlockActor))
                {
                    if (PadlockPokeCount == 0) Prompt = TEXT("[E] Потыкать замок");
                    else if (PadlockPokeCount < 5) Prompt = TEXT("[E] Ткнуть замок ещё раз");
                    else Prompt = TEXT("[E] Ткнуть замок ещё раз...");
                }
                else
                {
                    Prompt = TEXT("Путь открыт");
                }
                FinishPrompt();
                return;
            }
            Prompt = Dialogue->GetPromptString();
            FinishPrompt();
            return;
        }
    }
    if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        if (ARetroPullupEncounter* NearbyPullup = FindNearbyPullup(GetWorld(), Hero))
        {
            Prompt = NearbyPullup->GetActivePrompt(Hero);
            FinishPrompt();
            return;
        }
        if (ARetroShootingGallery* NearbyGallery = FindNearbyGallery(GetWorld(), Hero))
        {
            Prompt = NearbyGallery->GetActivePrompt(Hero);
            FinishPrompt();
            return;
        }
        if (ARetroBeatStation* NearbyBeat = FindNearbyBeatStation(GetWorld(), Hero))
        {
            Prompt = NearbyBeat->GetActivePrompt(Hero);
            FinishPrompt();
            return;
        }
        if (ARetroChamberColorPuzzle* CP = FindChamberPuzzle(GetWorld()))
        {
            const FString ChamberPrompt = CP->GetActivePrompt(Hero);
            if (!ChamberPrompt.IsEmpty())
            {
                Prompt = ChamberPrompt;
                UpdateHoverHighlight();
                return;
            }
        }
    }
    if (auto* Target = TraceInteraction())
    {
        switch(Target->Kind)
        {
            case ERetroInteraction::Note: Prompt = TEXT("[E] Прочитать письмо старика"); break;
            case ERetroInteraction::Sun: Prompt = Solved ? TEXT("Замок уже открыт") : FString::Printf(TEXT("[E] СОЛНЦЕ — %s"), SunOn ? TEXT("вкл") : TEXT("выкл")); break;
            case ERetroInteraction::Moon: Prompt = Solved ? TEXT("Замок уже открыт") : FString::Printf(TEXT("[E] ЛУНА — %s"), MoonOn ? TEXT("вкл") : TEXT("выкл")); break;
            case ERetroInteraction::Eye: Prompt = Solved ? TEXT("Замок уже открыт") : FString::Printf(TEXT("[E] ГЛАЗ — %s"), EyeOn ? TEXT("вкл") : TEXT("выкл")); break;
            case ERetroInteraction::Gate: Prompt = Solved ? TEXT("Путь открыт") : TEXT("Дверь заперта. Поговори с замком."); break;
        }
    }
    UpdateHoverHighlight();
}
void ARetroPuzzleDirector::SetHighlightedComponents(const TArray<UPrimitiveComponent*>& NewComps)
{
    bool bSame = (HighlightedComponents.Num() == NewComps.Num());
    if (bSame)
    {
        for (int32 i = 0; i < NewComps.Num(); ++i)
        {
            if (HighlightedComponents[i].Get() != NewComps[i])
            {
                bSame = false;
                break;
            }
        }
    }
    if (bSame) return;

    for (const TWeakObjectPtr<UPrimitiveComponent>& OldComp : HighlightedComponents)
    {
        if (OldComp.IsValid() && !NewComps.Contains(OldComp.Get()))
        {
            OldComp->SetRenderCustomDepth(false);
        }
    }
    HighlightedComponents.Reset(NewComps.Num());
    for (UPrimitiveComponent* Comp : NewComps)
    {
        if (IsValid(Comp))
        {
            Comp->SetRenderCustomDepth(true);
            HighlightedComponents.Add(Comp);
        }
    }
}
void ARetroPuzzleDirector::UpdateHoverHighlight()
{
    ARetroChamberColorPuzzle* CP = FindChamberPuzzle(GetWorld());
    const bool bDiaryOpen = CP && CP->IsEasterDiaryOpen();
    if (Finished || Dead || NoteOpen || IsDialogueOpen() || bDiaryOpen)
    {
        SetHighlightedComponents({});
        return;
    }

    TArray<UPrimitiveComponent*> Desired;
    ARetroCharacter* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (CP && Hero)
    {
        if (UPrimitiveComponent* ChamberComp = CP->GetHoveredHighlightComponent(Hero))
        {
            Desired.Add(ChamberComp);
        }
    }
    if (Desired.Num() == 0)
    {
        if (URetroDialogueComponent* Dlg = TraceDialogue())
        {
            AActor* OwnerActor = Dlg->GetOwner();
            if (OwnerActor == Door)
            {
                if (!bPadlockKilled && IsValid(PadlockActor))
                {
                    if (auto* SMC = PadlockActor->FindComponentByClass<UStaticMeshComponent>())
                    {
                        Desired.Add(SMC);
                    }
                }
            }
            else if (Cast<ARetroTrailNpc>(OwnerActor))
            {
                TArray<UStaticMeshComponent*> Meshes;
                OwnerActor->GetComponents<UStaticMeshComponent>(Meshes);
                for (UStaticMeshComponent* M : Meshes)
                {
                    if (M && M->IsVisible()) Desired.Add(M);
                }
            }
        }
    }
    if (Desired.Num() == 0)
    {
        if (URetroInteractionComponent* Target = TraceInteraction())
        {
            if (Target->Kind != ERetroInteraction::Gate)
            {
                if (AActor* OwnerActor = Target->GetOwner())
                {
                    TArray<UStaticMeshComponent*> Meshes;
                    OwnerActor->GetComponents<UStaticMeshComponent>(Meshes);
                    for (UStaticMeshComponent* M : Meshes)
                    {
                        if (M && M->IsVisible()) Desired.Add(M);
                    }
                }
            }
        }
    }
    if (Desired.Num() == 0 && !Prompt.IsEmpty() && Hero)
    {
        if (APlayerController* PC = Cast<APlayerController>(Hero->GetController()))
        {
            FVector Eye;
            FRotator Look;
            PC->GetPlayerViewPoint(Eye, Look);
            FCollisionQueryParams Query(SCENE_QUERY_STAT(HoverHighlight), false, Hero);
            FHitResult Hit;
            if (GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Look.Vector() * InteractionDistance, ECC_Visibility, Query))
            {
                AActor* HitActor = Hit.GetActor();
                if (HitActor && (Cast<ARetroSawRoom>(HitActor) || Cast<ARetroPullupEncounter>(HitActor) || Cast<ARetroShootingGallery>(HitActor) || Cast<ARetroBeatStation>(HitActor) || Cast<ARetroFinaleCastle>(HitActor)))
                {
                    if (UPrimitiveComponent* HitComp = Hit.GetComponent())
                    {
                        Desired.Add(HitComp);
                    }
                }
            }
        }
    }
    SetHighlightedComponents(Desired);
}
void ARetroPuzzleDirector::SetNoteOpen(bool Open)
{
    if (NoteOpen == Open) return;
    NoteOpen = Open;
    if (!IsDialogueOpen() && !Dead) SetPlayerInputLocked(Open);
}
void ARetroPuzzleDirector::Interact()
{
    if (IsDialogueOpen())
    {
        AdvanceDialogue();
        return;
    }
    if (NoteOpen)
    {
        if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this,0))) Hero->PlayHandGesture(true);
        SetNoteOpen(false); return;
    }
    if (Finished || Dead) return;
    if (auto* Dialogue = TraceDialogue())
    {
        if (Cast<ARetroFinaleCastle>(Dialogue->GetOwner())) return;
        if (Dialogue->GetOwner() == Door && Solved)
        {
            if (!bPadlockKilled && IsValid(PadlockActor))
            {
                PokeSolvedPadlock();
            }
            return;
        }
        StartDialogue(Dialogue);
        return;
    }
    if (auto* Target = TraceInteraction()) Target->Interact();
}
void ARetroPuzzleDirector::ToggleLever(AActor* Lever, bool& State, bool bPlayHandAndSound)
{
    if (bPlayHandAndSound)
    {
        if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this,0))) Hero->PlayHandGesture(false);
    }
    State = !State;
    if (Lever)
    {
        FRotator Rotation = Lever->GetActorRotation();
        Rotation.Roll = State ? 35.f : -35.f;
        Lever->SetActorRotation(Rotation);
    }
    if (bPlayHandAndSound && LeverSound) UGameplayStatics::PlaySound2D(this, LeverSound, .5f * FRetroUserSettings::Get().GetEffectiveSfxVolume());
}
void ARetroPuzzleDirector::HandleInteraction(ERetroInteraction Kind)
{
    if (Finished || Dead) return;
    if (Kind == ERetroInteraction::Note)
    {
        if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this,0))) Hero->PlayHandGesture(true);
        SetNoteOpen(!NoteOpen); return;
    }
    if (Solved || NoteOpen) return;
    bool bTriggeredChain = false;
    switch(Kind)
    {
        case ERetroInteraction::Sun:
            ToggleLever(LeverSun, SunOn, true);
            break;
        case ERetroInteraction::Moon:
            ToggleLever(LeverMoon, MoonOn, true);
            if (bCoupledLevers)
            {
                // Rusty coupling: pulling MOON also flips SUN!
                ToggleLever(LeverSun, SunOn, false);
                bTriggeredChain = true;
            }
            break;
        case ERetroInteraction::Eye:
            ToggleLever(LeverEye, EyeOn, true);
            if (bCoupledLevers)
            {
                // Rusty coupling: pulling EYE also flips MOON!
                ToggleLever(LeverMoon, MoonOn, false);
                bTriggeredChain = true;
            }
            break;
        default: return;
    }
    RefreshLeverIndicators();
    if (SunOn && !MoonOn && EyeOn)
    {
        Solved = true;
        Objective = TEXT("Дверь открыта. Выходи на лесную тропу.");
        SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("Погоди... ты правда распутал мои ржавые шестерёнки?! Ладно, открываюсь!"), VoiceSolved, 5.0f);
        GetWorldTimerManager().SetTimer(ScareTimer, this, &ARetroPuzzleDirector::PlayScare, ScareDelay, false);
    }
    else if (SunOn && MoonOn && EyeOn)
    {
        SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("Ха! Все три горят! Я ж сказал — ЛУНА должна быть выключена!"), VoiceAllThreeWrong, 4.5f);
    }
    else if (Kind == ERetroInteraction::Eye && bTriggeredChain)
    {
        SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("Опа! ГЛАЗ потянул за собой ЛУНУ! Говорил же, шестерёнки заедают!"), VoiceEyeOn, 4.2f);
    }
    else if (Kind == ERetroInteraction::Moon && bTriggeredChain)
    {
        SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("Ха-ха! Дёрнул ЛУНУ — и СОЛНЦЕ тоже переключилось! Удачи распутать!"), VoiceMoonOn, 4.2f);
    }
    else if (Kind == ERetroInteraction::Sun && SunOn)
    {
        SayBark(TEXT("ВОРЧЛИВЫЙ ЗАМОК"), TEXT("СОЛНЦЕ горит — хоть оно ни к чему не прикипело."), VoiceSunOn, 3.8f);
    }
}
void ARetroPuzzleDirector::SetMistCleared(bool bClear)
{
    bMistCleared = bClear;
    if (!bClear)
    {
        MistClearAlpha = 0.f;
    }
}
void ARetroPuzzleDirector::AdminOpenStartGate()
{
    CloseDialogue();
    SetNoteOpen(false);
    SunOn = true;
    MoonOn = false;
    EyeOn = true;
    if (ARetroChamberColorPuzzle* CP = FindChamberPuzzle(GetWorld()))
    {
        CP->ForceMarkSolved(true);
    }
    Solved = true;
    RefreshLeverIndicators();
    Objective = TEXT("Дверь открыта (админ). Выходи на лесную тропу.");
}
void ARetroPuzzleDirector::PlayScare()
{
    if (ScarePlayed) return;
    ScarePlayed = true;
    if (KnockSound) UGameplayStatics::PlaySoundAtLocation(this, KnockSound, FVector(-200,-280,120), .8f * FRetroUserSettings::Get().GetEffectiveSfxVolume());
    if (Apparition) Apparition->SetActorHiddenInGame(false);
}
void ARetroPuzzleDirector::EndPlay(const EEndPlayReason::Type Reason)
{
    GetWorldTimerManager().ClearTimer(ScareTimer);
    SetHighlightedComponents({});
    CloseDialogue();
    SetNoteOpen(false);
    if (Dead || Finished) SetPlayerInputLocked(false);
    Super::EndPlay(Reason);
}

void ARetroHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;
    auto* D = FindDirector(GetWorld());
    if (!D) return;
    const float S = FMath::Min(Canvas->SizeX/1280.f, Canvas->SizeY/720.f);
    const float W = Canvas->SizeX / S, H = Canvas->SizeY / S;
    const FLinearColor Gold(.64f,.56f,.34f), Ink(.008f,.012f,.008f,.96f), Paper(.87f,.84f,.71f);
    if (!HudFont)
    {
        HudFont = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
        if (!HudFont && GEngine) HudFont = GEngine->GetMediumFont();
    }
    const float FontMult = FRetroUserSettings::Get().HudFontScale;
    auto Text = [&](const FString& T, float X, float Y, float Scale=1.f, FLinearColor Color=FLinearColor::White)
    {
        if (!HudFont || T.IsEmpty()) return;
        const float FontSize = FMath::Max(9.f, 11.2f * Scale * FontMult * S);
        FSlateFontInfo FontInfo(HudFont, FontSize, FName("Regular"));
        FCanvasTextItem Item(FVector2D(X * S, Y * S), FText::FromString(T), FontInfo, Color);
        Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.75f));
        Canvas->DrawItem(Item);
    };
    auto Rect = [&](FLinearColor C,float X,float Y,float Width,float Height) { DrawRect(C,X*S,Y*S,Width*S,Height*S); };
    auto CenteredText = [&](const FString& T, float CenterX, float Y, float Scale=1.f, FLinearColor Color=FLinearColor::White)
    {
        if (!HudFont || T.IsEmpty()) return;
        const float FontSize = FMath::Max(9.f, 11.2f * Scale * FontMult * S);
        FSlateFontInfo FontInfo(HudFont, FontSize, FName("Regular"));
        FCanvasTextItem Item(FVector2D(CenterX * S, Y * S), FText::FromString(T), FontInfo, Color);
        Item.bCentreX = true;
        Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.85f));
        Canvas->DrawItem(Item);
    };
    ARetroSawRoom* ActiveSawRoom = FindActiveSawRoom(GetWorld());
    ARetroPullupEncounter* ActivePullup = FindHangingPullup(GetWorld());
    ARetroShootingGallery* ActiveGallery = FindActiveGallery(GetWorld());
    ARetroCharacter* HudHero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    ARetroBeatStation* ActiveBeat = FindActiveBeatStation(GetWorld());
    ARetroBeatStation* NearbyBeat = HudHero ? FindNearbyBeatStation(GetWorld(), HudHero) : nullptr;
    ARetroBeatStation* DisplayBeat = ActiveBeat ? ActiveBeat : NearbyBeat;
    ARetroFinaleCastle* ActiveFinale = FindActiveFinaleCastle(GetWorld(), HudHero);
    FString TopHeader = TEXT("ЛЕСНАЯ ТРОПА  /  ПОРУЧЕНИЕ СТАРИКА");
    FString TopObjective = D->Objective;
    if (ActiveFinale)
    {
        const bool bRepairOrAfter = ActiveFinale->Stage == ERetroFinaleStage::RepairBrokenDevice
            || ActiveFinale->Stage == ERetroFinaleStage::MistClearing
            || ActiveFinale->Stage == ERetroFinaleStage::Completed;
        TopHeader = bRepairOrAfter ? TEXT("ФИНАЛ  /  ПОРУЧЕНИЕ СТАРИКА") : TEXT("ФИНАЛ  /  ЗАМОК ЗЛОГО ЕГОРА");
        const FString FinaleObjective = ActiveFinale->GetObjectiveHudText();
        if (!FinaleObjective.IsEmpty()) TopObjective = FinaleObjective;
    }
    else if (ActivePullup)
    {
        TopHeader = TEXT("КОНЦЕРТНЫЙ ТУРНИК  /  ИСПЫТАНИЕ");
        TopObjective = ActivePullup->GetObjectiveHudText();
    }
    else if (ActiveGallery)
    {
        TopHeader = TEXT("ЯРМАРОЧНЫЙ ТИР  /  СТРЕЛЬБА");
        TopObjective = ActiveGallery->GetObjectiveHudText();
    }
    else if (ActiveSawRoom)
    {
        TopHeader = TEXT("ПОДЗЕМНАЯ КОМНАТА  /  ЭКСПЕРИМЕНТ");
        const FString SawObjective = ActiveSawRoom->GetObjectiveHudText();
        if (!SawObjective.IsEmpty()) TopObjective = SawObjective;
    }
    else if (DisplayBeat)
    {
        TopHeader = TEXT("ЛЕСНАЯ СТУДИЯ  /  БИТ И ФРИСТАЙЛ ИГОРЯ");
        TopObjective = DisplayBeat->GetObjectiveHudText();
    }
    const float TopW = FMath::Clamp(560.f * FMath::Max(1.f, FontMult), 560.f, 820.f);
    const float TopH = FMath::Clamp(66.f * FMath::Max(1.f, FontMult), 66.f, 96.f);
    Rect(FLinearColor(0,0,0,.62f),20,16,TopW,TopH);
    Text(TopHeader,32,23,1.15f,Gold);
    Text(TopObjective,32,23 + 26.f * FMath::Max(1.f, FontMult),0.95f,Paper);
    if (FRetroUserSettings::Get().bShowFps && GetWorld() && GetWorld()->GetDeltaSeconds() > KINDA_SMALL_NUMBER)
    {
        const int32 Fps = FMath::RoundToInt(1.f / GetWorld()->GetDeltaSeconds());
        Rect(FLinearColor(0,0,0,.62f), W - 115.f, 16.f, 95.f, 30.f);
        Text(FString::Printf(TEXT("FPS: %d"), Fps), W - 103.f, 22.f, 0.95f, Gold);
    }
    if (HudHero && (HudHero->GetAdminSpeedMultiplier() > 1.05f || HudHero->IsAdminNoclip() || D->bAdminIgnoreFog))
    {
        TArray<FString> Flags;
        if (HudHero->GetAdminSpeedMultiplier() > 1.05f) Flags.Add(FString::Printf(TEXT("%.0fx"), HudHero->GetAdminSpeedMultiplier()));
        if (HudHero->IsAdminNoclip()) Flags.Add(TEXT("NOCLIP"));
        if (D->bAdminIgnoreFog) Flags.Add(TEXT("NO-FOG"));
        const FString AdminText = FString::Printf(TEXT("ADMIN: %s  [F4]"), *FString::Join(Flags, TEXT(" | ")));
        const float PillW = FMath::Clamp(150.f + AdminText.Len() * 7.2f, 210.f, 430.f);
        Rect(FLinearColor(0.06f, 0.14f, 0.16f, 0.80f), W - PillW - 20.f, 52.f, PillW, 28.f);
        Text(AdminText, W - PillW - 8.f, 58.f, 0.85f, FLinearColor(0.45f, 0.94f, 0.96f, 1.f));
    }
    const FRetroUserSettings& Settings = FRetroUserSettings::Get();
    if (Settings.bShowControlHints)
    {
        const FString HintLine = FString::Printf(
            TEXT("WASD Ходьба   Мышь Обзор   %s Действие   1/2/3 Ответ   %s Рестарт   Esc / %s Пауза"),
            *Settings.KeyInteract.GetDisplayName().ToString(),
            *Settings.KeyRestart.GetDisplayName().ToString(),
            *Settings.KeyPauseAlt.GetDisplayName().ToString()
        );
        Text(HintLine, 24, H - 26, .85f, Paper);
    }
    if (!D->NoteOpen && !D->Finished && !D->Dead && !D->IsDialogueOpen())
    {
        if (ActiveGallery)
        {
            // Crisp shooting gallery aim reticle (cross ticks + center dot + corner ring ticks).
            const float CX = W * 0.5f;
            const float CY = H * 0.5f;
            const FLinearColor ReticleColor(1.0f, 0.90f, 0.32f, 0.95f);
            const FLinearColor ReticleOutline(0.f, 0.f, 0.f, 0.72f);
            // Dark halo
            Rect(ReticleOutline, CX - 15.f, CY - 2.f, 10.f, 4.f);
            Rect(ReticleOutline, CX + 5.f, CY - 2.f, 10.f, 4.f);
            Rect(ReticleOutline, CX - 2.f, CY - 15.f, 4.f, 10.f);
            Rect(ReticleOutline, CX - 2.f, CY + 5.f, 4.f, 10.f);
            // Bright cross
            Rect(ReticleColor, CX - 14.f, CY - 1.f, 9.f, 2.f);
            Rect(ReticleColor, CX + 5.f, CY - 1.f, 9.f, 2.f);
            Rect(ReticleColor, CX - 1.f, CY - 14.f, 2.f, 9.f);
            Rect(ReticleColor, CX - 1.f, CY + 5.f, 2.f, 9.f);
            Rect(FLinearColor(1.0f, 0.25f, 0.18f, 1.f), CX - 1.5f, CY - 1.5f, 3.f, 3.f);
            // Subtle outer ring segments
            Rect(ReticleColor, CX - 18.f, CY - 18.f, 6.f, 1.5f);
            Rect(ReticleColor, CX - 18.f, CY - 18.f, 1.5f, 6.f);
            Rect(ReticleColor, CX + 12.f, CY - 18.f, 6.f, 1.5f);
            Rect(ReticleColor, CX + 16.5f, CY - 18.f, 1.5f, 6.f);
            Rect(ReticleColor, CX - 18.f, CY + 16.5f, 6.f, 1.5f);
            Rect(ReticleColor, CX - 18.f, CY + 12.f, 1.5f, 6.f);
            Rect(ReticleColor, CX + 12.f, CY + 16.5f, 6.f, 1.5f);
            Rect(ReticleColor, CX + 16.5f, CY + 12.f, 1.5f, 6.f);
        }
        else if (Settings.bShowCrosshair)
        {
            Rect(Paper,W*.5f-1.5f,H*.5f-1.5f,3,3);
        }
        if (ActivePullup && ActivePullup->IsPlayerHanging())
        {
            const float BarW = 460.f;
            const float BarH = 24.f;
            const float BarX = (W - BarW) * 0.5f;
            const float BarY = H - 152.f;
            const float Progress = ActivePullup->GetHudProgress();
            const FLinearColor ConcertAccent(0.95f, 0.20f, 0.85f, 1.f);
            Rect(Gold, BarX - 3.f, BarY - 3.f, BarW + 6.f, BarH + 6.f);
            Rect(Ink, BarX, BarY, BarW, BarH);
            Rect(ConcertAccent, BarX + 2.f, BarY + 2.f, (BarW - 4.f) * Progress, BarH - 4.f);
            CenteredText(ActivePullup->GetObjectiveHudText().ToUpper(), W * 0.5f, BarY - 26.f, 1.05f, Gold);
        }
        else if (ActiveBeat && ActiveBeat->IsRecordingFreestyle())
        {
            const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
            const float RecPulse = 0.55f + 0.45f * FMath::Sin(TimeSec * 9.f);
            const float BarW = 460.f;
            const float BarH = 24.f;
            const float BarX = (W - BarW) * 0.5f;
            const float BarY = H - 152.f;
            const float Progress = ActiveBeat->GetRecordingProgress();
            const FLinearColor RecRed(0.98f, 0.14f + 0.12f * RecPulse, 0.12f, 1.f);
            Rect(RecRed, BarX - 3.f, BarY - 3.f, BarW + 6.f, BarH + 6.f);
            Rect(Ink, BarX, BarY, BarW, BarH);
            Rect(RecRed, BarX + 2.f, BarY + 2.f, (BarW - 4.f) * Progress, BarH - 4.f);
            CenteredText(TEXT("● ЗАПИСЬ ФРИСТАЙЛА"), W * 0.5f, BarY - 26.f, 1.08f, RecRed);
        }
        if (!D->Prompt.IsEmpty())
        {
            Rect(FLinearColor(0,0,0,.75f),W*.5f-270,H-110,540,40);
            Text(D->Prompt,W*.5f-250,H-100,1.f,Paper);
        }
    }
    if (!D->IsDialogueOpen() && !D->NoteOpen && !D->Finished && !D->Dead && D->BarkTimeRemaining > 0.f && !D->BarkLine.IsEmpty())
    {
        const float BW = 780.f, BH = 78.f;
        const float BX = (W - BW) * 0.5f;
        const float BY = ((ActivePullup && ActivePullup->IsPlayerHanging()) || (ActiveBeat && ActiveBeat->IsRecordingFreestyle())) ? (H - 275.f) : (H - 195.f);
        const float Shake = D->BarkShakeIntensity;
        if (Shake > 0.05f)
        {
            const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
            const float BoxJx = FMath::Sin(Now * 53.f) * Shake * 0.45f;
            const float BoxJy = FMath::Cos(Now * 67.f) * Shake * 0.45f;
            const float PanicBlend = FMath::Clamp((Shake - 1.0f) / 4.5f, 0.f, 1.f);
            const FLinearColor BorderColor = FMath::Lerp(Gold, FLinearColor(0.96f, 0.24f, 0.18f, 1.f), PanicBlend);
            const FLinearColor LineColor = FMath::Lerp(Paper, FLinearColor(1.0f, 0.78f, 0.72f, 1.f), PanicBlend);
            Rect(FLinearColor(0,0,0,.78f), BX + BoxJx, BY + BoxJy, BW, BH);
            Rect(BorderColor, BX + BoxJx, BY + BoxJy, BW, 2.f);
            Text(D->BarkSpeaker, BX + BoxJx + 18.f, BY + BoxJy + 10.f, 0.95f, BorderColor);
            if (HudFont && FSlateApplication::IsInitialized() && FSlateApplication::Get().GetRenderer())
            {
                TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
                const float FontSize = FMath::Max(9.f, 11.2f * 0.98f * FontMult * S);
                FSlateFontInfo FontInfo(HudFont, FontSize, FName("Regular"));
                for (int32 i = 0; i < D->BarkLine.Len(); ++i)
                {
                    if (FChar::IsWhitespace(D->BarkLine[i])) continue;
                    const float PrefixPx = (i > 0) ? FontMeasure->Measure(D->BarkLine.Left(i), FontInfo).X : 0.f;
                    const float Phase = Now * 44.f + i * 1.91f;
                    const float Jx = FMath::Sin(Phase * 1.37f + FMath::Cos(i * 4.73f)) * Shake * S;
                    const float Jy = FMath::Cos(Phase * 1.63f + FMath::Sin(i * 3.19f)) * Shake * S;
                    FCanvasTextItem Item(FVector2D((BX + BoxJx + 18.f) * S + PrefixPx + Jx, (BY + BoxJy + 38.f) * S + Jy), FText::FromString(D->BarkLine.Mid(i, 1)), FontInfo, LineColor);
                    Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.75f));
                    Canvas->DrawItem(Item);
                }
            }
            else
            {
                Text(D->BarkLine, BX + BoxJx + 18.f, BY + BoxJy + 38.f, 0.98f, LineColor);
            }
        }
        else
        {
            Rect(FLinearColor(0,0,0,.78f), BX, BY, BW, BH);
            Rect(Gold, BX, BY, BW, 2.f);
            Text(D->BarkSpeaker, BX + 18.f, BY + 10.f, 0.95f, Gold);
            Text(D->BarkLine, BX + 18.f, BY + 38.f, 0.98f, Paper);
        }
    }
    if (const FRetroDialogueNode* Node = D->GetActiveDialogueNode())
    {
        const int32 NumChoices = FMath::Min(3, Node->Choices.Num());
        const float BoxW = 860.f;
        const float BoxH = 165.f + NumChoices * 32.f;
        const float BX = (W - BoxW) * 0.5f;
        const float BY = H - BoxH - 54.f;
        Rect(Gold, BX - 3.f, BY - 3.f, BoxW + 6.f, BoxH + 6.f);
        Rect(Ink, BX, BY, BoxW, BoxH);

        FString SpeakerStr = !Node->Speaker.IsEmpty() ? Node->Speaker.ToString() : D->ActiveDialogue->SpeakerName.ToString();
        if (SpeakerStr.IsEmpty()) SpeakerStr = TEXT("НЕЗНАКОМЕЦ");
        if (D->IsVoicePlaying()) SpeakerStr += TEXT("  [ОЗВУЧКА]");
        Text(SpeakerStr.ToUpper(), BX + 24.f, BY + 16.f, 1.15f, Gold);

        // Simple word-wrap across up to 3 lines so long voiceover subtitles stay cleanly inside the box.
        FString Remaining = Node->Line.ToString();
        float LineY = BY + 52.f;
        constexpr int32 MaxChars = 76;
        for (int32 LineIdx = 0; LineIdx < 3 && !Remaining.IsEmpty(); ++LineIdx)
        {
            FString LineOut;
            int32 NewlineIdx = INDEX_NONE;
            if (Remaining.FindChar(TEXT('\n'), NewlineIdx) && NewlineIdx <= MaxChars)
            {
                LineOut = Remaining.Left(NewlineIdx);
                Remaining = Remaining.Mid(NewlineIdx + 1);
            }
            else if (Remaining.Len() <= MaxChars || LineIdx == 2)
            {
                LineOut = Remaining;
                Remaining.Empty();
            }
            else
            {
                int32 Split = MaxChars;
                while (Split > 20 && Remaining[Split] != TEXT(' ')) --Split;
                if (Remaining[Split] != TEXT(' ')) Split = MaxChars;
                LineOut = Remaining.Left(Split).TrimEnd();
                Remaining = Remaining.Mid(Split).TrimStart();
            }
            Text(LineOut, BX + 24.f, LineY, 1.0f, Paper);
            LineY += 26.f;
        }

        if (NumChoices > 0)
        {
            float ChoiceY = BY + 136.f;
            for (int32 i = 0; i < NumChoices; ++i)
            {
                Text(FString::Printf(TEXT("[%d] %s"), i + 1, *Node->Choices[i].Label.ToString()), BX + 28.f, ChoiceY, 1.0f, Gold);
                ChoiceY += 30.f;
            }
        }
        else
        {
            const TCHAR* Hint = (Node->NextNodeIndex != INDEX_NONE) ? TEXT("[E] Дальше") : TEXT("[E] Закончить разговор");
            Text(Hint, BX + BoxW - 240.f, BY + BoxH - 32.f, 0.95f, Gold);
        }
    }
    if (!UGameplayStatics::IsGamePaused(this) && !D->NoteOpen && !D->Finished && !D->Dead && !D->IsDialogueOpen())
    {
        if (ARetroTrailNpc* DuelNpc = FindActiveDuelNpc(GetWorld()))
        {
            const float BW = 660.f;
            const float BH = 122.f;
            const float BX = (W - BW) * 0.5f;
            const float BY = H * 0.24f;

            FLinearColor Accent = Gold;
            float Pulse = 0.f;
            if (DuelNpc->DuelState == ERetroDuelState::Draw)
            {
                const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
                Pulse = 0.5f + 0.5f * FMath::Sin(TimeSec * 22.f);
                Accent = FLinearColor(0.95f, 0.14f + 0.14f * Pulse, 0.10f, 1.f);
            }
            else if (DuelNpc->DuelState == ERetroDuelState::FalseStart || DuelNpc->DuelState == ERetroDuelState::Lost)
            {
                Accent = FLinearColor(0.95f, 0.62f, 0.12f, 1.f);
            }

            const float Border = (DuelNpc->DuelState == ERetroDuelState::Draw) ? (4.f + 2.f * Pulse) : 3.f;
            Rect(Accent, BX - Border, BY - Border, BW + Border * 2.f, BH + Border * 2.f);
            Rect(Ink, BX, BY, BW, BH);

            const float TitleScale = (DuelNpc->DuelState == ERetroDuelState::Draw) ? (2.15f + 0.18f * Pulse) : 1.75f;
            CenteredText(DuelNpc->DuelBannerTitle, W * 0.5f, BY + 20.f, TitleScale, Accent);
            CenteredText(DuelNpc->DuelBannerSubtitle, W * 0.5f, BY + 78.f, 1.05f, Paper);
        }
    }
    ARetroChamberColorPuzzle* ActiveChamber = FindChamberPuzzle(GetWorld());
    const bool bDiaryOpen = ActiveChamber && ActiveChamber->IsEasterDiaryOpen();
    if (D->Finished || D->Dead)
    {
        const float X=(W-760)*.5f,Y=(H-340)*.5f;
        Rect(Gold,X-3,Y-3,766,346); Rect(Ink,X,Y,760,340);
        if (D->Dead)
        {
            Text(TEXT("ПОГЛОЩЁН ТУМАНОМ"),X+30,Y+55,1.35f,Gold);
            Text(TEXT("Ты зашёл слишком далеко с тропы и потерялся в тумане."),X+30,Y+120,1.f,Paper);
            Text(TEXT("[R] Начать сначала     [Esc] Выход"),X+30,Y+240,1.1f,Gold);
        }
        else
        {
            Text(TEXT("ДЕЛО СДЕЛАНО!"),X+30,Y+52,1.35f,Gold);
            Text(TEXT("Злой Егор улетел вместе со своим замком, а клапан старика починен."),X+30,Y+118,0.95f,Paper);
            Text(TEXT("Болотный туман рассеивается над лесом. Отличная работа, Игорь!"),X+30,Y+152,0.95f,Paper);
            Text(TEXT("[R] Начать сначала     [Esc] Выход"),X+30,Y+244,1.1f,Gold);
        }
    }
    else if (D->NoteOpen || bDiaryOpen)
    {
        if (!ParchmentTex)
        {
            ParchmentTex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/T_UI_ParchmentSheet.T_UI_ParchmentSheet"));
        }
        if (!OpenBookTex)
        {
            OpenBookTex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/RetroPrototype/ChamberPuzzle/T_UI_OpenBook.T_UI_OpenBook"));
        }
        const float ReaderFontScale = FMath::Clamp(FontMult, 0.85f, 1.12f);
        auto InkText = [&](const FString& Str, float X, float Y, float Sc, FLinearColor Col, bool bBold = false, bool bCenter = false)
        {
            if (!HudFont || Str.IsEmpty()) return;
            const float FontSize = FMath::Max(11.f, 16.5f * Sc * ReaderFontScale * S);
            FSlateFontInfo FontInfo(HudFont, FontSize, bBold ? FName("Bold") : FName("Regular"));
            FCanvasTextItem Item(FVector2D(X * S, Y * S), FText::FromString(Str), FontInfo, Col);
            Item.bCentreX = bCenter;
            Item.EnableShadow(FLinearColor(0.95f, 0.86f, 0.68f, 0.25f));
            Canvas->DrawItem(Item);
        };
        const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
        const float SwayX = FMath::Sin(T * 1.15f) * 2.5f;
        const float SwayY = FMath::Cos(T * 1.55f) * 3.5f;
        const FLinearColor InkDark(0.16f, 0.09f, 0.04f, 0.96f);
        const FLinearColor InkRed(0.48f, 0.10f, 0.07f, 0.96f);
        const FLinearColor InkMuted(0.36f, 0.24f, 0.14f, 0.86f);
        const FLinearColor InkRule(0.32f, 0.20f, 0.10f, 0.45f);

        if (D->NoteOpen)
        {
            Rect(FLinearColor(0.f, 0.f, 0.f, 0.54f), 0.f, 0.f, W, H);
            const float LW = 650.f, LH = 540.f;
            const float LX = (W - LW) * 0.5f + SwayX;
            const float LY = (H - LH) * 0.5f + SwayY;
            // Soft drop shadow behind held parchment
            Rect(FLinearColor(0.f, 0.f, 0.f, 0.42f), LX + 18.f, LY + 22.f, LW - 32.f, LH - 32.f);
            if (ParchmentTex)
            {
                DrawTexture(ParchmentTex, LX * S, LY * S, LW * S, LH * S, 0.f, 0.f, 1.f, 1.f, FLinearColor::White, BLEND_Translucent);
            }
            else
            {
                Rect(FLinearColor(0.28f, 0.18f, 0.10f, 1.f), LX + 8.f, LY + 8.f, LW - 16.f, LH - 16.f);
                Rect(FLinearColor(0.86f, 0.76f, 0.56f, 1.f), LX + 16.f, LY + 16.f, LW - 32.f, LH - 32.f);
            }

            InkText(TEXT("ПИСЬМО ОТ СТАРИКА"), LX + LW * 0.5f, LY + 58.f, 1.28f, InkRed, true, true);
            Rect(InkRule, LX + 78.f, LY + 96.f, LW - 156.f, 2.f);

            InkText(TEXT("Игорь, выручай!"), LX + 72.f, LY + 118.f, 1.05f, InkDark, true);
            InkText(TEXT("В конце лесной тропы кое-что сломалось — нужно"), LX + 72.f, LY + 158.f, 0.94f, InkDark);
            InkText(TEXT("срочно починить, пока болотный туман не расползся"), LX + 72.f, LY + 188.f, 0.94f, InkDark);
            InkText(TEXT("по всей округе."), LX + 72.f, LY + 218.f, 0.94f, InkDark);

            InkText(TEXT("Поговори с ворчливым замком на двери: он выдвинет"), LX + 72.f, LY + 266.f, 0.94f, InkDark);
            InkText(TEXT("экран с цветами. Запомни порядок и повтори на"), LX + 72.f, LY + 296.f, 0.94f, InkDark);
            InkText(TEXT("трёх цветных тумбах (Синий / Красный / Зелёный)."), LX + 72.f, LY + 326.f, 0.94f, InkDark);

            InkText(TEXT("Держись фонарей на тропе и не уходи в густой туман."), LX + 72.f, LY + 374.f, 0.94f, InkDark);

            InkText(TEXT("— Старик"), LX + 72.f, LY + 448.f, 1.05f, InkRed, true);

            const float PillW = 210.f;
            Rect(FLinearColor(0.f, 0.f, 0.f, 0.66f), W * 0.5f - PillW * 0.5f, LY + LH + 12.f, PillW, 30.f);
            CenteredText(TEXT("[E] Убрать письмо"), W * 0.5f, LY + LH + 18.f, 0.92f, Gold);
        }
        else if (bDiaryOpen)
        {
            Rect(FLinearColor(0.f, 0.f, 0.f, 0.58f), 0.f, 0.f, W, H);
            const float BW = 940.f, BH = 560.f;
            const float BX = (W - BW) * 0.5f + SwayX;
            const float BY = (H - BH) * 0.5f + SwayY;
            // Soft drop shadow behind held leather book
            Rect(FLinearColor(0.f, 0.f, 0.f, 0.48f), BX + 14.f, BY + 20.f, BW - 24.f, BH - 24.f);
            if (OpenBookTex)
            {
                DrawTexture(OpenBookTex, BX * S, BY * S, BW * S, BH * S, 0.f, 0.f, 1.f, 1.f, FLinearColor::White, BLEND_Translucent);
            }
            else
            {
                Rect(FLinearColor(0.24f, 0.06f, 0.05f, 1.f), BX, BY, BW, BH);
                Rect(FLinearColor(0.86f, 0.77f, 0.58f, 1.f), BX + 26.f, BY + 22.f, BW * 0.5f - 36.f, BH - 44.f);
                Rect(FLinearColor(0.84f, 0.75f, 0.56f, 1.f), BX + BW * 0.5f + 10.f, BY + 22.f, BW * 0.5f - 36.f, BH - 44.f);
                Rect(FLinearColor(0.18f, 0.11f, 0.06f, 0.65f), BX + BW * 0.5f - 10.f, BY + 18.f, 20.f, BH - 36.f);
            }

            // Left page
            const float LPX = BX + 86.f;
            const float LPCX = BX + 262.f;
            InkText(TEXT("ТАЙНЫЙ ДНЕВНИК"), LPCX, BY + 62.f, 1.12f, InkRed, true, true);
            InkText(TEXT("ВОРЧЛИВОГО ЗАМКА"), LPCX, BY + 90.f, 0.96f, InkRed, true, true);
            Rect(InkRule, LPX + 10.f, BY + 122.f, 326.f, 2.f);

            InkText(TEXT("День 412"), LPX, BY + 144.f, 0.92f, InkRed, true);
            InkText(TEXT("Старик снова уехал и оставил меня"), LPX, BY + 170.f, 0.88f, InkDark);
            InkText(TEXT("охранять эту дурацкую дверь."), LPX, BY + 196.f, 0.88f, InkDark);

            InkText(TEXT("День 413"), LPX, BY + 236.f, 0.92f, InkRed, true);
            InkText(TEXT("Прикрутил к стене выдвижной витраж"), LPX, BY + 262.f, 0.88f, InkDark);
            InkText(TEXT("с цветами. Вышло очень стильно."), LPX, BY + 288.f, 0.88f, InkDark);

            InkText(TEXT("День 414"), LPX, BY + 328.f, 0.92f, InkRed, true);
            InkText(TEXT("Надеюсь, никто не догадается в диалоге"), LPX, BY + 354.f, 0.88f, InkDark);
            InkText(TEXT("выбрать «убить замок нахуй»..."), LPX, BY + 380.f, 0.88f, InkDark);

            InkText(TEXT("— 14 —"), LPCX, BY + 486.f, 0.82f, InkMuted, false, true);

            // Right page
            const float RPX = BX + 516.f;
            const float RPCX = BX + 686.f;
            InkText(TEXT("ДЛЯ ПОСЕТИТЕЛЕЙ"), RPCX, BY + 72.f, 1.08f, InkRed, true, true);
            Rect(InkRule, RPX + 10.f, BY + 110.f, 326.f, 2.f);

            InkText(TEXT("Если ты это читаешь — поздравляю!"), RPX, BY + 144.f, 0.90f, InkDark);
            InkText(TEXT("Ты всё-таки нашёл мою личную"), RPX, BY + 172.f, 0.90f, InkDark);
            InkText(TEXT("тайную VIP-каморку."), RPX, BY + 200.f, 0.90f, InkDark);

            InkText(TEXT("Можешь погладить мой золотой"), RPX, BY + 244.f, 0.90f, InkDark);
            InkText(TEXT("памятник в центре комнаты и нажать"), RPX, BY + 272.f, 0.90f, InkDark);
            InkText(TEXT("розовую кнопку напротив — там"), RPX, BY + 300.f, 0.90f, InkDark);
            InkText(TEXT("включается секретная дискотека."), RPX, BY + 328.f, 0.90f, InkDark);

            InkText(TEXT("Твой Ворчливый Замок ★"), RPX, BY + 394.f, 0.98f, InkRed, true);

            InkText(TEXT("— 15 —"), RPCX, BY + 486.f, 0.82f, InkMuted, false, true);

            const float PillW = 228.f;
            Rect(FLinearColor(0.f, 0.f, 0.f, 0.66f), W * 0.5f - PillW * 0.5f, BY + BH + 12.f, PillW, 30.f);
            CenteredText(TEXT("[E] Закрыть дневник"), W * 0.5f, BY + BH + 18.f, 0.92f, Gold);
        }
    }
    if (D->ScreenFadeAlpha > 0.01f)
    {
        const float ClampedAlpha = FMath::Clamp(D->ScreenFadeAlpha, 0.f, 1.f);
        Rect(FLinearColor(0.f, 0.f, 0.f, ClampedAlpha), 0.f, 0.f, W, H);
        if (!D->ScreenFadeCaption.IsEmpty())
        {
            CenteredText(D->ScreenFadeCaption, W * 0.5f, H * 0.48f, 1.45f, FLinearColor(Paper.R, Paper.G, Paper.B, ClampedAlpha));
        }
    }
    if (ActiveChamber && HudFont)
    {
        FString CdText;
        float CdProg = 0.f;
        FLinearColor CdColor = FLinearColor::White;
        if (ActiveChamber->GetCountdownVisual(CdText, CdProg, CdColor))
        {
            const float Eased = 1.f - FMath::Pow(1.f - CdProg, 2.2f);
            const bool bStartWord = (CdText.Len() > 1);
            const float Scale = bStartWord ? FMath::Lerp(10.5f, 3.6f, Eased) : FMath::Lerp(16.0f, 3.2f, Eased);
            const float FadeIn = FMath::Clamp(CdProg / 0.08f, 0.f, 1.f);
            const float FadeOut = FMath::Pow(FMath::Clamp(1.f - CdProg, 0.f, 1.f), 1.45f);
            const float Alpha = FadeIn * FadeOut;
            const float FontSize = FMath::Max(18.f, 11.2f * Scale * S);
            FSlateFontInfo CdFont(HudFont, FontSize, FName("Bold"));
            FCanvasTextItem Item(FVector2D(W * 0.5f * S, H * 0.46f * S), FText::FromString(CdText), CdFont, FLinearColor(CdColor.R, CdColor.G, CdColor.B, Alpha));
            Item.bCentreX = true;
            Item.bCentreY = true;
            Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, Alpha * 0.85f));
            Canvas->DrawItem(Item);
        }
    }
}

ARetroGameMode::ARetroGameMode()
{
    DefaultPawnClass = ARetroCharacter::StaticClass();
    PlayerControllerClass = ARetroPlayerController::StaticClass();
    HUDClass = ARetroHUD::StaticClass();
}
void ARetroGameMode::BeginPlay()
{
    Super::BeginPlay();
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("RetroSmokeTest"))) GetWorld()->SpawnActor<ARetroSmokeTest>();
#endif
}
