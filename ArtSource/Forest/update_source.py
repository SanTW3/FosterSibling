from pathlib import Path
p=Path('C:/Rendevouz/Forest/Source/FuhPuh')
h=(p/'RetroGameplay.h').read_text().replace('float ExitX = 1450.f;','float ExitX = 6900.f;')
(p/'RetroGameplay.h').write_text(h)
c=(p/'RetroGameplay.cpp').read_text().replace('The gate has opened. Leave through the passage.','The gate is open. Find the forest beyond the cave.').replace('The archive is behind you. For now.','You reached the far side of the woodland.').replace('The third vigil is over. The archive remembers.','The mist thins. Behind you, the forest keeps its silence.')
needle='    Prompt.Empty();'
c=c.replace(needle,'''    if (Solved && !Finished)
        if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this,0); Pawn && Pawn->GetActorLocation().X > 2050.f)
            Objective = TEXT("Follow the woodland trail through the mist.");
'''+needle)
(p/'RetroGameplay.cpp').write_text(c)
t=(p/'RetroSmokeTest.cpp').read_text()
t=t.replace('    case 34: if(!Check(Director->Finished,TEXT("Crossing exit completes prototype")))return;TravelPhase=2;Key(EKeys::R,true);break;\n    case 35: if(!Check(false,TEXT("R should have traveled from finished screen")))return;break;', '''    case 34:
        if(!Check(!Director->Finished,TEXT("Cave exit no longer ends the game")))return;
        PC->SetControlRotation(FRotator::ZeroRotator);Key(EKeys::W,true);NextStepAt=Elapsed+3.f;break;
    case 35: {
        Key(EKeys::W,false);
        if(!Check(PC->GetPawn()->GetActorLocation().X>2100 && PC->GetPawn()->GetActorLocation().Z>80 && !Director->Finished,TEXT("Player walks out of cave into forest without collision or falling")))return;
        FCollisionQueryParams Query;Query.AddIgnoredActor(PC->GetPawn());
        for(float X=2150;X<6800;X+=100)
        {
            const FVector A(X,320.f*FMath::Sin((X-1900.f)/1150.f),100);
            const FVector B(X+100,320.f*FMath::Sin((X+100-1900.f)/1150.f),100);
            if(!Check(!GetWorld()->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(34,90),Query),TEXT("Woodland path has capsule clearance")))return;
        }
        PC->GetPawn()->SetActorLocation(FVector(Director->ExitX+100,320.f*FMath::Sin((Director->ExitX+100-1900.f)/1150.f),100),false,nullptr,ETeleportType::TeleportPhysics);break; }
    case 36: if(!Check(Director->Finished,TEXT("Only far end of forest completes prototype")))return;TravelPhase=2;Key(EKeys::R,true);break;
    case 37: if(!Check(false,TEXT("R should have traveled from finished screen")))return;break;''')
(p/'RetroSmokeTest.cpp').write_text(t)
