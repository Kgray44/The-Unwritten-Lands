#pragma once
#include "ProvinceCorridor.h"
#include <memory>

// A terrain request for the existing V3 owners, not a second stand.
// Each segment needs a complete neighbourhood, even at a negative seam.
// Population, prior occupancy, bodies, transfer and live stages remain
// separate from the density of the underlying terrain.
namespace Terra::Province::BankOwners
{
using XY=Corridor::XY;
using Grid=Survey::Grid;
inline constexpr double LocalM=12.,BroadM=28.;
inline constexpr int HaloM=25; // GrowthLight Pad * Spacing, plus one face
static_assert(Span==64 && Across==32 && Half==1024 && Grid::B==16);

enum class Radius {Local,Broad};
struct Owner
{
    int X{},Y{};
    Radius Needed=Radius::Broad;
    int First{},Last{}; // edge ordinals, terminal point of each edge
    bool operator==(const Owner&) const=default;
};

// Clip crossings first. Otherwise the minimum occurs at a segment end
// or the projection of a box corner onto the closed chord.
inline double Separation2(XY a,XY b,int i,int j)
{
    const double x=Span*double(i),y=Span*double(j);
    const auto point=[&](XY p){
        const double u=p.X-std::clamp(p.X,x,x+Span),v=p.Y-std::clamp(p.Y,y,y+Span);
        return u*u+v*v;
    };
    double nearest=std::min(point(a),point(b));
    const double dx=b.X-a.X,dy=b.Y-a.Y,d=dx*dx+dy*dy;
    if (d>0.)
    {
        double lo=0.,hi=1.;
        const auto clip=[&](double p,double step,double base){
            if (!step) return p>=base && p<=base+Span;
            const double m=(base-p)/step,n=(base+Span-p)/step;
            lo=std::max(lo,std::min(m,n));hi=std::min(hi,std::max(m,n));
            return lo<=hi;
        };
        if (clip(a.X,dx,x) && clip(a.Y,dy,y)) return 0.;
        for (int corner=0;corner<4;++corner)
        {
            const double u=x+(corner%2)*Span-a.X,v=y+(corner/2)*Span-a.Y;
            const double t=std::clamp((u*dx+v*dy)/d,0.,1.);
            const double ex=u-t*dx,ey=v-t*dy;
            nearest=std::min(nearest,ex*ex+ey*ey);
        }
    }
    return nearest;
}

template<class Visit>
bool Each(XY a,XY b,double centreErrorM,const Visit& visit)
{
    if (!(centreErrorM>=0. && centreErrorM<=1. && Corridor::Range(a,b)<=3. &&
          std::abs(a.X)<Half && std::abs(a.Y)<Half)) return false;
    const double outer=BroadM+centreErrorM+1.e-8,inner=LocalM+centreErrorM+1.e-8;
    const auto tile=[](double x){return int(std::floor(x/Span));};
    for (int y=tile(std::min(a.Y,b.Y)-outer);y<=tile(std::max(a.Y,b.Y)+outer);++y)
        for (int x=tile(std::min(a.X,b.X)-outer);x<=tile(std::max(a.X,b.X)+outer);++x)
        {
            const double d=Separation2(a,b,x,y);
            if (d>outer*outer) continue;
            // Never clip the query at the island's bounding square.
            if (x< -16 || x>=16 || y< -16 || y>=16 ||
                visit(x,y,d<=inner*inner?Radius::Local:Radius::Broad)!=true) return false;
        }
    return true;
}

// Caller verifies the complete live receipts for all required slots of
// the same chart, ground, population ticket, generations and water window.
// A declared empty owner can be complete. A missing owner cannot.
struct Coverage {bool Local=false,Broad=false;};
template<class Present>
Coverage Read(XY a,XY b,double error,const Present& present)
{
    Coverage out{true,true};
    if (!Each(a,b,error,[&](int i,int j,Radius radius){
        if (present(i,j)!=true)
        {
            out.Broad=false;
            if (radius==Radius::Local) out.Local=false;
        }
        return true;
    })) return {};
    return out;
}

struct Draft
{
    std::uint64_t Layout{},Terrain{};
    std::vector<Owner> Tiles; // stable first-touch order, each owner once
    int LocalCount=0,Initial=0,Required=0;
    int VertexBudget() const {return Required*289+33400;}
    bool Fits() const {return !Tiles.empty() && VertexBudget()<=420000;}
};

// Apply only to a scratch grid between Corridor::Include and Build.
// No in-place expansion of an existing registered bed. Always include
// the complete owners (not just a narrow walking strip) and growth halo.
// Failure or over-budget leaves the input byte-for-byte untouched.
// A missing result and a non-fitting result are different diagnostics.
inline std::optional<Draft> Prepare(const Ground& g,const Landing::Chart& chart,
    const Corridor::Trail& t,Grid& grid,const std::atomic_bool& cancel,
    Radius scope,double error,bool stage)
{
    if (!g.Valid() || chart.Signature()!=g.ChartSignature() || chart.Seed!=g.Seed() ||
        t.Layout!=g.ChartSignature() || t.Terrain!=g.Digest() ||
        !(t.Complete() || t.Finish==Corridor::End::Quiet) ||
        t.Points.size()<2 || t.Points.size()>16384 || t.Points.front()!=chart.Start ||
        (scope!=Radius::Local && scope!=Radius::Broad) || cancel.load()) return {};
    auto scratch=std::make_unique<Grid>(grid);
    if (!Corridor::Include(g,chart,t,*scratch) || scratch->Base!=grid.Base) return {};
    Draft d{};
    d.Layout=t.Layout;d.Terrain=t.Terrain;d.Initial=grid.Fine;
    std::array<int,Across*Across> index{};
    for (int edge=1;edge<int(t.Points.size());++edge)
    {
        if (cancel.load()) return {};
        const auto add=[&](int x,int y,Radius need){
            if (scope==Radius::Local && need==Radius::Broad) return true;
            int& id=index[x+16+Across*(y+16)];
            if (!id)
            {
                d.Tiles.push_back({x,y,need,edge,edge});
                id=int(d.Tiles.size());
            }
            auto& owner=d.Tiles[id-1];
            if (need==Radius::Local) owner.Needed=need;
            owner.Last=edge;
            return true;
        };
        if (!Each(t.Points[edge-1],t.Points[edge],error,add)) return {};
    }
    for (const auto& tile:d.Tiles)
    {
        if (cancel.load()) return {};
        d.LocalCount+=int(tile.Needed==Radius::Local);
        const int x=tile.X*Span+Half,y=tile.Y*Span+Half;
        if (x<HaloM || y<HaloM || x+Span+HaloM>=2*Half || y+Span+HaloM>=2*Half) return {};
        for (int j=(y-HaloM)/Grid::B;j<=(y+Span+HaloM)/Grid::B;++j)
            for (int i=(x-HaloM)/Grid::B;i<=(x+Span+HaloM)/Grid::B;++i)
                if (!scratch->Dense(i,j))
                {
                    scratch->Base[j*Grid::N+i]=0;
                    ++scratch->Fine;
                }
    }
    d.Required=scratch->Fine;
    if (cancel.load()) return {};
    if (stage && d.Fits()) grid=std::move(*scratch);
    return d;
}
}
