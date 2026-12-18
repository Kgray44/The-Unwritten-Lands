#include "../../Source/UnwrittenLands/Engineering/Copper.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity::Forge::Copper;

namespace
{
void Require(bool Ok,int Line)
{
    if (Ok) return;
    std::fprintf(stderr,"Copper check failed at line %d\n",Line);
    std::exit(1);
}
#define CHECK(X) Require((X),__LINE__)
bool Near(double A,double B) { return std::abs(A-B)<1.e-10; }
void Off(const Circuit& C,bool Trip=false)
{
    CHECK(C.Valid && C.Trip==Trip && C.Drag==0. && C.Light==0. && C.Amps==0.);
    for (double W : C.Lamps) CHECK(W==0.);
}
void Loaded(const Circuit& C,double I,double LampR,double LossR)
{
    CHECK(C.Valid && !C.Trip && Near(C.Amps,I) && Near(C.Drag,3.*I));
    CHECK(Near(C.Light,LampR*I*I) && Near(C.Drag-C.Light,LossR*I*I));
}
}

int main()
{
    using enum Device;
    Device Loads[]={Generator,Lamp,Lamp,Closed,Lamp};
    const Lead Series[]={{0,2,1.},{3,4,1.},{5,6,1.},{7,1,1.}};
    const auto S=Solve(Loads,Series,0);
    Loaded(S,3./24.6,24.,.6);
    CHECK(Near(S.Lamps[1],S.Light*.5) && Near(S.Lamps[2],S.Lamps[1]));
    Loads[3]=Open;
    Off(Solve(Loads,Series,0));
    Off(Solve(Loads,{},0));

    // Unequal cable lengths and one dangling lamp on the positive rail.
    const Lead Parallel[]={{2,0,1.},{1,3,1.},{0,4,2.},{5,1,2.},{0,8,1.}};
    const auto P=Solve(Loads,Parallel,0);
    const double R=1./(1./12.04+1./12.08), I=3./(.5+R);
    const double A=I*R/12.04, B=I*R/12.08;
    CHECK(P.Valid && !P.Trip && Near(P.Amps,I) && P.Lamps[4]==0.);
    CHECK(Near(P.Lamps[1],12.*A*A) && Near(P.Lamps[2],12.*B*B));
    CHECK(Near(P.Drag-P.Light,.5*I*I+.04*A*A+.08*B*B));

    // A balanced bridge has no voltage across its diagonal lamp.
    const Device Bridge[]={Generator,Lamp,Lamp,Lamp,Lamp,Lamp};
    const Lead Arms[]={{0,2,1.},{3,4,1.},{5,1,1.},{0,6,1.},{7,8,1.},{9,1,1.},{3,10,1.},{7,11,1.}};
    const auto H=Solve(Bridge,Arms,0);
    Loaded(H,3./12.53,12.,.53);
    CHECK(Near(H.Lamps[5],0.));

    Device Split[]={Generator,Lamp,Generator,Lamp,Open};
    const Lead Islands[]={{0,2,2.},{3,1,3.},{4,6,1.},{7,5,1.},{0,8,1.},{9,4,1.}};
    const auto Left=Solve(Split,Islands,0),Right=Solve(Split,Islands,2);
    Loaded(Left,3./12.6,12.,.6);
    Loaded(Right,3./12.54,12.,.54);
    CHECK(Left.Lamps[1]==Left.Light && Left.Lamps[3]==0.);
    CHECK(Right.Lamps[1]==0. && Right.Lamps[3]==Right.Light);
    // Reverse the left rotor. Torque opposes rotation and lamp power is positive.
    constexpr double Omega=-7.;
    const double Current=3.*Omega/12.6;
    CHECK(Near(Left.Amps*Omega,Current) && Near(-Left.Drag*Omega,-3.*Current));
    CHECK(Near(Left.Light*Omega*Omega,12.*Current*Current));
    Split[4]=Closed;
    CHECK(!Solve(Split,Islands,0).Valid && !Solve(Split,Islands,2).Valid);

    // A switch across an operating lamp creates a short only on that island.
    const Lead Bypass[]={{0,2,2.},{3,1,3.},{4,6,1.},{7,5,1.},{0,8,1.},{9,1,1.}};
    Off(Solve(Split,Bypass,0),true);
    Loaded(Solve(Split,Bypass,2),3./12.54,12.,.54);
    Split[4]=Open;
    Loaded(Solve(Split,Bypass,0),3./12.6,12.,.6);
    const Lead MissingReturn[]={{0,2,1.},{3,8,1.},{9,1,1.},{4,6,1.}};
    Off(Solve(Split,MissingReturn,0));
    Off(Solve(Split,MissingReturn,2));
    const Lead SameRail[]={{0,2,1.},{3,0,1.}};
    Off(Solve(Split,SameRail,0));
    const Lead Overload[]={{0,2,1.},{3,1,1.},{0,4,1.},{5,1,1.},{0,8,1.},{9,1,1.}};
    Off(Solve(Loads,Overload,0),true);

    Lead Shunt[]={{0,1,225.}};
    Loaded(Solve(Loads,Shunt,0),.6,0.,5.); // exactly 6 A at rated speed
    Shunt[0].LengthM=224.99;
    Off(Solve(Loads,Shunt,0),true);
    for (double Length : {0.,-1.,1001.,std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::infinity()})
    {
        Shunt[0].LengthM=Length;
        CHECK(!Solve(Loads,Shunt,0).Valid);
    }
    Shunt[0]={0,10,1.};
    CHECK(!Solve(Loads,Shunt,0).Valid && !Solve(Loads,{},1).Valid);
    Shunt[0]={0,0,1.};
    CHECK(!Solve(Loads,Shunt,0).Valid);
    Shunt[0]={-1,1,1.};
    CHECK(!Solve(Loads,Shunt,0).Valid);
    const Device NoPost[]={Generator,Other};
    CHECK(!Solve(NoPost,SameRail,0).Valid);
    std::array<Device,32> Full;
    Full.fill(Lamp);
    Full[31]=Generator;
    std::array<Lead,24> Wires{};
    Wires[0]={62,0,1.};
    for (int K=1;K<23;++K) Wires[K]={2*K-1,2*K,1.};
    Wires[23]={45,63,1.};
    Loaded(Solve(Full,Wires,31),3./276.98,276.,.98);
    std::array<Lead,25> Excess{};
    CHECK(!Solve(Full,Excess,31).Valid);
    std::printf("Copper series %.9g W parallel %.9g W at 10 rad/s\n",100.*S.Light,100.*P.Light);
}
