#pragma once
#include "Province.h"
#include "Terra/ProvinceGrid.h"
#include "Ecoregions/District.h"
#include "Aesthetica/Foothill.h"
#include <vector>

namespace Verdant::Province
{
static_assert(TileM==Terra::Province::Span && ExtentM==Terra::Province::Half && PitchM==1);
inline constexpr int Edge=TileM+1;
inline constexpr int TileRadius=ExtentM/TileM;
struct Vertex
{
    float HeightCm,East,North,Up;
    Aesthetica::Foothill::Channels Material;
};
struct Tile
{
    int U,V;
    std::uint64_t Layout,Ground;
    // Row-major. XY = (U*64+i,V*64+j) island metres. Share one topology
    // across all sections. Never use a neighbour's private height estimate.
    std::vector<Vertex> Nodes;
    const Vertex& At(int i,int j) const {return Nodes[i+Edge*j];}
};

inline const auto& Topology()
{
    // Clockwise from above in the UE mesh. Match the support triangle's
    // anti-diagonal in every cell, including on negative tile coordinates.
    static const auto faces=[]{
        std::vector<int> t;
        t.reserve(6*TileM*TileM);
        for(int j=0;j<TileM;++j) for(int i=0;i<TileM;++i)
        {
            const int a=i+j*Edge,b=a+1,c=a+Edge,d=c+1;
            t.insert(t.end(),{a,c,b,d,b,c});
        }
        return t;
    }();
    return faces;
}

// Build off-thread against an immutable, retained pair. The publication
// owner checks the same ticket again before attaching render or collision.
template<class Terrain,class Current>
std::optional<Tile> MakeTile(const Chart& chart,const Terrain& ground,int u,int v,Current current)
{
    namespace D=Ecoregions::District;
    namespace M=Aesthetica::Foothill;
    if(u< -TileRadius || u>=TileRadius || v< -TileRadius || v>=TileRadius ||
       !current() || !ground.Valid() || chart.Seed!=ground.Seed()) return {};
    Tile tile{u,v,chart.Signature(),ground.Digest(),{}};
    if(!tile.Ground || tile.Layout!=ground.ChartSignature()) return {};
    tile.Nodes.reserve(Edge*Edge);
    for(int j=0;j<Edge;++j)
    {
        if(!current()) return {};
        for(int i=0;i<Edge;++i)
        {
            const int x=u*TileM+i,y=v*TileM+j;
            const auto s=ground.At(x,y);
            if(!s || s->X!=x || s->Y!=y || !(std::abs(s->ElevationM)<=512.)) return {};
            const double nx=s->SmoothX,ny=s->SmoothY,nz=s->SmoothZ;
            if(!(nz>0. && std::abs(nx*nx+ny*ny+nz*nz-1.)<.0001)) return {};
            std::optional<M::Channels> mat;
            if(s->ElevationM>0. && s->CoastM>=0. && s->BankM>=0.)
            {
                const auto c=D::Sample(D::At(*s,{chart.Affinity(x,y)}));
                if(!c) return {};
                mat=M::Pack(*s,D::Pressure(*c));
            }
            else mat=M::Submerged(*s);
            if(!mat) return {};
            tile.Nodes.push_back({float(100.*s->ElevationM),float(nx),float(ny),float(nz),*mat});
        }
    }
    if(!current()) return {};
    return tile;
}
}
