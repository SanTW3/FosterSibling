#include "RetroSmokeTest.h"
#include "RetroChamberPuzzle.h"
#include "RetroGameplay.h"
#include "RetroDialogue.h"
#include "RetroTrailNpc.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

static int32 TravelPhase = 0;
ARetroSmokeTest::ARetroSmokeTest() { PrimaryActorTick.bCanEverTick = true; }
void ARetroSmokeTest::Key(FKey KeyValue, bool Down)
{
    PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),KeyValue,Down ? IE_Pressed : IE_Released,FPlatformTime::Cycles64()));
}
void ARetroSmokeTest::Aim(AActor* Actor, FVector Offset)
{
    FVector Location = Actor->GetActorLocation()+Offset;
    Location.Z = 100;
    PC->GetPawn()->SetActorLocation(Location,false,nullptr,ETeleportType::TeleportPhysics);
    Cast<ACharacter>(PC->GetPawn())->GetCharacterMovement()->StopMovementImmediately();
    PC->SetControlRotation((Actor->GetActorLocation()-(Location+FVector(0,0,64))).Rotation());
}
bool ARetroSmokeTest::Check(bool Condition, const TCHAR* Label)
{
    if (!Condition)
    {
        UE_LOG(LogTemp,Error,TEXT("RETRO_TEST FAIL: %s (phase %d, step %d)"),Label,TravelPhase,Step);
        FPlatformMisc::RequestExitWithStatus(false,1);
        SetActorTickEnabled(false);
        return false;
    }
    UE_LOG(LogTemp,Display,TEXT("RETRO_TEST PASS: %s"),Label);
    return true;
}
void ARetroSmokeTest::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
#if !UE_BUILD_SHIPPING
    Elapsed += DeltaSeconds;
    if (ForestWalking) { TickForestTraversal(DeltaSeconds); return; }
    if (Elapsed < NextStepAt) return;
    NextStepAt = Elapsed + .35f;
    if (!PC)
    {
        PC=Cast<ARetroPlayerController>(UGameplayStatics::GetPlayerController(this,0));
        for(TActorIterator<ARetroPuzzleDirector> It(GetWorld());It;++It) { Director=*It;break; }
        if(!Check(PC && PC->GetPawn() && Director,TEXT("Native controller, pawn and director spawned")))return;
        ARetroChamberColorPuzzle* ChamberPuzzle = nullptr;
        for(TActorIterator<ARetroChamberColorPuzzle> It(GetWorld());It;++It) { ChamberPuzzle=*It;break; }
        if(!Check(Director->Note && Director->Door && ChamberPuzzle,TEXT("Migrated scene references and chamber color puzzle valid")))return;
        if(TravelPhase>0)
        {
            if(!Check(!Director->NoteOpen && !Director->Solved && !Director->bPadlockKilled && !Director->Finished && !Director->Dead && Director->FogDanger<0.05f && !ChamberPuzzle->IsPuzzleActive() && !ChamberPuzzle->HasSecretKey() && !ChamberPuzzle->IsSecretDoorOpen() && !Director->ScarePlayed && !PC->IsMoveInputIgnored() && !PC->IsLookInputIgnored(),TEXT("R reloaded map and reset color puzzle, secret door, fog death and input locks")))return;
            if(TravelPhase==2)
            {
                UE_LOG(LogTemp,Display,TEXT("RETRO_TEST ALL PASSED"));
                FPlatformMisc::RequestExitWithStatus(false,0);
                SetActorTickEnabled(false);
                return;
            }
            Step=20;
        }
    }
    switch(Step)
    {
    case -10: {
        auto* Hero=Cast<ARetroCharacter>(PC->GetPawn());
        if(!Check(Hero->Arms->GetStaticMesh()!=nullptr && !Hero->Arms->IsVisible() && !Hero->LeftArm->IsVisible() && Hero->LeftArm->GetStaticMesh()!=nullptr && !Hero->GetMesh()->IsVisible(),TEXT("Sleeve arms loaded and hidden at rest; body disabled")))return;
        Start=Hero->Camera->GetRelativeLocation();Key(EKeys::V,true);break; }
    case -9: {
        auto* Hero=Cast<ARetroCharacter>(PC->GetPawn());Key(EKeys::V,false);
        if(!Check(Hero->Camera->GetAttachParent()==Hero->GetRootComponent() && Hero->Camera->GetRelativeLocation().Equals(Start),TEXT("V cannot change the fixed first-person camera")))return;
        PC->SetControlRotation(FRotator(-75,90,0));break; }
    case -8: {
        auto* Hero=Cast<ARetroCharacter>(PC->GetPawn());
        if(!Check(Hero->Arms->GetAttachParent()==Hero->Camera && !Hero->GetMesh()->IsVisible(),TEXT("Looking down keeps arms attached and body hidden")))return;
        PC->SetControlRotation(FRotator::ZeroRotator);break; }
    case 0: Start=PC->GetPawn()->GetActorLocation();Key(EKeys::W,true);NextStepAt=Elapsed+.7f;break;
    case 1: Key(EKeys::W,false);if(!Check(FVector::Dist2D(Start,PC->GetPawn()->GetActorLocation())>25,TEXT("W moves native pawn via Enhanced Input")))return;break;
    case 2:
        if(!Check(!Cast<ARetroCharacter>(PC->GetPawn())->Arms->IsVisible(),TEXT("Walking does not show arms")))return;
        Aim(Director->Note,FVector(0,500,0));break;
    case 3: Key(EKeys::E,true);break;
    case 4: Key(EKeys::E,false);if(!Check(!Director->NoteOpen,TEXT("E cannot reach distant note")))return;break;
    case 5: Aim(Director->Note,FVector(0,150,0));break;
    case 6: if(!Check(Director->TraceInteraction()!=nullptr,TEXT("Camera trace finds note")))return;Key(EKeys::E,true);break;
    case 7: Key(EKeys::E,false);if(!Check(Director->NoteOpen && PC->IsMoveInputIgnored() && PC->IsLookInputIgnored() && Cast<ARetroCharacter>(PC->GetPawn())->Arms->IsVisible() && Cast<ARetroCharacter>(PC->GetPawn())->LeftArm->IsVisible(),TEXT("E opens note and locks movement/look")))return;break;
    case 8: Key(EKeys::E,true);break;
    case 9: Key(EKeys::E,false);if(!Check(!Director->NoteOpen && !PC->IsMoveInputIgnored() && !PC->IsLookInputIgnored(),TEXT("E closes note and restores movement/look")))return;break;
    case 10: Key(EKeys::E,true);break;
    case 11: Key(EKeys::E,false);if(!Check(Director->NoteOpen,TEXT("Repeated note open works")))return;break;
    case 12: TravelPhase=1;Key(EKeys::R,true);break;
    case 13: if(!Check(false,TEXT("R should have traveled from open note")))return;break;
    case 20: {
        ARetroChamberColorPuzzle* CP = nullptr;
        for(TActorIterator<ARetroChamberColorPuzzle> It(GetWorld());It;++It) { CP=*It;break; }
        if(!Check(CP!=nullptr,TEXT("ChamberColorPuzzle actor found")))return;
        CP->StartColorPuzzle();
        if(!Check(CP->IsPuzzleActive(),TEXT("Padlock dialogue starts color sequence puzzle")))return;
        NextStepAt=Elapsed+1.5f;break; }
    case 21: {
        ARetroChamberColorPuzzle* CP = nullptr;
        for(TActorIterator<ARetroChamberColorPuzzle> It(GetWorld());It;++It) { CP=*It;break; }
        if(!Check(CP && CP->IsScreenExtended(),TEXT("Color screen slides out from North wall")))return;
        // Wait for Round 1 sequence playback to enter WaitingForInput
        if(CP->PuzzleState!=ERetroColorPuzzleState::WaitingForInput){ NextStepAt=Elapsed+0.4f; return; }
        const int32 Len1=CP->GetCurrentSequenceLength();
        for(int32 i=0;i<Len1;++i) CP->PressColorButton(CP->GetCurrentExpectedColor(), Cast<ARetroCharacter>(PC->GetPawn()));
        if(!Check(CP->CurrentRound==2 && !Director->Solved,TEXT("Round 1 color sequence advances to Round 2")))return;
        NextStepAt=Elapsed+2.2f;break; }
    case 22: {
        ARetroChamberColorPuzzle* CP = nullptr;
        for(TActorIterator<ARetroChamberColorPuzzle> It(GetWorld());It;++It) { CP=*It;break; }
        if(!Check(CP!=nullptr,TEXT("ChamberColorPuzzle present for Round 2")))return;
        if(CP->PuzzleState!=ERetroColorPuzzleState::WaitingForInput){ NextStepAt=Elapsed+0.4f; return; }
        Start=Director->Door->GetActorLocation();
        const int32 Len2=CP->GetCurrentSequenceLength();
        for(int32 i=0;i<Len2;++i) CP->PressColorButton(CP->GetCurrentExpectedColor(), Cast<ARetroCharacter>(PC->GetPawn()));
        if(!Check(Director->Solved && CP->PuzzleState==ERetroColorPuzzleState::Solved,TEXT("Round 2 color sequence solves puzzle and unlocks gate")))return;
        NextStepAt=Elapsed+2.5f;break; }
    case 23:
        if(!Check(!Cast<ARetroCharacter>(PC->GetPawn())->Arms->IsVisible() && !Cast<ARetroCharacter>(PC->GetPawn())->LeftArm->IsVisible(),TEXT("Arms hide when the gesture finishes")))return;
        if(!Check(FVector::Dist(Director->Door->GetActorLocation(), Start)>100.f && Director->ScarePlayed,TEXT("Gate animates and delayed horror event fires")))return;
        // Test secret path: KillPadlock -> floating key drop -> auto pickup -> West secret door opens
        Director->KillPadlock();
        break;
    case 24: {
        ARetroChamberColorPuzzle* CP = nullptr;
        for(TActorIterator<ARetroChamberColorPuzzle> It(GetWorld());It;++It) { CP=*It;break; }
        if(!Check(Director->bPadlockKilled && CP && CP->IsKeyDropped(),TEXT("Killing padlock drops floating key")))return;
        CP->PickupSecretKey(Cast<ARetroCharacter>(PC->GetPawn()));
        if(!Check(CP->HasSecretKey(),TEXT("Player picks up floating golden secret key")))return;
        PC->GetPawn()->SetActorLocation(FVector(-460,0,100),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(0,180,0));
        NextStepAt=Elapsed+0.25f;break; }
    case 25: {
        ARetroChamberColorPuzzle* CP = nullptr;
        for(TActorIterator<ARetroChamberColorPuzzle> It(GetWorld());It;++It) { CP=*It;break; }
        if(!Check(CP && CP->TryInteract(Cast<ARetroCharacter>(PC->GetPawn())) && CP->IsSecretDoorOpen(),TEXT("Secret key unlocks West door opposite exit")))return;
        NextStepAt=Elapsed+0.9f;break; }
    case 26: {
        FCollisionQueryParams SweepQ;
        SweepQ.AddIgnoredActor(PC->GetPawn());
        const bool bBlocked = GetWorld()->SweepTestByChannel(FVector(-460,0,100), FVector(-900,0,100), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34,96), SweepQ);
        if(!Check(!bBlocked,TEXT("West secret doorway is open and clear for 34/96 capsule walk-through")))return;
        PC->GetPawn()->SetActorLocation(FVector(400,0,100),false,nullptr,ETeleportType::TeleportPhysics);
        Step=33;break; }
    case 34:
        if(!Check(!Director->Finished,TEXT("Cave exit no longer ends the game")))return;
        PC->SetControlRotation(FRotator::ZeroRotator);Key(EKeys::W,true);NextStepAt=Elapsed+5.f;break;
    case 35: {
        Key(EKeys::W,false);
        if(!Check(PC->GetPawn()->GetActorLocation().X>2100 && PC->GetPawn()->GetActorLocation().Z>80 && !Director->Finished,TEXT("Player walks out of cave into forest without collision or falling")))return;
        if (FParse::Param(FCommandLine::Get(), TEXT("ForestTraversalTest")))
        {
            // Continue from the position reached with W. The ordinary smoke below
            // remains unchanged when this optional argument is absent.
            if (!BuildForestTraversal()) return;
            ForestWalking = true;
            ++Step; // Resume the existing free-exploration/restart checks at 36.
            return;
        }
        FCollisionQueryParams Query;Query.AddIgnoredActor(PC->GetPawn());
        for (TActorIterator<ARetroTrailNpc> NpcIt(GetWorld()); NpcIt; ++NpcIt) Query.AddIgnoredActor(*NpcIt);
        for(float X=2150;X<6800;X+=100)
        {
            const FVector A(X,320.f*FMath::Sin((X-1900.f)/1150.f),100);
            const FVector B(X+100,320.f*FMath::Sin((X+100-1900.f)/1150.f),100);
            if(!Check(!GetWorld()->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(34,96),Query),TEXT("Woodland path has capsule clearance")))return;
        }
        PC->GetPawn()->SetActorLocation(FVector(7200,320.f*FMath::Sin((7200.f-1900.f)/1150.f),100),false,nullptr,ETeleportType::TeleportPhysics);break; }
    case 36: {
        if(!Check(!Director->Finished && !Director->Dead && !PC->IsMoveInputIgnored(),TEXT("Forest remains explorable beyond former finish")))return;
        // Verify branching dialogue + 1/2/3 choices + input lock/unlock on a transient NPC component.
        auto* TestNpc = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FVector(0,0,-500), FRotator::ZeroRotator);
        auto* Dlg = NewObject<URetroDialogueComponent>(TestNpc);
        Dlg->SpeakerName = FText::FromString(TEXT("TestNPC"));
        FRetroDialogueNode N0; N0.Line = FText::FromString(TEXT("Line 0"));
        FRetroDialogueChoice C0; C0.Label = FText::FromString(TEXT("Opt 1")); C0.NextNodeIndex = 1;
        FRetroDialogueChoice C1; C1.Label = FText::FromString(TEXT("Opt 2")); C1.NextNodeIndex = 2; C1.EventTag = FName("PickedTwo");
        N0.Choices = {C0, C1};
        FRetroDialogueNode N1; N1.Line = FText::FromString(TEXT("Line 1")); N1.NextNodeIndex = INDEX_NONE;
        FRetroDialogueNode N2; N2.Line = FText::FromString(TEXT("Line 2")); N2.NextNodeIndex = INDEX_NONE;
        Dlg->Nodes = {N0, N1, N2};
        Dlg->RegisterComponent();
        if(!Check(Director->StartDialogue(Dlg) && Director->IsDialogueOpen() && PC->IsMoveInputIgnored() && PC->IsLookInputIgnored(), TEXT("Dialogue opens and locks player movement/look"))) return;
        Key(EKeys::Two, true); break; }
    case 37:
        Key(EKeys::Two, false);
        if(!Check(Director->ActiveDialogueNodeIndex == 2 && Director->IsDialogueOpen(), TEXT("Key 2 selects branching dialogue choice"))) return;
        Key(EKeys::E, true); break;
    case 38:
        Key(EKeys::E, false);
        if(!Check(!Director->IsDialogueOpen() && !PC->IsMoveInputIgnored() && !PC->IsLookInputIgnored(), TEXT("E closes dialogue and restores movement/look"))) return;
        PC->GetPawn()->SetActorLocation(FVector(Director->FogLethalX+200.f,0,100),false,nullptr,ETeleportType::TeleportPhysics);
        NextStepAt=Elapsed+0.5f;break;
    case 39:
        if(!Check(Director->Dead && Director->FogDanger>=0.95f && PC->IsMoveInputIgnored() && PC->IsLookInputIgnored(),TEXT("Wandering deep into the mist thickens fog and kills player")))return;
        TravelPhase=2;Key(EKeys::R,true);break;
    case 40: if(!Check(false,TEXT("R should have traveled from mist death screen")))return;break;
    }
    ++Step;
