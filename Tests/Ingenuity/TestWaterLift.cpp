#include "WorkshopWater.h"
#include "MachineRecord.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;
using namespace Confluence::PortV1;
#define MILL(C) do { if (!(C)) {std::fprintf(stderr,"Mill %d %s\n",__LINE__,#C);std::exit(1);} } while(false)

// One board and ledger. No hand crank, energy setter or battery transfer.
double Charge(int Teeth,double Floor,double Flow,bool Lift)
{
    auto Board=std::make_unique<Workbench>();
    auto& W=*Board;
    const auto& C=W.C;
    const auto& L=C.Built;
    const auto& M=C.Power;
    const Grant G{57,203,Access::Edit};
    W.Refresh(G);
    auto Fit=[&](Request Q)
    {
        const auto P=W.Preview(G,W.View.Seen,Q);
        if (P.State.Status!=Result::Preview)
            std::fprintf(stderr,"Mill part %d wire %d: %s\n",L.Count,L.Wires,P.State.Detail);
        MILL(P.State.Status==Result::Preview && W.Submit(G,P.Key).Status==Result::Committed);
        return P.Item;
    };
    auto Add=[&](Kind K,double X,double Y,double Z,int Count=20,double Angle=0.)
    {
        auto P=Make(K,Count);
        P.Pos={X,Y,Z};
        P.Spin=Angle;
        return Fit(Placement{P});
    };
    auto Shaft=[&](double Y)
    {
        Add(Kind::Bearing,35.,Y,142.);
        Add(Kind::Shaft,0.,Y,142.);
    };
    const double Source=-20.-double(Teeth+20);
    Shaft(Source);
    const auto Wheel=Add(Kind::Flywheel,-17.,Source,142.);
    Add(Kind::Gear,0.,Source,142.,Teeth);
    Shaft(-20.);
    Add(Kind::Gear,0.,-20.,142.,20,Tau/40.);
    const auto Gen=Add(Kind::Generator,-27.,-20.,142.);
    const auto Pack=Add(Kind::Battery,33.,65.,198.);
    auto Act=[&](Operation Op,Id Part)
    {
        MILL(W.Act(G,W.View.Seen,Op,Part).Status==Result::Committed);
    };
    Id Run=0,Limit=0;
    if (Lift)
    {
        Run=Add(Kind::Switch,33.,112.,215.);
        Shaft(195.);
        const auto Motor=Add(Kind::Motor,-27.,195.,142.);
        Shaft(135.);
        Add(Kind::Gear,26.,195.,142.);
        Add(Kind::Gear,26.,135.,142.,40,Tau/80.);
        Add(Kind::Drum,-15.,135.,142.);
        Add(Kind::Load,-15.,130.,35.);
        Limit=Add(Kind::Limit,33.,130.,85.);
        Fit(Wire{0,Pack,Run,0,0});
        Fit(Wire{0,Run,Limit,1,0});
        Fit(Wire{0,Limit,Motor,1,0});
        Fit(Wire{0,Motor,Pack,1,1});
    }
    const auto Positive=Fit(Wire{0,Gen,Pack,1,0});
    const auto Negative=Fit(Wire{0,Pack,Gen,1,0});
    MILL(!M.StoredJ && !M.InputJ && M.CellId==Pack);
    const StoreKey World{1,2,3,4};
    constexpr std::int64_t Unit=1000000000;
    FStore A{World,StoreKey{1,0,0,0},0,Unit,2*Unit,Floor,1.};
    FStore B{World,StoreKey{2,0,0,0},0,0,2*Unit,0.,1.};
    FShaftPort Port(A,B);
    FRequest R{World,A.Id,B.Id,0,0,.5,Flow,4.,0.,.8};
    WorkshopWater Outlet;
    if (Lift)
    {
        // With the cell empty, a live run branch would look asleep.
        // It must still refuse coupling before the first water debit.
        Act(Operation::Switch,Run);
        for (int Frame=0;Frame<60;++Frame) W.Advance(G,1./60.);
        MILL(L.Parts[L.Index(Run)].Closed);
        const auto Refused=W.View.Seen;
        MILL(!Outlet.Bind(W,G,Refused,Wheel,Port,10));
        MILL(W.View.Seen==Refused && !C.WaterClock && !M.InputJ && !B.VolumeUL);
        Act(Operation::Switch,Run);
        for (int Frame=0;Frame<60;++Frame) W.Advance(G,1./60.);
        MILL(!L.Parts[L.Index(Run)].Closed);
    }
    const auto Old=W.View.Seen;
    MILL(!Outlet.Bind(W,G,Old,Gen,Port,10));
    MILL(Outlet.Bind(W,G,Old,Wheel,Port,10));
    MILL(C.WaterClock && std::abs(C.Network.Ratios[L.Index(Gen)]+.05*Teeth)<1.e-10);
    if (Lift) MILL(W.Can(G,W.View.Seen,Operation::Switch,Run).Status!=Result::Available);
    MILL(W.Can(G,W.View.Seen,Operation::Remove,Wheel).Status!=Result::Available);
    MILL(W.Can(G,W.View.Seen,Operation::Crank).Status!=Result::Available);
    MILL(!Outlet.Disconnect(W,G,W.View.Seen));
    MachineRecord::Buffer Bytes;
    MILL(!MachineRecord::Capture(W,G,{1,2,G.Installation,4},Bytes));
    double Used=0.,Offered=0.,Error=0.;
    for (std::uint64_t Step=1;Step<=200;++Step)
    {
        R.SignedM3s=Step<=80 ? Flow : 0.;
        R.RevisionA=A.Revision;
        R.RevisionB=B.Revision;
        if (Step==1)
        {
            auto Stale=G;
            ++Stale.Binding;
            MILL(!Outlet.Advance(W,Stale,Port,Step,A,B,R).Accepted && !B.VolumeUL);
        }
        const auto P=Outlet.Advance(W,G,Port,Step,A,B,R);
        MILL(P.Accepted && P.Published && !M.Trip && A.VolumeUL+B.VolumeUL==Unit);
        MILL(!M.HeightM && !M.LiftJ && !M.RotorRadS);
        MILL(P.TakenJ>=0. && P.TakenJ<=P.AvailableJ && P.HeatJ>=-1.e-8);
        MILL(std::abs(P.AvailableJ-P.TakenJ-P.UnallocatedJ)<1.e-8);
        MILL(std::abs(P.TakenJ-P.HeatJ-P.DeltaKineticJ-P.DeltaStoredJ-P.LightJ)<1.e-7);
        if (Step>80 || !Flow) MILL(!P.FlowM3s && !P.TakenJ && !P.AvailableJ);
        Used+=P.TakenJ;
        Offered+=P.AvailableJ;
        Error=std::max(Error,std::abs(M.Balance(C.Network)));
        const auto Mark=W.View.Seen;
        const auto Volume=A.VolumeUL;
        MILL(!W.Advance(G,.1) && !Outlet.Advance(W,G,Port,Step,A,B,R).Accepted);
        MILL(Mark==W.View.Seen && A.VolumeUL==Volume && std::abs(M.InputJ-Used)<1.e-8);
        if (Step>80 && !M.Turning && !M.Electric) break;
    }
    MILL(Error<1.e-6 && !M.Turning && !M.Electric && M.CellId==Pack);
    MILL(!Outlet.Disconnect(W,G,Old));
    MILL(Outlet.Disconnect(W,G,W.View.Seen) && !C.WaterClock);
    MILL(!Outlet.Advance(W,G,Port,201,A,B,R).Accepted);
    const double Stored=M.StoredJ;
    MILL(Stored>=0. && Stored<=Used && Used<=Offered);
    if (!Flow) MILL(!Stored && !Used && !B.VolumeUL);
    std::printf("Mill teeth=%d head0=%.3f flow=%.3f m3=%.9f available=%.8f paid=%.8f bank=%.8f residual=%.3g J\n",
        Teeth,Floor+1.,Flow,double(B.VolumeUL)/1.e9,Offered,Used,Stored,Error);
    if (!Lift) return Stored;

    MILL(Stored>120.);
    // Only the two generator leads come off. Both trains remain installed.
    Act(Operation::Remove,Positive);
    Act(Operation::Remove,Negative);
    MILL(L.Wires==4 && L.Index(Gen)>=0 && M.CellId==Pack && M.StoredJ==Stored);
    MILL(C.Network.Valid && C.Network.Lift.Coupled() && !M.HeightM && M.StoredJ==Stored);
    const auto Water=A.VolumeUL;
    Act(Operation::Switch,Run);
    for (int Frame=0;Frame<1200;++Frame)
    {
        W.Advance(G,1./60.);
        MILL(std::abs(M.InputJ-Used)<1.e-8 && M.CellId==Pack && !M.Trip && A.VolumeUL==Water);
        MILL(std::abs(M.Balance(C.Network))<1.e-6);
    }
    MILL(L.Parts[L.Index(Limit)].Pressed && !M.RotorRadS && !M.Electric);
    MILL(M.HeightM>=.38 && M.LiftJ>14.9 && M.StoredJ+M.LiftJ<Stored);
    Act(Operation::Switch,Run);
    for (int Frame=0;Frame<60;++Frame) W.Advance(G,1./60.);
    MILL(MachineRecord::Capture(W,G,{1,2,G.Installation,5},Bytes));
    MILL(!Outlet.Bind(W,G,W.View.Seen,Wheel,Port,10));
    std::printf("Mill held height=%.8f m work=%.8f bank=%.8f heat=%.8f balance=%.3g J\n",
        M.HeightM,M.LiftJ,M.StoredJ,M.HeatJ,M.Balance(C.Network));
    return Stored;
}
}

int main()
{
    MILL(!Charge(40,.5,0.,false));
    const double Rated=Charge(40,.5,.015,true);
    const double LowHead=Charge(40,0.,.015,false);
    const double LowFlow=Charge(40,.5,.0075,false);
    const double OtherGears=Charge(30,.5,.015,false);
    MILL(LowHead<Rated && LowFlow<Rated && std::abs(OtherGears-Rated)>1.);
}
