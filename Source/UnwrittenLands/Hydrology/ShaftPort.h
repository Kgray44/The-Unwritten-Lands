#pragma once
#include "PortV1.h"

namespace Confluence::PortV1
{
// One authoritative instance per physical outlet. Keep it on the world
// owner, never on an individual wheel or a camera. Advance once per fixed
// step, then allocate shaft work to loads in ascending stable ID order.
class FShaftPort final
{
    StoreKey World,Inlet,Outlet;
    std::uint64_t Step=0,LastLoad=0;
    double Remaining=0.;
    FReceipt Water{};
public:
    FShaftPort(const FStore& A,const FStore& B):World(A.World),Inlet(A.Id),Outlet(B.Id) {}
    FShaftPort(const FShaftPort&)=delete;
    FShaftPort& operator=(const FShaftPort&)=delete;

    // This is the finite tank rig. Four cubic metres per second is an
    // opening limit, never a promise of water. Efficiency includes the wheel.
    FlowResult Advance(std::uint64_t Tick,FStore& A,FStore& B,const FRequest& Request)
    {
        if (!Tick || Tick<=Step || Request.World!=World ||
            Request.A!=Inlet || Request.B!=Outlet) return {};
        Step=Tick;
        Remaining=0.;
        LastLoad=0;
        Water={};
        if (Request.LimitM3s>4. || Request.Efficiency>.8) return {};
        const auto Accepted=Commit(A,B,Request);
        if (!HasFlow(Accepted)) return {};
        Water=*Accepted;
        Remaining=Water.AvailableJ;
        return Water;
    }

    // The receipt is informational. Only a successful TakeJ is spendable.
    // No partial allocation on refusal. Unused work spills at the next tick.
    bool TakeJ(std::uint64_t Tick,std::uint64_t Load,const FStore& A,const FStore& B,double Joules)
    {
        if (!Tick || Step!=Tick || !Load || Load<=LastLoad || !Valid(A) || !Valid(B) ||
            A.World!=World || B.World!=World || A.Id!=Inlet || B.Id!=Outlet ||
            A.Revision!=Water.RevisionA || B.Revision!=Water.RevisionB ||
            !std::isfinite(Joules) || Joules<=0. || Joules>Remaining) return false;
        const double Left=Remaining-Joules;
        if (!(Left<Remaining)) return false;
        Remaining=Left;
        LastLoad=Load;
        return true;
    }
    double RemainingJ(std::uint64_t Tick) const {return Tick==Step ? Remaining : 0.;}
    void Retire() {World={}; Remaining=0.;}
};
}
