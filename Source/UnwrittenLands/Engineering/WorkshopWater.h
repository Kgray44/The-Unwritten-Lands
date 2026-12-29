#pragma once
#include "WaterDrive.h"
#include "WorkshopDrive.h"

namespace Ingenuity::Forge
{
// Exclusive, host-serialized connection to an existing board. The host
// owns the outlet, both stores and the fixed clock. No interval or stored
// energy is copied into this handle. End before releasing the host grant.
class WorkshopWater
{
    using Port=Confluence::PortV1::FShaftPort;
    using Store=Confluence::PortV1::FStore;
    using Request=Confluence::PortV1::FRequest;
    using Bench=Spatial::Workbench;
    using Grant=Spatial::Grant;
    using Stamp=Spatial::Stamp;
    const Bench* Station=nullptr;
    const Port* Outlet=nullptr;
    Stamp Live{};
    std::uint64_t Consumer=0;
    double RadiusM=0.;
    bool Shut=false;

    static bool Isolated(const Train& T,const Layout& L)
    {
        const auto& M=T.Motor;
        const auto& H=T.Lift;
        if (H.Limit>=0 && L.Parts[H.Limit].Pressed) return false;
        if (M.Rotor<0) return H.Load<0;
        if (H.Load<0 || !H.Coupled() || H.Drum<0) return false;
        // An open return can share a battery post, so graph membership
        // alone is insufficient. Check the installed motor branch against
        // both independent sources and all blocking-diode modes at rest.
        auto Off=[&](const MotorCircuit& D)
        {
            return D.Rotor==M.Rotor && D.Device[M.Rotor]>=0 &&
                D.MotorA(0.,0.)==0. && D.MotorA(1.,0.)==0.;
        };
        if (!Off(M)) return false;
        for (const auto& D:M.Open) if (!D || !Off(*D)) return false;
        return true;
    }

    bool Owns(const Bench& W,Grant G) const
    {
        return Station==&W && G.Mode==Spatial::Access::Edit && W.C.WaterClock &&
            W.View.Seen==Live && Live==Spatial::Detail::Mark(G,W.C);
    }
public:
    WorkshopWater()=default;
    WorkshopWater(const WorkshopWater&)=delete;
    WorkshopWater& operator=(const WorkshopWater&)=delete;
    bool Bind(Bench& W,Grant G,Stamp Seen,Spatial::Id Wheel,Port& Supply,std::uint64_t Load)
    {
        auto& C=W.C;
        if (Station || !Load || Seen!=W.View.Seen || Seen!=Spatial::Detail::Mark(G,C) ||
            Spatial::Detail::Check(G,C,W.Blade,true).Status!=Spatial::Result::Available ||
            W.Previewed.Key.Sequence || W.Previewed.Ghost || C.Power.Trip || C.Power.HeightM ||
            !C.Power.CellId || C.Revision>=0xfffffffdU) return false;
        // Reuse the runner's physical seating and gear validation once. Its
        // unpowered mount is only a graph builder. Never import its ledger.
        WaterDrive Runner;
        if (!Runner.Seat(C.Built,Wheel,Load,true)) return false;
        const auto& Net=Runner.Network();
        if (Net.Motor.Cell<0 || !Isolated(Net,C.Built) || Net.Motor.Gen<0 || Net.Tripped ||
            !Net.Plugged[Net.Motor.Gen] || C.Power.CellId!=C.Built.Parts[Net.Motor.Cell].Id ||
            Net.Motor.Mode(0.,0.,1.).CellA(0.,0.)!=0. ||
            std::abs(C.Power.Balance(Net))>1.e-6) return false;
        Station=&W;
        Outlet=&Supply;
        Consumer=Load;
        RadiusM=.01*C.Built.Parts[C.Built.Index(Wheel)].Radius;
        Shut=false;
        C.Network=Net;
        C.Power.Connect(C.Built,C.Network);
        C.WaterClock=true;
        ++C.Revision;
        W.Refresh(G);
        Live=W.View.Seen;
        return true;
    }
    WaterDrive::Interval Advance(Bench& W,Grant G,Port& Supply,std::uint64_t Tick,
                                 Store& A,Store& B,const Request& R)
    {
        if (!Owns(W,G) || &Supply!=Outlet || W.C.Power.Trip) return {};
        auto& C=W.C;
        auto Result=WaterDrive::IntervalFor(Supply,Tick,A,B,R,Consumer,RadiusM,C.Network,C.Built,C.Power);
        // A measured zero due to exhausted head is not a closed valve.
        if (Result.Accepted) Shut=Result.Published && !R.SignedM3s && !Result.FlowM3s;
        if (Result.Published)
        {
            W.Refresh(G);
            Live=W.View.Seen;
        }
        return Result;
    }
    bool Disconnect(Bench& W,Grant G,Stamp Seen)
    {
        if (!Owns(W,G) || Seen!=Live || !Shut || W.C.Power.Turning || W.C.Power.Electric ||
            W.C.Power.Omega || W.C.Power.RotorRadS) return false;
        return Retire(W,G);
    }
    // Host-only loss of permission, fault or removal. The outlet owner
    // closes its valve. Dissipate residual motion with the existing brake.
    // No refund of water, no second copy of charge and no hidden restart.
    bool Retire(Bench& W,Grant G)
    {
        if (Station!=&W || !W.C.WaterClock || G.Installation!=Live.Installation ||
            G.Binding!=Live.Binding || G.Mode!=Spatial::Access::Edit) return false;
        auto& C=W.C;
        C.Power.Stop(C.Network);
        C.WaterClock=false;
        ++C.Revision;
        // Back on the regular graph a wired generator needs an input
        // shaft. Unplug the two generator leads to run on storage alone.
        C.Network.Build(C.Built);
        C.Power.Connect(C.Built,C.Network);
        C.Note="Wheel isolated. Unplug the generator to run on stored charge";
        W.Refresh(G);
        Station=nullptr; Outlet=nullptr; Live={};
        Consumer=0; RadiusM=0.; Shut=false;
        return true;
    }
};
}
