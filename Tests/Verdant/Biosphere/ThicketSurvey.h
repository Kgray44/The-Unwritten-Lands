#pragma once
#include "ForestSurvey.h"
#include "Verdant/Biosphere/ThicketAccess.h"
#include "Verdant/Biosphere/ForestPacking.h"
#include <map>

namespace ForestSurvey
{
namespace U=T::Thickets;
namespace R=T::Registered;
}
#ifdef V3_COLONIES
#include "LowerSurvey.h"
#endif

namespace ForestSurvey
{

template<class Source>
void Pose(const T::Ticket& k,const Source& src,const T::Row& r)
{
    // Exercise acceptance and rejection arithmetic only. No native receipt.
    const auto& t=r.Tree;
    const auto b=R::Basis(t);
    R::Measurement m{t.Id,t.Form,r.Mount,r.Slot,b,{}};
    if (r.Solid)
        m.Body=R::Capsule{{t.X+.04*b.X.X-.02*b.Y.X,t.Y+.04*b.X.Y-.02*b.Y.Y,
            t.Z+1.99*t.Scale},{0.,0.,1.},.16*t.Scale,4.67*t.Scale};
    assert(R::Validate(k,src,r,m));
    m.Visual.Pivot.X+=.003;
    assert(!R::Validate(k,src,r,m));
    m.Visual=b;
    if (r.Solid)
    {
        m.Body->Centre.X+=.003;
        assert(!R::Validate(k,src,r,m));
        m.Body.reset();
        assert(!R::Validate(k,src,r,m));
    }
}
template<class Source>
struct LowerPotential
{
    const Source& Src;
    U::Key Expected;
    bool Vertical;
    bool Current(const U::Key& k) const {return k==Expected;}
    std::optional<bool> Clear(const U::Key& k,const U::Shoot& q) const
    {
        if (!Current(k)) return {};
        const auto d=Src.Footprint(q.Tree.X,q.Tree.Y,q.HoldM()+T::WaterGapM);
        if (!d) return {};
        return d->MinBankM>0. && d->MinCoastM>0.;
    }
    std::optional<bool> Bands(const U::Key& k,const T::Row& p,const Verdant::Arbor::CrownBands::Profile& profile) const
    {
        if (!Current(k)) return {};
        return Vertical && p.Tree.Form==profile.Code && p.Slot==profile.Slot;
    }
};
template<class Source,class Adults,class Rights>
std::vector<U::Shoot> Bundle(const U::Key& k,const Source& src,const Adults& atlas,const Rights& rights,
                             int x,int y,unsigned budget,U::Counts* work=nullptr)
{
    auto plan=std::make_unique<U::Plan>();
    assert(plan->Begin(k,x,y) && !plan->Resolve(k));
    for (unsigned j=0;!plan->Ready();++j)
        assert(j<U::Plan::Steps && plan->Step(k,src,atlas,rights,budget));
    const auto rows=plan->Resolve(k);
    assert(rows && plan->TileX()==x && plan->TileY()==y);
    if (work) *work=plan->Stats();
    std::vector<U::Shoot> copy(rows->begin(),rows->end());
    auto bad=k;
    ++bad.Events;
    assert(!plan->Resolve(bad));
    assert(!plan->Step(bad,src,atlas,rights,1) && !plan->Resolve(k));
    return copy;
}
template<class Source>
void Lower(const T::Ticket& k,const Source& src,const Atlas& atlas)
{
    // Select an entire neighbourhood by the shared Young district, never a camera.
    const auto anchor=src.Chart.Districts[unsigned(Verdant::Ecoregions::Family::Young)].Centre;
#ifdef V3_COLONIES
    constexpr int pad=3;
#else
    constexpr int pad=2;
#endif
    const int x0=std::clamp(int(std::floor(anchor.X/T::TileM)),pad-T::Extent,T::Extent-pad);
    const int y0=std::clamp(int(std::floor(anchor.Y/T::TileM)),pad-T::Extent,T::Extent-pad);
    for (unsigned mode:{0u,1u,2u})
    {
        const bool vertical=mode==1;
        const U::Key key{k,0xdead0004,0xdead0005u+mode,mode==2};
        const LowerPotential<Source> rights{src,key,vertical};
        std::map<std::uint64_t,std::vector<U::Shoot>> groups;
        std::vector<U::Shoot> all;
        std::array<std::vector<U::Shoot>,4*pad*pad> blocks;
        const auto ready=[&](const U::Key& token,int x,int y)->std::optional<std::span<const U::Shoot>>
        {
            const int u=x-x0+pad,v=y-y0+pad;
            if (token!=key || u<0 || u>=2*pad || v<0 || v>=2*pad) return {};
            return std::span<const U::Shoot>(blocks[2*pad*v+u]);
        };
        unsigned verified=0,stools=0;
        for (int v=-pad;v<pad;++v)
        for (int u=-pad;u<pad;++u)
        {
            const int x=x0+u,y=y0+v;
            const auto shoots=Bundle(key,src,atlas,rights,x,y,17);
            blocks[(v+pad)*2*pad+u+pad]=shoots;
            if (u< -2 || v< -2 || u>=2 || v>=2) continue;
            if (!u && !v)
            {
                const auto slow=Bundle(key,src,atlas,rights,x,y,1);
                assert(shoots.size()==slow.size());
                for (std::size_t i=0;i<slow.size();++i)
                {
                    const auto& a=shoots[i].Tree;
                    const auto& b=slow[i].Tree;
                    assert(a.Id==b.Id && a.Form==b.Form && a.X==b.X && a.Y==b.Y &&
                           a.Z==b.Z && a.Scale==b.Scale && a.Yaw==b.Yaw);
                }
            }
            const auto& adults=atlas.Tiles[K(x,y)].Trees;
            if (mode==0 && !adults.empty()) Pose(k,src,adults.front());
            std::uint64_t previous=0;
            for (const auto& q:shoots)
            {
                const auto& p=q.Tree;
                assert(p.Id>previous && (p.Id>>32)==k.Seed && ((p.Id>>24)&255)==0x52);
                previous=p.Id;
                assert(q.Count>=2 && q.Count<=5 && (p.Id&7u)==q.Ordinal);
                assert(std::floor(p.X/64.)==x && std::floor(p.Y/64.)==y);
                for (const auto& old:all) assert(!U::Pocket::Touch(old,q));
                assert(rights.Clear(key,q).value());
                assert(T::Nearby(k,p.X,p.Y,8.,atlas,[&](const T::Row& r)
                {assert(U::Pocket::AdultClear(key,rights,r,q).value());}));
                groups[p.Id>>3].push_back(q);
                all.push_back(q);
                if (p.Form==206) ++stools;
            }
        }
        for (int y=y0-1;y<=y0;++y)
        for (int x=x0-1;x<=x0;++x)
        {
            assert(U::Complete(key,x,y,ready));
            auto stale=key;
            ++stale.Lower;
            assert(!U::Complete(stale,x,y,ready));
            const auto rows=ready(key,x,y);
            for (const auto& a:*rows)
            {
                assert(U::Occupied(key,a.Tree.X,a.Tree.Y,.1,ready).value());
                U::Measurement actual{a.Tree.Id,a.Tree.Form,R::Basis(a.Tree),false};
                assert(U::Validate(key,src,atlas,rights,a,actual));
                actual.Visual.Pivot.Y+=.003;
                assert(!U::Validate(key,src,atlas,rights,a,actual));
            }
        }
        assert(!U::Occupied(key,(x0+pad)*64.,y0*64.,.1,ready));
#ifdef V3_COLONIES
        Herbs(key,src,atlas,ready,rights,x0,y0);
#endif
        for (const auto& item:groups)
        {
            const auto& q=item.second.front();
            // All companions of a central member must be in our 4x4 capture.
            const int x=int(std::floor(q.Tree.X/64.)),y=int(std::floor(q.Tree.Y/64.));
            if (x<x0-1 || x>x0 || y<y0-1 || y>y0) continue;
            assert(item.second.size()==q.Count);
            unsigned slots=0;
            for (const auto& p:item.second)
            {
                assert(p.Count==q.Count && !(slots&(1u<<p.Ordinal)));
                slots|=1u<<p.Ordinal;
            }
            assert(slots&1u);
            ++verified;
        }
        std::printf("young potential only seed=%u vertical=%d fringe=%d origin=%d,%d rows=%zu maple_stools=%u complete_groups=%u\n",
            k.Seed,int(vertical),int(key.Fringe),x0,y0,all.size(),stools,verified);
    }
}
}
