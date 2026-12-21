#pragma once

#include "Spatial.h"

// Game-thread commands. The world host supplies a fresh Grant and gates
// reach and ownership. The existing Composer remains the sole drive.
namespace Ingenuity::Forge::Spatial
{
enum class Operation { Starter, Undo, Remove, Crank, Switch, Redo };

struct Workbench
{
    Composer C;
    Knife Blade;
    Editor Edits;
    Proposal Previewed;
    Snapshot View;
    bool Dirty=true;

    void Refresh(Grant G)
    {
        View=Observe(G,C,Blade);
        Dirty=true;
    }
    void Release()
    {
        if (C.Power.Turning) C.Power.Released=true;
        ClearDraft();
        Refresh({});
    }
    void ClearDraft()
    {
        if (Previewed.Key.Sequence) Edits.Cancel(Previewed.Key);
        Previewed={};
        Dirty=true;
    }
    Proposal Preview(Grant G,Stamp Seen,const Request& Q)
    {
        Previewed=Edits.Preview(G,C,Blade,Seen,Q);
        Dirty=true;
        return Previewed;
    }
    Reply Cancel(Token Key)
    {
        const auto Answer=Edits.Cancel(Key);
        if (Answer.Status==Result::Cancelled) {Previewed={};Dirty=true;}
        return Answer;
    }
    Reply Submit(Grant G,Token Key)
    {
        const auto Answer=Edits.Commit(G,C,Blade,Key);
        if (Previewed.Key==Key) {Previewed={};Dirty=true;}
        if (Answer.Status==Result::Committed) Refresh(G);
        return Answer;
    }

    // Edit one existing cut. Keep the same endpoints and wire identity.
    // The creative bench supplies the requested material explicitly.
    Reply CheckLead(Grant G,Stamp Seen,Id Item,int Steps,Layout& Next,bool Resize=false) const
    {
        const auto Gate=Detail::Check(G,C,Blade,true);
        if (Gate.Status!=Result::Available) return Gate;
        if (Seen!=Detail::Mark(G,C)) return Reject(Reason::Stale,"Workshop changed. Inspect again");
        if (Previewed.Key.Sequence || Previewed.Ghost)
            return {Result::Pending,Reason::Busy,"Finish positioning the part"};
        if (Steps!=-1 && Steps!=1) return Reject(Reason::BadGeometry,
            Resize ? "Change one size at a time" : "Use a five centimetre increment");
        Next=C.Built;
        for (int I=0;I<Next.Wires;++I)
        {
            auto& W=Next.Cables[I];
            if (W.Id!=Item) continue;
            if (Resize)
            {
                const int Size=int(W.Stock)+Steps;
                if (Size<0) return Reject(Reason::Limit,"Already the thinnest wire");
                if (Size>int(Copper::Grade::Heavy)) return Reject(Reason::Limit,"Already the thickest wire");
                W.Stock=static_cast<Copper::Grade>(Size);
            }
            else W.CutCm+=5.*Steps;
            if (W.CutCm<=0.) return Reject(Reason::Slack,"Not enough slack to remove 5 cm");
            if (W.CutCm>1000.) return Reject(Reason::Limit,"At the 10 m bench cut limit");
            WireDetail::Lead Line;
            if (!Line.Set(Next.Parts[Next.Index(W.A)],Next.Parts[Next.Index(W.B)],W))
                return Reject(Reason::Slack,"Not enough slack to remove 5 cm");
            for (int J=Line.First;J<=Line.Last;++J)
            {
                const auto& P=Line.Path[J];
                if (P.Z<3.+Line.JacketCm || P.Z>277.-Line.JacketCm ||
                    std::abs(P.Y)>245.-Line.JacketCm || P.X< -98. || P.X>40.)
                    return Reject(Reason::Clearance,"Lead would leave the board");
            }
            if (!Next.WireClear(W)) return Reject(Reason::Clearance,"Lead would hit a part or belt");
            if (!GuidedWinch::FitsTravel(Next)) return Reject(Reason::Clearance,"Clear the lifting path");
            if (Resize) return {Result::Available,Reason::None,Steps>0 ? "Fit thicker copper" : "Fit thinner copper"};
            return {Result::Available,Reason::None,Steps>0 ? "Add 5 cm of wire" : "Shorten by 5 cm"};
        }
        return Reject(Reason::UnknownPart,"Lead no longer installed");
    }
    Reply AdjustLead(Grant G,Stamp Seen,Id Item,int Steps,bool Resize=false)
    {
        Layout Next;
        const auto Allowed=CheckLead(G,Seen,Item,Steps,Next,Resize);
        if (Allowed.Status!=Result::Available) return Allowed;
        C.Change(Next,C.Active);
        ClearDraft();
        Refresh(G);
        if (Resize) return {Result::Committed,Reason::None,Steps>0 ? "Fitted thicker copper" : "Fitted thinner copper"};
        return {Result::Committed,Reason::None,Steps>0 ? "Added 5 cm" : "Removed 5 cm"};
    }

