#pragma once
#include "GrowthHistory.h"

// A84. One retained dry SurveySpur placement. The signed terrain is also
// the source of the light opening. No camera, time, placement or new buds.
namespace Verdant::Arbor::RiverSpruce
{
namespace T=TreeModel;
namespace G=T::Growth;
inline constexpr unsigned Revision=8401;

struct Opening
{
    T::Point Local{};
    double Release{};
};

// BankM is the minimum bank clearance, not necessarily distance to the
// nearest channel centreline. Reject weak and ambiguous gradients. The
// direction fades above a 3% rise and vanishes at a 28% rise.
template<class Ground>
std::optional<Opening> Read(const Ground& land,double x,double y,const T::Plan& p)
{
    const auto site=land.Sample(x,y);
    if (!site || !(site->BankM>0. && site->BankM<13.) ||
        !T::Seed::Finite(site->ElevationM)) return {};
    if (site->Reach<0) return Opening{};
    const auto w=land.Sample(x-1.,y),e=land.Sample(x+1.,y);
    const auto s=land.Sample(x,y-1.),n=land.Sample(x,y+1.);
    if (!w || !e || !s || !n) return {};
    for (const auto* q:{&*w,&*e,&*s,&*n})
    {
        if (!T::Seed::Finite(q->ElevationM+q->BankM)) return {};
        if (q->Reach!=site->Reach) return Opening{};
    }
    const double dx=.5*(w->BankM-e->BankM),dy=.5*(s->BankM-n->BankM);
    const double length=std::hypot(dx,dy);
    // A gently widening bed can have a margin gradient slightly over one.
    if (!(length>=.65 && length<=1.15)) return Opening{};
    const double rise=.5*((e->ElevationM-w->ElevationM)*dx+
                          (n->ElevationM-s->ElevationM)*dy)/length;
    const double yaw=G::Tau*p.Traits[1]/3600.;
    const auto east=G::Ray(-yaw),north=G::Cross(G::Up,east);
    const auto bank=(east*dx+north*dy)*(1./length);
    const auto season=GrowthHistory::Detail::Read(p);
    const double sky=.68+.35*p.Traits[5]*.0001-.47*season.Shade+.50*G::Dot(season.Gap,bank);
    const double open=G::Ease((sky-.23)/.57)*G::Ease((13.-site->BankM)/5.)*
                      (1.-G::Ease((rise-.03)/.25));
    return Opening{bank,open};
}

// Keep the first internode and radial collar, bark, deadwood, broken tips,
// fork seats, secondary leader and all attachment keys. Release living
// outer internodes into the gap. The oldest lateral wood bows under load,
// with a smaller turn up on the terminal. The same axis feeds all tiers.
inline unsigned Release(T::Graph& graph,const T::Plan& p,const Opening& site)
{
    if (!(site.Release>0.)) return 0;
    const G::Draw d{p.Key};
    unsigned changed=0;
    for (unsigned i=0;i<graph.Count;++i)
    {
        auto& a=graph.Arms[i];
        if (a.Lost || a.Parent || a.P[0].Z>=535.) continue;
        const auto facing=G::Ray(a.Bearing);
        const double light=G::Ease(G::Dot(facing,site.Local)/.86);
        const double low=1.-G::Ease((a.P[0].Z-300.)/235.);
        const double access=light*low*site.Release*(.72+.28*d(a.Bud,71));
        if (access<.02) continue;
        const auto reach=G::Unit(facing*.54+site.Local*.46)*((31.+.22*a.Reach)*access);
        const auto curl=G::Cross(G::Up,facing)*(18.*access*d.Signed(a.Bud,72));
        const double cast=access*(56.+26.*p.Traits[3]*.0001+15.*d(a.Bud,73));
        for (unsigned j=2;j<=4;++j)
        {
            const double t=double(j-1)/3.;
            auto& v=a.P[j];
            v=v+reach*(t*(1.5-.5*t))+curl*(4.*t*(1.-t));
            // The 424 cm predicate controls close needles. Preserve both
            // sides of it, also for deeply bowed intermediate stations.
            const double floor=j==4 && v.Z>=424. ? 424. : 202.+9.*d(a.Bud,74);
            const double room=std::max(0.,v.Z-floor);
            const double fall=cast*t*(2.8-1.84*t);
            if (room>0.) v.Z-=room*fall/std::hypot(room,fall);
        }
        a.Bearing+=.34*access*G::Dot(G::Cross(G::Up,facing),site.Local);
        ++changed;
    }
    return changed;
}

template<class Ground>
bool Build(const T::Plan& p,const Ground& land,double x,double y,unsigned level,T::Mesh& out)
{
    out.Id=out.Key=0;
    out.Lod=4;
    out.Vertices.clear();
    out.Indices.clear();
    if (level>=4 || !T::Valid(p)) return false;
    const auto site=Read(land,x,y,p);
    if (!site) return false;
    auto graph=GrowthHistory::Grow(p);
    Release(graph,p,*site);
    out.Vertices.reserve(T::MaxVertices[level]);
    out.Indices.reserve(T::MaxIndices[level]);
    if (!G::Emit(graph,p,level,out))
    {
        out.Vertices.clear();out.Indices.clear();
        return false;
    }
    out.Id=p.Id;out.Key=p.Key;out.Lod=level;
    return true;
}
}
