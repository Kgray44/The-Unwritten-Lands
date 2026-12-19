#pragma once
#include "ForestTiles.h"

namespace Verdant::Biosphere::ForestTiles
{
// Immutable owner returns only completed, signed, ordered tiles of this
// exact ticket. A missing tile is never treated as an empty forest.
inline constexpr double LargestSweepM=4.40*1.06+GuardM;
template<class Reader,class Visit>
bool Nearby(const Ticket& k,double x,double y,double reach,const Reader& read,Visit&& visit)
{
    if (!k.Valid() || !(std::abs(x)<=1024. && std::abs(y)<=1024. &&
        reach>=0. && reach<=16.)) return false;
    const int left=std::max(-Extent,int(std::floor((x-reach)/TileM)));
    const int right=std::min(Extent-1,int(std::floor((x+reach)/TileM)));
    const int south=std::max(-Extent,int(std::floor((y-reach)/TileM)));
    const int north=std::min(Extent-1,int(std::floor((y+reach)/TileM)));
    // A rectangle this short touches at most four half-open owners.
    // Enumerate tile then signed cell, independent of tile residency order.
    for (int v=south;v<=north;++v)
    for (int u=left;u<=right;++u)
    {
        const auto rows=read(k,u,v);
        if (!rows || rows->size()>MaxRows) return false;
        const int i0=std::max(u*Cells,int(std::floor((x-reach)/Pitch)));
        const int i1=std::min((u+1)*Cells-1,int(std::floor((x+reach)/Pitch)));
        const int j0=std::max(v*Cells,int(std::floor((y-reach)/Pitch)));
        const int j1=std::min((v+1)*Cells-1,int(std::floor((y+reach)/Pitch)));
        for (int j=j0;j<=j1;++j)
        {
            const auto bottom=Id(k.Seed,i0,j),top=Id(k.Seed,i1,j);
            auto p=std::lower_bound(rows->begin(),rows->end(),bottom,
                [](const Row& r,std::uint64_t id){return r.Tree.Id<id;});
            for (;p!=rows->end() && p->Tree.Id<=top;++p)
            {
                const double dx=p->Tree.X-x,dy=p->Tree.Y-y;
                if (dx*dx+dy*dy<=reach*reach) visit(*p);
            }
        }
    }
    return true;
}
template<class Reader>
std::optional<bool> Closed(const Ticket& k,double x,double y,double radiusM,const Reader& read)
{
    if (!(radiusM>=0. && radiusM<=8. && std::abs(x)+radiusM<=1024. &&
          std::abs(y)+radiusM<=1024.)) return {};
    bool blocked=false;
    if (!Nearby(k,x,y,radiusM+LargestSweepM,read,[&](const Row& p)
    {
        const double dx=x-p.Tree.X,dy=y-p.Tree.Y;
        const double d=radiusM+std::max(p.SweepM(),p.HoldM());
        if (dx*dx+dy*dy<=d*d) blocked=true;
    })) return {};
    return blocked;
}
}
