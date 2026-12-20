// Inside ReviewAim, after the Aim lambda, alongside WorkshopDepthReview.inl.
        if (Command==TEXT("BenchChainA") || Command==TEXT("BenchChainB") || Command==TEXT("BenchChainC"))
        {
            if (Mode!=Tool::Part) return false;
            const auto X=Hand.Settings().Raw.Pos.X;
            const double Y=Command.EndsWith(TEXT("A")) ? -80. : Command.EndsWith(TEXT("B")) ? -40. : 40.;
            return Aim(FVector(X,Y,142.));
        }
        if (Command==TEXT("BenchChainSpin"))
        {
            if (Mode!=Tool::Part || Axis!=Jig::Adjustment::Spin || Pull.Held()) return false;
            const FModifierKeysState Mods(true,false,false,false,false,false,false,false,false);
            const TSet<FKey> Held;
            OnMouseWheel(GetCachedGeometry(),FPointerEvent(0,Pointer,Pointer,Held,EKeys::Invalid,1.f,Mods));
            return true;
        }
        if (Command==TEXT("BenchChainIn") || Command==TEXT("BenchChainOut"))
        {
            const auto Ray=Jig::AimAt(*Owner.Get(),Host->Frame(),Pointer);
            const auto& L=Host->Read().Installed;
            const int I=Command.EndsWith(TEXT("In")) ? 9 : 10;
            return Ray && L.Count==11 && L.Parts[I].Type==Kind::Sprocket &&
                RimPoint(L.Parts[I],Host->Frame(),Ray->Eye,Pointer);
        }
        if (Command==TEXT("BenchChainMesh") || Command==TEXT("BenchChainOn") || Command==TEXT("BenchChainOff"))
        {
            const auto& L=Host->Read().Installed;
            const bool MeshOnly=Command==TEXT("BenchChainMesh");
            const bool Joined=Command==TEXT("BenchChainOn");
            if (L.Count!=(MeshOnly ? 9 : 11) || L.Routes!=int(Joined) || Mode!=Tool::Inspect ||
                L.Parts[6].Type!=Kind::Crank || L.Parts[7].Type!=Kind::Gear || L.Parts[8].Type!=Kind::Gear) return false;
            using Ingenuity::Forge::Compare;
            for (int I=0;I<3;++I)
            {
                const auto& Bearing=L.Parts[I*2];
                const auto& Axle=L.Parts[I*2+1];
                if (Axle.Type!=Kind::Shaft || Bearing.Type!=Kind::Bearing ||
                    !Compare(Axle,Bearing).Connected()) return false;
                const double Y=I==0 ? -80. : I==1 ? -40. : 40.;
                if ((Axle.Pos-Jig::Vec{0.,Y,142.}).Norm()>.06) return false;
            }
            const auto& A=L.Parts[7];
            const auto& B=L.Parts[8];
            const auto Mesh=Compare(A,B);
            if (Mesh.Status!=Ingenuity::Forge::State::Good || Mesh.Ratio!=-1. ||
                FMath::Abs(Mesh.Contact.Overlap-8.)>.01 || !Compare(L.Parts[1],A).Connected() ||
                !Compare(L.Parts[3],B).Connected() || !Compare(L.Parts[1],L.Parts[6]).Connected()) return false;
            if (!MeshOnly)
                for (int I=0;I<2;++I)
                {
                    const auto& Wheel=L.Parts[9+I];
                    if (Wheel.Type!=Kind::Sprocket || FMath::Abs(Wheel.Pos.X+14.)>.015 ||
                        !Compare(L.Parts[3+2*I],Wheel).Connected()) return false;
                }
            if (Joined)
            {
                const auto Path=L.EvaluatePath(L.Paths[0]);
                if (!Path.Valid || !Path.Engaged || Path.Links!=60 || FMath::Abs(Path.Rest-240.)>.01 ||
                    !Bench::LoopOn(L,L.Parts[9].Id) || Bench::LoopOn(L,L.Parts[9].Id)!=Bench::LoopOn(L,L.Parts[10].Id)) return false;
            }
            UE_LOG(LogTemp,Display,TEXT("BENCH_CHAIN parts=%d ratio=%.3f overlap=%.3f joined=%d"),
                int(L.Count),Mesh.Ratio,Mesh.Contact.Overlap,int(Joined));
            return true;
        }
