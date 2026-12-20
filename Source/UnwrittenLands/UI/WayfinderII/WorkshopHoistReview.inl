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
                if (Key==TEXT("Bed")) return Site(Kind::Limit,33,152,35);
                if (Key==TEXT("RiseBack")) return Site(Kind::Switch,33,145,215);
                // Place only the down feed before leaving the board. Both limit
                // switches and the lead must be fitted later through field Use.
                if (Key==TEXT("WalkFeed"))
                    return Guiding && Raw.Type==Kind::Switch && FMath::Abs(Raw.Pos.X-33.)<.01 &&
                        L.Wires==3 && !Jig::BedFitted(L) && Aim(FVector(33.,165.,245.));
                if (Key==TEXT("FallFeed")) return Site(Kind::Switch,33,165,245);
                if (Key==TEXT("FallBack")) return Site(Kind::Switch,33,205,215);
                return false;
            }
            int Foot=-1,RiseBack=-1,FallFeed=-1,FallBack=-1;
            int A=-1,B=-1,D=-1,G=-1,M=-1,R=-1,T=-1,Q=-1,Small=-1,Large=-1;
            for (int I=0;I<L.Count;++I)
            {
                const auto& P=L.Parts[I];
                if (P.Type==Kind::Switch)
                {
                    if (P.Pos.Y<75.) A=I;
                    else if (FMath::Abs(P.Pos.Y-145.)<=5.) RiseBack=I;
                    else if (FMath::Abs(P.Pos.Y-165.)<=5.) FallFeed=I;
                    else if (FMath::Abs(P.Pos.Y-205.)<=5.) FallBack=I;
                    else D=I;
                }
                if (P.Type==Kind::Generator) G=I;
                if (P.Type==Kind::Battery) B=I;
                if (P.Type==Kind::Motor) M=I;
                if (P.Type==Kind::Drum) R=I;
                if (P.Type==Kind::Limit) (P.BedRoller() ? Foot : T)=I;
                if (P.Type==Kind::Load) Q=I;
                if (P.Type==Kind::Gear && P.Teeth.Count==20) Small=I;
                if (P.Type==Kind::Gear && P.Teeth.Count==40) Large=I;
            }
            if (A<0 || B<0 || G<0) return false;
            if (Key.Len()==2 && (Key[1]=='0' || Key[1]=='1' || Key[1]=='X'))
            {
                const auto Slot=Key[0];
                const int I=Slot=='A' ? A : Slot=='B' ? B : Slot=='D' ? D : Slot=='G' ? G :
                    Slot=='M' ? M : Slot=='T' ? T : Slot=='Q' ? Q : Slot=='U' ? D :
                    Slot=='V' ? RiseBack : Slot=='F' ? Foot : Slot=='J' ? FallFeed : Slot=='K' ? FallBack : -1;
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
            if (Key==TEXT("WalkRead"))
            {
                if (D>=0 || M<0 || R<0 || T<0 || Q<0 || Foot<0 || FallFeed<0 || View.Turning ||
                    L.Parts[A].Closed || L.Parts[FallFeed].Closed || L.Wires!=4 ||
                    !Jig::RopeSeat(L.Parts[R],L.Parts[Q]) || !Jig::LimitSeat(L.Parts[Q],L.Parts[T]) ||
                    !Jig::BedSeat(L.Parts[Q],L.Parts[Foot]) || !L.Parts[Foot].BedRoller() ||
                    !L.Parts[Foot].Pressed || L.Parts[T].Pressed) return false;
                const auto* LoadNow=Jig::HoistReading(View,L.Parts[Q].Id);
                if (!LoadNow || !LoadNow->HeightM || *LoadNow->HeightM!=0. ||
                    !LoadNow->LineMps || *LoadNow->LineMps!=0.) return false;
                for (int I=0;I<L.Wires;++I)
                {
                    const auto& Cable=L.Cables[I];
                    if (!Cable.Id || !Cable.Uses(L.Parts[FallFeed].Id,1) || !Cable.Uses(L.Parts[Foot].Id,0)) continue;
                    UE_LOG(LogTemp,Display,TEXT("BENCH_WALK_FIT pack=%u upper=%u bed=%u feed=%u lead=%u joules=%.9f"),
                        Pack.Id,L.Parts[T].Id,L.Parts[Foot].Id,L.Parts[FallFeed].Id,Cable.Id,*Cell->StoredJ);
                    return true;
                }
                return false;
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
            const bool Dual=Key==TEXT("Dual");
            if ((!Dual && Key!=TEXT("Sample")) || Hover.Op!=Action::Pick || Hover.Index>=0 ||
                (Hover.Item!=Sled.Id && Hover.Item!=Roller.Id)) return false;
            const auto* Live=Jig::HoistReading(View,Sled.Id);
            if (!Live || !Live->HeightM || !Live->LiftJ || !Live->LineMps || !Live->TensionN) return false;
            auto Joined=[&](int I,int PinI,int J,int PinJ){
                for (int N=0;N<L.Wires;++N)
                    if (L.Cables[N].Uses(L.Parts[I].Id,PinI) && L.Cables[N].Uses(L.Parts[J].Id,PinJ)) return true;
                return false;
            };
            if (!Joined(G,0,A,0) || !Joined(A,1,B,0) || !Joined(B,1,G,1) || !Joined(B,0,D,0)) return false;
            if (Dual)
            {
                if (Foot<0 || RiseBack<0 || FallFeed<0 || FallBack<0 || L.Wires!=13 ||
                    !Jig::BedSeat(Sled,L.Parts[Foot]) || !L.Parts[Foot].BedRoller() ||
                    !Joined(D,1,T,0) || !Joined(T,1,M,0) || !Joined(M,1,RiseBack,1) ||
                    !Joined(RiseBack,0,B,1) || !Joined(B,0,FallFeed,0) || !Joined(FallFeed,1,Foot,0) ||
                    !Joined(Foot,1,M,1) || !Joined(M,0,FallBack,1) || !Joined(FallBack,0,B,1) ||
                    Sled.PayloadKg!=4. || L.Parts[R].BarrelCm!=5.) return false;
                Jig::ReturnPath Path;
                Jig::TwoStops(View,Path);
                if (!Path.Complete || Path.Switch[0]!=Run.Id || Path.Switch[1]!=L.Parts[RiseBack].Id ||
                    Path.Switch[2]!=L.Parts[FallFeed].Id || Path.Switch[3]!=L.Parts[FallBack].Id) return false;
                UE_LOG(LogTemp,Display,TEXT("BENCH_DUAL binding=%llu ids=%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u wires=%d u=%d v=%d d=%d r=%d top=%d bed=%d joules=%.12f amps=%.12f height=%.12f speed=%.12f tension=%.12f lift=%.12f spin=%.12f"),
                    uint64(View.Seen.Binding),Pack.Id,Motor.Id,Run.Id,L.Parts[Small].Id,L.Parts[Large].Id,
                    L.Parts[R].Id,Sled.Id,Roller.Id,L.Parts[Foot].Id,L.Parts[RiseBack].Id,
                    L.Parts[FallFeed].Id,L.Parts[FallBack].Id,L.Parts[A].Id,L.Parts[G].Id,L.Wires,
                    int(Run.Closed),int(L.Parts[RiseBack].Closed),int(L.Parts[FallFeed].Closed),
                    int(L.Parts[FallBack].Closed),int(Roller.Pressed),int(L.Parts[Foot].Pressed),
                    *Cell->StoredJ,*Cell->BatteryA,*Live->HeightM,*Live->LineMps,*Live->TensionN,*Live->LiftJ,L.Parts[R].Spin);
                return true;
            }
            if (!(L.Wires==7 && Joined(D,1,T,0) && Joined(T,1,M,0) && Joined(M,1,B,1)) &&
                !(L.Wires==6 && Joined(D,1,M,1) && Joined(M,0,B,1))) return false;
            UE_LOG(LogTemp,Display,TEXT("BENCH_HOIST binding=%llu ids=%u,%u,%u,%u,%u,%u,%u,%u wires=%d run=%d pressed=%d joules=%.12f height=%.12f speed=%.12f tension=%.12f lift=%.12f spin=%.12f"),
                uint64(View.Seen.Binding),Pack.Id,Motor.Id,Run.Id,L.Parts[Small].Id,L.Parts[Large].Id,
                L.Parts[R].Id,Sled.Id,Roller.Id,L.Wires,int(Run.Closed),int(Roller.Pressed),
                *Cell->StoredJ,*Live->HeightM,*Live->LineMps,*Live->TensionN,*Live->LiftJ,L.Parts[R].Spin);
            return true;
        }
