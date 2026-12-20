#pragma once
#include "ProvinceStreams.h"

namespace Terra::Province::Stoss
{
// Fresh uplifts only. The regional ice direction follows the chart's
// outlet axis. This is a landform model, not a glacier simulation.
inline constexpr std::uint32_t Revision=0x53544f31u;
inline constexpr std::uint32_t SpurRevision=0x53544f32u;

inline double Sculpt(const Detail::Chart& map,double x,double y,double z,
                     double hard,double flake,double grit,double roll,bool spur=false)
{
    using Coast::Ramp;
    const auto outlet=map.Main.back();
    double sum=0.,weight=0.,keep=1.;
    for (const auto& p:map.Peaks)
    {
        const double dx=x-p.Centre.X,dy=y-p.Centre.Y;
        const double edge=p.PlateauM;
        if (std::max(std::abs(dx),std::abs(dy))>1.2*p.RadiusM) continue;
        const double along=(dx*outlet.X+dy*outlet.Y)/995.;
        const double cross=(dy*outlet.X-dx*outlet.Y)/995.;
        const double r=std::sqrt(.78*along*along+1.25*cross*cross);
        // Distribute wear down the up-ice flank. Fade the directional
        // term to zero at the summit to avoid a slope singularity.
        const double front=spur?Ramp(.18*edge,.66*edge,r)*Ramp(.03,.64,-along/(r+1.)):0.;
        const double end=edge+(.66+.26*front)*(p.RadiusM-edge);
        if (r>=end) continue;
        // Abrasion blends across the rim without stamping a path.
        // Integral of a ramp from 0 to 1 over the first 24 metres.
        const double run=std::max(0.,front==0.?r-1.08*edge-30.-8.*roll:
            r-Coast::Mix(1.08*edge+30.+8.*roll,.70*edge+4.+3.2*roll,front));
        const double descent=run<24.?run*run/48.:run-12.;
        const double slope=Coast::Mix(std::clamp((p.HeightM-64.)/(p.RadiusM-.8*edge+18.),.24,.57),.418,front);
        const double furrow=(.82-.54*front)*(1.-hard)*(1.-Ramp(.025,.38,std::abs(flake+.32*roll)));
        const double crown=p.HeightM-.032*r-slope*descent+
            (1.96-.6*front)*roll+(.44-.18*front)*flake+(.085-.04*front)*grit-furrow;
        // Short-jointed lee blocks are quarried on a broken transverse
        // front. Offset the two steps independently. They decay together
        // below the upper contact so there is no second raised wall.
        const double lee=Ramp(.07,.66,along/(r+1.));
        const double joint=Ramp(.12,.79,hard+.22*flake);
        const double lip=r-1.17*edge-12.+6.8*roll+2.9*flake+.13*cross;
        const double cut=(2.4+3.6*joint)*Ramp(-2.3,.1,lip)+
            (1.2+2.1*joint)*Ramp(3.,5.6,lip+3.2*flake-1.4*roll);
        const double blend=1.-Ramp(Coast::Mix(edge+30.,.74*edge+95.,front),end,r);
        // Saturate only where the reference summit is unexpectedly
        // high or low, e.g. at interlocking ridges. Blend overlapping
        // shoulders instead of switching abruptly at an owner bisector.
        const double shift=crown-lee*cut-z;
        const double over=std::max(0.,std::abs(shift)-7.);
        const double limit=shift>0.?5.:11.;
        sum+=blend*(shift-std::copysign(over*over/(limit+over),shift));
        weight+=blend;
        keep*=1.-blend;
    }
    return weight>0.?z+(1.-keep)*sum/weight:z;
}

// Before the original priority flood, erosion, sediment and field passes.
// No access to the camera, tile residency, ecology or placements.
inline double Apply(const Detail::Chart& map,const Detail::Network& water,
                    double x,double y,double z,double coast,double start,
                    double hard,double flake,double grit,double roll,bool spur=false)
{
    using Coast::Ramp;
    if (z<=74. || coast<=102. || start<=64.) return z;
    const double shaped=Sculpt(map,x,y,z,hard,flake,grit,roll,spur);
    if (shaped==z) return z;
    // A 32m bin's centre is less than 23m away. Never fade on the
    // bin index itself. Protect all 96m of the channel carving apron.
    const auto& bin=water.Bins[Detail::Network::Slot(x,y)];
    const double d=bin.Near>=161.?138.:water.Project(x,y).Nearest().Distance;
    const double t=Ramp(96.,138.,d)*Ramp(102.,148.,coast)*
        Ramp(64.,106.,start)*Ramp(74.,101.,z);
    return Coast::Mix(z,shaped,t);
}
}
