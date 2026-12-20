// Include inside SWorkshop::ReviewAim after the Aim lambda, editor review only.
        if (Command==TEXT("BenchStockGear") || Command==TEXT("BenchStockSprocket") ||
            Command==TEXT("BenchStockPulley"))
        {
            if (Mode!=Tool::Inspect || Bar.Cell<=0.) return false;
            const Kind Wanted=Command.EndsWith(TEXT("Gear")) ? Kind::Gear :
                Command.EndsWith(TEXT("Pulley")) ? Kind::Pulley : Kind::Sprocket;
            for (int I=0;I<Jig::TrayLayout::Count;++I) if (Bench::Catalog[I]==Wanted)
            {
                Pointer=FVector2D(Bar.Left+(I+.5)*Bar.Cell,Bar.Top+.5*Bar.Cell);
                return true;
            }
            return false;
        }
        if (Command==TEXT("BenchDepthAxis") || Command==TEXT("BenchDepthFree") ||
            Command==TEXT("BenchDepthOther"))
        {
            const double Y=Command.EndsWith(TEXT("Free")) ? -110. : Command.EndsWith(TEXT("Other")) ? 30. : 120.;
            return Aim(FVector(0.,Y,140.));
        }
        if (Command==TEXT("BenchDragAxis"))
        {
            if (!Pull.Held() || !HasMouseCapture()) return false;
            FVector2D End;
            if (!Owner->GetOwningPlayerController()->ProjectWorldLocationToScreen(
                Host->Frame().TransformPosition(FVector(0.,120.,140.)),End,true)) return false;
            TSet<FKey> Held;
            Held.Add(EKeys::LeftMouseButton);
            OnMouseMove(GetCachedGeometry(),FPointerEvent(0,End,Pointer,Held,EKeys::Invalid,0.f,FModifierKeysState()));
            return Pull.Dragging();
        }
        if (Command==TEXT("BenchAltFront") || Command==TEXT("BenchAltRear") || Command==TEXT("BenchFineFront"))
        {
            if (Mode!=Tool::Part || !Pull.Dragging() || Pull.Released() || !HasMouseCapture()) return false;
            TSet<FKey> Held;
            Held.Add(EKeys::LeftMouseButton);
            const bool Fine=Command==TEXT("BenchFineFront");
            const FModifierKeysState Mods(Fine,false,false,false,true,false,false,false,false);
            OnMouseWheel(GetCachedGeometry(),FPointerEvent(0,Pointer,Pointer,Held,EKeys::Invalid,Command==TEXT("BenchAltRear") ? 1.f : -1.f,Mods));
            return Pull.Dragging();
        }
        if (Command==TEXT("BenchBlockedDepth"))
        {
            const auto* Fit=Hand.Show(Host->Read(),*Host.Get());
            if (Mode!=Tool::Part || !Pull.Dragging() || !Fit) return false;
            UE_LOG(LogTemp,Display,TEXT("BENCH_BLOCK raw=%.3f shown=%d token=%d reason=%s"),
                Hand.Settings().Raw.Pos.X,int(Shown.Sequence!=0),int(Fit->Key.Sequence!=0),UTF8_TO_TCHAR(Fit->State.Detail));
            return !Shown.Sequence && !Fit->Key.Sequence && Fit->State.Status==Bench::Result::Rejected;
        }
        if (Command==TEXT("BenchDepthRead"))
        {
            if (Mode!=Tool::Part) return false;
            const auto* Fit=Hand.Show(Host->Read(),*Host.Get());
            if (!Fit) return false;
            const auto* P=Fit->Ghost ? &*Fit->Ghost : nullptr;
            const bool Valid=P && Shown.Sequence && Fit->Key==Shown && Fit->State.Status==Bench::Result::Preview;
            UE_LOG(LogTemp,Display,TEXT("BENCH_DEPTH raw=%.3f ghost=%d x=%.3f shown=%d drag=%d count=%d"),
                Hand.Settings().Raw.Pos.X,int(P!=nullptr),P ? P->Pos.X : 0.,int(Valid),int(Pull.Dragging()),
                int(Host->Read().Installed.Count));
            return Valid || !Shown.Sequence;
        }
        if (Command==TEXT("BenchStackRead"))
        {
            const auto& L=Host->Read().Installed;
            const auto* Camera=Owner->GetOwningPlayerController()->GetViewTarget();
            if (Mode!=Tool::Inspect || Pull.Held() || !Camera || L.Count<3 || L.Count>5 ||
                L.Parts[0].Type!=Kind::Shaft || L.Parts[1].Type!=Kind::Gear || L.Parts[2].Type!=Kind::Sprocket) return false;
            const auto& A=L.Parts[0];
            const auto& B=L.Parts[1];
            const auto& C=L.Parts[2];
            using Ingenuity::Forge::Compare;
            const auto Eye=Host->Frame().InverseTransformPosition(Camera->GetActorLocation());
            UE_LOG(LogTemp,Display,TEXT("BENCH_STACK count=%d gear=%.3f sprocket=%.3f eye=%.3f,%.3f,%.3f"),
                int(L.Count),B.Pos.X,C.Pos.X,Eye.X,Eye.Y,Eye.Z);
            UE_LOG(LogTemp,Display,TEXT("BENCH_AXLE xyz=%.5f,%.5f,%.5f length=%.5f gear=%d sprocket=%d"),
                A.Pos.X,A.Pos.Y,A.Pos.Z,A.Length,int(Compare(A,B).Connected()),int(Compare(A,C).Connected()));
            return (A.Pos-Jig::Vec{0.,120.,140.}).Norm()<.15 && FMath::Abs(A.Length-80.)<.01 &&
                Compare(A,B).Connected() && Compare(A,C).Connected() &&
                (L.Count<4 || (L.Parts[3].Type==Kind::Pulley && !Compare(A,L.Parts[3]).Connected())) &&
                (L.Count<5 || L.Parts[4].Type==Kind::Gear);
        }