    // This optional, undoable set uses the same physical mounting and
    // belt checks as individual placements. It installs no lamp or leads.
    static bool Starter(Layout& L)
    {
        if (L.Count || L.Routes || L.Wires || L.Next>0xfffffff0u) return false;
        auto Fit=[&](Kind K,double Y,int Teeth=20)
        {
            auto P=Make(K,Teeth);
            P.Pos.Y=Y;
            P.Pos.Z=142.;
            return L.Put(P);
        };
        if (!Fit(Kind::Bearing,-85.) || !Fit(Kind::Shaft,-85.) || !Fit(Kind::Crank,-85.)) return false;
        const Id First=L.Next;
        if (!Fit(Kind::Pulley,-85.) || !Fit(Kind::Pulley,-5.,40) ||
            !Fit(Kind::Bearing,-5.) || !Fit(Kind::Shaft,-5.) || !Fit(Kind::Generator,-5.)) return false;
        // Store finite work behind the drive pulley, so the light can
        // fade as the mechanism runs down when the hand lets go.
        auto Wheel=Make(Kind::Flywheel);
        Wheel.Pos={17.,-85.,142.};
        if (!L.Put(Wheel)) return false;
        Train Test;
        return L.Fit({0,2,{First,First+1}}) && Test.Build(L);
    }

