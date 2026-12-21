#pragma once
// Private to FieldDevices.cpp, after the field spool and before the subsystem.
#include "CableCut.h"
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
    View Last;
    S::Stamp Layout{},QuotedLayout{};
    Cut::Quote Removal;

    void Stow()
    {
        auto* PC=Owner.Get();
        *this={};
        if (PC) ExplorerCutter::Stow(*PC);
    }
    bool Ready(APlayerController& PC) const
    {
        const auto* Host=Cast<AHorizonController>(&PC);
        return Binding && Owner.Get()==&PC && Pawn.IsValid() && Pawn.Get()==PC.GetPawn() &&
            Host && !Host->GrappleInHand() && !Host->IsRefittingReel() &&
            FieldDeviceDetail::Eligible(PC) && ExplorerCutter::Ready(PC);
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
    };
    template<class Store>
    static Hit Pick(APlayerController& PC,const Store& Spool)
    {
        FVector Camera,Dir;
        Hit H;
        if (!GazeInteraction::Centre(PC,Camera,Dir) || !Dir.IsNormalized() || Camera.ContainsNaN()) return H;
        const auto Eye=PC.GetCharacter()->GetPawnViewLocation();
        double Best=1.e10,Nearest=1.e10;
        for (const auto& R:Spool.Runs)
        {
            if (!R || !R->Valid() || R->Driver.Get()!=&PC || !R->Closed || R->Editing) continue;
            const auto& Path=R->Route();
            const double Radius=Path.RadiusCm();
            for (int I=0;I<Path.Count;++I)
            {
                const auto& Points=R->Bodies[I].Nodes;
                const auto Centre=(Points.front()+Points.back())*.5;
                if ((World(Centre)-Eye).Size()>185.+Path.LengthCm[I]*.5+Radius) continue;
                // Test real links against the optical ray in world cm.
                // Choose the front jacket for overlapping physical hits.
                for (int J=0;J<C::Path::Links;++J)
                {
                    const auto A=World(Points[J])-Camera,D=World(Points[J+1]-Points[J]);
                    const auto Face=D-Dir*D.Dot(Dir);
                    const double T=Face.SizeSquared()>1.e-12 ?
                        FMath::Clamp(-A.Dot(Face)/Face.SizeSquared(),0.,1.) : (D.Dot(Dir)<0. ? 1. : 0.);
                    const auto V=A+D*T;
                    const double Along=V.Dot(Dir);
                    if (!(Along>1.)) continue;
                    const double Gap=FMath::Max(0.,(V-Dir*Along).Size()-Radius);
                    if (Gap>1.7 || Gap>Best || (Gap==Best && Along>=Nearest)) continue;
                    const auto At=Points[J]+(Points[J+1]-Points[J])*T;
                    if ((World(At)-Eye).Size()>185. || !R->Sight(Camera,World(At))) continue;
                    Best=Gap; Nearest=Along; H.Wire=R; H.At={I,J,T,At};
                }
            }
        }
        if (H.Wire) H.Inside=Cut::Locate(H.Wire->Route(),H.At,H.Measure);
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
        Out.Colour=R.Count()==1 ? TEXT("Orange") : Hues[int(E.Stock().Cores[N-1].Color)];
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
    template<class Store>
    View Paint(APlayerController& PC,const Store& Spool,const TSharedPtr<FGroundMachine>& Rig)
    {
        if (Last.Ticket && Painted==GFrameCounter) return Last;
        Last={}; Painted=GFrameCounter;
        auto& V=Last;
        V.Binding=Binding; V.Ticket=Key(); V.Phase=Phase::Wire; V.Pin=-5; V.Relevant=true;
        V.Part=TEXT("Wire cutter"); V.Reason=TEXT("Aim at a nearby laid wire or cable");
        const auto H=Pick(PC,Spool);
        if (!H.Wire) {Removal.Clear(); Section=0; return V;}
        const auto& R=*H.Wire;
        if (R.Id!=Section) {Removal.Clear(); Section=R.Id; Number=1;}
        V.Subject=R.Id; V.Revision=R.Terminals.Seen().Revision; V.AimCm=World(H.At.At);
        V.Part=R.Count()==1 ? TEXT("Wire") : TEXT("Cable");
        V.Cutter.Emplace();
        auto& Info=V.Cutter.GetValue();
        Layout=Rig ? Rig->Group.Bench.View.Seen : S::Stamp{};
        Meter(Rig,R,Number,Info);
        if (H.Inside)
        {
            Info.FromM=H.Measure.PaidCm*.01; Info.ToM=H.Measure.RestCm*.01;
        }
        else if (H.At.Span==0 && H.At.Link<C::Path::Links/2) Info.ToM=Info.LengthM;
        else Info.FromM=Info.LengthM;
        Info.CanDelete=Stopped(Rig,R);
        if (!Info.CanDelete || Layout!=QuotedLayout || !Removal.Current(Binding,GFrameCounter,R.Terminals))
            Removal.Clear();
        Info.Confirming=Removal.Binding!=0;
        if (!Info.CanDelete) V.Reason=TEXT("Stop the field rig first");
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
    static bool Rest(const Run& Old,P At,const C::Pivot& Fixed,double Paid,Contact& Seat,C::Pivot& Tip)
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
                (Next.At-Fixed.At).Size()>Paid || (Next.At-Fixed.At).Size()<=2.*Radius ||
                !Old.Clear(At,Next.At,Radius)) continue;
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
        Run& New,const C::Path& Piece,const Contact& Fresh,int Side)
    {
        if (!New.Open(PC)) return false;
        New.Editing=false; New.Ground=Rig; New.FirstCore=Old.FirstCore;
        for (int I=0;I<=Piece.Count;++I)
        {
            const auto& Point=Piece.Pins[I];
            if (Point.Hanging) continue;
            const auto Id=Point.Hit.Mount.Id;
            const auto* From=Fresh.Seat.Mount.Id==Id ? &Fresh : Old.Find(Id);
            if (!From) return false;
            New.Anchors[I]=*From;
        }
        if (!Piece.Check(New) || !New.Install(New.Id,Piece)) return false;
        for (int N=1;N<=Old.Count();++N)
        {
            // The jacket may clear a rock that still occludes a stripped
            // lead. Check every new finger against the actual scene.
            C::Art::Trace Fan{};
            if (!C::Art::FreshEnd(Piece,1-Side,N,Fan)) return false;
            const double R=F::Copper::StockFor(New.Terminals.Gauge(N)).RadiusCm();
            for (int I=1;I<=5;++I) if (!New.Clear(Fan[I-1],Fan[I],R)) return false;
            const auto* Tail=Old.Terminals.Read(Side,N);
            if (!Tail) return false;
            if (Tail->PartId)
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
                Old.Route().LengthCm[Before]==Piece.LengthCm[I]) New.Bodies[I]=Old.Bodies[Before];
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
        if (Slot==INDEX_NONE || !Stopped(Rig,Old)) return false;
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
                return Rest(Old,Here,Hold,Cm,Ends[Side],Tip);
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
    template<class Store>
    Answer Send(APlayerController& PC,Store& Spool,const TSharedPtr<FGroundMachine>& Rig,
        const View& Seen,Action KeyIn)
    {
        const bool Match=Ready(PC) && GFrameCounter-Painted<=1 && Seen.Binding==Binding &&
            FieldDeviceDetail::Same(Seen,Last) && Seen.Cutter.IsSet() && Last.Cutter.IsSet() &&
            Seen.Cutter->Confirming==Last.Cutter->Confirming && Seen.Cutter->Number==Number &&
            Seen.Cutter->CanDelete==Last.Cutter->CanDelete && Seen.Cutter->LengthM==Last.Cutter->LengthM &&
            Seen.Cutter->Clips==Last.Cutter->Clips;
        Last={};
        if (KeyIn==Action::KeepSection && Match) {Removal.Clear();return {true,TEXT("Section kept")};}
        const auto H=Match ? Pick(PC,Spool) : Hit{};
        const auto& R=H.Wire;
        if (!R || !R->Anchored() || R->Id!=Seen.Subject || R->Terminals.Seen().Revision!=Seen.Revision)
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
