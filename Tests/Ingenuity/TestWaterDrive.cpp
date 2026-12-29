#include "WaterDrive.h"
#include <cstdio>
#include <cstdlib>
#include <type_traits>
using namespace Ingenuity::Forge;
using namespace Confluence::PortV1;
#define WHEEL(X) do {if (!(X)) {std::fprintf(stderr,"Water drive %d: %s\n",__LINE__,#X);std::exit(1);}}while(false)

int main()
{
    static_assert(!std::is_copy_constructible_v<WaterDrive>);
    Layout L;
    auto Fit=[&](Kind K,double Y,double X,int Teeth=20,double Turn=0.)
    {
        auto P=Make(K,Teeth);
        P.Pos={X,Y,142.}; P.Spin=Turn;
        const auto Id=L.Next;
        WHEEL(L.Put(P));
        return Id;
    };
    Fit(Kind::Bearing,-80.,35.);
    Fit(Kind::Shaft,-80.,0.);
    const auto Wheel=Fit(Kind::Flywheel,-80.,-17.); // visible ahead of the large driver
    Fit(Kind::Gear,-80.,0.,40);
    Fit(Kind::Bearing,-20.,35.);
    Fit(Kind::Shaft,-20.,0.);
    Fit(Kind::Gear,-20.,0.,20,Tau/40.);
    const auto Gen=Fit(Kind::Generator,-20.,-27.);
    const auto Lamp=Fit(Kind::Lamp,125.,33.);
    WHEEL(L.Connect({0,Gen,Lamp,0,0}) && L.Connect({0,Lamp,Gen,1,1}));
    WaterDrive D;
    WHEEL(!D.Mount(L,Lamp,10) && D.Mount(L,Wheel,10) && !D.Mount(L,Wheel,10));
    const auto& T=D.Network();
    WHEEL(T.Valid && T.Ratios[L.Index(Gen)]==-2. && T.Generator>0.);
    const StoreKey World{1,2,3,4};
    constexpr std::int64_t Unit=1000000000;
    FStore A{World,StoreKey{1,0,0,0},0,Unit,2*Unit,0.,1.};
    FStore B{World,StoreKey{2,0,0,0},0,0,2*Unit,0.,1.};
    FRequest R{World,A.Id,B.Id,0,0,.5,4.,4.,0.,.8};
    FShaftPort P(A,B);
    const auto First=D.Advance(P,1,A,B,R);
    const auto& M=D.State();
    WHEEL(First.Accepted && First.Published && First.FlowM3s==1. && First.HeadM==.5);
    WHEEL(std::abs(First.AvailableJ-1961.33)<1.e-8 && A.VolumeUL==Unit/2 && B.VolumeUL==Unit/2);
    WHEEL(First.TakenJ>0. && First.TakenJ<First.AvailableJ && First.LightJ>0. && First.HeatJ>0.);
    WHEEL(First.TakenJ<=29.41995+1.e-8 && std::abs(First.TakenJ+First.UnallocatedJ-First.AvailableJ)<1.e-8);
    WHEEL(std::abs(First.TakenJ-First.DeltaKineticJ-First.LightJ-First.HeatJ)<1.e-8);
    WHEEL(!M.Trip && M.Omega>0. && M.InputJ==First.TakenJ && D.Parts().Parts[L.Index(Gen)].Spin!=0.);
    const auto Before=M.Omega;
    WHEEL(!D.Advance(P,1,A,B,R).Accepted && !P.TakeJ(1,10,A,B,.01) && M.Omega==Before);
    WHEEL(!P.TakeJ(1,11,A,B,First.AvailableJ) && P.TakeJ(1,11,A,B,First.UnallocatedJ));
    WHEEL(P.RemainingJ(1)==0. && !P.TakeJ(1,12,A,B,.01));
    R.RevisionA=R.RevisionB=1;
    const auto Equal=D.Advance(P,2,A,B,R);
    WHEEL(Equal.Accepted && Equal.Published && !Equal.FlowM3s && !Equal.TakenJ && M.Omega<Before);
    WHEEL(Equal.LightJ>0. && std::abs(Equal.DeltaKineticJ+Equal.HeatJ+Equal.LightJ)<1.e-8);
    for (std::uint64_t Tick=3;Tick<80 && M.Turning;++Tick) WHEEL(D.Advance(P,Tick,A,B,R).Published);
    WHEEL(!M.Turning && M.Omega==0. && M.InputJ==First.TakenJ && std::abs(M.Balance(T))<1.e-8);
    // Independent reverse outlet. Neither the stores nor the datum of
    // the original trial change when the reverse fixture is exercised.
    FStore Empty{World,StoreKey{3,0,0,0},0,0,2*Unit,0.,1.};
    FStore Full{World,StoreKey{4,0,0,0},0,Unit,2*Unit,0.,1.};
    FShaftPort Other(Empty,Full);
    WaterDrive Return;
    WHEEL(Return.Mount(L,Wheel,20));
    FRequest Opposite{World,Empty.Id,Full.Id,0,0,.5,-.2,4.,0.,.8};
    const auto Back=Return.Advance(Other,1,Empty,Full,Opposite);
    WHEEL(Back.Accepted && Back.Published && Back.FlowM3s<0. && Back.AvailableJ>0. &&
        !Back.TakenJ && !Return.State().Omega && Empty.VolumeUL+Full.VolumeUL==Unit);
    WHEEL(!Return.Advance(Other,2,Empty,Full,Opposite).Accepted && !Return.State().InputJ);
    WHEEL(A.VolumeUL==Unit/2 && B.VolumeUL==Unit/2 && M.InputJ==First.TakenJ);
    std::printf("wheel flow %.6f m3/s, head %.6f m, bound %.6f J, draw %.9f J, share %.9f J, omega %.9f, lamp %.9f J, heat %.9f J, coast lamp %.9f J, final residual %.3g J\n",
        First.FlowM3s,First.HeadM,First.AvailableJ,First.TakenJ,First.UnallocatedJ,Before,First.LightJ,First.HeatJ,M.LightJ-First.LightJ,M.Balance(T));
}
