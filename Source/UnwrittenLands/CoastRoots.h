#pragma once
#include <algorithm>
#include <cmath>

namespace Coast
{
// Return the vertical correction in cm for a rigid SM_Marram root plane.
// A linear function on each clipped triangle reaches its maximum at a
// footprint vertex, a grid-edge crossing or a lattice node inside the patch.
template<class Vec, class Ground>
double MarramSeat(const Vec& Base,const Vec& Across,const Vec& Along,double Pitch,const Ground& Floor)
{
    // Rounded out from the blade bases at z=-6 in Tools/Marram.py, including
    // LOD2's wider roots. Blade tips and wind padding do not touch the floor.
    constexpr double Hull[][2]={{-10,-75},{44,-75},{74,-45},{74,30},
                                {46,58},{-32,58},{-73,17},{-73,-12}};
    double Gap=0.;
    auto Sample=[&](double X,double Y,double Z)
    {
        Gap=std::max(Gap,Z+.5-Floor(X,Y)); // Leave half a cm below the surface.
    };
    auto Point=[&](int I)
    {
        return Base+Across*Hull[I][0]+Along*Hull[I][1];
    };
    double Left=Base.X,Right=Base.X,Bottom=Base.Y,Top=Base.Y;
    Vec A=Point(7);
    for (int I=0;I<8;++I)
    {
        const Vec B=Point(I);
        Sample(B.X,B.Y,B.Z);
        Left=std::min(Left,B.X); Right=std::max(Right,B.X);
        Bottom=std::min(Bottom,B.Y); Top=std::max(Top,B.Y);
        auto Cross=[&](double From,double To)
        {
            const double Last=std::max(From,To);
            for (double C=(std::floor(std::min(From,To)/Pitch)+1.)*Pitch; C<Last; C+=Pitch)
            {
                const double T=(C-From)/(To-From);
                Sample(A.X+(B.X-A.X)*T,A.Y+(B.Y-A.Y)*T,A.Z+(B.Z-A.Z)*T);
            }
        };
        Cross(A.X,B.X);
        Cross(A.Y,B.Y);
        Cross(A.X+A.Y,B.X+B.Y); // Lower and upper triangles share X+Y = k*pitch.
        A=B;
    }
    const double Det=Across.X*Along.Y-Across.Y*Along.X;
    if (std::abs(Det)<1.e-10) return Gap;
    for (double Y=std::ceil(Bottom/Pitch)*Pitch;Y<=Top;Y+=Pitch)
    for (double X=std::ceil(Left/Pitch)*Pitch;X<=Right;X+=Pitch)
    {
        const double U=((X-Base.X)*Along.Y-(Y-Base.Y)*Along.X)/Det;
        const double V=((Y-Base.Y)*Across.X-(X-Base.X)*Across.Y)/Det;
        if (U< -73. || U>74. || V< -75. || V>58. ||
            U+V< -85. || U+V>104. || U-V< -90. || U-V>119.) continue;
        Sample(X,Y,Base.Z+Across.Z*U+Along.Z*V);
    }
    return Gap;
}
}
