// Private editor route, included inside UHomeBuilder::Exercise by Gallery.patch.
// All menus, archive IO and photo validation remain with Wayfinder/Equipment.
if ((Gallery && Step>=130) || (FullGallery && Step>=100))
{
    auto* Guide=Cast<AWayfinderHUD>(PC->GetHUD());
    auto* Kit=Walker->FindComponentByClass<UFieldCamera>();
    if (!Guide || !Kit) { Stop(false,TEXT("gallery requires the guide and camera")); return; }
    auto Reviewed=[&]()
    {
        const auto Outcome=Guide->HomeReviewResult();
        if (Outcome==1) { NextStep=Time; return false; }
        if (Outcome!=2 || Guide->IsFieldMenuOpen() || PC->IsPaused())
        { Stop(false,TEXT("gallery menu did not finish")); return false; }
        return true;
    };
    auto Present=[&](bool Shown)
    {
        if (State.Pieces.Num()!=8 || State.Pieces.Last().Kind!=K::Frame || GalleryWorld!=State.World) return false;
        const auto& Item=State.Pieces.Last();
        FGuid Aimed;
        int32 Serial=0;
        TArray<uint8> Current;
        const auto* Panel=H->Parts.FindRef(Item.Id).Get();
        if (!IsValid(Panel) || Panel->GetIsReplicated() || !HomeFrame::InReach(*PC,Aimed,Serial) ||
            Item.Id!=Aimed || Serial!=Expected.Serial || State.Pieces!=Expected.Pieces ||
            HomeFrame::HasLocalPrint(*PC,Aimed)!=Shown || H->PrintCount!=(Shown ? 1 : 0) ||
            !H->Store(Current) || Current!=GalleryData) return false;
        if (!Shown) return !Panel->Print;
        return Panel->Print && Panel->Print->IsRegistered() && !Panel->Print->GetIsReplicated() &&
            Panel->Print->GetNumSections()==1 && Panel->Print->GetMaterial(0) &&
            Panel->Print->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
    };
    switch (Step)
    {
    case 130:
        if (Open || Kit->CameraPhase()!=0 || !Guide->ReviewHome(TEXT("Lantern")))
        { Stop(false,TEXT("build menu did not start")); return; }
        break;
    case 131:
        if (!Reviewed()) return;
        if (!Open || Choice!=K::Lantern || !Good) { Stop(false,TEXT("invalid menu selection ")+Guidance); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_GALLERY E selected lantern, valid preview"));
        Shot(TEXT("GalleryPreview"));
        Step=20;
        NextStep=Time+.55;
        return;
    case 100:
        if (Open || State.Pieces.Num()!=3 || Kit->CameraPhase()!=0 || Kit->VerifiedPrints!=0)
        { Stop(false,TEXT("expected fresh album and closed preview")); return; }
        GalleryWatch=Kit->OnFieldPrint.AddWeakLambda(this,[this](const FFieldPrint& Print)
        {
            if (Print.PhotoId.IsValid() && Print.World.IsValid() && Print.Filename==FPaths::GetCleanFilename(Print.Filename))
            {
                GalleryLeaf=Print.Filename;
                GalleryWorld=Print.World;
            }
        });
        Key(EKeys::C);
        NextStep=Time+1.;
        break;
    case 101:
        if (Kit->CameraPhase()!=int32(FieldKit::Phase::Held)) { Stop(false,TEXT("camera did not equip")); return; }
        Key(EKeys::RightMouseButton);
        NextStep=Time+1.45;
        break;
    case 102:
        if (Kit->CameraPhase()!=int32(FieldKit::Phase::Viewing)) { Stop(false,TEXT("finder unavailable")); return; }
        Key(EKeys::LeftMouseButton);
        break;
    case 103:
        if (Kit->VerifiedPrints==0) return;
        Kit->OnFieldPrint.Remove(GalleryWatch);
        if (Kit->VerifiedPrints!=1 || GalleryLeaf.IsEmpty() || GalleryWorld!=State.World)
        { Stop(false,TEXT("expected one verified local print on current island")); return; }
        NextStep=Time+1.;
        break;
    case 104:
        Key(EKeys::C);
        NextStep=Time+1.25;
        break;
    case 105:
        if (Kit->CameraPhase()!=0 || Kit->HasFieldPreview()) { Stop(false,TEXT("stow the camera")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_GALLERY verified camp photograph, camera stowed"));
        Step=6;
        return;
    case 110:
    {
        const FVector Table=TrialSpot+FVector(95,0,0);
        if (!Apply(Request(K::Table,Table)) || !Apply(Request(K::Frame,Table,12))) return;
        if (State.Pieces.Num()!=8 || State.Pieces.Last().Base!=State.Pieces[6].Id ||
            !H->Store(GalleryData) || GalleryData.Num()!=641)
        { Stop(false,TEXT("freestanding tabletop frame")); return; }
        Expected=State;
        if (!PC->FirstPersonWalk()) PC->ToggleView();
        NextStep=Time+1.;
        break;
    }
    case 111:
    case 112:
    {
        FVector Eye;
        FRotator FrameRotation;
        PC->GetPlayerViewPoint(Eye,FrameRotation);
        const auto Face=Origin+State.Pieces.Last().Point(6,0,21);
        PC->SetControlRotation((Face-Eye).Rotation());
        NextStep=Time+.55;
        break;
    }
    case 113:
        if (!PC->FirstPersonWalk() || !Present(false)) { Stop(false,TEXT("frame not in reach")); return; }
        Shot(TEXT("GalleryEmpty"));
        NextStep=Time+.6;
        break;
    case 114:
        if (!Present(false) || !Guide->ReviewHome(TEXT("Cancel"),GalleryLeaf))
        { Stop(false,TEXT("cancel menu unavailable")); return; }
        break;
    case 115:
        if (!Reviewed()) return;
        NextStep=Time+.65;
        break;
    case 116:
        if (!Present(false)) { Stop(false,TEXT("cancel changed the frame")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_GALLERY cancelled, empty frame and original ledger"));
        Shot(TEXT("GalleryCancelled"));
        Step=124;
        NextStep=Time+.65;
        return;
    case 124:
        if (FScreenshotRequest::IsScreenshotRequested()) { NextStep=Time; return; }
        if (!Present(false) || !Guide->ReviewHome(TEXT("Display"),GalleryLeaf)) { Stop(false,TEXT("display menu unavailable")); return; }
        Step=117;
        return;
    case 117:
        if (!Reviewed()) return;
        NextStep=Time+.75;
        break;
    case 118:
        if (!Present(true)) { Stop(false,TEXT("missing private frame surface")); return; }
        Shot(TEXT("GalleryDisplayed"));
        UE_LOG(LogTemp,Display,TEXT("HOME_GALLERY display registered=1 actor_replication=0 surface_replication=0 unchanged=641"));
        NextStep=Time+.75;
        break;
    case 119:
        Key(EKeys::K);
        NextStep=Time+.65;
        break;
    case 120:
    {
        const auto Rows=PC->WaymarkPage(0,1);
        if (!PC->LocalWalkState().bJourneySucceeded || Rows.Num()!=1 || !Present(true))
        { Stop(false,TEXT("save while framed")); return; }
        auto* Mark=Cast<UWaymark>(UGameplayStatics::LoadGameFromSlot(Rows[0].SlotId,0));
        if (!Mark || Mark->WorldId!=State.World || Mark->Schema!=2 || Mark->HomeData!=GalleryData)
        { Stop(false,TEXT("unexpected mark payload")); return; }
        UE_LOG(LogTemp,Display,TEXT("HOME_GALLERY saved original home bytes=641 crc=%08x"),
            FCrc::MemCrc32(GalleryData.GetData(),GalleryData.Num()-4));
        if (!Guide->ReviewHome(TEXT("Clear"),GalleryLeaf)) { Stop(false,TEXT("clear menu unavailable")); return; }
        break;
    }
    case 121:
        if (!Reviewed()) return;
        NextStep=Time+.75;
        break;
    case 122:
        if (!Present(false) || Kit->VerifiedPrints!=1 || H->NeedsSave())
        { Stop(false,TEXT("clear modified ledger or kept image")); return; }
        Shot(TEXT("GalleryCleared"));
        NextStep=Time+.6;
        break;
    case 123:
        UE_LOG(LogTemp,Display,TEXT("HOME_GALLERY cleared, ledger unchanged, verified prints=1"));
        Stop(true,TEXT("private camp print displayed and cleared"));
        return;
    default: Stop(false,TEXT("unexpected gallery phase")); return;
    }
    ++Step;
    return;
}