#endif
}

bool ARetroSmokeTest::ForestGroundPoint(const FVector& XY, FVector& Center) const
{
    const auto* Hero = Cast<ACharacter>(PC->GetPawn());
    const auto* Capsule = Hero->GetCapsuleComponent();
    const auto* Movement = Hero->GetCharacterMovement();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ForestGround), false, Hero);
    FHitResult Ground;
    // The current forest is grounded around Z=0. Do not classify the canopy or
    // the top of tall rocks as accessible ground simply because a ray hit them.
    if (!GetWorld()->LineTraceSingleByChannel(Ground, FVector(XY.X,XY.Y,80), FVector(XY.X,XY.Y,-120), ECC_Pawn, Query)
        || Ground.ImpactPoint.Z < -20 || Ground.ImpactPoint.Z > Movement->MaxStepHeight
        || !Movement->IsWalkable(Ground)) return false;
    Center = FVector(XY.X,XY.Y,Ground.ImpactPoint.Z + Capsule->GetScaledCapsuleHalfHeight() + 2.15f);
    const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight());
    if (GetWorld()->OverlapBlockingTestByChannel(Center,FQuat::Identity,ECC_Pawn,Shape,Query)) return false;
    FFindFloorResult Floor;
    Movement->FindFloor(Center,Floor,false);
    return Floor.IsWalkableFloor() && Floor.FloorDist <= Movement->MaxStepHeight + 2.4f;
}

