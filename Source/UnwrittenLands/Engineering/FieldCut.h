#pragma once
// Private to FieldDevices.cpp, after the field spool and before the subsystem.
#include "JumperCut.h"
#include "../Character/ExplorerCutter.h"

namespace FieldCableTool
{
namespace Cut=C::Cutter;
struct Scissors
{
    TWeakObjectPtr<APlayerController> Owner;
    TWeakObjectPtr<ACharacter> Pawn;
    uint64 Binding=0,Painted=0,Section=0;
    int Number=1;
    // Laid jackets support hands-free inspection. This mode cannot split
    // a run, stroke the hand tool or act on direct post jumpers.
    bool InspectOnly=false;
    View Last;
    S::Stamp Layout{},QuotedLayout{};
    Cut::Quote Removal;
#if WITH_EDITOR
    // A review command may run one tick after the last visible meter.
    double MeterOmega=0.;
#endif

    void Stow()
    {
        auto* PC=Owner.Get();
        const bool WasReading=InspectOnly;
        *this={};
        if (PC && !WasReading) ExplorerCutter::Stow(*PC);
    }
    bool Ready(APlayerController& PC) const
    {
        const auto* Host=Cast<AHorizonController>(&PC);
        return Binding && Owner.Get()==&PC && Pawn.IsValid() && Pawn.Get()==PC.GetPawn() &&
            Host && !Host->GrappleInHand() && !Host->IsRefittingReel() &&
            FieldDeviceDetail::Eligible(PC) && (InspectOnly || ExplorerCutter::Ready(PC));
    }
    bool Equip(APlayerController& PC)
    {
        if (Binding || !FieldDeviceDetail::Eligible(PC) || !ExplorerCutter::Equip(PC)) return false;
        Owner=&PC; Pawn=PC.GetCharacter(); Binding=Key(); Painted=GFrameCounter;
        return true;
    }
    struct Hit
    {
        TSharedPtr<Run> Wire;
        C::Grip At{};
        Cut::Interval Measure{};
        bool Inside=false;
        double GapCm=1.e10;
        F::Wire Direct{};
        bool Signal=false;
        uint64 Target() const {return Wire ? Wire->Id : Direct.Id ? (uint64(1)<<61)|Direct.Id : 0;}
    };
    template<class Store>
    Hit Pick(APlayerController& PC,const Store& Spool,const TSharedPtr<FGroundMachine>& Rig) const
    {
        FVector Camera,Dir;
        Hit H;
        if (!PC.GetCharacter() || !GazeInteraction::Centre(PC,Camera,Dir) || !Dir.IsNormalized() || Camera.ContainsNaN()) return H;
        const auto Eye=PC.GetCharacter()->GetPawnViewLocation();
        double Best=1.e10,Nearest=1.e10;
        bool Far=true;
        // The jacket can be read at terminal range. Direct leads and
        // actual cuts still require the original hand reach.
        constexpr double ReadCm=350.;
        auto Closer=[&](P Start,P End,double Radius,const Run* R,int I,int J,C::Grip& Grip)
        {
            const auto A=World(Start)-Camera,D=World(End-Start);
            const auto Face=D-Dir*D.Dot(Dir);
            const double T=Face.SizeSquared()>1.e-12 ?
                FMath::Clamp(-A.Dot(Face)/Face.SizeSquared(),0.,1.) : (D.Dot(Dir)<0. ? 1. : 0.);
            const auto V=A+D*T;
            const double Along=V.Dot(Dir);
            if (!(Along>1.)) return false;
            const double Gap=FMath::Max(0.,(V-Dir*Along).Size()-Radius);
            const double AimCm=R ? FMath::Clamp(Along*.018,1.7,5.) : 1.7;
            if (Gap>AimCm) return false;
            const auto At=Start+(End-Start)*T;
            const double Distance=(World(At)-Eye).Size();
            const bool BeyondHand=!InspectOnly && Distance>185.;
            if ((BeyondHand && !Far) || (BeyondHand==Far && (Gap>Best || (Gap==Best && Along>=Nearest)))) return false;
            if (Distance>(R ? ReadCm : 185.) ||
                !(R ? R->Sight(Camera,World(At)) : Rig->Visible(Camera,World(At)))) return false;
            Far=BeyondHand; Best=Gap; Nearest=Along; Grip={I,J,T,At};
            return true;
        };
        for (const auto& R:Spool.Runs)
        {
            if (!R || !R->Valid() || R->Driver.Get()!=&PC || !R->Closed || R->Editing) continue;
            const auto& Path=R->Route();
            const double Radius=Path.RadiusCm();
            for (int I=0;I<Path.Count;++I)
            {
                const auto& Points=R->Bodies[I].Nodes;
                const auto Centre=(Points.front()+Points.back())*.5;
                if ((World(Centre)-Eye).Size()>ReadCm+Path.LengthCm[I]*.5+Radius) continue;
                for (int J=0;J<C::Path::Links;++J)
                    if (Closer(Points[J],Points[J+1],Radius,R.Get(),I,J,H.At)) H.Wire=R;
            }
        }
        H.GapCm=Best;
        if (H.Wire) H.Inside=Cut::Locate(H.Wire->Route(),H.At,H.Measure);
        if (InspectOnly || !Rig || Rig->Driver.Get()!=&PC || !Rig->Valid() || Rig->Mode!=Phase::Idle) return H;
        const auto& Bench=Rig->Group.Bench;
        const auto& L=Bench.C.Built;
        for (int I=0;I<L.Wires;++I)
        {
            S::Polyline Points;
            bool Signal=false;
            if (!Rig->Art.ReadLead(Bench.C,I,Points,nullptr,&Signal)) continue;
            const auto& W=L.Cables[I];
            const auto Radius=F::Copper::StockFor(W.Stock).RadiusCm();
            if ((Rig->World(Points.front())-Eye).Size()>185.+W.CutCm+Radius) continue;
            C::Grip Picked;
            auto Start=CM(Rig->World(Points.front()));
            for (int J=0;J<F::WireDetail::Lead::Tip-1;++J)
            {
                const auto End=CM(Rig->World(Points[J+1]));
                Closer(Start,End,Radius,nullptr,0,J,Picked);
                Start=End;
            }
            if (Picked.Link<0) continue;
            H={};
            if (!Cut::OnJumper(W,Points,Picked.Link,Picked.Fraction,H.Measure)) return {};
            H.Direct=W; H.Signal=Signal; H.At=Picked; H.Inside=Cut::Interior(W,H.Measure);
        }
        return H;
    }
    static bool Stopped(const TSharedPtr<FGroundMachine>& Rig,const Run& R)
    {
        if (!Rig) return !R.Connected();
        const auto& Group=Rig->Group;
        return Rig->Driver==R.Driver && Rig->Valid() && Rig->Mode==Phase::Idle &&
            (!R.Connected() || R.Ground.Pin()==Rig) &&
            Group.Editing(Group.Bench.View.Seen).Status==S::Result::Available;
    }
    static FString Label(const TSharedPtr<FGroundMachine>& Rig,const C::Tail& T)
    {
        if (!T.PartId) return TEXT("Free");
        if (!Rig) return TEXT("Missing post");
        const auto& L=Rig->Group.Bench.C.Built;
        const int Index=L.Index(T.PartId);
        if (Index<0) return TEXT("Missing post");
        return FString::Printf(TEXT("%s %u / post %d"),UTF8_TO_TCHAR(F::Name(L.Parts[Index].Type)),T.PartId,T.Pin);
    }
    static void Meter(const TSharedPtr<FGroundMachine>& Rig,const Run& R,int N,WayfinderII::FCutterView& Out)
    {
        const auto& E=R.Terminals;
        const auto& A=*E.Read(0,N);
        const auto& B=*E.Read(1,N);
        const auto& Route=R.Route();
        static constexpr const TCHAR* Hues[]={TEXT("Red"),TEXT("Blue"),TEXT("Green"),TEXT("Yellow"),
            TEXT("Black"),TEXT("White"),TEXT("Orange"),TEXT("Violet")};
        Out.Colour=R.Socket.Stud ? (R.Socket.Signal ? TEXT("Red") : TEXT("Blue")) :
            R.Count()==1 ? TEXT("Orange") : Hues[int(E.Stock().Cores[N-1].Color)];
        Out.Number=N; Out.Count=R.Count(); Out.Spans=Route.Count; Out.Clips=Cut::Clips(Route);
        Out.AreaMM2=F::Copper::StockFor(E.Gauge(N)).AreaMM2;
        Out.DiameterMM=20.*Route.RadiusCm();
        Out.EndA=Label(Rig,A); Out.EndB=Label(Rig,B);
        Out.LengthM=.01*E.LengthCm(); Out.SlackM=.01*Cut::Slack(Route);
        Out.Ohms=.01*E.CutCm(N)*F::Copper::OhmsPerM(E.Gauge(N));
        if (!A.PartId || !B.PartId || !Rig) return;
        const auto& Machine=Rig->Group.Bench.C;
        const auto& G=Machine.Network;
        if (!G.Valid || G.Tripped || Machine.Power.Trip || Machine.Power.Overcurrent) return;
        int I=Machine.Built.Wires;
        for (const auto& W:Machine.Cores())
        {
            if (I<0 || I>=F::MaxWires) return;
            if (W.A==A.PartId && W.From==A.Pin && W.B==B.PartId && W.To==B.Pin &&
                W.CutCm==E.CutCm(N) && W.Stock==E.Gauge(N) && G.Metered[I])
            {
                const double Amps=G.LeadAmps[I]*std::abs(Machine.Power.Omega);
                Out.Amps=Amps; Out.DropV=Amps*Out.Ohms; Out.LossW=Amps*Amps*Out.Ohms;
                return;
            }
            ++I;
        }
    }
    static bool DirectReady(const TSharedPtr<FGroundMachine>& Rig,const F::Wire& W,const S::Stamp& Seen)
    {
        if (!Rig || !Rig->Valid() || Rig->Mode!=Phase::Idle ||
            Rig->Group.Editing(Seen).Status!=S::Result::Available) return false;
        const auto& L=Rig->Group.Bench.C.Built;
        for (int I=0;I<L.Wires;++I) if (L.Cables[I]==W) return true;
        return false;
    }
    static const TCHAR* LockedReason(const TSharedPtr<FGroundMachine>& Rig,const WayfinderII::FCutterView& Info)
    {
        if (!Rig || !Rig->Valid()) return TEXT("Check the field rig before editing");
        const auto& Drive=Rig->Group.Bench.C.Power;
        if (Drive.Braking || (Drive.Released && Drive.Turning))
            return TEXT("Wait for the crank to stop");
        if (Drive.Turning)
            return Info.Amps.IsSet() && std::abs(*Info.Amps)>1.e-8 ?
                TEXT("Current flowing. Stow the cutter and brake the crank") :
                TEXT("Crank turning. Stow the cutter and brake the crank");
        if (Drive.Electric || Drive.Omega!=0. || Drive.RotorRadS!=0. || Drive.Debt!=0.)
            return TEXT("Wait for the drive to stop");
        return TEXT("Check the field rig before editing");
    }
    void PaintJumper(const TSharedPtr<FGroundMachine>& Rig,const Hit& H,bool Room)
    {
        auto& V=Last;
        V.Part=TEXT("Post wire");
        const auto& B=Rig->Group.Bench;
        auto& Info=V.Cutter.GetValue();
        const auto& W=H.Direct;
        const auto Read=S::MeasureLeadWith(Rig->Group.Access,B.C,B.Blade,Layout,W.Id,
            [&](int I,S::Polyline& Line,double& Slack)->S::Reply
            {
                if (!Rig->Art.ReadLead(B.C,I,Line,&Slack)) return S::Reject(S::Reason::Stale,"Aim again");
                return {S::Result::Available,S::Reason::None,"Installed"};
            });
        if (Read.Item!=W.Id || Read.Connection!=W)
        {
            V.Cutter.Reset(); Removal.Clear(); V.Reason=TEXT("Aim again at the post wire"); return;
        }
        V.Revision=Layout.Revision;
        Info.Count=Info.Number=Info.Spans=1;
        Info.Colour=H.Signal ? TEXT("Red") : TEXT("Blue");
        Info.EndA=Label(Rig,{W.A,W.From});
        Info.EndB=Label(Rig,{W.B,W.To});
        Info.AreaMM2=Read.AreaMM2; Info.DiameterMM=Read.DiameterMM;
        Info.LengthM=.01*Read.CutCm; Info.SlackM=.01*Read.SlackCm; Info.Ohms=Read.Ohms;
        Info.FromM=.01*H.Measure.PaidCm; Info.ToM=.01*H.Measure.RestCm;
        if (Read.Amps && Read.DropV && Read.LossW && !B.C.Power.Trip && !B.C.Network.Tripped)
        {Info.Amps=*Read.Amps; Info.DropV=*Read.DropV; Info.LossW=*Read.LossW;}
#if WITH_EDITOR
        MeterOmega=B.C.Power.Omega;
#endif
        Info.CanDelete=DirectReady(Rig,W,Layout);
        if (!Info.CanDelete || QuotedLayout!=Layout ||
            !Removal.Current(Binding,GFrameCounter,{V.Subject,V.Revision},W.CutCm,0)) Removal.Clear();
        Info.Confirming=Removal.Binding!=0;
        if (!Info.CanDelete) V.Reason=LockedReason(Rig,Info);
        else if (Info.Confirming) V.Reason=TEXT("Confirm removal or keep this wire");
        else if (!H.Inside) V.Reason=TEXT("Move the cutter away from the post");
        else if (!Room) V.Reason=TEXT("Make room for both pieces first");
        else Run::Allow(V,TEXT("Cut here"));
    }
    template<class Store>
    View Paint(APlayerController& PC,const Store& Spool,const TSharedPtr<FGroundMachine>& Rig)
    {
        if (Last.Ticket && Painted==GFrameCounter) return Last;
        Last={}; Painted=GFrameCounter;
        auto& V=Last;
        V.Binding=Binding; V.Ticket=Key(); V.Phase=Phase::Wire; V.Pin=-5; V.Relevant=true;
        V.Part=TEXT("Wire cutter"); V.Reason=TEXT("Aim at a wire between posts or a laid wire or cable");
        const auto H=Pick(PC,Spool,Rig);
        if (!H.Target() || (InspectOnly && Spool.Hovered && Spool.Hovered->BankGap<=H.GapCm))
        {
            Removal.Clear(); Section=0;
            if (InspectOnly) V={};
            return V;
        }
        if (H.Target()!=Section) {Removal.Clear(); Section=H.Target(); Number=1;}
        V.Subject=Section; V.AimCm=World(H.At.At);
        V.Cutter.Emplace();
        Layout=Rig ? Rig->Group.Bench.View.Seen : S::Stamp{};
        if (H.Direct.Id) {PaintJumper(Rig,H,PairFits(Spool));return V;}
        const auto& R=*H.Wire;
        V.Revision=R.Terminals.Seen().Revision;
        V.Part=R.Count()==1 ? TEXT("Wire") : TEXT("Cable");
        auto& Info=V.Cutter.GetValue();
        Meter(Rig,R,Number,Info);
        const auto& Nodes=R.Bodies[H.At.Span].Nodes;
        const FVector Eye=PC.GetCharacter()->GetPawnViewLocation();
        const bool InReach=FVector::DistSquared(Eye,V.AimCm)<=185.*185.;
        // Trace only the two short neighbours of the picked link. Mark
        // the physical strand through blades, never a hidden remote end.
        FVector Camera,Direction;
        if (R.Ray(Camera,Direction))
        {
            for (int I=0;I<2;++I)
            {
                const auto Offset=(World(Nodes[H.At.Link+I])-V.AimCm).GetClampedToMaxSize(18.);
                if (Offset.SizeSquared()>1. && R.Sight(Camera,V.AimCm+Offset))
                    Info.Highlight[I]=Offset;
            }
        }
        if (H.Inside)
        {
            Info.FromM=H.Measure.PaidCm*.01; Info.ToM=H.Measure.RestCm*.01;
        }
        else if (H.At.Span==0 && H.At.Link<C::Path::Links/2) Info.ToM=Info.LengthM;
        else Info.FromM=Info.LengthM;
        Info.CanDelete=Stopped(Rig,R) && (InspectOnly || InReach);
        if (!Info.CanDelete || Layout!=QuotedLayout || !Removal.Current(Binding,GFrameCounter,R.Terminals))
            Removal.Clear();
        Info.Confirming=Removal.Binding!=0;
        if (InspectOnly)
        {
            V.Pin=-6;
            V.Reason.Reset();
            V.Phase=Info.Confirming ? Phase::Wire : Phase::Idle;
            if (!Info.CanDelete) V.Reason=LockedReason(Rig,Info);
            return V;
        }
        if (!InReach) V.Reason=TEXT("Step closer or crouch to reach the wire");
        else if (!Info.CanDelete) V.Reason=LockedReason(Rig,Info);
        else if (Info.Confirming) V.Reason=TEXT("Confirm removal or keep this section");
        else if (!H.Inside) V.Reason=TEXT("Move the cutter away from the end");
        else if (R.Route().Pins[H.At.Span].Hanging || R.Route().Pins[H.At.Span+1].Hanging)
            V.Reason=TEXT("This loose tail needs a support. Delete removes its section");
        else if (Spool.Runs.Num()>=16) V.Reason=TEXT("Remove a section before cutting again");
        else Run::Allow(V,TEXT("Cut here"));
        return V;
    }

