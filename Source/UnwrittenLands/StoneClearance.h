#pragma once
#include <algorithm>
#include <cmath>

namespace Coast
{
// Support planes in the island's horizontal coordinates, in centimetres.
// Project the whole tilted rock, including any overhang above the roots.
struct StoneOutline
{
    static constexpr int Directions=8;
    static constexpr double Diag=.7071067811865475244;
    static constexpr double X[Directions]={1,Diag,0,-Diag,-1,-Diag,0,Diag};
    static constexpr double Y[Directions]={0,Diag,1,Diag,0,-Diag,-1,-Diag};
    double Limits[Directions];
    bool Bank=false;

    StoneOutline() { for (double& Limit : Limits) Limit=-1.e30; }
    void Include(double A,double B)
    {
        for (int I=0;I<Directions;++I)
            Limits[I]=std::max(Limits[I],X[I]*A+Y[I]*B);
    }

    // Signed distance to the most restrictive support plane. A square
    // metre can straddle the edge even when its centre lies inside.
    double EdgeGap(double A,double B,int* Face=nullptr) const
    {
        double gap=-1.e30;
        for (int I=0;I<Directions;++I)
        {
            const double d=X[I]*A+Y[I]*B-Limits[I];
            if (d<=gap) continue;
            gap=d;
            if (Face) *Face=I;
        }
        return gap;
    }

    // The patch shrinks toward its planted anchor. The shader displacement
    // bound does not scale with the mesh, so reserve it before sizing.
    double Fit(const StoneOutline& Patch,double A,double B,double Gust,double BladeTravel=1.e30) const
    {
        double Ratio=0.;
        for (int I=0;I<Directions;++I)
        {
            const double Gap=X[I]*A+Y[I]*B-Limits[I]-1.;
            const double Room=Gap-Gust;
            const double Need=Patch.Limits[(I+4)%Directions];
            if (Room>=Need && Room>=0.) return 1.;
            if (Room>0.) Ratio=std::max(Ratio,Room/Need);
            // The material bounds motion by both its absolute cap and
            // the length of a tilted blade. Either separation is safe.
            if (Gap>0. && !Bank && BladeTravel<Gust*10.)
                Ratio=std::max(Ratio,std::min(1.,Gap/(Need+BladeTravel)));
        }
        return Ratio;
    }
};
}
