#include "Hydrology/ShaftPort.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include <type_traits>

int main()
{
    using namespace Confluence::PortV1;
    static_assert(!std::is_copy_constructible_v<FShaftPort>);
    constexpr int64 Unit=1000000000;
    const FGuid World(1,2,3,4),Other(7,7,7,7);
    FStore A{World,FGuid(1,0,0,0),0,Unit,2*Unit,0.,1.};
    FStore B{World,FGuid(2,0,0,0),0,0,2*Unit,0.,1.};
    FRequest R{World,A.Id,B.Id,0,0,.5,4.,4.,0.,.8};
    FShaftPort Port(A,B);
    const auto Power=Port.Advance(1,A,B,R);
    assert(Power.IsSet() && Power->SignedUL==Unit/2 && Power->SignedM3s==1. &&
        std::abs(Power->AvailableJ-1961.33)<1.e-8 && A.VolumeUL+B.VolumeUL==Unit);
    assert(!Port.Advance(1,A,B,R).IsSet() && !Port.TakeJ(2,1,A,B,10.));
    assert(!Port.TakeJ(1,1,A,B,1962.) && !Port.TakeJ(1,1,A,B,std::numeric_limits<double>::quiet_NaN()));
    assert(Port.TakeJ(1,10,A,B,1000.) && !Port.TakeJ(1,10,A,B,1.) && !Port.TakeJ(1,9,A,B,1.));
    auto Stale=A;
    Stale.World=Other;
    assert(!Port.TakeJ(1,20,Stale,B,1.));
    assert(!Port.TakeJ(1,20,A,B,962.));
    assert(Port.TakeJ(1,20,A,B,Port.RemainingJ(1)) && !Port.TakeJ(1,30,A,B,.001));
    R.RevisionA=R.RevisionB=1;
    const auto Still=Port.Advance(2,A,B,R);
    assert(Still.IsSet() && Still->SignedUL==0 && !Port.TakeJ(2,1,A,B,.001));
    B.FloorM=1.;
    R.SignedM3s=-.2;
    const auto Back=Port.Advance(3,A,B,R);
    assert(Back.IsSet() && Back->SignedUL==-Unit/10 && Back->AvailableJ>0.);
    assert(!Port.Advance(4,A,B,R).IsSet() && !Port.TakeJ(3,20,A,B,.001));
    R.RevisionA=R.RevisionB=2;
    R.Efficiency=.81;
    assert(!Port.Advance(5,A,B,R).IsSet());
    R.Efficiency=.8;
    R.LimitM3s=5.;
    assert(!Port.Advance(6,A,B,R).IsSet() && A.Revision==2 && B.Revision==2);
    R.LimitM3s=4.;
    assert(Port.Advance(7,A,B,R).IsSet() && Port.RemainingJ(7)>0.);
    Port.Retire();
    assert(!Port.TakeJ(7,1,A,B,1.) && !Port.Advance(8,A,B,R).IsSet());
    std::printf("PASS finite supply %.3f m3/s %.2f J %.2f W, saturation, stale, reverse, retirement\n",
        Power->SignedM3s,Power->AvailableJ,Power->AvailableJ/.5);
}