bool ARetroSmokeTest::ForestEdgeClear(const FVector& From, const FVector& To, FHitResult* BlockingHit) const
{
    const auto* Hero = Cast<ACharacter>(PC->GetPawn());
    const auto* Capsule = Hero->GetCapsuleComponent();
    const auto* Movement = Hero->GetCharacterMovement();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ForestEdge),false,Hero);
    const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight());
    FHitResult Hit;
    if (FMath::Abs(From.Z-To.Z) > Movement->MaxStepHeight) return false;
    if (!GetWorld()->SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Pawn,Shape,Query)) return true;
    if (BlockingHit) *BlockingHit = Hit;
    // Model an ordinary small step (e.g. the 2 cm trail edge), not jumping or
    // walking through an obstruction. All three capsule movements must be clear.
    if (Hit.bStartPenetrating || Hit.ImpactPoint.Z > FMath::Min(From.Z,To.Z)-Capsule->GetScaledCapsuleHalfHeight()+Movement->MaxStepHeight) return false;
    const FVector Lift(0,0,Movement->MaxStepHeight+1.f);
    return !GetWorld()->SweepSingleByChannel(Hit,From,From+Lift,FQuat::Identity,ECC_Pawn,Shape,Query)
        && !GetWorld()->SweepSingleByChannel(Hit,From+Lift,To+Lift,FQuat::Identity,ECC_Pawn,Shape,Query)
        && !GetWorld()->SweepSingleByChannel(Hit,To+Lift,To,FQuat::Identity,ECC_Pawn,Shape,Query);
}