    // The released ends need real resting places. A drop can stop on a
    // measured ground support or at full extension below a retained clip.
    // No new clamp is created by cutting in midair.
    static bool Rest(const Run& Old,P At,const C::Pivot& Fixed,double Paid,Contact& Seat,C::Pivot& Tip,
                     int Side=0)
    {
        if (Fixed.Hanging) return false;
        const double Radius=Old.Route().RadiusCm();
        const auto Toward=Fixed.At-At;
        const double Extent=Toward.Size();
        if (Extent<=2.*Radius) return false;
        const auto Back=Toward*(1./Extent);
        for (double Fraction:{.0,.125,.25,.5,.75})
        {
            // Move inwards just enough to leave the other fresh end
            // visible. Never stretch across an unmeasured hole.
            const double In=std::max({Extent-Paid+.03,Fraction*Extent,std::min(1.4+Radius,.3*Extent)});
            if (In>=Extent-2.*Radius) continue;
            const auto Here=World(At+Back*In);
            FHitResult H;
            if (!Old.Hit(Here+FVector::UpVector*Radius,Here-FVector::UpVector*(Paid+Radius+1.),H) ||
                !H.GetComponent() || H.ImpactNormal.Z<.70711 || !H.ImpactNormal.IsNormalized()) continue;
            auto* Body=H.GetComponent();
            if (!Body->IsRegistered() || Body==Old.Land->WildwoodCarrier() ||
                (!Cast<UGenesisTerrain>(Body) && Body->GetOwner()!=Old.Land.Get() &&
                (Body->Mobility!=EComponentMobility::Static || Cast<APawn>(Body->GetOwner())))) continue;
            Contact Candidate;
            Candidate.Shape=Body; Candidate.Item=H.Item; Candidate.Pose=Body->GetComponentTransform();
            Candidate.Seat={{Key(),Old.Id,CM(H.ImpactPoint)},CM(H.ImpactNormal),false};
            C::Pivot Next;
            if (!C::Seat(Candidate.Seat,Radius,Next) || Next.Clip ||
                (Next.At-Fixed.At).Size()>Paid || (Next.At-Fixed.At).Size()<=2.*Radius) continue;
            if (!Old.Clear(At,Next.At,Radius))
            {
                if (Fixed.Stud || Fixed.Clip) continue;
                // A short released end may pull up over a small crown.
                // All three sweeps must clear, including the return to bed.
                const P Up{0.,0.,std::min({In*.5,2.*Radius+1.,Paid*.12})};
                if (!Old.Clear(At,At+Up,Radius) || !Old.Clear(At+Up,Next.At+Up,Radius) ||
                    !Old.Clear(Next.At+Up,Next.At,Radius)) continue;
            }
            if (!Fixed.Stud && !Fixed.Clip)
            {
                C::Path Leg;
                Leg.Stock=Old.Route().Stock; Leg.Count=1;
                Leg.Pins[Side]=Fixed; Leg.Pins[1-Side]=Next;
                Leg.LengthCm[0]=Paid;
                // Do not accept the first reachable point until the full
                // released leg fits over the floor on its own paid stock.
                if (!Old.BedSpan(Leg,0,Run::Pay::Severed,&Candidate)) continue;
            }
            Seat=Candidate; Tip=Next;
            return true;
        }
        if (!Fixed.Clip) return false;
        const auto Down=Fixed.At-P{0.,0.,Paid};
        if (!Old.Clear(Fixed.At,Down,Radius)) return false;
        Tip={{{Key(),0,Down},{0.,0.,1.},false},Down,false,true};
        return true;
    }

