#pragma once
#include "ShoreGrid.h"
#include <cmath>

namespace Coast
{
// All positions are in metres on the original (undisplaced) sea mesh.
struct OutletGrid
{
    double X,Y,U,V,Cell;

    bool Near(double x,double y) const
    {
        // Include an entire original triangle beyond the longest split.
        const double radius=21.+1.5*Cell;
        return std::abs(x-X)<radius && std::abs(y-Y)<radius;
    }

    bool Split(double x,double y,double depth,int level) const
    {
        if (std::abs(x)>=120.*Cell || std::abs(y)>=120.*Cell) return false;
        const double along=(x-X)*U+(y-Y)*V;
        const double side=std::abs((x-X)*V-(y-Y)*U);
        // A quarter metre at the contact line, half a metre outside
        // it and one metre in the fading jet. Stop below the swell.
        if (along< -8. || along>18. || side>7. || depth< -1.1 || depth>3.5) return false;
        double pitch=1.;
        if (along>=-6. && along<=13. && side<=5.5 && depth<=2.) pitch=.5;
        if (along>=-4. && along<=9. && side<=4. && depth<=1.25) pitch=.25;
        return Cell>pitch*(2<<level);
    }

    // Decisions depend on the edge, never the face that found it first.
    // Each selected edge must return the same index from either side.
    template<class Mid,class Emit>
    void Refine(int a,int b,int c,Mid& mid,Emit& emit,int level=0) const
    {
        if (level<4)
        {
            const int v[]={a,b,c};
            const int m[]={mid(a,b,level),mid(b,c,level),mid(c,a,level)};
            if (ShoreFan(v,m,[&](int i,int j,int k){Refine(i,j,k,mid,emit,level+1);})) return;
        }
        emit(a,b,c);
    }
};
}
