#include "Homestead.h"
#if WITH_EDITOR
#include "HomeRules.h"
#include "HomeFrame.h"
#include "HomeMeadow.h"
#include "HomePose.h"
#include "../Character/ExplorerExpression.h"
#include "Components/SkeletalMeshComponent.h"
#include "../Hydrology/WaterQuery.h"
#include "Components/PointLightComponent.h"
#include "Components/BoxComponent.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Engine/HitResult.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/Paths.h"
#include "Misc/Crc.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

// Isolated Windward route. Never run in the owner's profile or against an existing save.
void UHomeBuilder::Exercise()
{
    using K=EHomeKind;
    const TCHAR* Args=FCommandLine::Get();
    if (Step==-1 || !FParse::Param(Args,TEXT("HomesteadTrial")) || !FParse::Param(Args,TEXT("WaymarkTest")) ||
        !FParse::Param(Args,TEXT("unattended")) || !FParse::Param(Args,TEXT("SaveToUserDir")) ||
        !FPaths::ProjectSavedDir().Contains(TEXT("H01Trial")) || GetWorld()->GetNetMode()!=NM_Standalone) return;
    auto* PC=CastChecked<AHorizonController>(GetOwner());
    auto* H=Homes();
    auto* Walker=PC->GetCharacter();
    const double Time=GetWorld()->GetTimeSeconds();
    if (Step==-2)
    {
        if (Time<NextStep || (FScreenshotRequest::IsScreenshotRequested() && Time<NextStep+1.)) return;
        Step=-1;
        FPlatformMisc::RequestExit(false);
        return;
    }
    const bool Gaze=FParse::Param(Args,TEXT("HomesteadGaze"));
    auto Input=[&](const TCHAR* Cmd){ UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(),Cmd,PC); };
    auto Weight=[](const auto& Layer)
    {
        // The private chair adapter exposes posture separately from eye height.
        if constexpr (requires { Layer.SeatedWeight(); }) return double(Layer.SeatedWeight());
        else return -1.;
    };
    auto EyeHeight=[&]()
    {
        FVector Eye;
        FRotator ViewRotation;
        PC->GetPlayerViewPoint(Eye,ViewRotation);
        return Eye.Z-Walker->GetActorLocation().Z;
    };
    auto Stop=[&](bool Ok,FString Why)
    {
        UE_LOG(LogTemp,Display,TEXT("HOME_TRIAL %s step=%d %s"),Ok ? TEXT("PASS") : TEXT("FAIL"),Step,*Why);
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Released,0.f));
        if (Gaze && Step>=49 && Step<=72)
        {
            Input(TEXT("Input.-key MouseX"));
            Input(TEXT("Input.-key LeftAlt"));
        }
        // Allow an in-flight viewport readback to retire before engine shutdown.
        Step=-2;
        NextStep=Time+.35;
    };
    const FString Signal=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD"));
    if (!Signal.IsEmpty() && IFileManager::Get().FileExists(*Signal)) { Stop(false,TEXT("yield to player")); return; }
    if (Time>65.) { Stop(false,TEXT("timeout")); return; }
    if (!Walker || !H || !H->CollisionReady() || Time<1.) return;
    if (FParse::Param(Args,TEXT("HomesteadFilm")) && Step!=14 && Step!=0 && Step!=18 && Step!=19 &&
        (Step!=44 || Time>=ChairEnd-1.6 || Time>=NextRestFrame) && FilmIndex<480 && !FScreenshotRequest::IsScreenshotRequested())
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("H01-Motion-%04d.png"),FilmIndex),false,false);
        UE_LOG(LogTemp,Display,TEXT("HOME_FILM index=%d time=%.4f step=%d"),FilmIndex,Time,Step);
        ++FilmIndex;
        if (Step==44) NextRestFrame=Time+.25;
    }
    if (Step==77 && Time<NextStep)
    {
        if (const auto* Layer=Walker->FindComponentByClass<UExplorerExpression>())
            UE_LOG(LogTemp,Display,TEXT("HOME_CANCEL step=76 time=%.4f eye_cm=%.3f amount=%.4f weight=%.4f"),
                Time,EyeHeight(),Layer->SeatedAmount(),Weight(*Layer));
    }
    if (Time<NextStep) return;
    auto& Island=H->Island();
    const auto& State=H->State();
    const auto Origin=Island.GetActorLocation();
    const auto Here=Walker->GetActorLocation()-Origin;
    if (!Walker->GetCharacterMovement()->IsMovingOnGround()) return;
    auto Request=[&](K Kind,FVector Aim,int Turn=0)
    {
        FHomeRequest R;
        R.World=State.World;
        R.Serial=State.Serial;
        R.Aim=Aim;
        R.Kind=Kind;
        R.Turn=Turn;
        return R;
    };
    auto Key=[&](FKey K0)
    {
        for (bool Down : {true,false})
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K0,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
    };
    auto Shot=[&](const TCHAR* Tag)
    {
        if (!FParse::Param(Args,TEXT("nullrhi")) && !FParse::Param(Args,TEXT("HomesteadFilm")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("H01-%s.png"),Tag),false,false);
    };
    auto Apply=[&](FHomeRequest R)
    {
        const double Start=FPlatformTime::Seconds();
        const auto Error=H->Apply(*PC,R,Author);
        UE_LOG(LogTemp,Display,TEXT("HOME_ACTION %s %s entries=%d elapsed_ms=%.3f"),UHomestead::NameOf(R.Kind),
            Error.IsEmpty() ? TEXT("accepted") : *Error,State.Pieces.Num(),1000.*(FPlatformTime::Seconds()-Start));
        if (!Error.IsEmpty()) Stop(false,Error);
        return Error.IsEmpty();
    };
    auto CheckGlobe=[&](bool Lit)
    {
        if (State.Pieces.IsEmpty() || State.Pieces.Last().Kind!=K::Lantern) return false;
        const auto* Part=H->Parts.FindRef(State.Pieces.Last().Id).Get();
        if (!IsValid(Part)) return false;
        TInlineComponentArray<UStaticMeshComponent*> Meshes;
        Part->GetComponents(Meshes);
        int Count=0,Emissive=0;
        for (const auto* Mesh : Meshes)
        {
            if (Mesh->GetClass()!=UStaticMeshComponent::StaticClass() || Mesh->GetStaticMesh()!=H->Round.Get()) continue;
            if (!Mesh->IsRegistered() || !Mesh->IsVisible() || Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
                !Mesh->GetMaterial(0)) return false;
            ++Count;
            if (Mesh->GetMaterial(0)==H->Luminous.Get()) ++Emissive;
        }
        if (Part->Piece.Active!=Lit || (Lit && (!Part->Glow || !Part->Glow->IsRegistered() ||
            Part->Glow->Intensity<=0.f)) || (!Lit && Part->Glow)) return false;
        UE_LOG(LogTemp,Display,TEXT("HOME_GLOBE step=%d lit=%d emissive=%d"),Step,int32(Lit),Emissive);
        return Count==1 && Emissive==int32(Lit);
    };
    auto CheckEntry=[&](bool OpenDoor)
    {
        if (State.Pieces.Num()!=6) return false;
        const auto& Door=State.Pieces.Last();
        if (Door.Kind!=K::Door || Door.Active!=OpenDoor) return false;
        const auto* Part=H->Parts.FindRef(Door.Id).Get();
        if (!IsValid(Part)) return false;
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(HomeDoorAim),false,Walker);
        int Pulls=0;
        bool CentreClear=false;
        for (int Side : {-1,0,1})
        {
            const double Y=Side*HomePhysics::HandleY(OpenDoor);
            FHitResult Hit;
            const bool Blocked=GetWorld()->LineTraceSingleByChannel(Hit,
                Origin+Door.Point(65,Y,HomePhysics::PullHeight),
                Origin+Door.Point(-65,Y,HomePhysics::PullHeight),ECC_Visibility,Query);
            if (Blocked && Hit.GetActor()!=Part) return false;
            if (Side==0) CentreClear=!Blocked;
            else if (Blocked) ++Pulls;
        }
        UE_LOG(LogTemp,Display,TEXT("HOME_ENTRY open=%d pulls=%d centre_clear=%d"),int32(OpenDoor),Pulls,int32(CentreClear));
        return Pulls==2 && CentreClear==OpenDoor;
    };
    // Character fitting diagnostics only. Use the actual seat's surface socket
    // as the frame and sample each bone after the corresponding transition.
    if ((Step==40 || Step==41 || Step==44) && !State.Pieces.IsEmpty())
    {
        const auto Ports=H->Connections(State.Pieces.Last().Id);
        const auto* Mesh=Walker->GetMesh();
        if (Mesh && Ports.Num()==1 && Ports[0].Socket==6)
        {
            const auto& SurfacePose=Ports[0].WorldTransform;
            const auto Capsule=SurfacePose.InverseTransformPosition(Walker->GetActorLocation());
            UE_LOG(LogTemp,Display,TEXT("HOME_FIT step=%d capsule_cm=%s"),Step,*Capsule.ToString());
            for (const FName Bone : {FName(TEXT("neck_01")),FName(TEXT("upperarm_l")),
                                     FName(TEXT("upperarm_r")),FName(TEXT("pelvis"))})
            {
                if (Mesh->GetBoneIndex(Bone)==INDEX_NONE) continue;
                const auto Centre=SurfacePose.InverseTransformPosition(Mesh->GetSocketLocation(Bone));
                UE_LOG(LogTemp,Display,TEXT("HOME_FIT step=%d bone=%s position_cm=%s"),Step,*Bone.ToString(),*Centre.ToString());
            }
        }
    }
    NextStep=Time+.25;
    if (FParse::Param(Args,TEXT("HomesteadRestart")))
    {
        if (!Step)
        {
            const auto Rows=PC->WaymarkPage(0,2);
            if (Rows.Num()!=2) { Stop(false,TEXT("expected two private marks")); return; }
            TrialSlot=Rows[1].SlotId;
            PC->OpenWaymark(TrialSlot);
            NextStep=Time+1.2;
        }
        else if (Step==1)
        {
            TArray<uint8> Data;
            if (!PC->LocalWalkState().bJourneySucceeded || State.Pieces.Num()!=8 || !H->Store(Data) || Data.Num()!=641 ||
                State.Pieces.Last().Kind!=K::Lantern || !State.Pieces.Last().Active || H->CoverAt(Walker->GetActorLocation())<.99f)
            { Stop(false,TEXT("restart restore")); return; }
            if (!CheckGlobe(true)) { Stop(false,TEXT("restart lantern glass")); return; }
            UE_LOG(LogTemp,Display,TEXT("HOME_RESTART records=%d crc=%08x"),State.Pieces.Num(),FCrc::MemCrc32(Data.GetData(),Data.Num()-4));
            Shot(TEXT("Restart"));
            NextStep=Time+.7;
        }
        else { Stop(true,TEXT("reopened occupied mark after process restart")); return; }
        ++Step;
        return;
    }
    switch(Step)
    {
    case 0:
    {
        if (!PC->WaymarkPage(0,1).IsEmpty()) { Stop(false,TEXT("requires unused private profile")); return; }
        if (FParse::Param(Args,TEXT("HomesteadCamp")))
        {
            const int32 Before=State.Serial;
            auto Hidden=Request(K::Chair,Here+FVector(325,0,0));
            if (Begin(K::Chair) || H->Apply(*PC,Hidden,Author)!=TEXT("This piece is unavailable here") ||
                State.Serial!=Before || !State.Pieces.IsEmpty() || !Begin(K::Lantern))
            { Stop(false,TEXT("camp catalogue or authority")); return; }
            Command(EHomeInput::Previous);
            if (Choice!=K::Chest) { Stop(false,TEXT("camp chest shortcut")); return; }
            Command(EHomeInput::Next);
            if (Choice!=K::Lantern) { Stop(false,TEXT("camp catalogue wrap")); return; }
            Cancel();
            UE_LOG(LogTemp,Display,TEXT("HOME_CONTROL camp chest shortcut and hidden chair refusal"));
        }
        UE_LOG(LogTemp,Display,TEXT("HOME_START recipe=%d revision=%d digest=%08x"),Island.Recipe.Version,Island.AuthoredRevision,Island.Digest);
        bool Steep=false,Channel=false;
        const auto Course=Island.TraceCreekCourse();
        for (int I=1;I<Course.Num() && I<512;++I)
        {
            const FVector Test=(Course[I]+Course[I-1])*.5;
            if (Confluence::At(Island,Test).Body!=Confluence::EBody::Channel) continue;
            FHomePiece Wet;
            Wet.At=Test-Origin;
            if (H->Fit(Wet,false).IsEmpty()) { Stop(false,TEXT("channel accepted")); return; }
            Channel=true;
            break;
        }
        for (int I=1;I<200 && !Steep;++I)
        {
            FHomePiece Cliff;
            Cliff.Kind=K::Foundation;
            Cliff.At=FRotator(0,137.5*I,0).Vector()*(Island.Recipe.Radius*(I%88+5));
            Steep=H->Fit(Cliff,false)==TEXT("Find flatter ground");
        }
        UE_LOG(LogTemp,Display,TEXT("HOME_SITE channel_rejected=%d steep_rejected=%d"),Channel,Steep);
        if (!Channel || !Steep) { Stop(false,TEXT("missing shore or cliff control")); return; }
        Approach=Here;
        Frames=0;
        Step=18;
        NextStep=Time;
        return;
    }
    case 18:
    {
        // Search in short batches. Sample the actual walking surface before moving
        // the capsule. All live reach and occupancy checks run after it settles.
        constexpr int Budget=6144;
        const int End=FMath::Min(Frames+96,Budget);
        TMap<FString,int32> Miss;
        auto Fits=[&](FHomePiece& Item)
        {
            auto Why=H->Fit(Item,false);
            if (Why.IsEmpty() && !H->Clear(Item,false)) Why=TEXT("obstruction");
            if (Why.IsEmpty()) return true;
            ++Miss.FindOrAdd(FString(UHomestead::NameOf(Item.Kind))+TEXT(" ")+Why);
            return false;
        };
        while (Frames<End)
        {
            const int I=Frames++;
            FHomePiece P;
            P.Kind=K::Foundation;
            P.At=Approach+FRotator(0,137.507764*I,0).Vector()*(440.+150.*FMath::Sqrt(double(I)));
            if (!Fits(P)) continue;
            const auto Outside=P.At-FVector(325,0,0);
            FHomePiece Tent,Fire,Lamp,Foot;
            Tent.Kind=K::Tent;
            Tent.Turn=1;
            Tent.At=P.At;
            Fire.Kind=K::Fire;
            Fire.Turn=1;
            Fire.At=Outside+FVector(122,149,0);
            Lamp.At=Outside+FVector(137,-170,0);
            Lamp.Turn=3;
            Foot.At=Outside;
            if (!Fits(Tent) || !Fits(Fire) || !Fits(Lamp) || !Fits(Foot)) continue;
            if (FMath::Abs(Foot.At.Z-P.At.Z)>32.) { ++Miss.FindOrAdd(TEXT("approach height")); continue; }
            const auto Point=Origin+Foot.At+FVector(0,0,102.);
            if (!Walker->TeleportTo(Point,FRotator::ZeroRotator)) { ++Miss.FindOrAdd(TEXT("landing")); continue; }
            PC->SetControlRotation(FRotator::ZeroRotator);
            TrialSpot=P.At;
            UE_LOG(LogTemp,Display,TEXT("HOME_SITE candidate=%d offset_cm=%.1f"),I,FVector::Dist2D(Approach,Outside));
            NextStep=Time+.55;
            Step=19;
            return;
        }
        for (const auto& Reason : Miss)
            UE_LOG(LogTemp,Display,TEXT("HOME_SITE batch_end=%d rejected=%d %s"),End,Reason.Value,*Reason.Key);
        if (Frames>=Budget) { Stop(false,TEXT("no usable site")); return; }
        NextStep=Time;
        return;
    }
    case 19:
    {
        FHomePiece Probe;
        FVector Aim;
        HomeFrame::Trace(*PC,Aim);
        Aim-=Origin;
        for (const auto& R : {Request(K::Foundation,TrialSpot),Request(K::Tent,Aim,1),
            Request(K::Lantern,Aim),Request(K::Fire,Here+FVector(122,149,0),1),
            Request(K::Lantern,Here+FVector(137,-170,0),3)})
        {
            const auto Reason=H->Propose(*PC,R,Probe);
            if (Reason.IsEmpty() && FVector::Dist2D(TrialSpot,Aim)<2.) continue;
            UE_LOG(LogTemp,Display,TEXT("HOME_SITE candidate=%d declined %s delta=%.2f %s"),Frames-1,
                UHomestead::NameOf(R.Kind),FVector::Dist2D(TrialSpot,Aim),*Reason);
            Step=18;
            NextStep=Time;
            return;
        }
        if (FParse::Param(Args,TEXT("HomesteadMeadow")))
        {
            if (!H->Yard) { Stop(false,TEXT("missing grass adapter")); return; }
            H->Yard->Probe=1;
        }
        Frames=0;
        if (Gaze)
        {
            auto* Layer=Walker->FindComponentByClass<UExplorerExpression>();
            if (!Layer || !Layer->PerformGesture(PC,EExplorerGesture::Sit))
            { Stop(false,TEXT("ground sit")); return; }
            Step=80;
            NextStep=Time+2.4;
            return;
        }
        Key(EKeys::F6);
        Step=20;
        return;
    }
    case 80:
    {
        auto* Layer=Walker->FindComponentByClass<UExplorerExpression>();
        if (!Layer || Layer->SeatedAmount()<.99f || Weight(*Layer)<.99)
        { Stop(false,TEXT("ground seat height or posture")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_GAZE ground_weight=%.4f amount=%.4f"),Weight(*Layer),Layer->SeatedAmount());
        if (!Layer->CancelExpression(PC,Layer->Expression.Ticket)) { Stop(false,TEXT("stand on ground")); return; }
        NextStep=Time+1.65;
        break;
    }
    case 81:
    {
        const auto* Layer=Walker->FindComponentByClass<UExplorerExpression>();
        if (!Layer || Layer->SeatedAmount()>.01f || Weight(*Layer)>.01)
        { Stop(false,TEXT("ground stand")); return; }
        Key(EKeys::F6);
        Step=20;
        return;
    }
    case 20:
        if (!Open || !Good || FVector::Dist2D(Draft.Aim,TrialSpot)>=2.)
        {
            Stop(false,FString::Printf(TEXT("no valid lantern preview open=%d available=%d delta=%.2f %s"),
                int(Open),int(Available()),FVector::Dist2D(Draft.Aim,TrialSpot),*Guidance));
            return;
        }
        Key(EKeys::Enter);
        break;
    case 21:
    {
        if (State.Pieces.Num()!=1 || State.Pieces[0].Kind!=K::Lantern || FVector::Dist2D(State.Pieces[0].At,TrialSpot)>=2.)
        { Stop(false,TEXT("Enter did not commit")); return; }
        auto Remove=Request(K::Lantern,TrialSpot);
        Remove.Target=State.Pieces[0].Id;
        Remove.Action=EHomeAction::Remove;
        if (!Apply(Remove)) return;
        UE_LOG(LogTemp,Display,TEXT("HOME_CHECK Enter placed and server removed lantern"));
        Step=1;
        return;
    }
    case 1:
        if (!Open || !Ghost.IsValid()) { Stop(false,TEXT("input did not open preview")); return; }
        Key(EKeys::Equals);
        break;
    case 2:
        if (Choice!=K::Fire) { Stop(false,TEXT("catalog input")); return; }
        Key(EKeys::F7);
        break;
    case 3:
        if (Angle!=1) { Stop(false,TEXT("rotation")); return; }
        Key(EKeys::F6);
        break;
    case 4:
    {
        if (Open || Ghost.IsValid() || State.Pieces.Num()) { Stop(false,TEXT("cancel")); return; }
        FHomePiece Overlap;
        const auto Reason=H->Propose(*PC,Request(K::Lantern,Here),Overlap);
        if (Reason!=TEXT("Clear the footprint first")) { Stop(false,TEXT("player overlap ")+Reason); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_CHECK occupied rejected reason=%s"),*Reason);
        Key(EKeys::F6);
        Step=22;
        return;
    }
    case 22:
        if (!Open || Choice!=K::Fire) { Stop(false,TEXT("reopen")); return; }
        Key(EKeys::Equals);
        break;
    case 23:
        if (Choice!=K::Tent || Angle!=0) { Stop(false,TEXT("tent selection")); return; }
        Key(EKeys::F7);
        NextStep=Time+.45;
        break;
    case 24:
        if (Choice!=K::Tent || Angle!=1 || !Ghost.IsValid() || FMath::Abs(Ghost->GetActorRotation().Yaw-15.)>.1)
        { Stop(false,TEXT("rotated preview")); return; }
        NextStep=Time+.45;
        break;
    case 25:
        if (Angle!=1 || !Ghost.IsValid() || !Good || FVector::Dist2D(Draft.Aim,TrialSpot)>=2.) { Stop(false,TEXT("tent preview ")+Guidance); return; }
        Key(EKeys::Enter);
        // Wait through the short confirmation so the conflicting footprint
        // and its own explanation remain visible together before cancelling.
        NextStep=Time+1.35;
        break;
    case 26:
        if (State.Pieces.Num()!=1 || State.Pieces[0].Kind!=K::Tent || State.Pieces[0].Turn!=1 ||
            FVector::Dist2D(State.Pieces[0].At,TrialSpot)>=2.)
        { Stop(false,TEXT("rotated tent confirmation ")+Feedback); return; }
        if (Good || Guidance.IsEmpty() || View().Hint!=Guidance)
        { Stop(false,TEXT("missing refusal in placement guide")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_CHECK Enter placed tent yaw=15 duplicate_preview=%s"),*Guidance);
        Key(EKeys::F6);
        break;
    case 27:
    {
        FHomePiece P;
        auto R=Request(K::Tent,TrialSpot,1);
        --R.Serial;
        if (H->Apply(*PC,R,Author).IsEmpty()) { Stop(false,TEXT("stale replay")); return; }
        if (H->Propose(*PC,Request(K::Tent,TrialSpot,1),P).IsEmpty()) { Stop(false,TEXT("duplicate tent")); return; }
        if (GetWorld()->OverlapBlockingTestByChannel(Origin+State.Pieces[0].At+FVector(0,0,112),
            FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(43.f,99.f),FCollisionQueryParams::DefaultQueryParam))
        { Stop(false,TEXT("tent head clearance")); return; }
        const double Cover=H->CoverAt(Origin+State.Pieces[0].At+FVector(0,0,70));
        if (Cover<.7) { Stop(false,TEXT("no tent cover")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_CHECK keys cancel occupied stale overlap tent=%.2f"),Cover);
        NextStep=Time+.65;
        Step=5;
        return;
    }
    case 5:
        if (!Apply(Request(K::Fire,Here+FVector(122.,149.,0.),1))) return;
        if (!Apply(Request(K::Lantern,Here+FVector(137.,-170.,0.),3))) return;
        PC->SetControlRotation(FRotator(-12.,0.,0.));
        Shot(TEXT("Camp"));
        NextStep=Time+.65;
        break;
    case 6:
    {
        if (FParse::Param(Args,TEXT("HomesteadMeadow")) &&
            (!H->Yard || H->Yard->Probe!=5 || H->Yard->TentId!=State.Pieces[0].Id))
        { Stop(false,TEXT("grass did not return under the same tent")); return; }
        auto CheckHearth=[&](bool Restored)
        {
            if (State.Pieces.Num()!=3 || State.Pieces[1].Kind!=K::Fire) return false;
            const auto* Hearth=H->Parts.FindRef(State.Pieces[1].Id).Get();
            auto* Mesh=IsValid(Hearth) ? Hearth->FindComponentByClass<UProceduralMeshComponent>() : nullptr;
            if (!IsValid(Mesh) || Mesh->GetNumSections()!=2 || !Mesh->IsRegistered() ||
                Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision || !Mesh->IsVisible() ||
                !H->Luminous || Mesh->GetMaterial(1)!=H->Luminous.Get() || !Hearth->Glow ||
                !Hearth->Glow->IsRegistered() || Hearth->Glow->Intensity<=0.f) return false;
            int32 Triangles=0;
            for (int I=0;I<2;++I)
            {
                const auto* Section=Mesh->GetProcMeshSection(I);
                if (!Section || !Section->bSectionVisible || Section->ProcIndexBuffer.Num()%3) return false;
                Triangles+=Section->ProcIndexBuffer.Num()/3;
            }
            const double Scale=Mesh->GetRelativeScale3D().Z;
            UE_LOG(LogTemp,Display,TEXT("HOME_HEARTH restored=%d faces=%d height_scale=%.4f"),
                int32(Restored),Triangles,Scale);
            return Triangles==392 && Scale>=.399 && Scale<=1.041;
        };
        if (!CheckHearth(false)) { Stop(false,TEXT("hearth before striking camp")); return; }
        // Round-trip a real tent before striking camp.
        TArray<uint8> Camp;
        const auto Before=State.Pieces;
        if (Before.Num()!=3 || !H->Store(Camp)) { Stop(false,TEXT("camp store")); return; }
        const FBox Sprig(Before[0].At-FVector(3.),Before[0].At+FVector(3.));
        const auto Beyond=Before[0].Point(149,0,0);
        const FBox Border(Beyond-FVector(3.),Beyond+FVector(3.));
        if (H->GroundPads().Num()!=1 || H->GroundPads()[0].Id!=Before[0].Id ||
            !H->CoversGroundHerb(Sprig) || H->CoversGroundHerb(Border))
        { Stop(false,TEXT("decorative footprint")); return; }
        const FHomeGroundPad Snapshot=H->GroundPads()[0];
        if (!H->ClearForTravel() || H->CollisionReady() || H->HasShelter() ||
            !H->GroundPads().IsEmpty() || H->CoversGroundHerb(Sprig) || !H->Restore(State.World,Camp) ||
            H->GroundPads().Num()!=1 || H->GroundPads()[0]!=Snapshot || !H->CoversGroundHerb(Sprig) ||
            !H->CollisionReady() || State.Pieces!=Before || !H->HasShelter() ||
            H->CoverAt(Origin+Before[0].At+FVector(0,0,70))<.7f ||
            H->CoverAt(Walker->GetActorLocation())>0.f || H->Lamps.Num()!=2 || !H->IsComponentTickEnabled() || !CheckHearth(true))
        { Stop(false,TEXT("camp restore")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_CHECK camp rebuilt with three stable objects and two lights"));
        while (State.Pieces.Num())
        {
            auto R=Request(State.Pieces.Last().Kind,TrialSpot);
            R.Action=EHomeAction::Remove;
            R.Target=State.Pieces.Last().Id;
            if (!Apply(R)) return;
        }
        if (!H->GroundPads().IsEmpty() || H->CoversGroundHerb(Sprig))
        { Stop(false,TEXT("discarded tent still masks plants")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_GROUND rotated edge, recovery and removal checked"));
        Step=29;
        NextStep=Time+(FParse::Param(Args,TEXT("HomesteadMeadow")) ? 1.25 : .65);
        return;
    }
    case 29:
    {
        if (FParse::Param(Args,TEXT("HomesteadMeadow")) && (!H->Yard || H->Yard->Probe!=6))
        { Stop(false,TEXT("grass transform recovery")); return; }
        if (!Apply(Request(K::Foundation,TrialSpot))) return;
        FHomePiece P;
        if (H->Propose(*PC,Request(K::Roof,TrialSpot),P).IsEmpty() ||
            H->Propose(*PC,Request(K::Table,TrialSpot+FVector(161,0,0)),P).IsEmpty())
        { Stop(false,TEXT("unsupported roof or overhang")); return; }
        auto Remove=Request(K::Foundation,TrialSpot);
        Remove.Action=EHomeAction::Remove;
        Remove.Target=State.Pieces[0].Id;
        H->InUse.BindLambda([](FGuid){return true;});
        const bool Protected=!H->Apply(*PC,Remove,Author).IsEmpty() &&
            !H->ClearForTravel() && !H->Restore(State.World,{}) && H->CollisionReady() &&
            State.Serial==Remove.Serial && State.Pieces.Num()==1 && State.Pieces[0].Id==Remove.Target;
        H->InUse.Unbind();
        if (!Protected) { Stop(false,TEXT("support veto ignored")); return; }
        if (FParse::Param(Args,TEXT("HomesteadFurnish")))
        {
            // One item travels into and out of a chest, across serialization.
            const auto ChestAt=TrialSpot+FVector(-30,78,0);
            const auto LampAt=TrialSpot+FVector(-30,-78,0);
            if (!Apply(Request(K::Chest,ChestAt)) || !Apply(Request(K::Lantern,LampAt))) return;
            const auto ChestId=State.Pieces[1].Id, LampId=State.Pieces[2].Id;
            auto Pack=Request(K::Lantern,ChestAt);
            Pack.Action=EHomeAction::Move;
            Pack.Container=ChestId;
            Pack.Target=LampId;
            auto Incorrect=Pack;
            Incorrect.Kind=K::Kettle;
            if (H->Apply(*PC,Incorrect,Author).IsEmpty() || State.Serial!=Pack.Serial)
            { Stop(false,TEXT("incorrect chest item accepted")); return; }
            if (!Apply(Pack)) return;
            auto Discard=Request(K::Chest,ChestAt);
            Discard.Action=EHomeAction::Remove;
            Discard.Target=ChestId;
            if (H->Apply(*PC,Discard,Author).IsEmpty()) { Stop(false,TEXT("occupied chest removed")); return; }
            TArray<uint8> Contents;
            if (!H->Store(Contents) || !H->Restore(State.World,Contents) || State.Pieces.Num()!=3 ||
                !H->CollisionReady() || !State.Pieces[1].Active || State.Pieces[2].Active ||
                !HomeRules::Packed(State.Pieces[2]) || State.Pieces[2].Id!=LampId ||
                State.Pieces[2].Base!=ChestId || H->Parts.Contains(LampId))
            { Stop(false,TEXT("storage round trip")); return; }
            if (FParse::Param(Args,TEXT("HomesteadControls")))
            {
                if (!Begin(K::Chest)) { Stop(false,TEXT("no chest preview")); return; }
                SelectMove(State.Pieces[2]);
                const auto First=MovingSerial;
                auto Change=Request(K::Chest,ChestAt);
                Change.Action=EHomeAction::Share;
                if (!Apply(Change)) return;
                Change.Serial=State.Serial;
                if (!Apply(Change)) return;
                Command(EHomeInput::Commit);
                if (View().Valid || Moving!=LampId || MovingSerial!=First || State.Serial==First ||
                    Ghost.IsValid() || !HomeRules::Packed(State.Pieces[2]))
                { Stop(false,TEXT("stale chest pickup")); return; }
                SelectMove(State.Pieces[2]);
                Result_Implementation(State.World,First,LampId,TEXT("Done"),true);
                if (Moving!=LampId || MovingSerial!=State.Serial)
                { Stop(false,TEXT("old move reply cleared current pickup")); return; }
                Cancel();
                TArray<uint8> Retained;
                if (Moving.IsValid() || !H->Store(Retained) || Retained!=Contents)
                { Stop(false,TEXT("cancel changed packed item")); return; }
                UE_LOG(LogTemp,Display,TEXT("HOME_CONTROL stale pickup, delayed reply and cancel retained chest bytes"));
            }
            auto Take=Request(K::Lantern,LampAt);
            Take.Action=EHomeAction::Move;
            Take.Target=LampId;
            if (!Apply(Take)) return;
            if (State.Pieces[1].Active || State.Pieces[2].Active || State.Pieces[2].Id!=LampId ||
                !H->Parts.Contains(LampId) || State.Pieces[2].Base!=State.Pieces[0].Id)
            { Stop(false,TEXT("unpacked identity")); return; }
            if (FParse::Param(Args,TEXT("HomesteadCamp")) && FParse::Param(Args,TEXT("HomesteadControls")))
            {
                // Replay the pickup through the player's controls. The first pass
                // above proves persistence without depending on camera aim.
                Expected=State;
                PC->ToggleView();
                Step=90;
                Frames=0;
                NextStep=Time+.95;
                return;
            }
            Take.Action=EHomeAction::Remove;
            Take.Serial=State.Serial;
            if (!Apply(Take)) return;
            Discard.Serial=State.Serial;
            if (!Apply(Discard)) return;
            UE_LOG(LogTemp,Display,TEXT("HOME_CHECK packed light preserved and retrieved"));
        }
        if (!FParse::Param(Args,TEXT("HomesteadPose"))) { Step=30; return; }
        if (!Apply(Request(K::Chair,TrialSpot))) return;
        Approach=Walker->GetActorLocation();
        if (!Walker->TeleportTo(Origin+TrialSpot+FVector(76,0,108),FRotator::ZeroRotator))
        { Stop(false,TEXT("seat approach")); return; }
        PC->SetControlRotation(FRotator(-10,71,0));
        NextStep=Time+.85;
        if (Gaze)
        {
            PC->SetControlRotation(FRotator::ZeroRotator);
            PC->ToggleView();
            Step=47;
        }
        else Step=40;
        return;
    }
    case 90: case 91: case 92: case 93: case 94: case 95:
    case 96: case 97: case 98: case 99: case 100:
    {
        if (!PC->FirstPersonWalk() || State.Pieces.Num()!=3 || Expected.Pieces.Num()!=3 ||
            State.Pieces[1].Id!=Expected.Pieces[1].Id || State.Pieces[2].Id!=Expected.Pieces[2].Id)
        { Stop(false,TEXT("lost chest or lantern")); return; }
        const auto ChestId=Expected.Pieces[1].Id,LampId=Expected.Pieces[2].Id;
        const bool Packed=HomeRules::Packed(State.Pieces[2]);
        const bool Stowed=Packed && State.Pieces[1].Active && !State.Pieces[2].Active &&
            State.Pieces[2].Base==ChestId && !H->Parts.Contains(LampId);
        // Use the live camera, ray, and actual bindings. Limit correction to
        // eight frames per target. No writing selection or draft coordinates.
        auto AimAt=[&](int Index,double Above)
        {
            FVector Eye,Point;
            FRotator Actual;
            PC->GetPlayerViewPoint(Eye,Actual);
            const auto* Hit=HomeFrame::Trace(*PC,Point);
            const auto Target=Origin+Expected.Pieces[Index].At+FVector(0,0,Above);
            if (Hit && Hit->Piece.Id==(Above>0. ? Expected.Pieces[Index].Id : Expected.Pieces[0].Id) &&
                (Above>0. || FVector::Dist2D(Point,Target)<12.))
            { Frames=0; return true; }
            if (++Frames>8) { Stop(false,TEXT("storage camera aim")); return false; }
            const auto Offset=((Target-Eye).Rotation()-Actual).GetNormalized();
            PC->SetControlRotation((PC->GetControlRotation()+FRotator(Offset.Pitch,Offset.Yaw,0.)).GetNormalized());
            NextStep=Time+.14;
            return false;
        };
        if (Step==90)
        {
            if (Open) { Stop(false,TEXT("storage began with open preview")); return; }
            if (!AimAt(2,25.)) return;
            Key(EKeys::F6);
        }
        else if (Step==91)
        {
            if (!Open || Selected!=LampId || !CheckGlobe(false)) { Stop(false,TEXT("lamp focus")); return; }
            Key(EKeys::F8);
        }
        else if (Step==92)
        {
            if (!State.Pieces[2].Active || !CheckGlobe(true)) { Stop(false,TEXT("F8 light")); return; }
            Key(EKeys::F9);
        }
        else if (Step==93)
        {
            if (Moving!=LampId) { Stop(false,TEXT("F9 pickup")); return; }
            if (!AimAt(1,27.)) return;
            Key(EKeys::F8);
        }
        else if (Step==94 || Step==98)
        {
            if (!Open || !Stowed || Moving.IsValid() || Selected!=ChestId)
            { Stop(false,TEXT("chest did not keep lantern")); return; }
            Key(EKeys::F8);
        }
        else if (Step==95)
        {
            if (!Stowed || Moving!=LampId) { Stop(false,TEXT("pickup altered chest")); return; }
            Key(EKeys::F6);
        }
        else if (Step==96)
        {
            if (Open || Moving.IsValid() || !Stowed || Ghost.IsValid())
            { Stop(false,TEXT("F6 lost packed lantern")); return; }
            UE_LOG(LogTemp,Display,TEXT("HOME_CONTROL F8 lit, F9 picked, F8 stored, F6 retained lamp"));
            NextStep=Time+.45;
        }
        else if (Step==97)
        {
            if (!AimAt(1,27.)) return;
            Key(EKeys::F6);
        }
        else if (Step==99)
        {
            if (Moving!=LampId || !Stowed) { Stop(false,TEXT("second pickup")); return; }
            if (!AimAt(2,0.)) return;
            Key(EKeys::Enter);
        }
        else
        {
            if (Moving.IsValid() || Packed || State.Pieces[1].Active || State.Pieces[2].Active ||
                State.Pieces[2].Base!=State.Pieces[0].Id ||
                FVector::Dist2D(State.Pieces[2].At,Expected.Pieces[2].At)>=12. || !CheckGlobe(false))
            { Stop(false,TEXT("Enter did not recover unlit lamp")); return; }
            UE_LOG(LogTemp,Display,TEXT("HOME_CONTROL F8 Enter returned same lantern unlit on original platform"));
            Key(EKeys::F6);
            for (int I : {2,1})
            {
                auto ClearItem=Request(Expected.Pieces[I].Kind,Expected.Pieces[I].At);
                ClearItem.Target=Expected.Pieces[I].Id;
                ClearItem.Action=EHomeAction::Remove;
                if (!Apply(ClearItem)) return;
            }
            UE_LOG(LogTemp,Display,TEXT("HOME_CHECK packed light preserved and retrieved"));
            PC->ToggleView();
            PC->SetControlRotation(FRotator(-12.,0.,0.));
            NextStep=Time+.95;
            Step=30;
            return;
        }
        break;
    }
    case 47:
        if (!PC->FirstPersonWalk()) { Stop(false,TEXT("standing eye transition")); return; }
        EyeBaseline=EyeHeight();
        UE_LOG(LogTemp,Display,TEXT("HOME_GAZE standing eye_cm=%.3f"),EyeBaseline);
        PC->ToggleView();
        PC->SetControlRotation(FRotator(-10,71,0));
        NextStep=Time+.95;
        Step=40;
        return;
    case 40:
    {
        if (!Walker->GetMesh()) { Stop(false,TEXT("no character mesh")); return; }
        StandingHip=Walker->GetMesh()->GetSocketLocation(TEXT("pelvis"));
        FVector Eye;
        FRotator Rotation;
        PC->GetPlayerViewPoint(Eye,Rotation);
        StandingEyeZ=Eye.Z;
        auto Seat=Request(K::Chair,TrialSpot);
        Seat.Target=State.Pieces.Last().Id;
        Seat.Action=EHomeAction::Use;
        if (!Apply(Seat)) return;
        Seat.Serial=State.Serial;
        Seat.Action=EHomeAction::Remove;
        if (H->Apply(*PC,Seat,Author).IsEmpty()) { Stop(false,TEXT("occupied seat removed")); return; }
        if (H->Uses.Num()!=1) { Stop(false,TEXT("missing chair duration")); return; }
        ChairEnd=Time+H->Uses[0].Duration;
        NextStep=Time+1.65;
        break;
    }
    case 41:
    {
        FHomePose Pose;
        auto* Body=Walker->GetMesh();
        const auto* Expression=Walker->FindComponentByClass<UExplorerExpression>();
        if (!Body || !Expression || !ReadHomePose(*Walker,Pose) || Pose.Action!=1)
        { Stop(false,TEXT("no home pose")); return; }
        auto Joint=[&](FName Bone){ return Pose.Anchor.InverseTransformPosition(Body->GetSocketLocation(Bone)); };
        const FVector Hip=Joint(TEXT("pelvis")),Left=Joint(TEXT("hand_l")),Right=Joint(TEXT("hand_r"));
        const double Lower=Expression->SeatedAmount();
        UE_LOG(LogTemp,Display,TEXT("HOME_POSE pelvis_cm=%s wrist_l=%s wrist_r=%s lower=%.3f"),
            *Hip.ToString(),*Left.ToString(),*Right.ToString(),Lower);
        FVector Eye;
        FRotator Rotation;
        PC->GetPlayerViewPoint(Eye,Rotation);
        UE_LOG(LogTemp,Display,TEXT("HOME_CHAIR surface_cm=%.2f follow_drop_cm=%.2f"),
            Pose.Anchor.GetLocation().Z-TrialSpot.Z-Origin.Z,StandingEyeZ-Eye.Z);
        Shot(TEXT("Seated"));
        if (Hip.Size2D()>6. || FMath::Abs(Hip.Z-14.5)>5. || FMath::Abs(Lower-30./76.)>.08)
        { Stop(false,TEXT("chair alignment")); return; }
        NextStep=Time+.7;
        break;
    }
    case 42:
        if (Gaze)
        {
            PC->SetControlRotation(FRotator::ZeroRotator);
            PC->ToggleView();
            Step=48;
            NextStep=Time+.95;
            return;
        }
        Step=44;
        NextStep=ChairEnd+.85;
        return;
    case 48:
    {
        const auto* Layer=Walker->FindComponentByClass<UExplorerExpression>();
        const double Drop=EyeBaseline-EyeHeight();
        if (!Layer || !PC->FirstPersonWalk() || Weight(*Layer)<.99 || FMath::Abs(Drop-30.)>3.)
        { Stop(false,FString::Printf(TEXT("seated eye drop %.2f"),Drop)); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_GAZE seat_weight=%.4f amount=%.4f eye_cm=%.3f drop_cm=%.3f"),
            Weight(*Layer),Layer->SeatedAmount(),EyeHeight(),Drop);
        ChairYaw=Walker->GetActorRotation().Yaw;
        ControlYaw=PC->GetControlRotation().Yaw;
        SetComponentTickInterval(0.f);
        Input(TEXT("Input.+key LeftAlt"));
        break;
    }
    case 49:
        if (!PC->IsInputKeyDown(EKeys::LeftAlt)) { Stop(false,TEXT("Alt not held")); return; }
        Input(TEXT("Input.+key MouseX 70"));
        NextStep=Time;
        Step=70;
        return;
    case 70:
    case 71:
    case 72:
    {
        FVector Eye;
        FRotator ViewRotation;
        PC->GetPlayerViewPoint(Eye,ViewRotation);
        const double Look=FMath::Abs(FRotator::NormalizeAxis(ViewRotation.Yaw-ControlYaw));
        const double BodyTurn=FMath::Abs(FRotator::NormalizeAxis(Walker->GetActorRotation().Yaw-ChairYaw));
        const double ControlTurn=FMath::Abs(FRotator::NormalizeAxis(PC->GetControlRotation().Yaw-ControlYaw));
        const bool Held=PC->IsInputKeyDown(EKeys::LeftAlt);
        const auto* Layer=Walker->FindComponentByClass<UExplorerExpression>();
        FHomePose Pose;
        const bool ValidPose=ReadHomePose(*Walker,Pose) && Pose.Action==1;
        const double Posture=Layer ? Weight(*Layer) : -1.;
        UE_LOG(LogTemp,Display,TEXT("HOME_LOOK step=%d alt=%d pose=%d weight=%.4f yaw=%.3f body=%.3f control=%.3f remaining=%.4f"),
            Step,int32(Held),int32(ValidPose),Posture,FRotator::NormalizeAxis(ViewRotation.Yaw-ControlYaw),
            BodyTurn,ControlTurn,ChairEnd-Time);
        if (BodyTurn>.1 || ControlTurn>.1 || Look>82.1 || Time>ChairEnd-1.2 ||
            Posture<.99 || !ValidPose || Held!=(Step!=72))
        { Stop(false,TEXT("seated look escaped bounds")); return; }
        if (Step==71 && Look<40.) { Stop(false,TEXT("orbit not held")); return; }
        if (Step!=70 && Time<NextRestFrame) { NextStep=Time; return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_GAZE step=%d orbit=%.3f body=%.3f control=%.3f"),Step,Look,BodyTurn,ControlTurn);
        if (Step==70)
        {
            if (Look<40.) { NextStep=Time; return; }
            // Removing a forced analog key negates the last injected value
            // and flushes pressed keys in UE 5.9. Feed zero until after Alt
            // has been released and the camera has completed its return.
            Input(TEXT("Input.+key MouseX 0"));
            NextRestFrame=Time+.55;
            NextStep=Time;
        }
        else if (Step==71)
        {
            Input(TEXT("Input.-key LeftAlt"));
            NextRestFrame=Time+1.35;
            NextStep=Time;
        }
        else
        {
            if (Look>.1) { Stop(false,TEXT("orbit did not return")); return; }
            Input(TEXT("Input.-key MouseX"));
            SetComponentTickInterval(.05f);
            PC->ToggleView();
            PC->SetControlRotation(FRotator(-10,71,0));
            Step=44;
            NextStep=ChairEnd+.85;
            return;
        }
        break;
    }
    case 44:
    {
        FHomePose Pose;
        const auto* Body=Walker->GetMesh();
        const auto* Expression=Walker->FindComponentByClass<UExplorerExpression>();
        if (!Body || !Expression || ReadHomePose(*Walker,Pose) || !H->Uses.IsEmpty() ||
            Expression->SeatedAmount()>.01f || (Gaze && Weight(*Expression)>.01))
        { Stop(false,TEXT("automatic stand")); return; }
        const FVector Hip=Body->GetSocketLocation(TEXT("pelvis"));
        FVector Eye;
        FRotator Rotation;
        PC->GetPlayerViewPoint(Eye,Rotation);
        UE_LOG(LogTemp,Display,TEXT("HOME_STAND pelvis_delta_cm=%.2f eye_delta_cm=%.2f lower=%.3f"),
            FVector::Dist(Hip,StandingHip),Eye.Z-StandingEyeZ,Expression->SeatedAmount());
        if (FVector::Dist(Hip,StandingHip)>10.) { Stop(false,TEXT("stand position")); return; }
        Shot(TEXT("Standing"));
        NextStep=Time+.5;
        break;
    }
    case 45:
        if (Gaze)
        {
            PC->SetControlRotation(FRotator::ZeroRotator);
            PC->ToggleView();
            Step=73;
            NextStep=Time+.95;
            return;
        }
        Step=74;
        return;
    case 73:
        UE_LOG(LogTemp,Display,TEXT("HOME_GAZE stood eye_cm=%.3f"),EyeHeight());
        if (!PC->FirstPersonWalk() || FMath::Abs(EyeHeight()-EyeBaseline)>3.)
        { Stop(false,TEXT("eye did not return")); return; }
        break;
    case 74:
    {
        auto Seat=Request(K::Chair,TrialSpot);
        Seat.Target=State.Pieces.Last().Id;
        Seat.Action=EHomeAction::Use;
        if (FParse::Param(Args,TEXT("HomesteadControls")))
        {
            if (!Begin(K::Chair) || Selected!=Seat.Target || !View().SeatOnly)
            { Stop(false,TEXT("chair not selected at standing point")); return; }
            Command(EHomeInput::Move);
            Command(EHomeInput::Remove);
            if (Moving.IsValid() || View().ConfirmRemoval)
            { Stop(false,TEXT("blind chair edit")); return; }
            Key(EKeys::F8);
            Step=78;
            return;
        }
        if (!Apply(Seat)) return;
        Step=78;
        return;
    }
    case 78:
    {
        if (H->Uses.Num()!=1 || H->Uses[0].Id!=State.Pieces.Last().Id)
        { Stop(false,TEXT("chair use was not accepted")); return; }
        if (Open)
        {
            Key(EKeys::F6);
            UE_LOG(LogTemp,Display,TEXT("HOME_CONTROL F8 accepted chair behind walker"));
        }
        SetComponentTickInterval(0.f); // measure the release on every game frame
        Step=75;
        NextStep=Time+1.65;
        return;
    }
    case 75:
    case 76:
    case 77:
    {
        const auto* Layer=Walker->FindComponentByClass<UExplorerExpression>();
        if (!Layer) { Stop(false,TEXT("missing expression layer")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_CANCEL step=%d time=%.4f eye_cm=%.3f amount=%.4f weight=%.4f"),
            Step,Time,EyeHeight(),Layer->SeatedAmount(),Weight(*Layer));
        if (Step==75)
        {
            if (H->Uses.Num()!=1 || (Gaze && Weight(*Layer)<.99)) { Stop(false,TEXT("second seat")); return; }
            ChairEnd=Time+.65;
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Pressed,1.f));
            NextStep=Time;
            break;
        }
        if (Step==76)
        {
            // At high frame rates a single frame of W can move less than the
            // allowed settling tolerance before the next authority check.
            if (!H->Uses.IsEmpty() && Walker->GetActorLocation().Equals(H->Uses[0].StartPosition,3.))
            {
                if (Time>=ChairEnd) { Stop(false,TEXT("no movement during second use")); return; }
                NextStep=Time;
                return;
            }
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Released,0.f));
            Walker->GetCharacterMovement()->StopMovementImmediately();
            NextStep=Time+.85;
            break;
        }
        FHomePose Pose;
        if (ReadHomePose(*Walker,Pose) || !H->Uses.IsEmpty() || Layer->SeatedAmount()>.01 ||
            (Gaze && Weight(*Layer)>.01)) { Stop(false,TEXT("seat persisted on walk")); return; }
        SetComponentTickInterval(.05f);
        if (Gaze) PC->ToggleView();
        if (!Walker->TeleportTo(Approach,FRotator::ZeroRotator)) { Stop(false,TEXT("leave seat")); return; }
        PC->SetControlRotation(FRotator(-12,0,0));
        NextStep=Time+.9;
        Step=43;
        return;
    }
    case 43:
    {
        FHomePose Pose;
        if (ReadHomePose(*Walker,Pose) || !H->Uses.IsEmpty()) { Stop(false,TEXT("stale pose")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_CHECK movement ended second chair use"));
        auto Seat=Request(K::Chair,TrialSpot);
        Seat.Target=State.Pieces.Last().Id;
        Seat.Action=EHomeAction::Remove;
        if (!Apply(Seat)) return;
        Step=30;
        return;
    }
    case 30:
        if (!Apply(Request(K::Wall,TrialSpot,0))) return;
        break;
    case 31:
        if (FParse::Param(Args,TEXT("HomesteadControls")))
        {
            // The first socket has the rear wall. Rotate the actual preview onto
            // the next side using the same binding as a player.
            if (!Begin(K::Window) || Good) { Stop(false,TEXT("shared wall socket")); return; }
            Key(EKeys::F7);
            Step=60;
            NextStep=Time+.55;
            return;
        }
        if (!Apply(Request(K::Window,TrialSpot,1))) return;
        break;
    case 60:
        if (!Open || !Good || Angle!=1) { Stop(false,TEXT("window rotation ")+Guidance); return; }
        Key(EKeys::Enter);
        break;
    case 61:
        if (State.Pieces.Num()!=3 || State.Pieces[2].Kind!=K::Window ||
            State.Pieces[2].Socket!=1 || State.Pieces[2].Base!=State.Pieces[0].Id)
        { Stop(false,TEXT("window snap failed")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_CONTROL F7 Enter turned window onto socket 1"));
        Key(EKeys::F6);
        Step=32;
        return;
    case 32:
        if (!Apply(Request(K::Wall,TrialSpot,3))) return;
        break;
    case 33:
        if (!Apply(Request(K::Roof,TrialSpot))) return;
        break;
    case 34:
        if (!Apply(Request(K::Door,TrialSpot,2))) return;
        NextStep=Time+.6;
        break;
    case 35:
    {
        if (!CheckEntry(false)) { Stop(false,TEXT("closed door aim")); return; }
        if (FParse::Param(Args,TEXT("HomesteadControls")))
        {
            if (!Begin(K::Door) || Selected!=State.Pieces.Last().Id)
            { Stop(false,TEXT("door not in focus")); return; }
            Key(EKeys::Delete);
            NextStep=Time+.6;
            Step=62;
            return;
        }
        auto Door=Request(K::Door,TrialSpot);
        Door.Action=EHomeAction::Use;
        Door.Target=State.Pieces.Last().Id;
        if (!Apply(Door)) return;
        Step=36;
        return;
    }
    case 62:
        if (State.Pieces.Num()!=6 || State.Pieces.Last().Active || !View().ConfirmRemoval)
        { Stop(false,TEXT("single delete changed door or lost prompt")); return; }
        // In this solo-only test, change and restore access between two input
        // events. The same door and layout remain, but the snapshot is stale.
        for (int I=0;I<2;++I)
        {
            auto Change=Request(K::Door,TrialSpot);
            Change.Action=EHomeAction::Share;
            if (!Apply(Change)) return;
        }
        if (State.Shared || View().ConfirmRemoval)
        { Stop(false,TEXT("obsolete removal confirmation")); return; }
        Key(EKeys::Delete);
        Step=64;
        NextStep=Time+.45;
        return;
    case 64:
        if (State.Pieces.Num()!=6 || State.Pieces.Last().Active || !View().ConfirmRemoval ||
            ConfirmSerial!=State.Serial || Selected!=State.Pieces.Last().Id)
        { Stop(false,TEXT("removal survived revision change")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_CONTROL stale Delete rearmed for current revision"));
        Key(EKeys::F8);
        Step=63;
        return;
    case 63:
        if (State.Pieces.Num()!=6 || !State.Pieces.Last().Active || Confirm.IsValid())
        { Stop(false,TEXT("F8 door did not supersede removal")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_CONTROL single Delete retained door, F8 opened and cancelled removal"));
        Key(EKeys::F6);
        Step=36;
        return;
    case 36:
    {
        if (!CheckEntry(true)) { Stop(false,TEXT("open door aim")); return; }
        auto Remove=Request(K::Foundation,TrialSpot);
        Remove.Action=EHomeAction::Remove;
        Remove.Target=State.Pieces[0].Id;
        if (H->Apply(*PC,Remove,Author).IsEmpty()) { Stop(false,TEXT("loaded support removed")); return; }
        Shot(TEXT("Entry"));
        NextStep=Time+.7;
        Step=7;
        return;
    }
    case 7:
        if (Here.X<TrialSpot.X-55.)
        {
            if (!Frames) PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Pressed,1.f));
            NextStep=Time;
            if (++Frames>120) { Stop(false,FString::Printf(TEXT("entry stalled at %.1f"),Here.X-TrialSpot.X)); }
            return;
        }
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Released,0.f));
        Walker->GetCharacterMovement()->StopMovementImmediately();
        UE_LOG(LogTemp,Display,TEXT("HOME_CHECK entered by movement frames=%d cover=%.2f"),Frames,H->CoverAt(Walker->GetActorLocation()));
        break;
    case 8:
    {
        if (H->CoverAt(Walker->GetActorLocation())<.99f) { Stop(false,TEXT("interior uncovered")); return; }
        const FVector Table=TrialSpot+FVector(87,75,0);
        if (!Apply(Request(K::Table,Table)) || !Apply(Request(K::Lantern,Table))) return;
        const auto Lamp=State.Pieces.Last();
        if (Lamp.Base!=State.Pieces[6].Id || !Lamp.Active) { Stop(false,TEXT("table lamp")); return; }
        PC->SetControlRotation(FRotator(-12,24,0));
        PC->ToggleView();
        NextStep=Time+.85;
        Step=50;
        return;
    }
    case 50:
    case 51:
    {
        const auto Lamp=State.Pieces.Last();
        const auto* Housing=H->Parts.FindRef(Lamp.Id).Get();
        auto* Body=IsValid(Housing) ? Housing->FindComponentByClass<UBoxComponent>() : nullptr;
        if (!IsValid(Body) || !Body->IsRegistered()) { Stop(false,TEXT("missing lantern body")); return; }
        auto Toggle=Request(K::Lantern,Lamp.At);
        Toggle.Target=Lamp.Id;
        Toggle.Action=EHomeAction::Use;
        if (!Apply(Toggle)) return;
        const bool On=State.Pieces.Last().Active;
        if (On!=(Step==51) || !CheckGlobe(On)) { Stop(false,TEXT("lantern switch")); return; }
        if (H->Parts.FindRef(Lamp.Id).Get()!=Housing || !IsValid(Body) || !Body->IsRegistered() ||
            Housing->FindComponentByClass<UBoxComponent>()!=Body || Body->GetCollisionEnabled()!=ECollisionEnabled::QueryOnly ||
            (H->Uses.IsEmpty() && !H->PrintCount && H->IsComponentTickEnabled()))
        { Stop(false,TEXT("lantern housing, collision or weather tick")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_CHECK lamp_switch=%d housing_kept=1"),int32(On));
        if (!On) Shot(TEXT("Unlit"));
        Step=On ? 9 : 51;
        NextStep=Time+.95;
        return;
    }
    case 9:
    {
        int Lights=0;
        for (TActorIterator<AHomeAssembly> It(GetWorld());It;++It)
            if (It->Glow && It->Glow->IsRegistered() && It->Glow->Intensity>0.f) ++Lights;
        if (Lights!=1) { Stop(false,TEXT("light registration")); return; }
        Shot(TEXT("Inside"));
        Key(EKeys::K);
        ++Step;
        return;
    }
    case 10:
    {
        const auto Rows=PC->WaymarkPage(0,1);
        if (!PC->LocalWalkState().bJourneySucceeded || Rows.IsEmpty()) { Stop(false,TEXT("save")); return; }
        TrialSlot=Rows[0].SlotId;
        Expected=State;
        auto* Mark=Cast<UWaymark>(UGameplayStatics::LoadGameFromSlot(TrialSlot,0));
        if (!Mark) { Stop(false,TEXT("waymark data")); return; }
        TArray<uint8> Bytes;
        if (!H->Store(Bytes) || Bytes.Num()!=641) { Stop(false,TEXT("record length")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_CHECK lamp=1 entities=%d bytes=%d crc=%08x"),
            Expected.Pieces.Num(),Bytes.Num(),FCrc::MemCrc32(Bytes.GetData(),Bytes.Num()-4));
        NextStep=Time+1.1;
        break;
    }
    case 11:
        PC->NewIsland();
        if (!PC->LocalWalkState().bJourneySucceeded || State.World==Expected.World || State.Pieces.Num())
        { Stop(false,TEXT("new world isolation")); return; }
        NextStep=Time+1.2;
        break;
    case 12:
        PC->OpenWaymark(TrialSlot);
        if (!PC->LocalWalkState().bJourneySucceeded || State.World!=Expected.World ||
            State.Pieces!=Expected.Pieces || H->CoverAt(Walker->GetActorLocation())<.99f)
        { Stop(false,TEXT("restored identity, location or contents")); return; }
        NextStep=Time+.8;
        break;
    case 13:
        if (!CheckGlobe(true)) { Stop(false,TEXT("return lantern glass")); return; }
        Shot(TEXT("Return"));
        UE_LOG(LogTemp,Display,TEXT("HOME_CHECK waymark returned %d stable entities"),State.Pieces.Num());
        break;
    case 14:
        Stop(true,TEXT("camp to cabin and world travel"));
        return;
    default: return;
    }
    ++Step;
}
#endif