    static bool Stage(APlayerController& PC,const TSharedPtr<FGroundMachine>& Rig,const Run& Old,
        Run& New,C::Path Piece,const Contact& Fresh,int Side)
    {
        if (!New.Open(PC)) return false;
        New.Editing=false; New.Ground=Rig; New.FirstCore=Old.FirstCore;
        for (int I=0;I<=Piece.Count;++I)
        {
            const auto& Point=Piece.Pins[I];
            if (Point.Stud) {New.Socket=Point;continue;}
            if (Point.Hanging) continue;
            const auto Id=Point.Hit.Mount.Id;
            const auto* From=Fresh.Seat.Mount.Id==Id ? &Fresh : Old.Find(Id);
            if (!From) return false;
            New.Anchors[I]=*From;
        }
        const int Span=Side ? 0 : Piece.Count-1;
        if (Fresh.Seat.Mount.Id && !New.BedSpan(Piece,Span,Run::Pay::Severed)) return false;
        if (!Piece.Check(New) || !New.Install(New.Id,Piece)) return false;
        for (int N=1;N<=Old.Count();++N)
        {
            // The jacket may clear a rock that still occludes a stripped
            // lead. Check every new finger against the actual scene.
            C::Art::Trace Fan{};
            if (!Piece.Socket() && !C::Art::FreshEnd(Piece,1-Side,N,Fan)) return false;
            const double R=F::Copper::StockFor(New.Terminals.Gauge(N)).RadiusCm();
            if (!Piece.Socket()) for (int I=1;I<=5;++I) if (!New.Clear(Fan[I-1],Fan[I],R)) return false;
            const auto* Tail=Old.Terminals.Read(Side,N);
            if (!Tail) return false;
            if (Tail->PartId && !Piece.Pins[Side ? Piece.Count : 0].Stud)
            {
                if (!Rig || !New.Terminals.Set(New.Terminals.Seen(),Rig->Group.Bench.C.Built,
                    Side,N,Tail->PartId,Tail->Pin,New)) return false;
                const auto* Retained=New.Terminals.Read(Side,N);
                if (Retained->Post!=Tail->Post || std::abs(Retained->LengthCm-Tail->LengthCm)>1.e-6)
                    return false;
            }
        }
        // An unaffected span keeps its specific motion even if its index
        // changes. Only the severed span starts from the new resting shape.
        for (int I=0;I<Piece.Count;++I)
        {
            const int Before=Side ? Old.Route().Count-Piece.Count+I : I;
            if (Old.Route().Pins[Before]==Piece.Pins[I] && Old.Route().Pins[Before+1]==Piece.Pins[I+1] &&
                Old.Route().LengthCm[Before]==Piece.LengthCm[I])
            {
                New.Bodies[I]=Old.Bodies[Before];
                const auto& Live=New.Bodies[I].Nodes;
                for (int J=1;J<=Piece.Links;++J)
                    if (!New.Clear(Live[J-1],Live[J],Piece.RadiusCm())) return false;
            }
            else if (!Piece.Seed(I,New.Bodies[I])) return false;
        }
        return New.Model.Draw(New.Actor->GetRootComponent(),New.Finish.Get(),Piece,New.Bodies,&New.Terminals);
    }

