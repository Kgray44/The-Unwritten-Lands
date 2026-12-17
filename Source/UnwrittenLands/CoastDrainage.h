#pragma once
#include "CoastBends.h"

namespace Coast::Bends
{
// Route between the original spring and verified ocean outlet. Each row
// crosses the drainage corridor once. Compare paths through the whole
// corridor so a cheap early turn cannot strand the stream behind a spur.
// Input ground samples are metres on the uncut collision triangles.
template<class Ground>
bool Drain(const RillPoint* centre,double* offsets,int count,const Ground& ground)
{
    constexpr int Middle=8, Columns=2*Middle+1;
    constexpr double Step=.7, Unreachable=1.e20;
    struct Site { double X,Y,Z,East,North,Cost; };
    std::array<Site,Columns> from{},to{};
    std::array<std::array<unsigned char,Columns>,BendCapacity> parent;
    for (int i=0;i<count;++i)
    {
        const auto& a=centre[std::max(0,i-5)];
        const auto& b=centre[std::min(count-1,i+5)];
        const auto& p=centre[i];
        const double dx=b.X-a.X,dy=b.Y-a.Y,span=std::hypot(dx,dy);
        if (!(span>.001)) return false;
        const double scale=Ramp(.62,.96,span/(b.Along-a.Along))/span;
        for (int j=0;j<Columns;++j)
        {
            auto& site=to[j];
            site.Cost=Unreachable;
            if ((i==0 || i==count-1) && j!=Middle) continue;
            const double lateral=(j-Middle)*Step;
            const double x=p.X-dy*scale*lateral,y=p.Y+dx*scale*lateral;
            if (x*x+y*y<11.*11.) continue;
            // Average the fall line over four metres to avoid reacting
            // to the choice of triangle along a grid diagonal.
            const double east=.25*(ground(x-2.,y)-ground(x+2.,y));
            const double north=.25*(ground(x,y-2.)-ground(x,y+2.));
            site={x,y,ground(x,y),east,north,Unreachable};
            if (!i) { site.Cost=0.; continue; }
            for (int k=std::max(0,j-2);k<=std::min(Columns-1,j+2);++k)
            {
                const auto& q=from[k];
                if (q.Cost>=Unreachable) continue;
                const double u=x-q.X,v=y-q.Y,length=std::hypot(u,v);
                if (length<.45 || length>2.65) continue;
                const double gx=.5*(q.East+east),gy=.5*(q.North+north);
                const double slope=std::hypot(gx,gy);
                const double steep=Ramp(.075,.155,slope);
                const double alignment=(gx*u+gy*v)/std::max(.00001,slope*length);
                // Flat reaches can wander. On a hillside follow gravity
                // and penalize both cross-slope travel and uphill cuts.
                const double miss=lateral-offsets[i]*(1.-steep);
                const double cost=q.Cost+length*(.16+4.*steep*(1.-alignment))
                    +Mix(.11,.008,steep)*miss*miss+32.*std::max(0.,site.Z-q.Z);
                if (cost<site.Cost)
                {
                    site.Cost=cost;
                    parent[i][j]=static_cast<unsigned char>(k);
                }
            }
        }
        from=to;
    }
    if (!(from[Middle].Cost<Unreachable)) return false;
    for (int i=count-1,j=Middle;i>0;--i)
    {
        offsets[i]=(j-Middle)*Step;
        j=parent[i][j];
    }
    return true;
}
}
