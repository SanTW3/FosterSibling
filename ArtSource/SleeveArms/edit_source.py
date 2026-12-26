from pathlib import Path
p=Path('C:/Rendevouz/SleeveArms/Source/FuhPuh')
h=(p/'RetroGameplay.h').read_text();h=h.replace('    float ArmsPhase = 0.f;\n    float ArmsBob = 0.f;','    float HandGestureTime = 1.f;\n    bool BothHandsGesture = false;')
needle='    virtual void PawnClientRestart() override;'
h=h.replace(needle,'''    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="First Person") TObjectPtr<UStaticMeshComponent> LeftArm;
    UFUNCTION(BlueprintCallable, Category="First Person") void PlayHandGesture(bool BothHands);
'''+needle)
(p/'RetroGameplay.h').write_text(h)
c=(p/'RetroGameplay.cpp').read_text();c=c.replace('/Game/RetroPrototype/Hero/SM_FirstPersonArms.SM_FirstPersonArms','/Game/RetroPrototype/Hero/SM_StickArmRight.SM_StickArmRight')
needle='    GetMesh()->SetVisibility(false);'
c=c.replace(needle,'''    Arms->SetVisibility(false);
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
'''+needle)
a=c.index('void ARetroCharacter::Tick(');b=c.index('void ARetroCharacter::PawnClientRestart()',a)
c=c[:a]+'''void ARetroCharacter::PlayHandGesture(bool BothHands)
{
    HandGestureTime = 0.f;
    BothHandsGesture = BothHands;
    Arms->SetRelativeLocation(FVector(0,0,-28));
    LeftArm->SetRelativeLocation(FVector(0,0,-28));
    Arms->SetVisibility(true);
    LeftArm->SetVisibility(BothHands);
}
void ARetroCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    constexpr float Duration = .85f;
    if (HandGestureTime >= Duration) return;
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

'''+c[b:]
c=c.replace('    if (NoteOpen) { SetNoteOpen(false); return; }','''    if (NoteOpen)
    {
        if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this,0))) Hero->PlayHandGesture(true);
        SetNoteOpen(false); return;
    }''')
c=c.replace('    State = !State;','    if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this,0))) Hero->PlayHandGesture(false);\n    State = !State;')
c=c.replace('    if (Kind == ERetroInteraction::Note) { SetNoteOpen(!NoteOpen); return; }','''    if (Kind == ERetroInteraction::Note)
    {
        if (auto* Hero = Cast<ARetroCharacter>(UGameplayStatics::GetPlayerPawn(this,0))) Hero->PlayHandGesture(true);
        SetNoteOpen(!NoteOpen); return;
    }''')
(p/'RetroGameplay.cpp').write_text(c)
t=(p/'RetroSmokeTest.cpp').read_text().replace('Hero->Arms->IsVisible() && !Hero->GetMesh()->IsVisible()','!Hero->Arms->IsVisible() && !Hero->LeftArm->IsVisible() && Hero->LeftArm->GetStaticMesh()!=nullptr && !Hero->GetMesh()->IsVisible()').replace('Only first-person arms are visible; full body is disabled','Sleeve arms loaded and hidden at rest; body disabled')
t=t.replace('    case 2: Aim(','''    case 2:
        if(!Check(!Cast<ARetroCharacter>(PC->GetPawn())->Arms->IsVisible(),TEXT("Walking does not show arms")))return;
        Aim(''')
t=t.replace('Director->NoteOpen && PC->IsMoveInputIgnored() && PC->IsLookInputIgnored()','Director->NoteOpen && PC->IsMoveInputIgnored() && PC->IsLookInputIgnored() && Cast<ARetroCharacter>(PC->GetPawn())->Arms->IsVisible() && Cast<ARetroCharacter>(PC->GetPawn())->LeftArm->IsVisible()')
t=t.replace('    case 23: Aim(','''    case 23:
        if(!Check(Cast<ARetroCharacter>(PC->GetPawn())->Arms->IsVisible() && !Cast<ARetroCharacter>(PC->GetPawn())->LeftArm->IsVisible(),TEXT("Lever gesture shows only right sleeve")))return;
        Aim(''')
t=t.replace('    case 26: Aim(','''    case 26:
        if(!Check(Cast<ARetroCharacter>(PC->GetPawn())->Arms->IsVisible(),TEXT("Repeated lever gesture works")))return;
        Aim(''')
t=t.replace('    case 32: if(','''    case 32:
        if(!Check(!Cast<ARetroCharacter>(PC->GetPawn())->Arms->IsVisible() && !Cast<ARetroCharacter>(PC->GetPawn())->LeftArm->IsVisible(),TEXT("Arms hide when the gesture finishes")))return;
        if(''')
(p/'RetroSmokeTest.cpp').write_text(t)
