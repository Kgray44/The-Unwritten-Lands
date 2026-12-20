#pragma once
#include "ForgeArt.h"

namespace Ingenuity::Forge::WinchArt
{
using namespace Millwright;
inline const FLinearColor Fibre(.52f,.284f,.093f,.82f);
inline const FLinearColor Oxide(.06f,.116f,.122f,.71f);

inline void Barrel(FJoinery& Out,const Part& P)
{
    const FVector X=FVector::ForwardVector;
    ForgeArt::FPattern Turn{Out,5.};
    const double R=P.BarrelCm;
    Turn.Ring(-4.,4.,3.,R-.2,Gunmetal);
    // Retaining flanges with bright index marks, a keyed bronze boss,
    // dead turns and shallow circumferential single-layer grooves.
    for (double Side:{-1.,1.})
    {
        Turn.Ring(4.5*Side-.5,4.5*Side+.5,3.,R+2.,Oxide,48,true);
        Turn.Ring(4.85*Side-.15,4.85*Side+.15,R+1.37,R+2.,Bronze);
    }
    Turn.Ring(-5.08,-4.93,3.,3.95,Bronze,28);
    for (int I=0;I<20;++I)
    {
        const double A=(I-9.5)*.4;
        Out.Rim(X*A,R-.25,R+(I<2 ? .18 : -.13),.32,I<2 ? Fibre : Gunmetal,28);
    }
    for (int I=0;I<8;++I)
    {
        const auto V=ForgeArt::Radial(I*Tau/8.);
        Turn.Pin(V*(R+.37)-X*5.,.46,.47,I ? Bronze : Cream,8);
        Out.Rail(V*4.-X*5.03,V*(R+1.2)-X*5.03,.16,.47,I ? Gunmetal : Vermilion);
    }
}

inline void LoadShoe(FJoinery& Base,FJoinery& Car,FJoinery& Rope,const Part& P,bool Lug=false)
{
    const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
    ForgeArt::FPattern Turn{Car,5.};
    // The bed is the permanent pick target. The raised stack, bail and
    // exposed single fall move independently of that support.
    Base.Rail(-Z*7.4-X*4.,-Z*7.4+X*54.8,1.25,13.,Gunmetal,Z);
    Base.Rail(-Z*7.4-X*4.-Y*6.5,-Z*7.4-X*4.+Y*6.5,1.9,1.7,Bronze);
    for (const double S:{-1.,1.})
        Base.Rail(-Z*7.+Y*(5.*S),-Z*7.+Y*(5.*S)+X*8.,1.1,1.3,Oak);
    Turn.Pin({0.,0.,-.5},6.04,8.4,Oxide,32);
    Turn.Pin({-4.25,0.,-.5},4.75,.67,Bronze,32);
    Turn.Pin({-4.63,0.,-.5},4.15,.22,Gunmetal,32);
    const int Bars=P.PayloadKg==8. ? 4 : P.PayloadKg==4. ? 2 : 1;
    for (int I=0;I<Bars;++I)
    {
        const FVector C(-4.83,1.4*(I-.5*(Bars-1)),-.5);
        Car.Rail(C-Z*2.3,C+Z*2.3,.32,.72,Cream);
    }
    Car.Rim(Z*6.,1.16,2.,1.7,Bronze,20);
    Car.Rail(X*3.5+Z*3.,X*3.5+Z*7.8,1.65,4.8,Vermilion);
    if (Lug) Car.Rail(X*3.5+Y*4.5,X*3.5+Y*11.,1.6,2.3,Vermilion,Z);
    Rope.Rim(Z*.5,.015,.2,1.,Fibre,12,Z);
}

inline void Roller(FJoinery& Base,FJoinery& Lever,bool Bed=false)
{
    const FVector X=FVector::ForwardVector,Z=FVector::UpVector;
    ForgeArt::FPattern Turn{Base,7.};
    Turn.Pin(X*4.5,12.,5.,Gunmetal,32);
    Turn.Ring(-5.8,3.,.86,11.,Oxide);
    Turn.Pin(-X*5.73,4.75,.8,Bronze,28);
    Turn.Pin(-X*6.2,3.41,.55,Cream,20);
    // Spring-loaded trip finger on the negative X face, clear of the
    // central fall. Marker rotation follows contact travel.
    const FVector Tip=Bed ? FVector(0.,12.5,1.7) : -Z*2.5;
    Lever.Rail(-X*6.6,-X*43.+Tip,1.25,1.34,Gunmetal);
    Lever.Rim(-X*44.5+Tip,.45,1.7,2.2,Vermilion,18);
    Lever.Rail(-X*6.8,-X*6.8+Z*3.,.52,.78,Vermilion);
}
}
