// Inside the editor-only AWayfinderHUD::ReviewWorkshop. Only read the
// simulation. Ordinary Slate and controller edges perform all mutations.
#include "LoomReview.inl"
    if (Command.StartsWith(TEXT("BenchRoll")))
    {
        const auto* Cmd=FCommandLine::Get();
        if (!FParse::Param(Cmd,TEXT("WorkshopReview")) || !FParse::Param(Cmd,TEXT("BookRoute")) ||
            !FParse::Param(Cmd,TEXT("RenderOffscreen")) || !FParse::Param(Cmd,TEXT("unattended")) ||
            FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty()) return false;
        const FString Op=Command.Mid(9);
        if (Workshop)
        {
            if (!Workshop->HasKeyboardFocus()) return false;
            if (Op==TEXT("Add")) return Tap(EKeys::Insert);
            if (Op==TEXT("Gauge")) return Tap(EKeys::RightBracket);
            if (Op==TEXT("Colour")) return Tap(EKeys::Down);
            if (Op==TEXT("Single")) return Tap(EKeys::One);
            if (Op==TEXT("Bundle")) return Tap(EKeys::Two);
            return false;
        }
        auto* PC=Cast<AHorizonController>(GetOwningPlayerController());
        auto* H=GetWorld() ? GetWorld()->GetSubsystem<UWindwardWorkshop>() : nullptr;
        if (!PC || !H || Menu || !PC->GetCharacter() || PC->GrappleInHand() || H->Active(*PC) ||
            PC->GetNetMode()!=NM_Standalone || !PC->IsLocalController()) return false;
        auto Mouse=[&](bool Down){
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::LeftMouseButton,
                Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        };
        uint64 Id=0,Revision=0;
        int32 Count=0,Number=0,Side=-1;
        double Paid=0.,Slack=0.;
        bool Installed=false;
        auto Read=[&](int32 Index){
            return FFieldDevices::ReadRoll(*PC,Id,Revision,Count,Index,Paid,Slack,Number,Side,Installed);
        };
        if (Op==TEXT("Lost"))
        {
            if (DeviceActive() || DeviceAdjusting() || Read(-1)) return false;
            Mouse(false);
            return !DeviceAdjusting() && !DeviceActive() && !Read(-1);
        }
        if (Op==TEXT("Done")) return !DeviceActive() && !DeviceAdjusting() && Read(-1) && Installed;
        const bool ReadNext=(Op==TEXT("NextDown") || Op==TEXT("NextUp")) && InspectingCable();
        if (!DeviceReady() || (!DeviceActive() && !ReadNext) || !PC->FirstPersonWalk()) return false;
        if (Op==TEXT("DropFocus"))
        {
            const auto Window=Viewport.IsValid() ? Viewport->GetGameViewportWidget() : nullptr;
            if (!Window || !Window->HasKeyboardFocus() || !DeviceAdjusting()) return false;
            FSlateApplication::Get().ClearKeyboardFocus(EFocusCause::Cleared);
            return !Window->HasKeyboardFocus();
        }
        if (Op==TEXT("Tap") || Op==TEXT("Down"))
        {
            if (DeviceAdjusting() || PC->BoundKey(EKeys::LeftMouseButton)!=EKeys::LeftMouseButton) return false;
            Mouse(true);
            if (Op==TEXT("Tap")) Mouse(false);
            return true;
        }
        if (Op==TEXT("Up"))
        {
            if (!DeviceAdjusting()) return false;
            Mouse(false);
            return true;
        }
        if (Op==TEXT("CutDown") || Op==TEXT("CutUp") || Op==TEXT("NextDown") || Op==TEXT("NextUp"))
        {
            const auto K=Op.StartsWith(TEXT("Cut")) ? EKeys::U : EKeys::Right;
            const bool Down=Op.EndsWith(TEXT("Down"));
            const bool IsDown=PC->IsInputKeyDown(K) || (K==EKeys::Right && (ConductorHeld&2));
            if (IsDown==Down) return false;
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(K),
                Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
            return true;
        }
        if (Op==TEXT("Read"))
        {
            if (DeviceAdjusting() || !Read(-1) || !Id || Count<0 || Count>2) return false;
            const auto Spans=Count;
            const auto Before=Revision;
            const auto Identity=Id;
            double First=0.,Free=0.,Second=0.,Other=0.;
            for (int I=0;I<Spans;++I)
            {
                if (!Read(I) || Before!=Revision || Identity!=Id || Spans!=Count) return false;
                if (I==0) {First=Paid;Free=Slack;}
                else {Second=Paid;Other=Slack;}
            }
            UE_LOG(LogTemp,Display,TEXT("BENCH_ROLL id=%llu rev=%llu count=%d installed=%d side=%d core=%d first=%.9f slack=%.9f second=%.9f other=%.9f"),
                Id,Revision,Count,int(Installed),Side,Number,First,Free,Second,Other);
            return true;
        }
        FVector Eye;
        FRotator View;
        PC->GetPlayerViewPoint(Eye,View);
        FVector Target;
        if (Op==TEXT("Start") || Op==TEXT("End"))
        {
            const auto Frame=H->Frame();
            const auto Spot=Frame.TransformPosition(FVector(-340.,Op==TEXT("Start") ? -172. : -84.,0.));
            FCollisionQueryParams Query;
            Query.AddIgnoredActor(PC->GetCharacter());
            FHitResult Hit;
            if (!GetWorld()->LineTraceSingleByChannel(Hit,Spot+FVector(0.,0.,120.),
                Spot-FVector(0.,0.,120.),ECC_Visibility,Query) || Hit.ImpactNormal.Z<.85) return false;
            Target=Hit.ImpactPoint;
        }
        else if (Op==TEXT("Span") || Op==TEXT("Pull") || Op==TEXT("Take"))
        {
            if (!FFieldDevices::RollPoint(*PC,0,6,Target)) return false;
            if (Op==TEXT("Pull") || Op==TEXT("Take"))
            {
                if (!DeviceAdjusting()) return false;
                FVector A,B;
                FVector2D Left,Right,Middle;
                auto Project=[&](FVector P,FVector2D& At){return PC->ProjectWorldLocationToScreen(P,At,true);};
                if (!FFieldDevices::RollPoint(*PC,0,0,A) || !FFieldDevices::RollPoint(*PC,0,12,B) ||
                    !Project(A,Left) || !Project(B,Right) || !Project(Target,Middle)) return false;
                const auto Along=(Right-Left).GetSafeNormal();
                auto Out=FVector2D(-Along.Y,Along.X);
                if (Out.Y<0.) Out=-Out;
                if (FVector2D::DotProduct(Middle-Left,Out)<-.01) Out=-Out;
                if (Op==TEXT("Take")) Out=-Out;
                FVector Ray,Dir;
                if (!PC->DeprojectScreenPositionToWorld(Middle.X+Out.X*18.,Middle.Y+Out.Y*18.,Ray,Dir)) return false;
                Target=Eye+Dir*150.;
            }
        }
        else return false;
        const auto Rotation=(Target-Eye).Rotation();
        if (Rotation.ContainsNaN()) return false;
        PC->SetControlRotation(Rotation);
        return true;
    }
