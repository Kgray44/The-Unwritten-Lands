#pragma once
#include "ForestSurvey.h"
#include "Verdant/Biosphere/ProvincePassage.h"
#include "Verdant/Biosphere/ProvinceLower.h"

// Diagnostic envelopes and simulated bodies only, never live permissions.
// Use the caller's existing terrain, accepted opportunity atlas and seed.
namespace ForestSurvey::Walk
{
namespace W=T::Waterside;
namespace P=T::Passage;
namespace R=T::Registered;
namespace U=T::Thickets;
namespace L=T::Lower;
struct Fixed
{
    L::Key Key;
    std::optional<bool> Free=true;
    bool Current(const T::Ticket& k) const {return k==Key.Upper.Forest;}
    bool Current(const U::Key& k) const {return k==Key.Upper;}
    bool Current(const L::Key& k) const {return k==Key;}
    template<class K,class Q>
    std::optional<bool> Clear(const K& k,const Q&) const {return Current(k)?Free:std::nullopt;}
};

inline void Tilt()
{
    unsigned cases=0,erased=0;
    double extra=0.;
    for (int i=0;i<24;++i)
    for (double size:{.90,1.,1.06})
    for (int j=0;j<16;++j)
    for (double tilt:{0.,.0002,.0004,.0007})
    {
        const double angle=i*3.141592653589793/12.,phi=j*3.141592653589793/8.;
        const double dx=std::cos(angle),dy=std::sin(angle);
        const P::Line line{-4.*dx,-4.*dy,4.*dx,4.*dy,.44,1.92,.45};
        const double radius=.16*size,height=4.67*size,d=.44+T::GuardM+radius+.0005;
        R::Capsule c{{-dy*d,dx*d,1.99*size},
            {tilt*std::cos(phi),tilt*std::sin(phi),std::sqrt(1.-tilt*tilt)},radius,height};
        const Verdant::Wildwood::Stem stem{1,101,c.Centre.X-.04*size,c.Centre.Y+.02*size,0.,size,0.};
        assert(R::BodyFits(stem,c));
        const double exact=.0005-(.5*height-radius)*std::abs(c.Axis.Y*dx-c.Axis.X*dy);
        const double conservative=P::Detail::Margin(line,c);
        assert(conservative<=exact+1.e-12);
        extra=std::max(extra,exact-conservative);
        erased+=unsigned(exact<0.);
        ++cases;
    }
    assert(cases==4608 && erased==1600 && extra<.001614);
    std::printf("synthetic tilt cases=%u erased=%u worst_extra_m=%.8f\n",cases,erased,extra);
}

inline void Crossing(const T::Ticket& k,const Verdant::Province::Chart& chart,
                     const W::Land& g,const Atlas& atlas)
{
    const W::Window w{k,{k.Layout,k.Terrain,84,85},86,.010};
    auto now=w;
    const auto active=[&](const W::Window& t){return now==t;};
    bool absent=false,retire=false;
    double rise=.10,clearance=1.;
    const auto high=[&](W::U::Key s,Terra::Province::Triangle t)->std::optional<W::U::Envelope>
    {
        if (retire) {++now.Generation;retire=false;}
        if (absent && t.X<0) return {};
        const auto a=clearance-rise*(t.X-.25);
        return W::U::Envelope{s,t,{t.A-a,t.B-a+t.Step*rise,t.C-a}};
    };
    const W::Coverage water{w,g,high,active};
    const U::Key key{k,87,88,true,true};
    const L::Key herbKey{key,89,0x53};
    Fixed fixed{herbKey};
    const W::Claims masks{water,fixed};
    const T::Surface surface{chart,g,masks};
    T::Row adult{};
    adult.Tree={T::Id(k.Seed,0,0),101,.25,.25,4.,1.,0.};
    adult.RootM=1.15;
    const double radius=adult.HoldM()+T::WaterGapM;
    const T::Query root{adult,radius};
    U::Shoot shoot{{(std::uint64_t(k.Seed)<<32)|0x52000001ull,113,.25,.25,4.,1.,0.},
        .34,.60,3.77,6.15,2,1};
    assert(masks.Clear(k,root)==true && masks.Clear(key,shoot)==true &&
        masks.Clear(herbKey,shoot)==true && !masks.Clear(k,T::Query{adult,radius-.001}));
    // Root centres and the bare roots remain dry. The full signed water
    // buffer of the adult is wet, then the shoot buffer becomes wet too.
    clearance=.25;
    const auto worst=water.Foot(k,.25,.25,radius);
    assert(worst && std::abs(worst->GapM+.0274)<1.e-9);
    assert(masks.Clear(k,root)==false && masks.Clear(key,shoot)==true);
    clearance=.20;
    assert(masks.Clear(key,shoot)==false && masks.Clear(herbKey,shoot)==false);
    rise=0.;
    // The 10 mm freeboard and 2 mm readback allowance are both closed.
    clearance=.012;
    assert(masks.Clear(k,root)==false);
    clearance=.0121;
    assert(masks.Clear(k,root)==true);
    absent=true;
    fixed.Free=false;
    assert(!masks.Clear(k,root) && !masks.Clear(herbKey,shoot));
    absent=false;
    assert(masks.Clear(k,root)==false);
    fixed.Free.reset();
    assert(!masks.Clear(key,shoot));
    fixed.Free=true;
    retire=true;
    assert(!masks.Clear(k,root));
    now=w;
    ++now.Envelope.Surface;
    assert(!masks.Current(k));
    now=w;
    clearance=1.;
    const auto empty=[](const T::Ticket&,int,int)->Span{return std::span<const T::Row>{};};
    const auto missing=[](const T::Ticket&,int u,int)->Span
    {
        if (u<0) return {};
        return std::span<const T::Row>{};
    };
    bool skew=false;
    const auto simulated=[&](const W::Window&,const T::Row& r)->std::optional<R::Measurement>
    {
        const auto& a=r.Tree;
        const auto b=R::Basis(a);
        return R::Measurement{a.Id,a.Form,r.Mount,r.Slot,b,
            R::Capsule{{a.X+.04*b.X.X-.02*b.Y.X+(skew ? .003 : 0.),
                        a.Y+.04*b.X.Y-.02*b.Y.Y,a.Z+1.99*a.Scale},
                        {0.,0.,1.},.16*a.Scale,4.67*a.Scale}};
    };
    std::optional<bool> others=true;
    const auto other=[&](const W::Window&,const P::Line&,double pad)
    {assert(pad==T::GuardM);return others;};
    P::Line line{-4.,.25,4.,.25,.44,1.92,1000.}; // isolate other masks
    const auto pass=P::Inspect(water,surface,line,empty,simulated,other);
    assert(pass && pass->Clear(now) && !pass->Bodies && !pass->TrunkGapM);
    ++now.Generation;
    assert(!pass->Clear(now));
    now=w;
    assert(!P::Inspect(water,surface,line,missing,simulated,other));
    clearance=.011;
    const auto wet=P::Inspect(water,surface,line,empty,simulated,other);
    assert(wet && !wet->Clear(now));
    clearance=1.;
    others=false;
    const auto blocked=P::Inspect(water,surface,line,empty,simulated,other);
    assert(blocked && !blocked->Clear(now) && !blocked->Fixed);
    others.reset();
    assert(!P::Inspect(water,surface,line,empty,simulated,other));
    others=true;
    // A line at true tangency cannot pass even far above the nominal
    // grade test. A small individually allowed axis change can erase
    // submillimetre apparent horizontal clearance.
    R::Capsule c{{0.,line.AY+.44+.16+T::GuardM,2.},{0.,0.,1.},.16,4.67};
    assert(std::abs(P::Detail::Margin(line,c))<1.e-12);
    c.Centre.Y+=.0005;
    assert(P::Detail::Margin(line,c)>0.);
    c.Axis={0.,.0004,std::sqrt(1.-.0004*.0004)};
    assert(P::Detail::Margin(line,c)<0.);
    // One real accepted opportunity, one synthetic body. The route
    // goes through its centre. Missing or skewed readback must fail.
    for (const auto& tile:atlas.Tiles)
    for (const auto& p:tile.Trees)
    {
        const auto& a=p.Tree;
        if (!p.Solid || std::max(std::abs(a.X),std::abs(a.Y))>1015.) continue;
        line.AX=a.X-4.;line.BX=a.X+4.;line.AY=line.BY=a.Y;
        const auto hit=P::Inspect(water,surface,line,atlas,simulated,other);
        assert(hit && hit->Bodies && hit->TrunkGapM && *hit->TrunkGapM<0. && !hit->Clear(now));
        skew=true;
        assert(!P::Inspect(water,surface,line,atlas,simulated,other));
        std::printf("synthetic passage seed=%u id=%llu bodies=%u gap=%.6f high=%.6f\n",
            k.Seed,hit->LimitingId,hit->Bodies,*hit->TrunkGapM,worst->GapM);
        return;
    }
    assert(false && "missing solid sample");
}
}
