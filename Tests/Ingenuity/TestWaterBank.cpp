#include "WaterDrive.h"
#include <cstdio>
#include <cstdlib>

using namespace Ingenuity::Forge;
using namespace Confluence::PortV1;
#define CHECK_FLOW(X) do {if (!(X)) { std::fprintf(stderr,"Water bank %d: %s\n",__LINE__,#X);std::exit(1); }}while(false)

// Two independent controls with the same initial water, gears and load.
// No replenishment. A stopped outlet must not stop electrical accounting.
static void Trial(bool Throttled)
{
    Layout L;
    auto Put=[&](Kind K,double Y,double X,int Count=20,double Spin=0.)
    {
        auto P=Make(K,Count);
        P.Pos={X,Y,142.}; P.Spin=Spin;
        const auto Id=L.Next;
        CHECK_FLOW(L.Put(P));
        return Id;
    };
    Put(Kind::Bearing,-80.,35.);
    Put(Kind::Shaft,-80.,0.);
    const auto Wheel=Put(Kind::Flywheel,-80.,-17.);
    Put(Kind::Gear,-80.,0.,40);
    Put(Kind::Bearing,-20.,35.);
    Put(Kind::Shaft,-20.,0.);
    Put(Kind::Gear,-20.,0.,20,Tau/40.);
    const auto Gen=Put(Kind::Generator,-20.,-27.);
    const auto Pack=Put(Kind::Battery,65.,33.);
    const auto Lamp=Put(Kind::Lamp,185.,33.);
    // A single gear mesh reverses the shaft. Generator 1 is now positive.
    CHECK_FLOW(L.Connect({0,Gen,Pack,1,0}));
    CHECK_FLOW(L.Connect({0,Pack,Gen,1,0}));
    CHECK_FLOW(L.Connect({0,Pack,Lamp,0,0}));
    CHECK_FLOW(L.Connect({0,Lamp,Pack,1,1}));
    WaterDrive Machine;
    CHECK_FLOW(Machine.Mount(L,Wheel,10));
    const auto& T=Machine.Network();
    const auto& M=Machine.State();
    CHECK_FLOW(T.Ratios[L.Index(Gen)]==-2. && M.CellId==Pack && !M.StoredJ);
    const StoreKey World{1,2,3,4};
    constexpr std::int64_t Unit=1000000000;
    FStore A{World,StoreKey{1,0,0,0},0,Unit,2*Unit,0.,1.};
    FStore B{World,StoreKey{2,0,0,0},0,0,2*Unit,0.,1.};
    FShaftPort Supply(A,B);
    FRequest R{World,A.Id,B.Id,0,0,.5,0.,4.,0.,.8};
    double Taken=0.,Peak=0.,BankOnly=0.;
    for (std::uint64_t Tick=1;Tick<=110;++Tick)
    {
        const bool Open=Tick<=(Throttled ? 30u : 1u);
        R.SignedM3s=Open ? (Throttled ? .015 : 4.) : 0.;
        R.RevisionA=A.Revision; R.RevisionB=B.Revision;
        const std::int64_t Old=A.VolumeUL;
        const auto Out=Machine.Advance(Supply,Tick,A,B,R);
        CHECK_FLOW(Out.Accepted && Out.Published && !M.Trip && A.VolumeUL+B.VolumeUL==Unit);
        CHECK_FLOW(std::abs(Out.TakenJ-Out.DeltaKineticJ-Out.DeltaStoredJ-Out.LightJ-Out.HeatJ)<1.e-7);
        CHECK_FLOW(std::abs(Out.AvailableJ-Out.UnallocatedJ-Out.TakenJ)<1.e-7);
        CHECK_FLOW(std::abs(M.Balance(T))<1.e-7 && Out.HeatJ>=-1.e-8);
        Taken+=Out.TakenJ;
        Peak=std::max(Peak,M.StoredJ);
        if (Open)
        {
            CHECK_FLOW(A.VolumeUL<Old && Out.FlowM3s>0. && Out.TakenJ>0.);
            if (!Throttled) CHECK_FLOW(Out.FlowM3s==1. && Out.HeadM==.5 &&
                std::abs(Out.AvailableJ-1961.33)<1.e-7 && Out.TakenJ<=29.41995+1.e-8);
            else CHECK_FLOW(std::abs(Out.FlowM3s-.015)<1.e-8);
        }
        else
        {
            CHECK_FLOW(A.VolumeUL==Old && !Out.FlowM3s && !Out.AvailableJ && !Out.TakenJ);
            if (Out.DeltaStoredJ<0. && Out.LightJ>0. && M.StoredJ>0.)
            {
                const auto& D=T.Motor.Mode(M.Omega,0.,M.StoredJ);
                if (!D.InputA(M.Omega,0.) && D.CellA(M.Omega,0.)<0. &&
                    std::abs(Out.DeltaStoredJ)+1.e-8>=Out.LightJ) BankOnly+=Out.LightJ;
            }
        }
        const auto Saved=M.StoredJ,Energy=M.InputJ,Angle=Machine.Parts().Parts[L.Index(Gen)].Spin;
        CHECK_FLOW(!Machine.Advance(Supply,Tick,A,B,R).Accepted && M.StoredJ==Saved &&
                   M.InputJ==Energy && Machine.Parts().Parts[L.Index(Gen)].Spin==Angle);
    }
    CHECK_FLOW(!M.Electric && !M.Turning && !M.StoredJ && !M.OutputW && M.LightJ>0.);
    CHECK_FLOW(!M.LightWatts(T,L.Index(Lamp)));
    CHECK_FLOW(std::abs(M.HeatJ+M.LightJ-Taken)<1.e-7);
    if (Throttled) CHECK_FLOW(Peak>10. && BankOnly>5. && B.VolumeUL<Unit/2);
    else CHECK_FLOW(!Peak && !BankOnly && B.VolumeUL==Unit/2);
    std::printf("Valve %s %.6f m3 shaft %.8f J peak %.8f J light %.8f J heat %.8f J bank-only samples %.8f J residual %.3g J\n",
        Throttled ? "15 L/s" : "4 m3/s",double(B.VolumeUL)/1.e9,Taken,Peak,M.LightJ,M.HeatJ,BankOnly,M.Balance(T));
}

int main()
{
    Trial(false);
    Trial(true);
    return 0;
}
