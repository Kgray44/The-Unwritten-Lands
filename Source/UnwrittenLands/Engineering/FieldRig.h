#pragma once
#include "WorkshopDrive.h"

// One group of level stands in local cm. The world host supplies surveyed
// sole locations. The two belt wheels share their axial plane. Each new
// supply line or drive belt is cut once, independent of visual resolution.
namespace Ingenuity::Forge::Field
{
namespace S=Spatial;
using S::Id;
using S::Reason;
using S::Result;
using S::Reject;
using S::Reply;
using S::Stamp;
inline constexpr int Limit=8;
inline constexpr std::array Stock{Kind::Crank,Kind::Generator,Kind::Switch,Kind::Lamp};
inline bool Rotor(Kind K) {return K==Kind::Generator || K==Kind::Crank;}
inline Vec Half(Kind K) {return Rotor(K) ? Vec{K==Kind::Crank ? 47. : 45.,25.,65.} : Vec{18.,17.,63.};}
struct Stand
{
    Kind Type{};
    Vec Sole{};
    Id Item=0,Rim=0,First=0;
    int Count=0;
    bool Owns(Id Which) const {return First && Which>=First && Which-First<Id(Count);}
};
struct Plan
{
    Layout Next;
    Stand Fixture;
    int Slot=-1;
};

struct Rig
{
    S::Workbench Bench;
    S::Grant Access{};
    std::array<Stand,Limit> Installed{};
    int Count=0;

    void Open(S::Serial Binding)
    {
        Access={Binding,Binding,S::Access::Edit};
        Bench.Refresh(Access);
    }
    int Find(Id Item) const
    {
        for (int I=0;I<Count;++I) if (Installed[I].Owns(Item)) return I;
        return -1;
    }
    bool Has(Kind K) const
    {
        for (int I=0;I<Count;++I) if (Installed[I].Type==K) return true;
        return false;
    }
    // Only a second pulley needs an existing axial plane. A switch
    // or lamp anywhere else on the island cannot dictate shaft position.
    const Stand* PeerRim(Id Moving) const
    {
        for (int I=0;I<Count;++I)
            if (Installed[I].Rim && Installed[I].Item!=Moving) return &Installed[I];
        return nullptr;
    }
    Reply Editing(Stamp Seen) const
    {
        if (Seen!=S::Detail::Mark(Access,Bench.C)) return Reject(Reason::Stale,"Aim again");
        if (Access.Mode!=S::Access::Edit) return Reject(Reason::ReadOnly,"Read only");
        return S::Detail::Check(Access,Bench.C,Bench.Blade,true);
    }

