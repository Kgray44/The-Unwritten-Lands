#pragma once
#include "ForgeDrive.h"
#include "Hydrology/ShaftPort.h"

namespace Ingenuity::Forge
{
// First consumer on one host-serialized finite A -> B outlet. The wheel
// shares the inertia and outer pitch of its fitted flywheel. Host owns
// both reservoirs, the one FShaftPort and the monotonically ordered tick.
class WaterDrive
{
    using Port=Confluence::PortV1::FShaftPort;
    using Store=Confluence::PortV1::FStore;
    using Request=Confluence::PortV1::FRequest;
    Layout Installed;
    Train Drive;
    Motion Power;
    double RadiusM=0.;
    std::uint64_t Load=0;
public:
    WaterDrive()=default;
    WaterDrive(const WaterDrive&)=delete;
    WaterDrive& operator=(const WaterDrive&)=delete;
    struct Interval
    {
        bool Accepted=false,Published=false;
        double FlowM3s=0.,HeadM=0.,AvailableJ=0.,TakenJ=0.,UnallocatedJ=0.;
        double LightJ=0.,HeatJ=0.,DeltaKineticJ=0.,DeltaStoredJ=0.;
    };
    const Layout& Parts() const {return Installed;}
    const Train& Network() const {return Drive;}
    const Motion& State() const {return Power;}
    bool Mount(const Layout& L,std::uint32_t Wheel,std::uint64_t LoadId)
    {
        return Seat(L,Wheel,LoadId,false);
    }
private:
    bool Seat(const Layout& L,std::uint32_t Wheel,std::uint64_t LoadId,bool Parked)
    {
        if (Load || !LoadId || !Wheel || L.Count<1 || L.Count>MaxParts) return false;
        const int I=L.Index(Wheel);
        if (I<0 || L.Parts[I].Type!=Kind::Flywheel) return false;
        // Derive the axle from an actual keyed fit. Reject ambiguous or
        // intersecting assemblies even when supplied outside the editor.
        int Axle=-1;
        for (int J=0;J<L.Count;++J)
        {
            const auto& P=L.Parts[J];
            // Only the owning bench can attest to a parked, electrically
            // isolated lift. Standalone mounts keep the original exclusion.
            if (!Parked && (P.Type==Kind::Load || P.Type==Kind::Limit)) return false;
            if (!P.Fits() || L.Index(P.Id)!=J) return false;
            for (int K=0;K<J;++K) if (Compare(P,L.Parts[K]).Status==Ingenuity::Forge::State::Block) return false;
            if (P.Type!=Kind::Shaft || !Compare(L.Parts[I],P).Connected()) continue;
            if (Axle>=0) return false;
            Axle=J;
        }
        if (Axle<0 || !Drive.Build(L,-1,Axle) || Drive.Output[I] || Drive.Ratios[I]!=1.) return false;
        Installed=L;
        // This host accepts an unenergized layout once. Never import a
        // stored balance from the caller or from an earlier installation.
        Power.Connect(Installed,Drive);
        RadiusM=.01*L.Parts[I].Radius;
        Load=LoadId;
        return true;
    }
public:
    Interval Advance(Port& Supply,std::uint64_t Tick,Store& A,Store& B,const Request& R)
    {
        return IntervalFor(Supply,Tick,A,B,R,Load,RadiusM,Drive,Installed,Power);
    }
private:
    friend class WorkshopWater;
    static Interval IntervalFor(Port& Supply,std::uint64_t Tick,Store& A,Store& B,const Request& R,
        std::uint64_t Consumer,double PitchM,const Train& Graph,Layout& Assembly,Motion& Ledger)
    {
        Interval Out;
        if (!Consumer || R.Seconds!=.5) return Out;
        const auto Water=Supply.Advance(Tick,A,B,R);
        if (!Confluence::PortV1::HasFlow(Water)) return Out;
        Out.Accepted=true;
        Out.FlowM3s=Water->SignedM3s;
        Out.HeadM=Water->NetHeadM;
        Out.AvailableJ=Water->AvailableJ;
        Out.UnallocatedJ=Out.AvailableJ;
        // An overrunning clutch rejects reverse water. A small runner
        // intercepts at most 15 L/s. The rest bypasses the paddles.
        constexpr double Dt=1./120.;
        const double Flow=std::clamp(Out.FlowM3s,0.,.015);
        const double Jet=std::sqrt(2.*9.80665*std::max(0.,Out.HeadM));
        const double Budget=Flow>0. ? Out.AvailableJ*(Flow/Out.FlowM3s) : 0.;
        // Stage all 60 mechanical steps. Nothing is published before the
        // one exact debit. Unallocated energy stays on the port until
        // another load takes it or the host spills it on the next tick.
        auto Next=Ledger;
        auto Moving=Assembly;
        for (int I=0;I<60 && !Next.Trip;++I)
        {
            const double Rim=Next.Omega*PitchM;
            const double Force=1000.*Flow*std::max(0.,Jet-Rim);
            // Upper bound on work over the step, including acceleration
            // from rest. All other loads oppose the input or dissipate.
            const double Rated=std::min(12.,PitchM*Force);
            const double Angle=Dt*(Next.Omega+.5*Dt*Rated/Graph.J);
            const double Torque=Angle>0. ? std::min(Rated,(Budget/60.)/Angle) : 0.;
            if (!Next.Turning && !Next.Electric && Torque<=0.)
            {
                // The last moving substep paid for light. The remainder is
                // idle, so publish zero instantaneous power without erasing joules.
                Next.OutputW=0.;
                Next.LampPower={};
                break;
            }
            Next.Turning=Next.Released=Next.Omega>0. || Torque>0.;
            Next.DrivenStep(Moving,Graph,Dt,Torque);
            if (Graph.Lift.Load>=0 && (Next.HeightM || Next.RotorRadS || Next.LiftJ)) return Out;
        }
        const double Used=Next.InputJ-Ledger.InputJ;
        if (!Copper::FiniteValue(Used) || Used<0. || Used>Budget+1.e-8 ||
            std::abs(Next.Balance(Graph))>1.e-6 ||
            (Used>0. && !Supply.TakeJ(Tick,Consumer,A,B,Used))) return Out;
        Out.Published=true;
        Out.TakenJ=Used;
        Out.UnallocatedJ=Supply.RemainingJ(Tick);
        Out.LightJ=Next.LightJ-Ledger.LightJ;
        Out.HeatJ=Next.HeatJ-Ledger.HeatJ;
        Out.DeltaKineticJ=Next.Kinetic(Graph)-Ledger.Kinetic(Graph);
        Out.DeltaStoredJ=Next.StoredJ-Ledger.StoredJ;
        Ledger=Next;
        Assembly=Moving;
        return Out;
    }
};
}
