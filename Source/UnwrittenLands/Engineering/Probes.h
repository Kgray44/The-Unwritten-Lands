#pragma once

#include "Spatial.h"
#include "ActiveCopper.h"

namespace Ingenuity::Forge::Spatial
{
enum class ProbeSide { Red, Black };
enum class ProbeStatus { Reading, Disconnected, Floating, Invalid, Overrange };
struct ProbeTip
{
    Id Owner=0;
    int Pin=-1;
    Vec CentreCm{}; // Current installed post in jig space
};
struct ProbeSample
{
    ProbeStatus Status=ProbeStatus::Invalid;
    Reply State{};
    ProbeTip Red{},Black{};
    std::optional<double> Volts; // V(red) - V(black), present only for Reading
};

// One per observer. Tips follow stable installed IDs across moves, slot
// compaction, switch throws and shaft motion. They never occupy a wire
// socket, add a branch or provide a common reference between islands.
class Probes
{
    using DC=Copper::NetworkDC;
    struct ContactPoint
    {
        Id Owner=0;
        int Pin=-1;
        Kind Type=Kind::Gear;
    };
    ContactPoint Hot{},Common{};
    Serial Station=0,Lease=0;

    // Passive boards already meter currents per absolute crank rad/s.
    // Keep just the corresponding node-voltage response, not the factor.
    std::array<double,DC::Pins> PerSpeed{};
    std::array<int,DC::Pins> Island{};
    Id Revision=0,GeometryKey=0;
    int Root=-1;
    bool Ready=false;

    static Reply CheckView(Grant G,const Composer& C,const Knife& Blade,Stamp Seen)
    {
        const auto Gate=Detail::Check(G,C,Blade,false);
        if (Gate.Status!=Result::Available) return Gate;
        if (Seen!=Detail::Mark(G,C)) return Reject(Reason::Stale,"Inspect the current workshop");
        return Gate;
    }
    static int Locate(const Layout& L,Id Owner,int Pin,ProbeTip& Tip)
    {
        if (!Owner || Pin<0 || Pin>1) return -1;
        const int I=L.Index(Owner);
        if (I<0) return -1;
        const auto& P=L.Parts[I];
        if (!WireDetail::Accessible(P)) return -1;
        // The wire-capacity flag on Geometry is for adding conductors.
        // A high impedance tip can also touch a fully wired post.
        const Vec Centre=P.Post(Pin);
        if (!P.OnStand && !P.Pedestal && Centre.X<WireDetail::Plane) return -1;
        Tip={Owner,Pin,Centre};
        return I;
    }
    static int Follow(const Layout& L,ContactPoint& Clip,ProbeTip& Tip)
    {
        const int I=Locate(L,Clip.Owner,Clip.Pin,Tip);
        if (I<0 || L.Parts[I].Type!=Clip.Type)
        {
            Clip={}; Tip={};
            return -1;
        }
        return 2*I+Clip.Pin;
    }

