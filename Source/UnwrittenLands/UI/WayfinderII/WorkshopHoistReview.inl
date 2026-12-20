// Inside SWorkshop::ReviewAim, WITH_EDITOR only. Aim and observe. Every
// placement, wire, switch and crank still requires a separate Slate event.
        if (Command.StartsWith(TEXT("BenchHoist")))
        {
            if (Measuring || Pull.Held() || HeldKey.IsValid()) return false;
            const FString Key=Command.Mid(10);
            const auto& View=Host->Read();
            const auto& L=View.Installed;
            if (View.Read.Status!=Bench::Result::Available || View.Overload || View.Overcurrent) return false;
            if (Key==TEXT("Guide"))
            {
                if (Mode!=Tool::Inspect || Guiding) return false;
                Pointer=FVector2D(Extent.X*.5+390.*Unit,64.*Unit);
                return AtPointer().Op==Action::Guide;
            }
            if (Key==TEXT("TrayDrum") || Key==TEXT("TrayLoad") || Key==TEXT("TrayLimit"))
            {
                const auto Wanted=Key==TEXT("TrayDrum") ? Kind::Drum : Key==TEXT("TrayLoad") ? Kind::Load : Kind::Limit;
                if (Mode!=Tool::Inspect || Bar.Cell<=0.) return false;
                for (int I=0;I<Bar.Count;++I) if (Bench::Catalog[I]==Wanted)
                {
                    Pointer=FVector2D(Bar.Left+(I+.5)*Bar.Cell,Bar.Top+.5*Bar.Cell);
                    return AtPointer().Op==Action::Lift;
                }
                return false;
            }
            if (Mode==Tool::Part)
            {
                const auto Raw=Hand.Settings().Raw;
                auto Site=[&](Kind Expected,double X,double Y,double Z){
                    return Guiding && Raw.Type==Expected && FMath::Abs(Raw.Pos.X-X)<.01 &&
                        Jig::WinchGuide(View).Stock==Expected && Aim(FVector(X,Y,Z));
                };
                if (Key==TEXT("Charge")) return Site(Kind::Switch,33,25,232);
                if (Key==TEXT("Pack")) return Site(Kind::Battery,33,65,198);
                if (Key==TEXT("Run")) return Site(Kind::Switch,33,112,215);
                if (Key==TEXT("Motor")) return Site(Kind::Motor,-27,195,142);
                if (Key==TEXT("Upper")) return Site(Kind::Bearing,35,195,142);
                if (Key==TEXT("Lower")) return Site(Kind::Bearing,35,135,142);
                if (Key==TEXT("Input")) return Site(Kind::Shaft,0,195,142);
                if (Key==TEXT("Output")) return Site(Kind::Shaft,0,135,142);
                if (Key==TEXT("Small")) return Raw.Teeth.Count==20 && Site(Kind::Gear,26,195,142);
                if (Key==TEXT("Large")) return Raw.Teeth.Count==40 && Site(Kind::Gear,26,135,142);
                if (Key==TEXT("Drum")) return Raw.BarrelCm==5. && Site(Kind::Drum,-15,135,142);
                if (Key==TEXT("Load")) return Raw.PayloadKg==4. && Site(Kind::Load,-15,130,35);
                if (Key==TEXT("Limit")) return Site(Kind::Limit,33,130,85);
                return false;
            }
            int A=-1,B=-1,D=-1,G=-1,M=-1,R=-1,T=-1,Q=-1,Small=-1,Large=-1;
            for (int I=0;I<L.Count;++I)
            {
                const auto& P=L.Parts[I];
                if (P.Type==Kind::Switch) (P.Pos.Y<75. ? A : D)=I;
                if (P.Type==Kind::Generator) G=I;
                if (P.Type==Kind::Battery) B=I;
                if (P.Type==Kind::Motor) M=I;
                if (P.Type==Kind::Drum) R=I;
                if (P.Type==Kind::Limit) T=I;
                if (P.Type==Kind::Load) Q=I;
                if (P.Type==Kind::Gear && P.Teeth.Count==20) Small=I;
                if (P.Type==Kind::Gear && P.Teeth.Count==40) Large=I;
            }
            if (A<0 || B<0 || G<0) return false;
            if (Key.Len()==2 && (Key[1]=='0' || Key[1]=='1' || Key[1]=='X'))
            {
                const auto Slot=Key[0];
                const int I=Slot=='A' ? A : Slot=='B' ? B : Slot=='D' ? D : Slot=='G' ? G :
                    Slot=='M' ? M : Slot=='T' ? T : Slot=='Q' ? Q : -1;
                if (I<0) return false;
                const auto& P=L.Parts[I];
                const auto Point=Key[1]=='X' ? P.Pos : P.Post(Key[1]=='1' ? 1 : 0);
                return Aim(FVector(Point.X,Point.Y,Point.Z));
            }
            if (Mode!=Tool::Inspect || Hover!=AtPointer()) return false;
            const auto& Pack=L.Parts[B];
            const auto* Cell=Jig::BatteryReading(View,Pack.Id);
            if (!Cell || !Cell->StoredJ || !Cell->BatteryA) return false;
            if (Key==TEXT("Energy"))
            {
                if (Hover.Op!=Action::Pick || Hover.Item!=Pack.Id || Hover.Index>=0 || L.Wires!=3) return false;
                UE_LOG(LogTemp,Display,TEXT("BENCH_STORE pack=%u closed=%d crank=%d joules=%.9f amps=%.9f"),
                    Pack.Id,int(L.Parts[A].Closed),int(View.Turning),*Cell->StoredJ,*Cell->BatteryA);
                return true;
            }
            if (D<0 || M<0 || R<0 || T<0 || Q<0 || Small<0 || Large<0 || View.Turning ||
                L.Parts[A].Closed || !Jig::Compare(L.Parts[Small],L.Parts[Large]).Connected() ||
                !Jig::RopeSeat(L.Parts[R],L.Parts[Q]) || !Jig::LimitSeat(L.Parts[Q],L.Parts[T])) return false;
            const auto& Run=L.Parts[D];
            const auto& Roller=L.Parts[T];
            const auto& Motor=L.Parts[M];
            const auto& Sled=L.Parts[Q];
            if (Key==TEXT("CutFeed") || Key==TEXT("CutLive") || Key==TEXT("CutReturn"))
            {
                if (Run.Closed || !Roller.Pressed) return false;
                for (int I=0;I<L.Wires;++I)
                {
                    const auto& W=L.Cables[I];
                    const bool Wanted=Key==TEXT("CutFeed") ? W.Uses(Run.Id,1) && W.Uses(Roller.Id,0) :
                        Key==TEXT("CutLive") ? W.Uses(Roller.Id,1) && W.Uses(Motor.Id,0) :
                        W.Uses(Motor.Id,1) && W.Uses(Pack.Id,1);
                    if (!Wanted) continue;
                    const auto Trace=Host->TraceLead(View.Seen,W.Id);
                    if (Trace.State.Status!=Bench::Result::Available || Trace.Item!=W.Id) return false;
                    const auto Prior=Pointer;
                    for (int J=1;J+1<int(Trace.PointsCm.size());++J)
                    {
                        const auto P=Trace.PointsCm[J];
                        if (!Aim(FVector(P.X,P.Y,P.Z))) continue;
                        const auto Hit=AtPointer();
                        if (Hit.Op==Action::TraceWire && Hit.Item==W.Id && Hit.Index==1) return true;
                    }
                    Pointer=Prior;
                    return false;
                }
                return false;
            }
            if (Key!=TEXT("Sample") || Hover.Op!=Action::Pick || Hover.Index>=0 ||
                (Hover.Item!=Sled.Id && Hover.Item!=Roller.Id)) return false;
            const auto* Live=Jig::HoistReading(View,Sled.Id);
            if (!Live || !Live->HeightM || !Live->LiftJ || !Live->LineMps || !Live->TensionN) return false;
            auto Joined=[&](int I,int PinI,int J,int PinJ){
                for (int N=0;N<L.Wires;++N)
                    if (L.Cables[N].Uses(L.Parts[I].Id,PinI) && L.Cables[N].Uses(L.Parts[J].Id,PinJ)) return true;
                return false;
            };
            if (!Joined(G,0,A,0) || !Joined(A,1,B,0) || !Joined(B,1,G,1) || !Joined(B,0,D,0)) return false;
            if (!(L.Wires==7 && Joined(D,1,T,0) && Joined(T,1,M,0) && Joined(M,1,B,1)) &&
                !(L.Wires==6 && Joined(D,1,M,1) && Joined(M,0,B,1))) return false;
            UE_LOG(LogTemp,Display,TEXT("BENCH_HOIST binding=%llu ids=%u,%u,%u,%u,%u,%u,%u,%u wires=%d run=%d pressed=%d joules=%.12f height=%.12f speed=%.12f tension=%.12f lift=%.12f spin=%.12f"),
                uint64(View.Seen.Binding),Pack.Id,Motor.Id,Run.Id,L.Parts[Small].Id,L.Parts[Large].Id,
                L.Parts[R].Id,Sled.Id,Roller.Id,L.Wires,int(Run.Closed),int(Roller.Pressed),
                *Cell->StoredJ,*Live->HeightM,*Live->LineMps,*Live->TensionN,*Live->LiftJ,L.Parts[R].Spin);
            return true;
        }
