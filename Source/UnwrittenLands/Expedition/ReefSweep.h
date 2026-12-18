#pragma once
#include <algorithm>
#include <cmath>
#include <span>

// Shared narrow phase for Landscape's clipped prisms. All inputs are in
// unscaled reef-local decimetres. X follows the passage. A prism supplies
// MinX,MaxX,MinY,MaxY,MinSum,MaxSum,MinDiff,MaxDiff,Bottom and Top.
namespace Expedition::Reef
{
struct Point { double X,Y,Z; };

// Conservative envelope about one linear sweep. Include any angular
// excursion and hull or passenger motion in the three half extents.
struct Sweep
{
    Point Start,End,Half;
};
enum class State { Invalid, Clear, Blocked };
struct Hit
{
    State Result=State::Invalid;
    double Time=0.;
    int Index=-1;
    Point Outward{};
    double InitialOverlap=0.; // nearest face of this prism, not a global depenetration
};

inline bool Local(Point P)
{
    return std::abs(P.X)<=1.e6 && std::abs(P.Y)<=1.e6 && std::abs(P.Z)<=1.e6;
}

// Test every occupied interval including tangency. A missing or malformed
// shape is unknown, never automatic authorization to pass.
template<class Prism>
Hit First(std::span<const Prism> Shapes,const Sweep& S)
{
    if (Shapes.empty() || Shapes.size()>32 || !Local(S.Start) || !Local(S.End) ||
        !Local(S.Half) || S.Half.X<0. || S.Half.Y<0. || S.Half.Z<0.) return {};
    Hit Best{State::Clear,1.};
    constexpr double Diagonal=.7071067811865475244;
    for (int I=0;I<int(Shapes.size());++I)
    {
        const auto& P=Shapes[I];
        double Enter=0.,Leave=1.,Inside=1.e30;
        Point Normal{};
        bool Valid=true;
        const auto Clip=[&](double A,double B,double H,double Min,double Max,Point Axis)
        {
            if (!(Min<=Max && Min>=-2.e6 && Max<=2.e6)) { Valid=false; return; }
            Min-=H;
            Max+=H;
            if (Enter==0. && A>=Min && A<=Max)
            {
                const double Gap=std::min(A-Min,Max-A)*(Axis.X!=0. && Axis.Y!=0. ? Diagonal : 1.);
                if (Gap<Inside)
                {
                    Inside=Gap;
                    const double Dir=A-Min<=Max-A ? -1. : 1.;
                    Normal={Dir*Axis.X,Dir*Axis.Y,Dir*Axis.Z};
                }
            }
            if (A==B)
            {
                if (A<Min || A>Max) Leave=-1.;
                return;
            }
            const double Sign=B>A ? -1. : 1.;
            const double Near=((B>A ? Min : Max)-A)/(B-A);
            const double Far=((B>A ? Max : Min)-A)/(B-A);
            if (Near>Enter)
            {
                Enter=Near;
                Normal={Sign*Axis.X,Sign*Axis.Y,Sign*Axis.Z};
            }
            Leave=std::min(Leave,Far);
        };
        const auto A=S.Start,B=S.End,H=S.Half;
        Clip(A.X,B.X,H.X,P.MinX,P.MaxX,{1.,0.,0.});
        Clip(A.Y,B.Y,H.Y,P.MinY,P.MaxY,{0.,1.,0.});
        Clip(A.X+A.Y,B.X+B.Y,H.X+H.Y,P.MinSum,P.MaxSum,{Diagonal,Diagonal,0.});
        Clip(A.X-A.Y,B.X-B.Y,H.X+H.Y,P.MinDiff,P.MaxDiff,{Diagonal,-Diagonal,0.});
        Clip(A.Z,B.Z,H.Z,P.Bottom,P.Top,{0.,0.,1.});
        if (!Valid) return {};
        if (Enter<=Leave && (Best.Result==State::Clear || Enter<Best.Time))
            Best={State::Blocked,Enter,I,Normal,Enter==0. ? Inside : 0.};
    }
    return Best;
}
}
