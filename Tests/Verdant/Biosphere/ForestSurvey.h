// Portable province qualification on the real Ground + frozen caller masks.
// This can be used directly by the Core harness with no replacement reader.
#pragma once
#include "Verdant/Biosphere/ForestSurface.h"
#include "Verdant/Biosphere/ProvinceFloor.h"
#include <cassert>
#include <bit>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

#ifdef NDEBUG
#error Keep qualification assertions enabled
#endif

namespace ForestSurvey
{
namespace T=Verdant::Biosphere::ForestTiles;
using Rows=std::vector<T::Row>;
using Span=std::optional<std::span<const T::Row>>;
using Clock=std::chrono::steady_clock;
constexpr int Width=2*T::Extent;
constexpr int K(int x,int y){return (y+T::Extent)*Width+x+T::Extent;}
struct Atlas
{
    T::Ticket Key;
    struct Tile {Rows Trees;bool Complete=false;};
    std::array<Tile,Width*Width> Tiles{};
    Span operator()(const T::Ticket& k,int x,int y) const
    {
        if (!(k==Key) || !T::Inside(x,y)) return {};
        const auto& t=Tiles[K(x,y)];
        if (!t.Complete) return {};
        return std::span<const T::Row>(t.Trees);
    }
};
inline void Fold(std::uint64_t& hash,std::uint64_t value)
{
    hash=(hash^value)*1099511628211ull;
}
inline std::uint64_t Hash(std::span<const T::Row> rows)
{
    std::uint64_t h=14695981039346656037ull,previous=0;
    for (const auto& row:rows)
    {
        const auto& t=row.Tree;
        assert(t.Id>previous);
        previous=t.Id;
        Fold(h,t.Id);Fold(h,t.Form);Fold(h,unsigned(row.Mount));Fold(h,row.Slot);
        Fold(h,row.Solid);Fold(h,row.Bank);
        for (double v:{t.X,t.Y,t.Z,t.Scale,t.Yaw,row.RootM,row.CrownM,row.HeightM,row.Grade,
                       row.Growth.Maturity,row.Growth.Exposure}) Fold(h,std::bit_cast<std::uint64_t>(v));
    }
    return h;
}
template<class Source>
Rows Generate(const T::Ticket& k,const Source& src,int x,int y,unsigned budget,T::Counts& c)
{
    auto plan=std::make_unique<T::Plan>();
    assert(plan->Begin(k,x,y) && !plan->Resolve(k));
    assert(plan->Step(k,src,0) && !plan->Work());
    while (!plan->Ready())
    {
        const auto old=plan->Work();
        if (!plan->Step(k,src,budget))
        {
            const auto slot=plan->Work();
            const auto& n=plan->Stats();
            std::fprintf(stderr,"Forest stopped seed=%u tile=%d,%d step=%u budgets=%u samples=%u support=%u clear=%u current=%d\n",
                k.Seed,x,y,slot,budget,n.Sampled,n.Supported,n.Cleared,int(src.Current(k)));
            if (slot<T::MaxVisits)
            {
                const int u=x*T::Cells+int(slot%T::Width)-T::Halo,v=y*T::Cells+int(slot/T::Width)-T::Halo;
                const auto salt=k.Seed^unsigned(k.Layout)^Coast::Scramble(unsigned(k.Layout>>32));
                const auto seed=Coast::Scramble(salt^0x511e0101u);
                const double a=T::Position(seed,u,v,false),b=T::Position(seed,u,v,true);
                const auto p=src.Sample(a,b);
                std::fprintf(stderr,"cell=(%d,%d) xy=(%.17g,%.17g) site=%d valid=%d\n",
                    u,v,a,b,int(p.has_value()),int(p && T::Detail::Valid(*p)));
            }
            std::abort();
        }
        assert(plan->Work()>old && plan->Work()-old<=budget);
    }
    c=plan->Stats();
    assert(c.Visited==T::MaxVisits && plan->Work()==T::MaxSteps);
    assert(c.Habitat+c.Gap+c.Support+c.Blocked+c.Lost+c.Accepted==T::MaxRows);
    assert(c.Bodies<=c.Accepted && c.Accepted<=T::MaxRows);
    const auto rows=plan->Resolve(k);
    assert(rows && rows->size()==c.Accepted);
    auto stale=k;
    ++stale.Water;
    assert(!plan->Resolve(stale));
    Rows copy(rows->begin(),rows->end());
    plan->Cancel();
    assert(!plan->Resolve(k));
    return copy;
}
struct Totals
{
    std::uint64_t Signature=14695981039346656037ull,Forms[303]{},Triangles[4]{};
    unsigned Trees{},Bodies{},Escarpment{},NearBank{},Left{},Right{},Widest{};
    unsigned Dry{},Shade{},EligibleHills{},HillCover{},Open{},OpenCover{},Bank{},BankCover{};
    unsigned Sites{},Suitable{},Masked{},Competition{},Cohort{};
    double ElapsedMs{},PeakMs{};
};
inline void Charge(Totals& out,const T::Row& r)
{
    const auto code=r.Tree.Form;
    const auto* mesh=T::Art::MeshFor(code);
    assert(mesh && code<303 && r.Slot<3);
    ++out.Forms[code];
    for (unsigned i=0;i<4;++i)
    {
        const auto triangles=r.Mount==T::Seat::Escarpment ? T::Steep::Forms[r.Slot].Triangles[i] :
            r.Mount==T::Seat::Canopy101 ? T::Art::Canopy101[r.Slot].Triangles[i] :
            r.Mount==T::Seat::Bankwood ? T::Hill::BankFor(code)->Triangles[i] : mesh->Triangles[i];
        out.Triangles[i]+=triangles;
    }
}
template<class Source>
void CompareSeam(const T::Ticket& k,const Source& src,const Atlas& atlas,int x,int y)
{
    T::Patch a,b;
    assert(a.Begin(k,x,y) && b.Begin(k,x+1,y));
    while (!b.Ready()) assert(b.Step(k,src,atlas,33));
    while (!a.Ready()) assert(a.Step(k,src,atlas,17));
    const auto p=a.Resolve(k),q=b.Resolve(k);
    assert(p && q);
    for (int j=0;j<T::Samples;++j)
        assert((*p)[j*T::Samples+T::Samples-1]==(*q)[j*T::Samples]);
    auto stale=k;
    ++stale.Occupancy;
    assert(!a.Resolve(stale));
    const auto hole=[&](const T::Ticket& token,int u,int v)->Span
    {return u==x+1 && v==y ? Span{} : atlas(token,u,v);};
    assert(!T::Closed(k,T::TileM*(x+1),T::TileM*y+32.,.1,hole));
    assert(!T::FloorAt(k,src,T::TileM*(x+1),T::TileM*y+32.,hole));
}
template<class Source>
Totals Inspect(const T::Ticket& k,const Source& src,Atlas& atlas)
{
    assert(src.Current(k));
    atlas.Key=k;
    Totals out;
    T::Counts c{};
    // Coprime permutation. Seams always see the same immutable fixed claims.
    for (int i=0;i<Width*Width;++i)
    {
        const int index=(307*i+37)%(Width*Width),x=index%Width-T::Extent,y=index/Width-T::Extent;
        auto& tile=atlas.Tiles[index];
        assert(!tile.Complete);
        const auto start=Clock::now();
        tile.Trees=Generate(k,src,x,y,61,c);
        const double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        out.ElapsedMs+=ms;out.PeakMs=std::max(out.PeakMs,ms);
        tile.Complete=true;
        out.Trees+=c.Accepted;out.Bodies+=c.Bodies;out.Escarpment+=c.SteepSoil;out.NearBank+=c.Banks;
        out.Sites+=c.Sampled;out.Suitable+=c.Supported;out.Masked+=c.Blocked;
        out.Competition+=c.Lost;out.Cohort+=c.Gap;
        out.Widest=std::max(c.Accepted,out.Widest);
    }
    for (int y=-T::Extent;y<T::Extent;++y)
    for (int x=-T::Extent;x<T::Extent;++x)
    {
        const auto& rows=atlas.Tiles[K(x,y)].Trees;
        Fold(out.Signature,Hash(rows));
        if (x>=-1 && x<=1 && y>=-1 && y<=1)
            assert(Hash(rows)==Hash(Generate(k,src,x,y,1,c)));
        for (const auto& r:rows)
        {
            Charge(out,r);
            const auto& t=r.Tree;
            assert(std::floor(t.X/64.)==x && std::floor(t.Y/64.)==y);
            assert(t.Id==T::Id(k.Seed,int(std::floor(t.X/T::Pitch)),int(std::floor(t.Y/T::Pitch))));
            assert(src.Clear(k,{r,r.HoldM()+T::WaterGapM}).value());
            const auto s=src.Land.Sample(t.X,t.Y);
            assert(s && std::abs(t.Z-s->ElevationM)<.0001);
            if (r.Bank) {if (s->CrossM<0.) ++out.Left; else ++out.Right;}
            const auto root=src.Footprint(t.X,t.Y,r.HoldM()).value();
            assert(root.MaxGrade==r.Grade && root.MinBankM>0. && root.MinCoastM>0.);
            assert(T::Nearby(k,t.X,t.Y,10.,atlas,[&](const T::Row& other)
            {
                if (t.Id!=other.Tree.Id) assert(!T::Conflict(r,other));
            }));
        }
        // Uniform, camera-independent 4 m quadrature. The union of swept
        // crowns is an upper bound, never visible sky or a GPU measurement.
        for (int j=2;j<64;j+=4)
        for (int i=2;i<64;i+=4)
        {
            const double px=64.*x+i,py=64.*y+j;
            const auto point=src.Land.Sample(px,py).value();
            if (point.ElevationM<=0. || point.CoastM<=0. || point.BankM<=0.) continue;
            bool cover=false;
            assert(T::Nearby(k,px,py,T::LargestSweepM,atlas,[&](const T::Row& r)
            {if (std::hypot(px-r.Tree.X,py-r.Tree.Y)<=r.CrownM) cover=true;}));
            ++out.Dry;out.Shade+=unsigned(cover);
            if (point.Grade>.22 && point.Grade<=.95 && point.Soil>=.40 && point.Bedrock<.60)
            {++out.EligibleHills;out.HillCover+=unsigned(cover);}
            if (point.BankM<13.)
            {++out.Bank;out.BankCover+=unsigned(cover);}
            if (point.Bedrock>=.70 || point.Grade>.95)
            {++out.Open;out.OpenCover+=unsigned(cover);}
        }
    }
    CompareSeam(k,src,atlas,-1,0);
    CompareSeam(k,src,atlas,0,-1);
    assert(out.Trees && out.NearBank==out.Left+out.Right);
    return out;
}
}
