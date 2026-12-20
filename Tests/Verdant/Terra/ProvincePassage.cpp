// Core-only C++20. Assertions enabled. No game, water or placement grant.
#include "Verdant/Terra/ProvincePassage.h"
#include "Verdant/ProvinceTile.h"
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error Run the terrain proof with assertions enabled
#endif

namespace P=Terra::Province;
namespace H=P::Passage;
namespace V=Verdant::Province;

int main()
{
    const auto m=V::Make(232);
    const auto g=P::Ground::BuildSpur(m.Seed,m,false,true);
    if (!g.Valid()) return 2;
    const P::Upper::Key k{g.ChartSignature(),g.Digest(),1,1};
    const auto now=[&](P::Upper::Key a){return a==k;};
    std::array<V::Tile,15> tiles{};
    const auto& indices=V::Topology();
    assert(indices.size()==24576);
    for(int v=0;v<5;++v) for(int u=3;u<6;++u)
    {
        auto part=V::MakeTile(m,g,u,v,[&]{return true;});
        if (!part || part->Layout!=k.Layout || part->Ground!=k.Terrain) return 3;
        tiles[u-3+3*v]=std::move(*part);
    }
    const auto section=[&](P::Upper::Key key,H::Address a)->std::optional<H::Registered>{
        if (!now(key) || a.U<3 || a.U>5 || a.V<0 || a.V>4 ||
            a.Primitive<0 || a.Primitive>=8192) return {};
        const auto& tile=tiles[a.U-3+3*a.V];
        if (tile.Nodes.size()!=4225 || tile.U!=a.U || tile.V!=a.V) return {};
        H::Registered row{key,a,{}};
        for(int n=0;n<3;++n)
        {
            const int i=indices[3*a.Primitive+n];
            if (i<0 || i>=4225) return {};
            row.Face.Nodes[n]=i;
            row.HeightCm[n]=tile.Nodes[i].HeightCm;
        }
        return row;
    };
    // Independent source loop. Locate must recover BOTH halves and
    // their UE order, including the last vertex of each positive tile.
    for(int y=0;y<320;++y) for(int x=192;x<384;++x) for(int d:{1,-1})
    {
        const auto t=g.Face(x+(d>0?.25:.75),y+(d>0?.25:.75));assert(t);
        const auto a=H::Locate(*t);assert(a && a->U==x/64 && a->V==y/64);
        assert(a->Primitive==2*(x%64+64*(y%64))+(d<0));
        const auto p=section(k,*a);assert(p && H::Matches(*p,k,*t));
    }
    assert(!H::Locate({-1024,0,-1,0.,0.,0.}) && !H::Locate({1024,1,1,0.,0.,0.}));
    const auto corner=H::Locate({0,0,-1,0.,0.,0.});
    assert(corner && corner->U==-1 && corner->V==-1 && corner->Primitive==8191);
    // Synthetic terrain-only envelope. Never substitute for a live upper.
    const auto dry=[](P::Upper::Key key,P::Triangle t){
        return P::Upper::Envelope{key,t,{-100.,-100.,-100.}};};
    const auto inside=[&](const auto& read){
        return H::Check(g,k,320.,256.,320.,256.,.44,read,dry,now);};
    for(const int u:{4,5}) for(const int v:{3,4})
    {
        const auto partial=[&](P::Upper::Key key,H::Address a)->std::optional<H::Registered>{
            if (a.U==u && a.V==v) return {};
            return section(key,a);};
        assert(!inside(partial));
    }
    assert(inside(section));
    for(int corrupt=0;corrupt<4;++corrupt)
    {
        const auto stale=[&](P::Upper::Key key,H::Address a){
            auto p=section(key,a);assert(p);
            if (corrupt==0) ++p->Source.Surface;
            if (corrupt==1) std::swap(p->Face.Nodes[0],p->Face.Nodes[1]);
            if (corrupt==2) p->HeightCm[2]+=.01f;
            if (corrupt==3) ++p->Face.Primitive;
            return p;};
        assert(!inside(stale));
    }
    const auto wet=[](P::Upper::Key key,P::Triangle t){
        return P::Upper::Envelope{key,t,{t.A,t.B,t.C}};};
    const auto submerged=H::Check(g,k,320.,256.,320.,255.,.44,section,wet,now);
    assert(submerged && !submerged->Dry(k,0.));

    const std::array<V::Point,6> path{{m.Start,{319,264},{320,264},{320,149},{321,149},{321,121}}};
    const auto line=g.Course(0);
    assert(line.size()>315 && std::hypot(line[315].X-334.93,line[315].Y-114.22)<.01);
    double high=0.,gap=4096.;
    int faces=0,total=0;
    for(const int dir:{1,-1})
    for(int leg=0;leg<5;++leg)
    {
        const int i=dir==1?leg:5-leg;
        auto a=path[i];const auto b=path[i+dir];
        const int count=std::max(1,int(std::ceil(std::hypot(a.X-b.X,a.Y-b.Y))));
        for(int j=count;j>0;--j)
        {
            const double x=a.X+(b.X-a.X)/j,y=a.Y+(b.Y-a.Y)/j;
            const auto proof=H::Check(g,k,a.X,a.Y,x,y,.44,section,dry,now);
            const auto foot=g.Footprint(.5*(a.X+x),.5*(a.Y+y),.94);
            if (!proof || !foot) return 4;
            high=std::max(high,proof->MaxGrade);
            gap=std::min(gap,foot->MinBankM);
            faces+=proof->Faces;++total;a={x,y};
        }
    }
    std::printf("PASSAGE232 digest=%016llx sections=15 vertices=63375 faces=122880 steps=%d visits=%d grade=%.9f bank=%.6f\n",
        static_cast<unsigned long long>(g.Digest()),total,faces,high,gap);
    return total==292 && high<=.35 && gap>1.?0:5;
}