bool ARetroSmokeTest::BuildForestTraversal()
{
    auto* Hero = Cast<ACharacter>(PC->GetPawn());
    if (!Check(Hero && FMath::IsNearlyEqual(Hero->GetCapsuleComponent()->GetScaledCapsuleRadius(),34.f)
        && FMath::IsNearlyEqual(Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),96.f),TEXT("Forest traversal uses the real 34/96 cm capsule"))) return false;
    Hero->GetCharacterMovement()->StopMovementImmediately();
    constexpr int32 NX=56, NY=53; // X2500..8000, Y-2600..2600, 100 cm cells.
    TArray<FVector> Centers; Centers.SetNum(NX*NY);
    TArray<bool> Free; Free.Init(false,NX*NY);
    TArray<TArray<int32>> Neighbors; Neighbors.SetNum(NX*NY);
    int32 FreeCount=0,EdgeCount=0;
    for (int32 X=0;X<NX;++X) for (int32 Y=0;Y<NY;++Y)
    {
        const int32 I=X*NY+Y;
        Free[I]=ForestGroundPoint(FVector(2500+X*100,-2600+Y*100,0),Centers[I]);
        FreeCount+=Free[I] ? 1 : 0;
    }
    for (int32 X=0;X<NX;++X) for (int32 Y=0;Y<NY;++Y)
    {
        const int32 I=X*NY+Y;
        if (!Free[I]) continue;
        for (const int32 J : {X+1<NX ? I+NY : INDEX_NONE,Y+1<NY ? I+1 : INDEX_NONE})
            if (J!=INDEX_NONE && Free[J] && ForestEdgeClear(Centers[I],Centers[J]) && ForestEdgeClear(Centers[J],Centers[I]))
            { Neighbors[I].Add(J); Neighbors[J].Add(I); ++EdgeCount; }
    }
    auto TrailY=[](float X) { return X>1900 ? 320.f*FMath::Sin((X-1900.f)/1150.f) : 0.f; };
    auto Nearest=[&](const FVector& Point,const TArray<bool>* Allowed=nullptr)
    {
        int32 Best=INDEX_NONE; double Distance=250.*250.;
        for (int32 I=0;I<Free.Num();++I) if (Free[I] && (!Allowed || (*Allowed)[I]))
        {
            const double D=FVector::DistSquared2D(Point,Centers[I]);
            if (D<Distance) { Distance=D; Best=I; }
        }
        return Best;
    };
    const int32 Seed=Nearest(FVector(2600,TrailY(2600),0));
    if (!Check(Seed!=INDEX_NONE,TEXT("Forest grid has a grounded entrance seed"))) return false;
    TArray<bool> Reachable; Reachable.Init(false,Free.Num());
    TArray<int32> Queue; Queue.Add(Seed); Reachable[Seed]=true;
    for (int32 Head=0;Head<Queue.Num();++Head)
        for (int32 J:Neighbors[Queue[Head]]) if (!Reachable[J]) { Reachable[J]=true; Queue.Add(J); }
    UE_LOG(LogTemp,Display,TEXT("FOREST_GRID X=2500..8000 Y=-2600..2600 spacing=100 capsule=34/96 samples=%d free=%d blocked_or_no_floor=%d edges=%d reachable=%d unreachable_free=%d"),Free.Num(),FreeCount,Free.Num()-FreeCount,EdgeCount,Queue.Num(),FreeCount-Queue.Num());
    // Report isolated pockets explicitly; a coarse grid can leave tiny pockets
    // between rocks. A detached open area of 16 or more square-metre samples is
    // a traversal failure, rather than silently choosing only reachable targets.
    TArray<bool> Seen=Reachable;
    int32 LargestDetached=0;
    for (int32 I=0;I<Free.Num();++I) if (Free[I] && !Seen[I])
    {
        TArray<int32> Island; Island.Add(I); Seen[I]=true;
        for (int32 Head=0;Head<Island.Num();++Head)
            for (int32 J:Neighbors[Island[Head]]) if (!Seen[J]) { Seen[J]=true; Island.Add(J); }
        LargestDetached=FMath::Max(LargestDetached,Island.Num());
        UE_LOG(LogTemp,Display,TEXT("FOREST_GRID detached samples=%d example=%s"),Island.Num(),*Centers[I].ToString());
    }
    if (!Check(LargestDetached<16,TEXT("Forest has no detached open grid region of 16 or more cells"))) return false;
    auto AddGroundWaypoint=[&](float X,float Y)
    {
        FVector Center;
        if (!ForestGroundPoint(FVector(X,Y,0),Center))
        {
            UE_LOG(LogTemp,Error,TEXT("FOREST_TRAVERSAL missing floor or occupied route point X=%.1f Y=%.1f"),X,Y);
            LogForestBlock(FVector(X,Y,100));
            return Check(false,TEXT("Authored trail waypoint has grounded capsule clearance"));
        }
        ForestWaypoints.Add(Center); return true;
    };
    const float CurrentX=Hero->GetActorLocation().X;
    for (float X=FMath::CeilToFloat(CurrentX/100.f)*100.f;X<7800;X+=100)
        if (!AddGroundWaypoint(X,TrailY(X))) return false;
    if (!AddGroundWaypoint(7800,TrailY(7800))) return false;
    ForestCheckpoints.Add(ForestWaypoints.Num()-1,TEXT("far trail X7800"));
    int32 Cursor=Nearest(ForestWaypoints.Last(),&Reachable);
    if (!Check(Cursor!=INDEX_NONE && ForestEdgeClear(ForestWaypoints.Last(),Centers[Cursor]),TEXT("Far trail joins the reachable woodland grid"))) return false;
    ForestWaypoints.Add(Centers[Cursor]);
    auto AddBFSRoute=[&](const FVector& Target,const TCHAR* Label)
    {
        // Select the nearest FREE cell before reachability filtering. A wall
        // must fail the intended sector, not quietly relocate it across a wall.
        const int32 Goal=Nearest(Target);
        if (!Check(Goal!=INDEX_NONE && Reachable[Goal],TEXT("Requested forest sector has a reachable free point within 250 cm")))
        { UE_LOG(LogTemp,Error,TEXT("FOREST_TRAVERSAL inaccessible sector %s target=%s"),Label,*Target.ToString()); return false; }
        TArray<int32> Parent; Parent.Init(INDEX_NONE,Free.Num());
        TArray<int32> Search; Search.Add(Cursor); Parent[Cursor]=Cursor;
        for (int32 Head=0;Head<Search.Num() && Parent[Goal]==INDEX_NONE;++Head)
            for (int32 J:Neighbors[Search[Head]]) if (Parent[J]==INDEX_NONE) { Parent[J]=Search[Head]; Search.Add(J); }
        if (!Check(Parent[Goal]!=INDEX_NONE,TEXT("BFS route exists between forest sectors"))) return false;
        TArray<int32> Reverse;
        for (int32 I=Goal;I!=Cursor;I=Parent[I]) Reverse.Add(I);
        for (int32 I=Reverse.Num()-1;I>=0;--I) ForestWaypoints.Add(Centers[Reverse[I]]);
        ForestCheckpoints.Add(ForestWaypoints.Num()-1,Label);
        UE_LOG(LogTemp,Display,TEXT("FOREST_ROUTE planned sector=%s requested=%s actual=%s hops=%d"),Label,*Target.ToString(),*Centers[Goal].ToString(),Reverse.Num());
        Cursor=Goal; return true;
    };
    if (!AddBFSRoute(FVector(7600,-2300,0),TEXT("east south woodland"))
        || !AddBFSRoute(FVector(5400,-2300,0),TEXT("middle south woodland"))
        || !AddBFSRoute(FVector(2800,-2300,0),TEXT("west south woodland"))
        || !AddBFSRoute(FVector(2800,2300,0),TEXT("west north woodland"))
        || !AddBFSRoute(FVector(5400,2300,0),TEXT("middle north woodland"))
        || !AddBFSRoute(FVector(7600,2300,0),TEXT("east north woodland"))
        || !AddBFSRoute(FVector(2600,TrailY(2600),0),TEXT("return to cave approach"))) return false;
    for (float X=2600;X>=400;X-=100) if (!AddGroundWaypoint(X,TrailY(X))) return false;
    ForestCheckpoints.Add(ForestWaypoints.Num()-1,TEXT("returned through open gate to X400"));
    UE_LOG(LogTemp,Display,TEXT("FOREST_TRAVERSAL BEGIN waypoints=%d from=%s; walking only, no route teleports"),ForestWaypoints.Num(),*Hero->GetActorLocation().ToString());
    return true;
}

