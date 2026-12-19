#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Local centimetres, independent of world generation and placement order.
namespace HearthShape
{
struct FRock
{
    double Radius,Depth,Width,Height,Twist;
};
constexpr int Stones=11;
constexpr FRock Rock(std::uint32_t Id,int Index)
{
    const unsigned N=(unsigned(Index)+Id%Stones)%Stones;
    return {42.+((N*7)%4),17.+((N*5)%6),23.+((N*5)%6),14.+((N*5)%9),double((N*7)%15)-7.};
}

struct FFlame
{
    double X,Y,Radius,Length,Curve;
};
constexpr FFlame Tongues[]={
    {-12.,-9.,5.5,22.,-4.},{13.,-7.,5.,18.,3.},{-7.,11.,6.,26.,5.},{9.,9.,5.,20.,-4.},
    {0.,0.,8.,34.,3.},{-10.,1.,4.,15.,-2.},{11.,0.,4.5,24.,-5.}
};
constexpr int Sides=8, Layers=4, Outer=4, Count=int(sizeof(Tongues)/sizeof(FFlame));
constexpr double BaseZ=14.;
struct FPoint { double X,Y,Z; };
inline FPoint Vertex(const FFlame& F,int Layer,int Side)
{
    constexpr double Height[]={0.,.27,.58,.83,1.};
    constexpr double Width[]={.7,1.,.65,.3,0.};
    constexpr double Sway[]={0.,.25,-.45,.24,1.};
    const double Phase=Side*6.283185307179586/Sides;
    const double Radius=Width[Layer]*F.Radius;
    return {F.X+Radius*std::cos(Phase)+F.Curve*Sway[Layer],
            F.Y+.8*Radius*std::sin(Phase),F.Length*Height[Layer]};
}
// Clockwise outward faces, shared ring vertices, one tip per tongue.
template<class F>
inline void Faces(int Start,F Add)
{
    for (int J=0;J<Layers;++J) for (int K=0;K<Sides;++K)
    {
        const int A=Start+J*Sides+K,B=Start+J*Sides+(K+1)%Sides;
        if (J+1<Layers) { Add(A,A+Sides,B); Add(B,A+Sides,B+Sides); }
        else Add(A,Start+Sides*Layers,B);
    }
}
struct FResponse { double Height, Lean; };
inline FResponse Weather(double Rain,double Gust,double Wind,double Flicker)
{
    return {std::clamp(1.+.25*Flicker-.55*Rain,.4,1.04),
            std::clamp(.015*Wind+.15*Gust,0.,.26)};
}
}