    Reply Can(Grant G,Stamp Seen,Operation Op,Id Item=0) const
    {
        const bool RunningControl=Op==Operation::Crank || Op==Operation::Switch;
        const auto Gate=Detail::Check(G,C,Blade,!RunningControl);
        if (Gate.Status!=Result::Available) return Gate;
        if (G.Mode!=Access::Edit) return {Result::Unavailable,Reason::ReadOnly,"Inspection only"};
        if (C.WaterClock) return {Result::Pending,Reason::Busy,"Isolate the wheel before changing drives"};
        if (Seen!=Detail::Mark(G,C)) return Reject(Reason::Stale,"Workshop changed. Inspect again");
        if (Blade.Pending || C.Holding || C.Lead.A || C.Draft.Count || Previewed.Key.Sequence)
            return {Result::Pending,Reason::Busy,"Finish or cancel the current action"};
        if (C.Revision==std::numeric_limits<Id>::max()) return Reject(Reason::Limit,"Revision exhausted");
        const auto& L=C.Built;
        if (C.Power.HeightM>0. && !RunningControl)
        {
            if (Op==Operation::Remove)
                for (int I=0;I<L.Wires;++I) if (L.Cables[I].Id==Item) return Gate;
            return Reject(Reason::Busy,"Lower the load before changing the mechanism");
        }
        if ((Op==Operation::Remove && C.Power.StoredJ>0. && Item==C.Power.CellId) ||
            (Op==Operation::Undo && C.Past>0 && !C.Power.Keeps(C.Undo[C.Past-1])) ||
            (Op==Operation::Redo && C.Future>0 && !C.Power.Keeps(C.Redo[C.Future-1])))
            return Reject(Reason::Busy,"Discharge the battery before removal");
        if (Op==Operation::Starter)
            return L.Count ? Reject(Reason::Busy,"Starter needs an empty bench") : Gate;
        if (Op==Operation::Undo)
            return C.Past>0 ? Gate : Reject(Reason::Unchanged,"No earlier edit");
        if (Op==Operation::Redo)
            return C.Future>0 ? Gate : Reject(Reason::Unchanged,"No edit to redo");
        if (Op==Operation::Crank)
        {
            if (C.Power.Braking) return {Result::Pending,Reason::Moving,"Brake settling"};
            if (!C.Power.Turning && !C.Network.Valid) return Reject(Reason::BadGeometry,C.Network.Why);
            if (C.Network.Root<0) return Reject(Reason::BadGeometry,"Fit a hand crank");
            return Gate;
        }
        const int At=L.Index(Item);
        if (Op==Operation::Switch)
        {
            if (At<0 || L.Parts[At].Type!=Kind::Switch || !WireDetail::Accessible(L.Parts[At]))
                return Reject(Reason::BadPost,"Choose a seated switch");
            return Gate;
        }
        if (Op!=Operation::Remove || !Item) return Reject(Reason::UnknownPart,"Select an installed part");
        // Layout::Remove already unplugs the part's leads and unroutes
        // every incident belt or chain in the same Composer change.
        if (At>=0) return Gate;
        for (int I=0;I<L.Wires;++I) if (L.Cables[I].Id==Item) return Gate;
        for (int I=0;I<L.Routes;++I) if (L.Paths[I].Id==Item) return Gate;
        return Reject(Reason::UnknownPart,"Part no longer installed");
    }
    Reply Act(Grant G,Stamp Seen,Operation Op,Id Item=0)
    {
        const auto Allowed=Can(G,Seen,Op,Item);
        if (Allowed.Status!=Result::Available) return Allowed;
        const char* Note="Fitted";
        if (Op==Operation::Starter)
        {
            auto Next=C.Built;
            if (!Starter(Next)) return Reject(Reason::BadGeometry,"Drive cannot be fitted");
            C.Change(Next,Next.Count-2);
            Note="Fit a switch and a lamp or motor, then connect their posts";
        }
        else if (Op==Operation::Undo || Op==Operation::Redo)
        {
            C.History(Op==Operation::Redo);
            Note=Op==Operation::Redo ? "Edit redone" : "Edit undone";
        }
        else if (Op==Operation::Crank)
        {
            if (C.Power.Turning) {C.Power.Brake();Note="Braking";}
            else {C.Turn();Note="Turning crank";}
        }
        else if (Op==Operation::Switch)
        {
            C.Select(C.Built.Index(Item));
            Blade.Press(C);
            Note=Blade.Goal ? "Closing switch" : "Opening switch";
        }
        else
        {
            auto Next=C.Built;
            if (!Next.Remove(Item))
            {
                for (int I=0;I<Next.Wires;++I)
                    if (Next.Cables[I].Id==Item) {Next.Unplug(I);break;}
                for (int I=0;I<Next.Routes;++I)
                    if (Next.Paths[I].Id==Item) {Next.Unroute(I);break;}
            }
            C.Change(Next,Next.Count-1);
            Note="Removed";
        }
        ClearDraft();
        Refresh(G);
        return {Result::Committed,Reason::None,Note};
    }
    double Advance(Grant G,double Seconds)
    {
        if (C.WaterClock) return 0.;
        if (!C.Power.Turning && !C.Power.Electric && !Blade.Pending) return 0.;
        const double Start=C.Power.Debt;
        const bool Running=C.Power.Turning || C.Power.Electric;
        if (!Blade.Tick(C,Seconds)) return 0.;
        if (G.Mode==Access::Edit) Refresh(G);
        Dirty=true;
        return Running ? std::max(0.,Start+Seconds-C.Power.Debt) : 0.;
    }
};

// Closest intersection with each component's finite cylindrical envelope.
// A near post takes precedence only on an exposed face of its own part.
inline double SurfaceHit(Vec Eye,Vec D,const Part& P)
{
    const auto Axis=P.Axis(),Offset=Eye-P.Pos;
    const double U=Axis.Dot(Offset),V=Axis.Dot(D),Half=.5*P.Length;
    double Lo=0.,Hi=3000.;
    if (!WireDetail::Clip(U,V,Half,Lo,Hi)) return 0.;
    const auto Along=Offset-Axis*U,Across=D-Axis*V;
    if (P.Type==Kind::Crank)
    {
        // The crank sweeps a disc, but the empty space on either side
        // of the moving arm still exposes the pulley behind it.
        const auto Radial=P.Side()*std::cos(P.Spin)+P.Up()*std::sin(P.Spin);
        const auto Normal=P.Up()*std::cos(P.Spin)-P.Side()*std::sin(P.Spin);
        const double U0=Along.Dot(Radial),DU=Across.Dot(Radial);
        const double V0=Along.Dot(Normal),DV=Across.Dot(Normal);
        double Best=3000.;
        auto Box=[&](double Y,double Width,double Height)
        {
            double Start=Lo,End=Hi;
            if (WireDetail::Clip(U0-Y,DU,Width,Start,End) &&
                WireDetail::Clip(V0,DV,Height,Start,End)) Best=std::min(Best,Start);
        };
        Box(0.,5.,5.);
        Box(-8.1,3.28,3.28);
        Box(3.35,12.35,2.);
        Box(P.Radius-2.3,2.2,2.2);
        return Best<3000. ? Best : 0.;
    }
    const double A=Across.Dot(Across),B=Along.Dot(Across);
    const double C=Along.Dot(Along)-P.Outside()*P.Outside();
    if (A<1.e-12) return C<=0. ? Lo : 0.;
    const double Disc=B*B-A*C;
    if (Disc<0.) return 0.;
    const double Root=std::sqrt(Disc);
    Lo=std::max(Lo,(-B-Root)/A);
    Hi=std::min(Hi,(-B+Root)/A);
    return Lo<=Hi ? Lo : 0.;
}
// A cursor can cross more than one conductor. Order whole leads by the
// closest visible segment and resolve coincident runs by depth, then ID.
struct LeadPicks
{
    struct Match
    {
        Id Item=0;
        double Gap=0.,Depth=0.;
        Vec PointCm{};
    };
    std::array<Match,MaxWires> List{};
    int Count=0;
    template<class Visible>
    void Offer(Id Item,const Polyline& Line,Vec Eye,Vec Unit,Visible Clear,double JacketCm=WireDetail::Radius)
    {
        if (!Item || Count>=MaxWires) return;
        Match Best{};
        for (int I=1;I<int(Line.size());++I)
        {
            const auto Start=Line[I-1]-Eye,Edge=Line[I]-Line[I-1];
            const auto Across=Edge-Unit*Unit.Dot(Edge);
            const double Along=std::clamp(-Start.Dot(Across)/std::max(1.e-12,Across.Dot(Across)),0.,1.);
            const auto Offset=Start+Edge*Along;
            const double Depth=Unit.Dot(Offset);
            if (!(Depth>0. && Depth<3000.)) continue;
            const double Gap=(Offset-Unit*Depth).Norm();
            // At board distance this is about four pixels at 1280 width.
            if (!(Gap<=JacketCm+.0036*Depth) || (Best.Item && Gap>=Best.Gap)) continue;
            Best={Item,Gap,Depth,Eye+Offset};
        }
        if (!Best.Item || !Clear(Best.PointCm)) return;
        int Position=Count++;
        while (Position)
        {
            const auto& Prev=List[Position-1];
            if (Prev.Gap<Best.Gap || (Prev.Gap==Best.Gap && (Prev.Depth<Best.Depth ||
                (Prev.Depth==Best.Depth && Prev.Item<Best.Item)))) break;
            List[Position]=Prev;
            --Position;
        }
        List[Position]=Best;
    }
    Id Pick(int Cycle) const {return Cycle>=0 && Count ? List[Cycle%Count].Item : 0;}
};

struct Pick
{
    Id Item=0;
    int Pin=-1;
    double Distance=3000.;
};
inline Pick Nearest(const Layout& L,Vec Eye,Vec Direction)
{
    Pick Best;
    const double Len=Direction.Norm();
    if (!FlexibleDetail::Finite(Len) || Len<1.e-7 || !FlexibleDetail::Finite(Eye.Norm())) return Best;
    const auto D=Direction*(1./Len);
    for (int I=0;I<L.Count;++I)
    {
        const auto& P=L.Parts[I];
        const double Hit=SurfaceHit(Eye,D,P);
        if (Hit>0. && Hit<Best.Distance) Best={P.Id,-1,Hit};
    }
    for (int I=0;I<L.Count;++I)
    {
        const auto& P=L.Parts[I];
        if (!P.Terminal()) continue;
        for (int K=0;K<2;++K)
        {
            const auto Delta=P.Post(K)-Eye;
            const double Depth=Delta.Dot(D);
            if (Depth<=0. || (Depth>Best.Distance && Best.Item!=P.Id)) continue;
            if ((Delta-D*Depth).Norm()<=4. && (!Best.Item || Depth<Best.Distance || Best.Item==P.Id))
                Best={P.Id,K,Depth};
        }
    }
    return Best;
}
}
