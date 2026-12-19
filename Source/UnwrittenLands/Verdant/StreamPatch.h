#pragma once
#include "../CoastRill.h"

namespace Verdant::StreamPatch
{
// One four-metre cell has a 15 by 15 interior. The surrounding rim is
// projected at first encounter by the owner of the island bed.
inline constexpr int InnerSide=15, PerCell=InnerSide*InnerSide, BatchSize=32;
struct Cell { int Key,First,Last; };
struct Point { Coast::RillVertex V; Coast::RockStrike Strike; };

template<class Position>
inline void Project(const Coast::Rill& Curve,const Coast::Field& Field,
                    std::span<const Unwritten::Reach::FTerms> Reaches,
                    const Position* Sites,const Cell& Patch,Point* Out)
{
    const int X0=Patch.Key%257-128,Y0=Patch.Key/257-128;
    for (int B=1;B<=InnerSide;++B)
    for (int A=1;A<=InnerSide;++A)
    {
        const int I=X0*(InnerSide+1)+A,J=Y0*(InnerSide+1)+B;
        const auto F=Coast::RillFace(double(I)/Curve.Divisions,double(J)/Curve.Divisions);
        const int K=(F.Y+128)*257+128+F.X;
        const double H=F.At(Sites[K].Z,Sites[K+F.Step].Z,Sites[K+257*F.Step].Z);
        auto& Sample=Out[(B-1)*InnerSide+A-1];
        Sample.V=Curve.Vertex(Field,I*Curve.Pitch,J*Curve.Pitch,H*.01,
                              Patch.First,Patch.Last,Reaches,&Sample.Strike);
    }
}
}
