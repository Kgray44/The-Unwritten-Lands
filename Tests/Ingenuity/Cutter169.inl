// Include inside AWayfinderHUD::ReviewWorkshop beside CableSectionReview.inl
// in editor Development only. Gameplay owns every key and LMB edge.
    if (Command.StartsWith(TEXT("BenchSnip")))
    {
        const auto* Flags=FCommandLine::Get();
        if (!FParse::Param(Flags,TEXT("WorkshopReview")) || !FParse::Param(Flags,TEXT("BookRoute")) ||
            !FParse::Param(Flags,TEXT("RenderOffscreen")) || !FParse::Param(Flags,TEXT("unattended")) ||
            FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty()) return false;
        auto* PC=Cast<AHorizonController>(GetOwningPlayerController());
        auto* Host=GetWorld() ? GetWorld()->GetSubsystem<UWindwardWorkshop>() : nullptr;
        if (!PC || !Host || Workshop || Menu || PC->GrappleInHand() || !PC->GetCharacter() ||
            PC->GetNetMode()!=NM_Standalone || !PC->IsLocalController() || Host->Active(*PC) ||
            !PC->FirstPersonWalk() || !DeviceReady()) return false;
        const auto Op=Command.Mid(9);
        auto Edge=[&](FKey Code,bool Down)
        {
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(Code,
                Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        };
        if (Op==TEXT("Low")) return !DeviceActive() && PC->GetCharacter()->bIsCrouched;
        if (Op==TEXT("Off")) return !FFieldDevices::CutterHeld(*PC) && !DeviceActive();
        if (Op==TEXT("On")) return FFieldDevices::CutterHeld(*PC) && CutterActive();
        if (Op==TEXT("Tap"))
        {
            if (!CutterActive() || PC->BoundKey(EKeys::LeftMouseButton)!=EKeys::LeftMouseButton) return false;
            Edge(EKeys::LeftMouseButton,true);
            Edge(EKeys::LeftMouseButton,false);
            return true;
        }
        if (Op.EndsWith(TEXT("Down")) || Op.EndsWith(TEXT("Up")))
        {
            const bool Down=Op.EndsWith(TEXT("Down"));
            const auto Name=Op.LeftChop(Down ? 4 : 2);
            const auto Code=Name==TEXT("Shift") ? EKeys::LeftShift : Name==TEXT("Eight") ?
                PC->BoundKey(EKeys::Eight) : Name==TEXT("Delete") ? EKeys::Delete : Name==TEXT("Yes") ?
                EKeys::Enter : Name==TEXT("Keep") ? EKeys::BackSpace : Name==TEXT("Crouch") ? PC->BoundKey(EKeys::C) : EKeys::Invalid;
            if (!Code.IsValid() || PC->IsInputKeyDown(Code)==Down) return false;
            Edge(Code,Down);
            return true;
        }
        FVector Eye,Target;
        FRotator View;
        PC->GetPlayerViewPoint(Eye,View);
        if (Op==TEXT("LiveRead")) return CutterActive() && FFieldDevices::InspectLoad(*PC,nullptr);
        if (Op==TEXT("Empty")) return !DeviceActive() && !InspectingCable() && FFieldDevices::InspectCuts(*PC,-3,Target,true);
        if (Op==TEXT("ReadFree")) return InspectingCable() && FFieldDevices::InspectCuts(*PC,-1,Target,true);
        if (Op==TEXT("Middle"))
        {
            if (!FFieldDevices::InspectCuts(*PC,0,Target,true)) return false;
        }
        else if (Op==TEXT("LiveAim"))
        {
            if (!CutterActive() || !FFieldDevices::InspectLoad(*PC,&Target)) return false;
        }
        else if (Op==TEXT("Start") || Op==TEXT("Finish"))
        {
            const auto Spot=Host->Frame().TransformPosition(FVector(-244.,Op==TEXT("Start") ? -172. : -84.,0.));
            FCollisionQueryParams Filter;
            Filter.AddIgnoredActor(PC->GetCharacter());
            FHitResult Hit;
            const FVector Rise(0.,0.,120.);
            if (!GetWorld()->LineTraceSingleByChannel(Hit,Spot+Rise,Spot-Rise,ECC_Visibility,Filter) ||
                Hit.ImpactNormal.Z<.85) return false;
            Target=Hit.ImpactPoint;
        }
        else
        {
            const int I=Op==TEXT("Read") ? -1 : Op==TEXT("First") ? 0 :
                Op==TEXT("Second") ? 1 : Op==TEXT("Jumper") ? -2 : -3;
            if (I==-3 || !CutterActive() || !FFieldDevices::InspectCuts(*PC,I,Target)) return false;
            if (I==-1) return true;
        }
        const auto Face=(Target-Eye).Rotation();
        if (Face.ContainsNaN() || (Target-Eye).Size()<1.) return false;
        PC->SetControlRotation(Face);
        return true;
    }