    template<class Store>
    bool Replace(APlayerController& PC,Store& Spool,const TSharedPtr<FGroundMachine>& Rig,
        const Hit& H,bool Remove)
    {
        auto& Old=*H.Wire;
        const int Slot=Spool.Runs.Find(H.Wire);
        // Send just checked the original supports on this thread. Recheck
        // after staging the replacement, immediately before publication.
        if ((InspectOnly && !Remove) || Slot==INDEX_NONE || !Stopped(Rig,Old)) return false;
        TSharedPtr<Run> Left,Right;
        if (!Remove)
        {
            if (!H.Inside || Spool.Runs.Num()>=16) return false;
            const auto& P0=Old.Route();
            Left=MakeShared<Run>(P0.Stock); Right=MakeShared<Run>(P0.Stock);
            Contact Ends[2];
            C::Path A,B;
            auto Settle=[&](int Side,P Here,const C::Pivot& Hold,double Cm,C::Pivot& Tip)
            {
                return Rest(Old,Here,Hold,Cm,Ends[Side],Tip,Side);
            };
            int Spans=0;
            for (const auto& R:Spool.Runs) Spans+=R->Route().Count;
            if (!Cut::Divide(P0,H.At,Left->Id,Right->Id,Settle,A,B) ||
                Spans-P0.Count+A.Count+B.Count>6*C::Path::Max ||
                (A.Pins[A.Count].At-B.Pins[0].At).Size()<2.*P0.RadiusCm()+.5 ||
                !Stage(PC,Rig,Old,*Left,A,Ends[0],0) || !Stage(PC,Rig,Old,*Right,B,Ends[1],1))
            {
                Left->Destroy(); Right->Destroy();
                return false;
            }
        }
        // Publish once. The graph is never rebuilt with one side installed.
        // Keep the old owner and all clips alive until the graph accepts.
        const bool Current=Ready(PC) && Stopped(Rig,Old) && Old.Anchored() &&
            (!Rig || Layout==Rig->Group.Bench.View.Seen) && Spool.Runs.IsValidIndex(Slot) &&
            Spool.Runs[Slot]==H.Wire;
        if (Current)
        {
            Spool.Runs.RemoveAt(Slot);
            if (!Remove)
            {
                Spool.Runs.Insert(Left,Slot);
                Spool.Runs.Insert(Right,Slot+1);
            }
            if (!Rig || Spool.Apply(*Rig))
            {
                Spool.Hovered.Reset();
                Old.Destroy();
                if (!Remove) ExplorerCutter::Stroke(PC,World(H.At.At));
                return true;
            }
            if (!Remove) Spool.Runs.RemoveAt(Slot,2);
            Spool.Runs.Insert(H.Wire,Slot);
        }
        if (Left) Left->Destroy();
        if (Right) Right->Destroy();
        return false;
    }
    static bool StagePost(APlayerController& PC,const TSharedPtr<FGroundMachine>& Rig,
        const Hit& H,int Side,Run& New)
    {
        const auto& L=Rig->Group.Bench.C.Built;
        const int Slot=L.Index(Side ? H.Direct.B : H.Direct.A);
        if (Slot<0 || !New.Open(PC)) return false;
        New.Editing=false; New.Ground=Rig;
        const auto& Body=L.Parts[Slot];
        const auto Point=CM(Rig->World(Body.Post(Side ? H.Direct.To : H.Direct.From)));
        const auto Face=CM(Rig->Base.TransformVectorNoScale(World({-1.,0.,0.})));
        C::Path Piece;
        if (!Cut::Remainder(H.Direct,H.Measure,Side,H.Signal,New.Id,Rig->Group.Access.Binding,Point,Face,Piece))
            return false;
        New.Socket=Piece.Pins[Side];
        if (!New.CurrentStud(New.Socket)) return false;
        auto& End=Piece.Pins[1-Side];
        const double Paid=Piece.LengthCm[0],R=Piece.RadiusCm();
        const auto Down=New.Socket.At-P{0.,0.,Paid};
        if (New.Clear(New.Socket.At,Down,R))
            End={{{Key(),0,Down},{0.,0.,1.},false},Down,false,true};
        else
        {
            // For a long offcut use a real fresh seat in front of this
            // stand. Refuse if there is no clear, supported configuration.
            bool Found=false;
            for (double Reach:{.9,.65,.45,.25})
            {
                const auto Here=New.Socket.At+Face*(Paid*Reach);
                Contact Foot;
                if (!Rest(New,Here,New.Socket,Paid,Foot,End)) continue;
                New.Anchors[1-Side]=Foot;
                if (Piece.Check(New)) {Found=true;break;}
            }
            if (!Found) return false;
        }
        return Piece.Check(New) && New.Install(New.Id,Piece) &&
            New.Terminals.Check(New.Terminals.Seen(),L,New) && New.Refit(Piece);
    }
    template<class Store>
    static bool PairFits(const Store& Spool)
    {
        if (Spool.Runs.Num()>14) return false;
        int N=2;
        for (const auto& R:Spool.Runs) N+=R->Route().Count;
        return N<=6*C::Path::Max;
    }
    template<class Store>
    Answer SendJumper(APlayerController& PC,Store& Spool,const TSharedPtr<FGroundMachine>& Rig,
        const View& Seen,const Hit& H,Action Cmd)
    {
        const auto& W=H.Direct;
        const C::Stamp Mark{Seen.Subject,Seen.Revision};
        if (!Rig || Rig->Driver.Get()!=&PC || H.Target()!=Seen.Subject || Seen.Revision!=Layout.Revision ||
            !Seen.Cutter->CanDelete || !DirectReady(Rig,W,Layout) ||
            Seen.Cutter->LengthM!=W.CutCm*.01 || Seen.Cutter->Clips)
        {Removal.Clear();return Denied(TEXT("Stop the field rig and aim again"));}
        if (Cmd==Action::DeleteSection && !Seen.Cutter->Confirming)
        {
            QuotedLayout=Layout;
            Removal.Arm(Binding,GFrameCounter,Mark,W.CutCm,0);
            return {true,TEXT("Check the length before removing")};
        }
        const bool Remove=Cmd==Action::ConfirmDelete;
        const bool Confirmed=Remove && Seen.Cutter->Confirming && QuotedLayout==Layout &&
            Removal.Current(Binding,GFrameCounter,Mark,W.CutCm,0);
        const bool Split=Cmd==Action::Use && !Removal.Binding && Seen.Allowed && H.Inside &&
            Seen.AimCm.Equals(World(H.At.At),1.) && std::abs(Seen.Cutter->FromM*100.-H.Measure.PaidCm)<=1.;
        Removal.Clear();
        if (!Confirmed && !Split) return Denied(TEXT("Aim again at the post wire"));
        TSharedPtr<Run> A,B;
        auto Abort=[&]()
        {
            if (A) A->Destroy();
            if (B) B->Destroy();
            return Denied(TEXT("Wire changed or no clear drop for both ends"));
        };
        if (Split)
        {
            if (!PairFits(Spool)) return Denied(TEXT("Make room for both pieces first"));
            Spool.Runs.Reserve(Spool.Runs.Num()+2);
            A=MakeShared<Run>(W.Stock); B=MakeShared<Run>(W.Stock);
            if (!StagePost(PC,Rig,H,0,*A) || !StagePost(PC,Rig,H,1,*B) ||
                !A->Anchored() || !B->Anchored() ||
                (A->Route().Pins[1].At-B->Route().Pins[0].At).Size()<2.*A->Route().RadiusCm()+.5) return Abort();
        }
        // Both new pieces are electrically open. Existing routed cores keep
        // their identities. Cut is the only graph write and last fallible step.
        if (!Ready(PC) || Rig->Driver.Get()!=&PC || !DirectReady(Rig,W,Layout) ||
            Rig->Group.Cut(Layout,W.Id).Status!=S::Result::Committed) return Abort();
        Spool.Hovered.Reset();
        Section=0; Number=1;
        if (Split)
        {
            Spool.Runs.Add(A); Spool.Runs.Add(B);
            ExplorerCutter::Stroke(PC,World(H.At.At));
        }
        return {true,Remove ? TEXT("Post wire removed") : TEXT("Cut. Each post retains its wire")};
    }
    template<class Store>
    Answer Send(APlayerController& PC,Store& Spool,const TSharedPtr<FGroundMachine>& Rig,
        const View& Seen,Action KeyIn)
    {
        if (InspectOnly && (Seen.Pin!=-6 || (KeyIn!=Action::Previous && KeyIn!=Action::Next &&
            KeyIn!=Action::DeleteSection && KeyIn!=Action::ConfirmDelete && KeyIn!=Action::KeepSection)))
            return Denied(TEXT("Use the cutter to split a section"));
        const bool Match=Ready(PC) && GFrameCounter-Painted<=1 && Seen.Binding==Binding &&
            FieldDeviceDetail::Same(Seen,Last) && Seen.Cutter.IsSet() && Last.Cutter.IsSet() &&
            Seen.Cutter->Confirming==Last.Cutter->Confirming && Seen.Cutter->Number==Number &&
            Seen.Cutter->CanDelete==Last.Cutter->CanDelete && Seen.Cutter->LengthM==Last.Cutter->LengthM &&
            Seen.Cutter->Clips==Last.Cutter->Clips;
        Last={};
        if (KeyIn==Action::KeepSection && Match) {Removal.Clear();return {true,TEXT("Section kept")};}
        const auto H=Match ? Pick(PC,Spool,Rig) : Hit{};
        if (H.Direct.Id) return SendJumper(PC,Spool,Rig,Seen,H,KeyIn);
        const auto& R=H.Wire;
        if (!R || (!InspectOnly && FVector::DistSquared(PC.GetCharacter()->GetPawnViewLocation(),World(H.At.At))>185.*185.) ||
            !R->Anchored() || R->Id!=Seen.Subject || R->Terminals.Seen().Revision!=Seen.Revision)
        {Removal.Clear();return Denied(TEXT("Aim again at this section"));}
        if (KeyIn==Action::Next || KeyIn==Action::Previous)
        {
            Removal.Clear();
            Number=1+(Number-1+(KeyIn==Action::Next ? 1 : R->Count()-1))%R->Count();
            return {true,TEXT("Conductor selected")};
        }
        if (!Stopped(Rig,*R) || !Seen.Cutter->CanDelete || Layout!=(Rig ? Rig->Group.Bench.View.Seen : S::Stamp{}))
        {Removal.Clear();return Denied(TEXT("Stop the rig and check the section again"));}
        if (KeyIn==Action::DeleteSection && !Seen.Cutter->Confirming)
        {
            Removal.Arm(Binding,GFrameCounter,R->Terminals);
            QuotedLayout=Layout;
            return {true,TEXT("Check the length before removing")};
        }
        const bool Remove=KeyIn==Action::ConfirmDelete;
        if (Remove)
        {
            if (!Seen.Cutter->Confirming || QuotedLayout!=Layout ||
                !Removal.Spend(Binding,GFrameCounter,R->Terminals))
            {Removal.Clear();return Denied(TEXT("Confirm the current section first"));}
        }
        else if (KeyIn!=Action::Use || !Seen.Allowed || !H.Inside || Removal.Binding ||
            !Seen.AimCm.Equals(World(H.At.At),1.) ||
            std::abs(Seen.Cutter->FromM*100.-H.Measure.PaidCm)>1.)
        {Removal.Clear();return Denied(TEXT("Aim again at the cut point"));}
        if (!Replace(PC,Spool,Rig,H,Remove))
            return Denied(Remove ? TEXT("Section changed") : TEXT("No clear resting place for both ends"));
        Section=0; Number=1;
        return {true,Remove ? TEXT("Section removed") : TEXT("Cut. Both new ends are open")};
    }
};
}