    Reply Prepare(Plan& Out,Stamp Seen,Kind K,Vec Ground,double Spin,Id Moving) const
    {
        const auto Gate=Editing(Seen);
        if (Gate.Status!=Result::Available) return Gate;
        if (std::find(Stock.begin(),Stock.end(),K)==Stock.end() ||
            !Flex::ContactDetail::FiniteCm({Ground.X,Ground.Y,Ground.Z}) ||
            !FlexibleDetail::Finite(Spin) || std::abs(Spin)>Tau || std::abs(Ground.X)>400000. ||
            std::abs(Ground.Y)>400000. || std::abs(Ground.Z)>400000.)
            return Reject(Reason::BadGeometry,"Choose a valid site on this island");
        const int Slot=Moving ? Find(Moving) : Count;
        if (Slot<0 || Slot>=Limit || (Moving && (Installed[Slot].Item!=Moving || Installed[Slot].Type!=K)))
            return Reject(Reason::UnknownPart,"Stand missing or at the stand limit");
        const auto* Peer=PeerRim(Moving);
        if (Rotor(K) && ((Peer && std::abs(Ground.X-Peer->Sole.X)>.001) || Spin!=0.))
            return Reject(Reason::BadGeometry,"Line up the shaft pulleys");
        const auto Size=Half(K);
        Id OtherRim=0;
        for (int I=0;I<Count;++I)
        {
            if (I==Slot) continue;
            const auto& Other=Installed[I];
            if (Rotor(K) && Other.Type==K) return Reject(Reason::Duplicate,"Move the existing shaft");
            const auto Space=Half(Other.Type)+Size;
            const auto Delta=Ground-Other.Sole;
            if (std::abs(Delta.X)<Space.X+2. && std::abs(Delta.Y)<Space.Y+2.)
                return Reject(Reason::Collision,"Leave room between the feet");
            if (Other.Rim) OtherRim=Other.Rim;
        }

        Out.Slot=Slot;
        auto& L=Out.Next;
        L=Bench.C.Built;
        auto& F=Out.Fixture;
        if (Moving)
        {
            F=Installed[Slot];
            const Vec Delta=Ground-F.Sole;
            const int Body=L.Index(Moving);
            if (Body<0 || (Delta.Norm()<.01 && (Rotor(K) || L.Parts[Body].Spin==Spin)))
                return Reject(Reason::Unchanged,"Aim at a new spot");
            F.Sole=Ground;
            // Translate the entire supported axle before checking swept
            // clearance. No transient misalignment or new component IDs.
            for (int I=0;I<L.Count;++I) if (F.Owns(L.Parts[I].Id))
            {
                auto& P=L.Parts[I];
                P.Pos=P.Pos+Delta;
                if (P.PlateDevice()) P.Spin=Spin;
            }
        }
        else
        {
            F={K,Ground,0,0,L.Next,0};
            auto Fit=[&](Kind T,int Teeth=20)
            {
                auto P=Make(T,Teeth);
                P.OnStand=true;
                if (T==Kind::Flywheel) P.Pos.X=17.;
                P.Pos={Ground.X+(P.PlateDevice() ? 0. : P.Pos.X),Ground.Y,Ground.Z+102.};
                if (P.PlateDevice()) {P.Pedestal=true;P.Spin=Spin;}
                if (T==K) F.Item=L.Next;
                if (T==Kind::Pulley) F.Rim=L.Next;
                ++F.Count;
                return L.Put(P);
            };
            if ((Rotor(K) && (!Fit(Kind::Bearing) || !Fit(Kind::Shaft) ||
                !Fit(Kind::Pulley,K==Kind::Generator ? 40 : 20) ||
                (K==Kind::Crank && !Fit(Kind::Flywheel)))) || !Fit(K))
                return Reject(Reason::Clearance,"Check clearance around the stand");
            if (F.Rim && OtherRim)
            {
                const bool Crank=K==Kind::Crank;
                if (!L.Fit({0,2,{Crank ? F.Rim : OtherRim,Crank ? OtherRim : F.Rim}}))
                    return Reject(Reason::Clearance,"Leave a clear belt run between shafts");
            }
        }
        for (int I=0;I<L.Count;++I)
        {
            const auto& A=L.Parts[I];
            if (!F.Owns(A.Id)) continue;
            if (!A.Fits()) return Reject(Reason::BadGeometry,"Check the stand geometry");
            for (int J=0;J<L.Count;++J)
                if (J!=I && Compare(A,L.Parts[J]).Status==State::Block)
                    return Reject(Reason::Collision,"Moving parts would touch");
        }
        for (int I=0;I<L.Routes;++I)
        {
            const auto T=L.EvaluatePath(L.Paths[I]);
            if (!T.Valid) return Reject(Reason::Clearance,T.Why);
            if (!T.Engaged) return Reject(Reason::Slack,"Move back until the belt is taut");
        }
        for (int I=0;I<L.Wires;++I) if (!L.WireClear(L.Cables[I]))
            return Reject(Reason::Slack,"Check clearance or lengthen the wire first");
        return Gate;
    }
    Reply Mount(Stamp Seen,Kind K,Vec Sole,double Spin=0.,Id Moving=0)
    {
        Plan Draft;
        const auto Gate=Prepare(Draft,Seen,K,Sole,Spin,Moving);
        if (Gate.Status!=Result::Available) return Gate;
        Installed[Draft.Slot]=Draft.Fixture;
        if (!Moving) ++Count;
        Bench.C.Change(Draft.Next,Draft.Next.Index(Draft.Fixture.Item),false);
        Bench.Refresh(Access);
        return {Result::Committed,Reason::None,Moving ? "Stand moved" : "Stand mounted"};
    }
    // The host checks support identity and measures each run. No extra
    // visual cable goes in Built. Replace the whole set or change nothing.
    Reply PatchCores(Stamp Seen,std::span<const Wire> Wires)
    {
        const auto Gate=Editing(Seen);
        if (Gate.Status!=Result::Available) return Gate;
        auto& C=Bench.C;
        if (Bench.Previewed.Key.Sequence || Bench.Previewed.Ghost || C.WaterClock ||
            C.Power.CellId || C.Power.StoredJ || C.Power.HeightM)
            return Reject(Reason::Busy,"Stop and isolate the field equipment");
        if (Count<0 || Count>Limit || Wires.size()>C.Routed.size() ||
            Wires.size()>std::size_t(MaxWires-C.Built.Wires))
            return Reject(Reason::Limit,"Too many field conductors");
        for (const auto& W:Wires)
            for (auto Item:{W.A,W.B})
            {
                if (IsJoint(Item)) continue;
                const int Slot=Find(Item);
                if (Slot<0 || Installed[Slot].Item!=Item)
                    return Reject(Reason::BadPost,"Field terminal missing");
            }
        if (!Wires.empty())
        {
            Train Check;
            if (!Check.Build(C.Built,-1,-1,Wires))
                return Reject(Reason::InvalidPath,Check.Why);
        }
        const auto Previous=C.Cores();
        if (std::equal(Previous.begin(),Previous.end(),Wires.begin(),Wires.end()))
            return Reject(Reason::Unchanged,"No change to the field wiring");
        // The supplied span may alias the current bank.
        std::array<Wire,Train::MaxCores> Next{};
        std::copy(Wires.begin(),Wires.end(),Next.begin());
        C.Routed=Next;
        C.RoutedCount=int(Wires.size());
        C.Change(C.Built,C.Active,false);
        Bench.Refresh(Access);
        return {Result::Committed,Reason::None,Wires.empty() ? "Field wiring removed" : "Field wiring connected"};
    }
    Reply RouteWire(Stamp Seen,Wire W,Layout& Next) const
    {
        const auto Gate=Editing(Seen);
        if (Gate.Status!=Result::Available) return Gate;
        Next=Bench.C.Built;
        if (W.Id || W.CutCm!=0. || !W.A || W.A==W.B)
            return Reject(Reason::BadPost,"Choose a post on another device");
        if (Next.Wires==MaxWires) return Reject(Reason::Limit,"All leads in use");
        const double Minimum=100.*Next.LengthM(W);
        if (Minimum<=0.) return Reject(Reason::BadPost,"Choose two live binding posts");
        W.CutCm=Minimum+8.;
        if (!Next.Connect(W) || !Train::ValidCores(Next,Bench.C.Cores()))
            return Reject(Reason::InvalidPath,"Repeated connection or obstructed wire");
        return Gate;
    }
    Reply Link(Stamp Seen,Wire W)
    {
        Layout Next;
        const auto Gate=RouteWire(Seen,W,Next);
        if (Gate.Status!=Result::Available) return Gate;
        Bench.C.Change(Next,Next.Index(W.B),false);
        Bench.Refresh(Access);
        return {Result::Committed,Reason::None,"Wire connected"};
    }
    Reply ChangeWire(Stamp Seen,Id Item,int Steps,Layout& Next) const
    {
        const auto Gate=Editing(Seen);
        if (Gate.Status!=Result::Available) return Gate;
        if (Steps< -1 || Steps>1) return Reject(Reason::BadGeometry,"Use a five centimetre step");
        Next=Bench.C.Built;
        for (int I=0;I<Next.Wires;++I)
        {
            auto& W=Next.Cables[I];
            if (W.Id!=Item) continue;
            if (Steps==0) { Next.Unplug(I); return Gate; }
            W.CutCm+=5.*Steps;
            if (!Next.WireClear(W)) return Reject(Reason::Slack,"Wire too short or obstructed");
            return Gate;
        }
        return Reject(Reason::UnknownPart,"Wire missing");
    }
    Reply Cut(Stamp Seen,Id Item) {return EditWire(Seen,Item,0);}
    Reply Adjust(Stamp Seen,Id Item,int Steps)
    {
        return Steps==0 ? Reject(Reason::Unchanged,"Choose a length change") : EditWire(Seen,Item,Steps);
    }
    Reply CanUse(Stamp Seen,Id Item) const
    {
        const int Slot=Find(Item);
        if (Slot<0 || Installed[Slot].Item!=Item ||
            (Installed[Slot].Type!=Kind::Crank && Installed[Slot].Type!=Kind::Switch))
            return Reject(Reason::WrongKind,"Aim at the crank or switch");
        return Bench.Can(Access,Seen,Installed[Slot].Type==Kind::Crank ? S::Operation::Crank :
            S::Operation::Switch,Item);
    }
    Reply Use(Stamp Seen,Id Item)
    {
        const auto Gate=CanUse(Seen,Item);
        if (Gate.Status!=Result::Available) return Gate;
        return Bench.Act(Access,Seen,Installed[Find(Item)].Type==Kind::Crank ? S::Operation::Crank :
            S::Operation::Switch,Item);
    }
private:
    Reply EditWire(Stamp Seen,Id Item,int Steps)
    {
        Layout Next;
        const auto Gate=ChangeWire(Seen,Item,Steps,Next);
        if (Gate.Status!=Result::Available) return Gate;
        Bench.C.Change(Next,Bench.C.Active,false);
        Bench.Refresh(Access);
        return {Result::Committed,Reason::None,Steps ? "Wire length adjusted" : "Wire disconnected"};
    }
};
}