void ARetroSmokeTest::SetForestForward(bool Pressed)
{
    if (Pressed!=ForestForwardPressed) { Key(EKeys::W,Pressed); ForestForwardPressed=Pressed; }
}

void ARetroSmokeTest::LogForestBlock(const FVector& Target) const
{
    const auto* Hero=Cast<ACharacter>(PC->GetPawn());
    const auto* Capsule=Hero->GetCapsuleComponent();
    const FVector From=Hero->GetActorLocation();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ForestStuck),false,Hero);
    FHitResult Hit;
    const FVector To=From+(Target-From).GetClampedToMaxSize(200.f);
    if (GetWorld()->SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight()),Query))
    {
        UE_LOG(LogTemp,Error,TEXT("FOREST_BLOCK actor=%s component=%s point=%s normal=%s start_penetrating=%d from=%s target=%s"),
            *GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()),*Hit.ImpactPoint.ToString(),*Hit.ImpactNormal.ToString(),Hit.bStartPenetrating,*From.ToString(),*Target.ToString());
    }
    else
    {
        UE_LOG(LogTemp,Error,TEXT("FOREST_BLOCK no capsule hit within 200cm; from=%s target=%s velocity=%s floor=%s falling=%d input_locked=%d"),
            *From.ToString(),*Target.ToString(),*Hero->GetVelocity().ToString(),*GetNameSafe(Hero->GetCharacterMovement()->CurrentFloor.HitResult.GetActor()),Hero->GetCharacterMovement()->IsFalling(),PC->IsMoveInputIgnored());
    }
}

