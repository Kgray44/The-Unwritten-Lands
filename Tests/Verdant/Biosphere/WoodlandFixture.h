#pragma once
#include "PassageStand.h"
#include "Verdant/Terra/Crags.h"
#if defined(BIOSPHERE_ARETES) || defined(BIOSPHERE_RIDGE)
#include "Verdant/Terra/Aretes.h"
#endif
#if __has_include("Verdant/Terra/Till.h")
#include "Verdant/Terra/Till.h"
#endif
#if __has_include("Verdant/Terra/Storm.h")
#include "Verdant/Terra/Storm.h"
#endif
#if __has_include("Verdant/Terra/Corries.h")
#include "Verdant/Terra/Corries.h"
#endif
#if __has_include("Verdant/Terra/Seepage.h")
#include "Verdant/Terra/Seepage.h"
#endif
#include "Verdant/Terra/UplandsStudy.h"
#include "Verdant/Biosphere/Woodland.h"
#include "Verdant/Arbor/Broadleaf.h"
#include <chrono>
#include <cstdio>
#include <random>
#ifdef NDEBUG
#error Keep assertions active
#endif

namespace W=Verdant::Biosphere::Woodland;
namespace V=Terra::Valley;
namespace Art=Verdant::Arbor::Stand;
using Clock=std::chrono::steady_clock;
inline double Milliseconds(Clock::time_point start)
{
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}

// Recreate PlantWildwood's channel and rock exclusion query. No old trees
// or old flora, including those which previously occupied the arrival.
struct WoodlandFixture:PassageStand
{
    using Cell=std::pair<int,int>;
    std::map<Cell,std::vector<Rock>> Masks;
    std::vector<W::Stem> Parents;
    std::uint64_t Identity=14695981039346656037ull;
    static Cell KeyAt(double x,double y){return {int(std::floor(x/16.)),int(std::floor(y/16.))};}
    bool Clear(double x,double y,double radius,bool water=true) const
    {
        const auto [u,v]=KeyAt(x,y);
        for (int j=v-1;j<=v+1;++j)
        for (int i=u-1;i<=u+1;++i)
        {
            const auto group=Masks.find({i,j});
            if (group==Masks.end()) continue;
            for (const auto& p:group->second)
                if ((water || p.R!=13.) && (x-p.X)*(x-p.X)+(y-p.Y)*(y-p.Y)<(radius+p.R)*(radius+p.R))
                    return false;
        }
        return true;
    }
    explicit WoodlandFixture(const W::World& w):
        PassageStand(WaterOnly{},w,[](const auto& a,const auto& r,const auto& q){
#if defined(BIOSPHERE_ARETES) || defined(BIOSPHERE_RIDGE)
            if (a.Producer==V::Aretes::Producer) return V::Aretes::Inspect(a.Field,8,a,r,q).has_value();
#endif
            if (a.Producer==V::Drumlins::Producer || a.Producer==V::Uplands::Producer)
                return V::Uplands::Inspect(a.Field,8,a,r,q).has_value();
#if __has_include("Verdant/Terra/Till.h")
            if (a.Producer==V::Till::Producer) return V::Till::Inspect(a.Field,8,a,r,q).has_value();
#endif
#if __has_include("Verdant/Terra/Storm.h")
            if (a.Producer==V::Storm::Producer) return V::Storm::Inspect(a.Field,8,a,r,q).has_value();
#endif
#if __has_include("Verdant/Terra/Corries.h")
            if (a.Producer==V::Corries::Producer) return V::Corries::Inspect(a.Field,8,a,r,q).has_value();
#endif
#if __has_include("Verdant/Terra/Seepage.h")
            if (a.Producer==V::Seepage::Producer) return V::Seepage::Inspect(a.Field,8,a,r,q).has_value();
#endif
            return ((a.Producer==V::Crags::Producer && a.Digest==0x3f4774a5) ||
                    ((a.Producer==0x54530109 || a.Producer==0x5453010au) && a.Digest==0xe5254341)) && q.Supply.size()==675 &&
                r.Count==144 && r.Rocks.size()==2 && q.AreaM2==38864 && std::abs(q.Rate-.505548214)<1.e-7;
        })
    {
        assert(Trees.empty() && !Stones.empty() && !Course.empty());
        for (const auto& p:Course)
            Masks[KeyAt(.01*p.X,.01*p.Y)].push_back({.01*p.X,.01*p.Y,13.});
        for (const auto& s:Stones)
        {
            assert(s.R<13.);
            Masks[KeyAt(s.X,s.Y)].push_back(s);
        }
        constexpr int n=Verdant::Wildwood::Limit;
        for (int j=-n;j<n;++j) for (int i=-n;i<n;++i)
        {
            const auto p=Verdant::Wildwood::Grow(w,i,j,.64f,
                [&](double x,double y,double radius){return Clear(x,y,radius);});
            if (!p) continue;
            Parents.push_back(*p);
            const auto* crown=Art::CrownFor(p->Form,p->Id);
            const auto key=p->Form*4+(crown ? crown->Slot : 0u);
            Identity=((Identity^p->Id)*1099511628211ull^key)*1099511628211ull;
        }
        assert(!Parents.empty());
    }
};
