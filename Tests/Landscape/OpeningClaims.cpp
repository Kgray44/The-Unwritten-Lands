// Standalone geometry and host composition fixture. No terrain is queried.
#include "Landscape/OpeningClaims.h"
#include <array>
#include <cstdio>
#include <limits>

namespace C=Living::OpeningClaims;
using I=C::I;
using A=I::Answer;
using P=I::Phase;

// Independent check. Solve the XY quadratic first, then test the highest
// point in the intersecting parameter interval against the lower slab.
static bool Reference(const C::Segment& s,double x,double y,double r,double z)
{
    const auto a=s.A,b=s.B;
    const double dx=b.X-a.X,dy=b.Y-a.Y,u=x-a.X,v=y-a.Y;
    const double rr=r+s.RadiusM+C::Guard+1.e-9;
    const double dot=u*dx+v*dy,den=dx*dx+dy*dy;
    const double det=dot*dot-den*(u*u+v*v-rr*rr);
    if (det<0.) return false;
    const double first=std::max(0.,(dot-std::sqrt(det))/den);
    const double last=std::min(1.,(dot+std::sqrt(det))/den);
    const double t=b.CeilingM>a.CeilingM ? last : first;
    return first<=last && z-C::Guard-1.e-9<=std::lerp(a.CeilingM,b.CeilingM,t);
}

int main()
{
    unsigned tests=0,missed=0;
    for (int i=-4;i<=12;++i)
    for (int j=-8;j<=8;++j)
    for (int k=0;k<=16;++k)
    for (double radius:{.18,.48,1.2})
    {
        const double x=i*.5,y=j*.5,z=k*.375,r=radius-.10;
        C::Segment s{C::Kind::Approach,{0.,0.,1.2},{4.,1.5,4.5},.10};
        const bool hit=C::Detail::Hits(s,x,y,r,z,false);
        if (hit!=Reference(s,x,y,r,z)) return 1;
        const double t=std::clamp((x*4.+y*1.5)/18.25,0.,1.);
        if (hit && z-C::Guard-1.e-9>std::lerp(1.2,4.5,t)) ++missed;
        std::swap(s.A,s.B);
        if (hit!=C::Detail::Hits(s,x,y,r,z,false)) return 2;
        ++tests;
    }
    if (tests!=14739 || missed!=109) return 3;

    // Bare identity fixture for Deck. Never pass this to world generation.
    C::W::World w{};
    w.Field.Seed=204; w.Digest=1; w.Course.Count=2;
    w.Nodes.resize(Verdant::Terra::Valley::Count);
    I::Ticket key{I::Rule::Layered,w.Field.Seed,w.Producer,w.Digest,1,2,3};
    I::Row row{};
    row.Tree={876183617699ull,101,0.,0.,10.,1.,0.};
    const auto shape=C::W::CrownContest::Measure(row);
    if (!shape) return 4;
    I::Winner tree{row,*shape,0};
    const auto trial=[&](double y,double h,C::Kind kind)
    {
        std::array<C::Segment,1> edges{{{kind,{-3.,y,h},{3.,y,h},.35}}};
        C::Deck deck;
        if (deck.Bind(key,w,1,1,edges) || deck.Bind(key,w,2,0,edges) ||
            !deck.Bind(key,w,2,1,edges) || deck.Bind(key,w,2,1,edges)) return A::Unknown;
        edges.front().Use=C::Kind::Opening;
        edges.front().A.Y=edges.front().B.Y=0.;
        auto stale=key;
        ++stale.Claims;
        if (deck.Screen(stale,w,tree,P::Registered,{A::Clear,.001}).Result!=A::Unknown ||
            deck.Screen(key,w,tree,P::Packed,{A::Clear,.0021}).Result!=A::Unknown ||
            deck.Screen(key,w,tree,P::Offer,{A::Clear,.001}).Result!=A::Unknown ||
            deck.Screen(key,w,tree,P::Packed,{}).Result!=A::Unknown ||
            deck.Screen(key,w,tree,P::Offer,{A::Blocked,0.}).Result!=A::Blocked) return A::Unknown;
        const auto offered=deck.Screen(key,w,tree,P::Offer,{A::Clear,0.});
        for (auto phase:{P::Registered,P::Packed})
        {
            const auto checked=deck.Screen(key,w,tree,phase,{A::Clear,.002});
            if (checked.Result!=offered.Result || checked.ErrorM!=.002) return A::Unknown;
        }
        return offered.Result;
    };
    if (trial(2.5,10.5,C::Kind::Approach)!=A::Clear) return 5;
    if (trial(2.5,18.,C::Kind::Approach)!=A::Blocked) return 6;
    if (trial(2.5,10.5,C::Kind::Opening)!=A::Blocked) return 7;
    if (trial(1.,8.,C::Kind::Approach)!=A::Blocked) return 8;
    if (trial(3.308,10.5,C::Kind::Opening)!=A::Blocked ||
        trial(3.309,10.5,C::Kind::Opening)!=A::Clear) return 9;
    if (trial(2.5,std::numeric_limits<double>::quiet_NaN(),C::Kind::Approach)!=A::Unknown) return 10;
    std::printf("OPENING_CLAIMS cases=%u nearest_only_missed=%u\n",tests,missed);
    return 0;
}