    bool Passive(const Composer& C)
    {
        const auto& L=C.Built;
        const auto& N=C.Network;
        if (Revision==C.Revision && GeometryKey==C.GeometryRevision && Root==N.Root) return Ready;
        Revision=C.Revision; GeometryKey=C.GeometryRevision; Root=N.Root;
        Ready=false;
        DC Net;
        DC::Sources Emf{};
        std::array<Copper::Branch,DC::Branches> Branches{};
        static_assert(MaxWires+MaxParts<=DC::Branches && MaxParts*2<=DC::Pins);
        int Count=0;
        for (int I=0;I<L.Wires;++I)
        {
            const auto& W=L.Cables[I];
            const int A=L.Index(W.A),B=L.Index(W.B);
            if (A<0 || B<0 || !L.Parts[A].Terminal() || !L.Parts[B].Terminal()) return false;
            Branches[Count++]={2*A+W.From,2*B+W.To,W.Resistance()};
        }
        for (int I=0;I<L.Count;++I)
        {
            const auto& P=L.Parts[I];
            double R=0.;
            if (P.Type==Kind::Lamp) R=Copper::LampOhm;
            else if (P.Type==Kind::Switch && P.Closed) R=Copper::SwitchOhm;
            else if (P.Type==Kind::Generator && N.Plugged[I])
            {
                R=Copper::ArmatureOhm;
                Emf[Count]=Copper::EmfPerRadS*std::abs(N.Ratios[I]);
            }
            if (R>0.) Branches[Count++]={2*I,2*I+1,R};
        }
        DC::Sample Unit;
        if (!Net.Build(2*L.Count,std::span<const Copper::Branch>(Branches.data(),Count)) ||
            !Net.Solve(Emf,Unit)) return false;
        PerSpeed=Unit.V;
        Island=Net.Island;
        Ready=true;
        return true;
    }
public:
    void Clear() { *this=Probes{}; }
    void Lift(ProbeSide Side)
    {
        if (Side==ProbeSide::Red) Hot={};
        else if (Side==ProbeSide::Black) Common={};
    }
    // A failed relocation leaves both previous clips undisturbed.
    Reply Place(Grant G,const Composer& C,const Knife& Blade,Stamp Seen,ProbeSide Side,Id Owner,int Pin)
    {
        const auto Gate=CheckView(G,C,Blade,Seen);
        if (Gate.Status!=Result::Available) return Gate;
        ProbeTip Tip;
        const int I=Locate(C.Built,Owner,Pin,Tip);
        if (I<0 || (Side!=ProbeSide::Red && Side!=ProbeSide::Black))
            return Reject(Reason::BadPost,"Choose an installed post");
        if (Station!=G.Installation || Lease!=G.Binding) Clear();
        Station=G.Installation; Lease=G.Binding;
        auto& Clip=Side==ProbeSide::Red ? Hot : Common;
        Clip={Tip.Owner,Tip.Pin,C.Built.Parts[I].Type};
        return {Result::Committed,Reason::None,Side==ProbeSide::Red ? "Red probe placed" : "Black probe placed"};
    }
    ProbeSample Read(Grant G,const Composer& C,const Knife& Blade,Stamp Seen,double RangeV=60.)
    {
        ProbeSample Out;
        Out.State=CheckView(G,C,Blade,Seen);
        if (Out.State.Status!=Result::Available) return Out;
        if (Station && (Station!=G.Installation || Lease!=G.Binding))
        {
            Out.State=Reject(Reason::Stale,"Place probes on this installation");
            return Out;
        }
        const auto& L=C.Built;
        const int A=Follow(L,Hot,Out.Red),B=Follow(L,Common,Out.Black);
        if (A<0 || B<0)
        {
            Out.Status=ProbeStatus::Disconnected;
            Out.State.Detail="Place both probes";
            return Out;
        }
        const auto& N=C.Network;
        const auto& M=C.Power;
        if (!N.Valid || N.Tripped || M.Overcurrent || !Copper::FiniteValue(M.Omega) ||
            !Copper::FiniteValue(M.RotorRadS) || !Copper::FiniteValue(RangeV) || RangeV<=0.)
        {
            Out.State=Reject(Reason::BadState,"No valid DC reading");
            return Out;
        }
        const auto& D=N.Motor.Mode(M.Omega,M.RotorRadS,M.StoredJ);
        std::optional<double> Value;
        if (D.Rotor>=0 || D.Cell>=0)
        {
            if (D.Rotor>=L.Count || D.Gen>=L.Count || D.Cell>=L.Count || (D.Cell<0 && D.Gen<0) ||
                (D.Rotor>=0 && L.Parts[D.Rotor].Type!=Kind::Motor) ||
                (D.Gen>=0 && L.Parts[D.Gen].Type!=Kind::Generator) ||
                (D.Cell>=0 && (L.Parts[D.Cell].Type!=Kind::Battery || L.Parts[D.Cell].Id!=M.CellId || M.Trip)))
            {
                Out.State=Reject(Reason::BadState,"Check motor and generator");
                return Out;
            }
            Value=D.Voltage(A,B,M.Omega,M.RotorRadS);
        }
        else
        {
            if (!Passive(C))
            {
                Out.State=Reject(Reason::BadState,"Check circuit");
                return Out;
            }
            if (Island[A]==Island[B]) Value=(PerSpeed[A]-PerSpeed[B])*std::abs(M.Omega);
        }
        if (!Value)
        {
            Out.Status=ProbeStatus::Floating;
            Out.State.Detail="No shared electrical path";
        }
        else if (!Copper::FiniteValue(*Value))
            Out.State=Reject(Reason::BadState,"Invalid voltage");
        else if (std::abs(*Value)>RangeV)
        {
            Out.Status=ProbeStatus::Overrange;
            Out.State.Detail="Above meter range";
        }
        else
        {
            Out.Status=ProbeStatus::Reading;
            Out.State.Detail="DC volts";
            Out.Volts=*Value;
        }
        return Out;
    }
};
}
