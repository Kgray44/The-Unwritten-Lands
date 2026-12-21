// Inside the Development editor BookRoute. Aim through the player camera.
// No construction, wiring, simulation or tool state is written by this probe.
    if (Command.StartsWith(TEXT("BenchLoom")))
    {
        const auto* Cmd=FCommandLine::Get();
        if (!FParse::Param(Cmd,TEXT("WorkshopReview")) || !FParse::Param(Cmd,TEXT("BookRoute")) ||
            !FParse::Param(Cmd,TEXT("RenderOffscreen")) || !FParse::Param(Cmd,TEXT("unattended")) ||
            FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty()) return false;
        auto* PC=Cast<AHorizonController>(GetOwningPlayerController());
        auto* H=GetWorld() ? GetWorld()->GetSubsystem<UWindwardWorkshop>() : nullptr;
        if (!PC || !H || Workshop || Menu || !PC->GetCharacter() || PC->GrappleInHand() || H->Active(*PC) ||
            PC->GetNetMode()!=NM_Standalone || !PC->IsLocalController() || !PC->FirstPersonWalk() ||
            !DeviceReady() || DeviceAdjusting()) return false;
        const FString Op=Command.Mid(9);
        if (Op==TEXT("Preview")) return DeviceActive() && FFieldDevices::GroundPreview(*PC,false);
        if (Op==TEXT("Cancelled")) return !DeviceActive() && FFieldDevices::GroundPreview(*PC,true);
        if (Op==TEXT("StockDown") || Op==TEXT("StockUp"))
        {
            const bool Down=Op==TEXT("StockDown");
            if ((Down && DeviceActive()) || PC->IsInputKeyDown(EKeys::Eight)==Down) return false;
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(EKeys::Eight),
                Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
            return true;
        }
        FVector Eye;
        FRotator View;
        PC->GetPlayerViewPoint(Eye,View);
        auto Aim=[&](FVector Point){
            const auto Face=(Point-Eye).Rotation();
            if (Face.ContainsNaN() || FVector::DistSquared(Point,Eye)<1.) return false;
            PC->SetControlRotation(Face);
            return true;
        };
        auto GroundAt=[&](FVector Spot){
            FCollisionQueryParams Query;
            Query.AddIgnoredActor(PC->GetCharacter());
            FHitResult Hit;
            const FVector Up(0.,0.,100.);
            return GetWorld()->LineTraceSingleByChannel(Hit,Spot+Up,Spot-Up,ECC_Visibility,Query) &&
                Hit.ImpactNormal.Z>.85 && Aim(Hit.ImpactPoint);
        };
        // Turn away from the board before picking the first stand; that view
        // fixes the base yaw. All other positions follow the installed sole.
        if (Op==TEXT("Back")) return Aim(Eye-H->Frame().TransformVectorNoScale(FVector(200.,0.,0.)));
        if (Op==TEXT("Distant"))
        {
            const FVector Spot=H->Frame().TransformPosition(FVector(-2220.,-78.,0.));
            const FVector Up(0.,0.,1100.);
            FHitResult Hit;
            return GetWorld()->LineTraceSingleByChannel(Hit,Spot+Up,Spot-Up,ECC_Visibility) &&
                Hit.ImpactNormal.Z>.85 && Aim(Hit.ImpactPoint);
        }
        if (Op==TEXT("First")) return GroundAt(H->Frame().TransformPosition(FVector(-326.,-78.,0.)));
        using EFixture=Ingenuity::Forge::Kind;
        FVector Body,A,B;
        FTransform Pose;
        uint32 Crank=0,Gen=0,Knife=0,Light=0;
        auto FindPart=[&](EFixture Kind,uint32& Id){
            return FFieldDevices::FieldPart(*PC,Kind,Id,Body,A,B,Pose);
        };
        if (!FindPart(EFixture::Crank,Crank)) return false;
        if (Op==TEXT("Handle")) return Aim(Body);
        if (Op==TEXT("Dynamo")) return GroundAt(Pose.TransformPosition(FVector(0.,-10.,0.)));
        if (Op==TEXT("Blade")) return GroundAt(Pose.TransformPosition(FVector(15.,58.,0.)));
        if (Op==TEXT("Light")) return GroundAt(Pose.TransformPosition(FVector(-20.,128.,0.)));
        if (Op==TEXT("Near") || Op==TEXT("Far"))
            return GroundAt(Pose.TransformPosition(FVector(-75.,Op==TEXT("Near") ? 36. : 150.,0.)));
        if (!FindPart(EFixture::Generator,Gen)) return false;
        if (Op==TEXT("G0") || Op==TEXT("G1")) return Aim(Op==TEXT("G0") ? A : B);
        if (!FindPart(EFixture::Switch,Knife)) return false;
        if (Op==TEXT("S0") || Op==TEXT("S1")) return Aim(Op==TEXT("S0") ? A : B);
        if (Op==TEXT("Toggle")) return Aim(Body);
        if (!FindPart(EFixture::Lamp,Light)) return false;
        if (Op==TEXT("L0") || Op==TEXT("L1")) return Aim(Op==TEXT("L0") ? A : B);
        if (Op==TEXT("Lamp")) return Aim(Body);
        if (Op==TEXT("A1") || Op==TEXT("B1") || Op==TEXT("A2") || Op==TEXT("B2"))
        {
            FVector Tip;
            return DeviceActive() && FFieldDevices::RollTip(*PC,Op[0]=='B',Op[1]-'0',Tip) && Aim(Tip);
        }
        if (Op!=TEXT("Read")) return false;
        FFieldDevices::FCircuit T{};
        if (!FFieldDevices::ReadCircuit(*PC,T) || T.Cores!=2) return false;
        UE_LOG(LogTemp,Display,TEXT("BENCH_CIRCUIT id=%llu rev=%llu crank=%u gen=%u blade=%u lamp=%u editing=%d wires=%d complete=%d live=%d closed=%d turning=%d trip=%d watts=%.12g omega=%.12g lead=%.12g balance=%.12g"),
            T.Id,T.Revision,Crank,Gen,Knife,Light,int(DeviceActive()),T.Wires,T.Complete,T.Energized,
            int(T.Closed),int(T.Turning),int(T.Trip),T.LampW,T.Omega,T.LeadOhms,T.BalanceJ);
        for (int I=0;I<T.Cores;++I)
            UE_LOG(LogTemp,Display,TEXT("BENCH_CORE n=%d a=%u ap=%d b=%u bp=%d measured=%d amps=%.12g ohms=%.12g"),
                I+1,T.Part[0][I],T.Pin[0][I],T.Part[1][I],T.Pin[1][I],int(T.Metered[I]),T.Amps[I],T.Ohms[I]);
        return true;
    }