void ARetroSmokeTest::TickForestTraversal(float DeltaSeconds)
{
    auto* Hero=Cast<ACharacter>(PC->GetPawn());
    ForestElapsed+=DeltaSeconds;
    ForestFallingTime=Hero->GetCharacterMovement()->IsFalling() ? ForestFallingTime+DeltaSeconds : 0.f;
    if (ForestElapsed>300.f || ForestFallingTime>.8f || Director->Finished || PC->IsMoveInputIgnored())
    {
        SetForestForward(false); LogForestBlock(ForestWaypoints[ForestWaypoint]);
        Check(false,TEXT("Forest walking must retain control, floor and finish within 300 seconds")); return;
    }
    const FVector Location=Hero->GetActorLocation();
    const FVector Target=ForestWaypoints[ForestWaypoint];
    const float Distance=FVector::Dist2D(Location,Target);
    if (Distance<15.f)
    {
        if (const FString* Label=ForestCheckpoints.Find(ForestWaypoint))
        {
            UE_LOG(LogTemp,Display,TEXT("FOREST_TRAVERSAL REACHED %s position=%s elapsed=%.2f"),**Label,*Location.ToString(),ForestElapsed);
        }
        if (Location.X>=7750) ForestFarEndReached=true;
        ++ForestWaypoint; ForestStuckTime=0.f; ForestBestDistance=TNumericLimits<float>::Max();
        if (ForestWaypoint==ForestWaypoints.Num())
        {
            SetForestForward(false); Hero->GetCharacterMovement()->StopMovementImmediately();
            if (!Check(ForestFarEndReached && Location.X<450 && !Director->Finished && !PC->IsMoveInputIgnored(),TEXT("Walked to X7800, both woodland sides and back through the gate without teleporting"))) return;
            UE_LOG(LogTemp,Display,TEXT("FOREST_TRAVERSAL ALL PASSED waypoints=%d elapsed=%.2f; grid coverage is sampled, not a proof of every sub-metre gap"),ForestWaypoints.Num(),ForestElapsed);
            ForestWalking=false; NextStepAt=Elapsed+.35f;
        }
        return;
    }
    if (Distance<ForestBestDistance-2.f) { ForestBestDistance=Distance; ForestStuckTime=0.f; }
    else ForestStuckTime+=DeltaSeconds;
    if (ForestStuckTime>3.f)
    {
        SetForestForward(false); LogForestBlock(Target);
        Check(false,TEXT("Player made no waypoint progress for three seconds")); return;
    }
    const FVector Direction=(Target-Location).GetSafeNormal2D();
    PC->SetControlRotation(FRotator(0,Direction.Rotation().Yaw,0));
    // Brake at waypoints so a 90 degree turn does not cut a capsule-checked corner.
    // This uses the actual W binding and CharacterMovement, never SetActorLocation.
    const float DesiredSpeed=FMath::Clamp(Distance*3.f,45.f,420.f);
    const FVector Velocity=Hero->GetVelocity();
    SetForestForward(Velocity.Size2D()<DesiredSpeed && (Velocity.Size2D()<80.f || FVector::DotProduct(Velocity.GetSafeNormal2D(),Direction)>.5f));
}
