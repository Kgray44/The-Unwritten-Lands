// Only included by the private editor overlay. No live game controls.
#include "../Engineering/Joint.h"

void UHomeBuilder::ExerciseRig()
{
    using K=EHomeKind;
    auto* PC=CastChecked<AHorizonController>(GetOwner());
    auto* H=Homes();
    auto* Walker=PC->GetCharacter();
    const double Now=GetWorld()->GetTimeSeconds();
    auto Stop=[&](bool Success,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("HOME_RIG %s step=%d %s"),Success ? TEXT("PASS") : TEXT("FAIL"),Step,Why);
        Step=-2;
        NextStep=Now+.35;
    };
    if (Now>65. || GetWorld()->GetNetMode()!=NM_Standalone || !PC->HasAuthority() || !PC->IsLocalController())
    { Stop(false,TEXT("unavailable host or timeout")); return; }
    if (!H || !H->CollisionReady() || !Walker || !Walker->GetCharacterMovement()->IsMovingOnGround() ||
        Now<NextStep || Now<1.) return;
    const auto& L=H->State();
    auto& Island=H->Island();
    const FVector Origin=Island.GetActorLocation();
    auto Make=[&](K Kind,FVector At,uint8 Turn=0)
    {
        FHomeRequest R;
        R.Kind=Kind;
        R.World=L.World;
        R.Serial=L.Serial;
        R.Aim=At;
        R.Turn=Turn;
        return R;
    };
    auto Reach=[&](const FHomePiece& A,double X,double Y)
    {
        PC->SetControlRotation({-8.,A.Facing().Yaw,0.});
        return Walker->TeleportTo(Origin+A.Point(X,Y,107.),A.Facing());
    };
    auto Shot=[](const TCHAR* Tag)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("H01-Rig-%s.png"),Tag),false,false);
    };
    auto Blocker=[&](bool Installed)
    {
        if (L.Pieces.Num()!=2) return false;
        const auto& A=L.Pieces[0];
        const FCollisionQueryParams Ignore(SCENE_QUERY_STAT(HomeRigClear),false,Walker);
        for (auto Channel : {ECC_Pawn,ECC_Camera})
        {
            FHitResult Hit;
            const bool Blocked=GetWorld()->LineTraceSingleByChannel(Hit,Origin+A.Point(-150,180,100),
                Origin+A.Point(0,180,100),Channel,Ignore);
            if (Blocked!=Installed || (Blocked && Hit.GetActor()!=TrialRig->Get())) return false;
        }
        UE_LOG(LogTemp,Display,TEXT("HOME_RIG collision pawn_camera=%d"),int32(Installed));
        return true;
    };
    NextStep=Now+.7;
    switch (Step)
    {
    case 0:
    {
        if (!L.Pieces.IsEmpty() || TrialRig || H->InUse.IsBound() || !PC->WaymarkPage(0,1).IsEmpty())
        { Stop(false,TEXT("requires unused private world")); return; }
        TrialRig=MakeShared<Ingenuity::FJoint>();
        if (!Ingenuity::FJoint::Preflight(L.World,Island.Digest,{}) || !Ingenuity::FJoint::Validate(*H,{}))
        { Stop(false,TEXT("empty mount payload")); return; }
        Approach=Walker->GetActorLocation()-Origin;
        Frames=0;
        Step=10;
        NextStep=Now;
        return;
    }
    case 10:
    {
        // Test only. Check the time between candidates. At most one ring per frame.
        // Exercise() checks the player-yield signal again on the next frame.
        constexpr int Limit=24*48;
        const int End=FMath::Min(Frames+24,Limit);
        const double Start=FPlatformTime::Seconds();
        const int First=Frames;
        while (Frames<End)
        {
            if (Frames>First && FPlatformTime::Seconds()-Start>=.002) break;
            const int I=Frames++;
            FHomePiece A;
            A.Kind=K::Foundation;
            A.Turn=uint8(I%24);
            A.At=Approach+A.Facing().Vector()*(330.+380.*(I/24));
            if (!H->Fit(A,false).IsEmpty() || !H->Clear(A,false)) continue;
            FHomePiece B;
            B.Kind=K::Deck;
            B.Turn=A.Turn;
            B.At=A.Point(0,360,0);
            // A free deck samples the same nine heights as a snapped one,
            // with its top 18 cm above the highest point. Recheck collision
            // at the common plane, including the deeper deck supports.
            if (!H->Fit(B,false).IsEmpty() || !HomePhysics::TrialBayHeight(A.At.Z,B.At.Z)) continue;
            B.At.Z=A.At.Z;
            if (!H->Clear(B,false) || !H->ClearMachineSpace(A)) continue;
            const auto Out=A.Point(-310,82,0);
            const auto S=Confluence::At(Island,Origin+Out);
            if (S.Body!=Confluence::EBody::Dry || FMath::Abs(S.BedM*100.-Origin.Z-A.At.Z)>38.) continue;
            const FVector Spot(Origin.X+Out.X,Origin.Y+Out.Y,100.+S.BedM*100.);
            if (!Walker->TeleportTo(Spot,A.Facing())) continue;
            PC->SetControlRotation({-10.,A.Facing().Yaw,0.});
            TrialSpot=A.At;
            Angle=A.Turn;
            UE_LOG(LogTemp,Display,TEXT("HOME_RIG site candidate=%d tested_this_frame=%d"),I,Frames-First);
            Step=1;
            return;
        }
        if (Frames==Limit) { Stop(false,TEXT("no two suitable dry bays")); return; }
        NextStep=Now;
        return;
    }
    case 1:
    {
        if (!H->Apply(*PC,Make(K::Foundation,TrialSpot,Angle),Author).IsEmpty() ||
            !H->Apply(*PC,Make(K::Deck,TrialSpot,1),Author).IsEmpty() || L.Pieces.Num()!=2)
        { Stop(false,TEXT("both supported bays required")); return; }
        if (!Reach(L.Pieces[0],0.,160.)) { Stop(false,TEXT("approach")); return; }
        break;
    }
    case 2:
    {
        const auto A=L.Pieces[0],B=L.Pieces[1];
        if (H->FindMount(*PC,A.Id) || H->FindMount(*PC,B.Id) ||
            !A.Local(B.At).Equals(FVector(0,360,0),.5) || H->ClearMount(*PC,L.World,L.Serial,A.Id,B.Id) ||
            TrialRig->Install(*H,*PC,FGuid::NewGuid(),A.Id,B.Id,L.Serial) || H->InUse.IsBound())
        { Stop(false,TEXT("player inside mount was not protected")); return; }
        if (!Reach(A,-176.,0.)) { Stop(false,TEXT("failed to clear platform")); return; }
        break;
    }
    case 3:
    {
        const auto A=L.Pieces[0],B=L.Pieces[1];
        const auto Near=H->FindMount(*PC,A.Id);
        const auto Far=H->FindMount(*PC,B.Id);
        if (!Near || !Far || Near->World!=L.World || Far->World!=L.World ||
            Near->Left!=A.Id || Near->Right!=B.Id || Far->Left!=A.Id || Far->Right!=B.Id ||
            Near->Serial!=L.Serial || Far->Serial!=L.Serial || H->FindMount(*PC,FGuid::NewGuid()))
        { Stop(false,TEXT("mount discovery from either bay")); return; }
        const auto Device=FGuid::NewGuid();
        auto Install=[&](FGuid Left,FGuid Right,int32 Serial)
        { return TrialRig->Install(*H,*PC,Device,Left,Right,Serial); };
        if (!H->ClearMount(*PC,L.World,L.Serial,A.Id,B.Id) || H->ClearMount(*PC,FGuid::NewGuid(),L.Serial,A.Id,B.Id) ||
            Install(A.Id,B.Id,L.Serial-1) || Install(A.Id,A.Id,L.Serial) ||
            Install(B.Id,A.Id,L.Serial) || Install(A.Id,FGuid::NewGuid(),L.Serial) || H->InUse.IsBound())
        { Stop(false,TEXT("clearance, stale serial or foreign support")); return; }
        const auto Point=A.Point(0,90,0);
        if (!H->Apply(*PC,Make(K::Lantern,Point),Author).IsEmpty() ||
            H->FindMount(*PC,A.Id) || H->FindMount(*PC,B.Id) || Install(A.Id,B.Id,L.Serial))
        { Stop(false,TEXT("occupied platform")); return; }
        auto Remove=Make(K::Lantern,Point);
        Remove.Action=EHomeAction::Remove;
        Remove.Target=L.Pieces.Last().Id;
        if (!H->Apply(*PC,Remove,Author).IsEmpty() ||
            H->ClearMount(*PC,Near->World,Near->Serial,Near->Left,Near->Right) ||
            Install(Near->Left,Near->Right,Near->Serial))
        { Stop(false,TEXT("obsolete mount offer after clearing the lamp")); return; }
        const auto Current=H->FindMount(*PC,B.Id);
        if (!Current || Current->World!=L.World || !Install(Current->Left,Current->Right,Current->Serial) ||
            H->FindMount(*PC,A.Id) || H->FindMount(*PC,B.Id) || !Blocker(true) ||
            TrialRig->Device()!=Device || TrialRig->Left()!=A.Id || TrialRig->Right()!=B.Id)
        { Stop(false,TEXT("mount host-issued identities")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_RIG ordered offer from either bay, stale and occupied refused"));
        const int32 InstalledSerial=L.Serial;
        if (H->Restore(L.World,{}) || H->ClearForTravel() || !H->CollisionReady() ||
            L.Serial!=InstalledSerial || !TrialRig->Get() || !H->InUse.IsBoundToObject(TrialRig->Get()))
        { Stop(false,TEXT("bulk operation bypassed mounted supports")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_RIG direct clear and empty restore refused while mounted"));
        for (const auto& Bay : {A,B})
        {
            auto Change=Make(Bay.Kind,Bay.At);
            Change.Action=EHomeAction::Remove;
            Change.Target=Bay.Id;
            if (H->Apply(*PC,Change,Author)!=TEXT("Disconnect the attached equipment first"))
            { Stop(false,TEXT("unprotected support")); return; }
        }
        if (H->Apply(*PC,Make(K::Lantern,Point),Author)!=TEXT("Leave room for the attached equipment"))
        { Stop(false,TEXT("reserved volume")); return; }
        Expected=L;
        UE_LOG(LogTemp,Display,TEXT("HOME_RIG checks player object stale foreign reversed duplicate both_guards volume"));
        if (!TrialRig->BeginLift(*PC)) { Stop(false,TEXT("lift start or stale inspection")); return; }
        Shot(TEXT("Mounted"));
        NextStep=Now+1.55;
        break;
    }
    case 4:
    {
        TArray<uint8> Prior;
        if (!TrialRig->CheckLift(*PC) || !TrialRig->Store(*H,Prior) || Prior.Num()!=224)
        { Stop(false,TEXT("expected partial discharge and interrupted lift")); return; }
        PC->SaveWaymark();
        auto Rows=PC->WaymarkPage(0,1);
        if (!PC->LocalWalkState().bJourneySucceeded || Rows.Num()!=1)
        { Stop(false,TEXT("joint save")); return; }
        TrialSlot=Rows[0].SlotId;
        auto* Mark=Cast<UWaymark>(UGameplayStatics::LoadGameFromSlot(TrialSlot,0));
        if (!Mark || Mark->Schema!=3 || Mark->WorldId!=L.World || Mark->HomeData.Num()!=179 ||
            Mark->RigData!=Prior || !Ingenuity::FJoint::RejectsForeign(*H,Prior))
        { Stop(false,TEXT("joint disk record")); return; }
        const int32 Serial=L.Serial;
        Mark->RigData.Last()^=1;
        bool Fallback=false;
        TArray<uint8> After;
        if (Island.Visit(*Mark,Walker,Fallback) || Serial!=L.Serial || !TrialRig->Store(*H,After) || After!=Prior)
        { Stop(false,TEXT("bad rig changed live installation")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_RIG saved two supports and 224 rig bytes, stale and foreign records refused"));
        // A coupled record may pass device preflight but fail AFTER retirement.
        // Corrupt the in-memory support copy. Neither disk nor the machine should
        // advance while the previous installation is recovered in this tick.
        Mark->RigData.Last()^=1;
        Mark->HomeData[21]^=1;
        if (Island.Visit(*Mark,Walker,Fallback) || L.Serial<=Serial || L.World!=Expected.World ||
            L.Pieces!=Expected.Pieces || !RigRecovery.IsEmpty() || !Blocker(true) ||
            !TrialRig->Store(*H,After) || After!=Prior)
        { Stop(false,TEXT("damaged support rollback")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_RIG bad support rolled back with identical device bytes"));
        Shot(TEXT("Suspended"));
        NextStep=Now+1.;
        break;
    }
    case 5:
    {
        auto* Mark=Cast<UWaymark>(UGameplayStatics::LoadGameFromSlot(TrialSlot,0));
        TArray<uint8> Restored;
        const int32 BeforeOpen=L.Serial;
        PC->OpenWaymark(TrialSlot);
        if (!Mark || !PC->LocalWalkState().bJourneySucceeded || L.Serial<=BeforeOpen || !RigRecovery.IsEmpty() ||
            L.World!=Expected.World || L.Pieces!=Expected.Pieces || !H->CollisionReady() ||
            !TrialRig->Store(*H,Restored) || Restored!=Mark->RigData ||
            !Blocker(true) || !TrialRig->CheckResume(*PC,Restored) || !H->InUse.IsBound() ||
            !H->InUse.Execute(L.Pieces[0].Id) || !H->InUse.Execute(L.Pieces[1].Id))
        { Stop(false,TEXT("identity, chamber, lift or support changed across reload")); return; }
        ReloadHeight=TrialRig->Get()->Read().Height;
        ReloadUpper=TrialRig->Get()->Read().Tanks.UpperM3;
        UE_LOG(LogTemp,Display,TEXT("HOME_RIG restored all device bytes and both support IDs before tick"));
        Shot(TEXT("Resumed"));
        NextStep=Now+1.25;
        break;
    }
    case 6:
    {
        if (!TrialRig->Get()) { Stop(false,TEXT("missing machine after reload")); return; }
        const auto& MovingRig=TrialRig->Get()->Read();
        if (!MovingRig.Valid() || MovingRig.Height<=ReloadHeight || MovingRig.Tanks.UpperM3>=ReloadUpper)
        { Stop(false,TEXT("machine did not resume")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_RIG moving after reload lift_m=%.6f to %.6f tank_L=%.6f to %.6f"),
            ReloadHeight,MovingRig.Height,ReloadUpper*1000.,MovingRig.Tanks.UpperM3*1000.);
        Shot(TEXT("Advancing"));
        break;
    }
    case 7:
    {
        if (!TrialRig->Store(*H,RigRecovery) || RigRecovery.Num()!=224 ||
            !TrialRig->Unload(*H) || !Blocker(false) || H->InUse.IsBound() ||
            !H->FindMount(*PC,L.Pieces[1].Id) ||
            !H->ClearMount(*PC,L.World,L.Serial,L.Pieces[0].Id,L.Pieces[1].Id))
        { Stop(false,TEXT("mount remained occupied after retirement")); return; }
        // Preserve a copy through the journey in case the empty landing fails.
        auto Retirement=MoveTemp(RigRecovery);
        PC->NewIsland();
        if (!PC->LocalWalkState().bJourneySucceeded) RigRecovery=MoveTemp(Retirement);
        if (!PC->LocalWalkState().bJourneySucceeded || H->InUse.IsBound() || TrialRig->Get() ||
            L.World==Expected.World || !L.Pieces.IsEmpty() || !H->CollisionReady())
        { Stop(false,TEXT("empty arrival")); return; }
        break;
    }
    case 8:
        Shot(TEXT("Empty"));
        break;
    case 9:
        Stop(true,TEXT("solo guarded lift, interrupted save and empty arrival"));
        return;
    default: Stop(false,TEXT("unexpected joint test state")); return;
    }
    ++Step;
}
