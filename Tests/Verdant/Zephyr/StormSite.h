#pragma once
#include "Verdant/Zephyr/TrunkShape.h"
#include "Verdant/Biosphere/YokeStem.h"
#include <cassert>
#include <cstdio>

// Call after assembling the unoccupied community in the FirstGrowth replay.
// The placements come from the event. Particle, sun and wind inputs are probes.
namespace StormSite
{
namespace Z=Verdant::Zephyr;
namespace Air=Z::TrunkAir;
namespace R=Verdant::Relics;
inline int Byte(double x){return int(255.*std::clamp(x,0.,1.)+.5);}

inline void Neighbour(const R::World& w,const R::Canopy& canopy,const R::Woods::BeltMix& stand,
                      const R::FirstGrowth::Candidates& sites)
{
    namespace Y=R::Woods::Yoke;
    if (sites.Frame.Expected!=Air::Receipt) return;
    const auto log=std::find_if(sites.Logs.begin(),sites.Logs.end(),[](const auto& e){return e.Id==Air::Event;});
    assert(log!=sites.Logs.end() && R::Current(w,canopy,sites.Token,*log));
    int item=0;
    for (const auto& row:stand.Rows())
    {
        const auto& tree=row.Tree;
        if (R::Woods::TreeArt::Find(tree.Form)->Intent!=R::Woods::TreeArt::Collision::ExistingProxy) continue;
        if (tree.Id==log->Neighbour)
        {
            const auto total=stand.Stats().Physical;
            const auto root=Y::Resolve(w,canopy,stand,total,tree.Id,log->Snapshot,item);
            std::printf("STORM_TREE item=%d total=%u form=%u scale=%.6f root=%d\n",
                        item,unsigned(total),tree.Form,tree.Scale,int(bool(root)));
            std::fflush(stdout);
            assert(root && Y::Identical(tree,root->Tree));
            assert(!Y::Resolve(w,canopy,stand,total,tree.Id,log->Snapshot,item-1));
            assert(!Y::Resolve(w,canopy,stand,total,tree.Id,log->Snapshot+1,item));
            return;
        }
        ++item;
    }
    assert(false);
}

template<class Community>
void Check(const R::World& world,const R::Canopy& trees,
           const R::FirstGrowth::Candidates& sites,const Community& scene)
{
    assert(!scene.Cavity && sites.Frame.Expected==Air::Receipt && scene.Site.SourceToken==sites.Token);
    const auto it=std::find_if(sites.Logs.begin(),sites.Logs.end(),[](const auto& event){return event.Id==Air::Event;});
    assert(it!=sites.Logs.end() && it->Past==scene.Site.Past && scene.Site.Pose==it->Bed.Pose);
    const auto shape=Air::Shape(*it,true);
    assert(shape && shape->Roots && scene.Drift.size()==10);
    auto broken=*it;
    broken.Bed.Pose.Forward=broken.Bed.Pose.Side;
    assert(!Air::Shape(broken,true));
    broken=*it;
    ++broken.Id;
    assert(!Air::Shape(broken,true));
    const auto& s=*shape;
    const auto across=Z::V{s.Side.X,s.Side.Y,0.}.Unit();
    const Z::Sunbeam sun{(across*(-1.)+Z::V{0.,0.,.18}).Unit(),.74};
    const Z::Sunbeam sky{{0.,0.,1.},.74};
    // Use the same optical field used at birth by Underlight::Nearby.
    // The drift probes use controlled wind and sun directions only.
    double low=1.,peak=0.;
    unsigned shaded=0,sheltered=0,retained=0,reverse=0,clear=0;
    const Air::Motion motion{&s};
    for (const auto& fragment:scene.Drift)
    {
        assert(fragment.EventId==Air::Event);
        const auto& q=fragment.Pose.Origin;
        Z::Flake f;
        f.P={q.X,q.Y,q.Z+.14}; f.Life=3.; f.Length=.02; f.Age=1.;
        const auto floor=trees.At(world,q.X,q.Y);
        assert(floor && floor->Sun>=0. && floor->Sun<=1.);
        low=std::min(low,floor->Sun);
        peak=std::max(peak,floor->Sun);
        f.Type=Z::Kind::Pollen; f.SunAccess=floor->Sun;
        const auto beam=motion.Filter(f,sun);
        const auto unfiltered=Z::Blade(f,1.,sun);
        const auto filtered=Z::Blade(f,1.,beam);
        assert(beam.Strength<=sun.Strength);
        bool changed=false;
        for (unsigned v=0;v<Z::Stride;++v)
        {
            assert((unfiltered[v].Point-filtered[v].Point).Squared()==0.);
            changed|=Byte(unfiltered[v].RGB.Y)!=Byte(filtered[v].RGB.Y);
        }
        shaded+=unsigned(changed);
        const auto wind=across*4.;
        const double side=s.Axes(f.P-s.Origin).Y;
        const double forward=s.Shelter(f.P,wind),back=s.Shelter(f.P,wind*(-1.));
        // Two pieces rest on the opposite side of the log. Wind reversal
        // must move the protected region across the actual trunk.
        assert(side>0. ? back==0. : forward==0.);
        sheltered+=unsigned(forward>0.);
        reverse+=unsigned(back>0.);
        auto high=f;
        high.P.Z+=2.;
        clear+=unsigned(s.Shelter(high.P,wind)==0. && motion.Filter(high,sun).Strength==sun.Strength &&
                        motion.Filter(high,sky).Strength==sky.Strength);
        f.State=Z::Phase::Rest;f.Type=Z::Kind::Birch;f.Cling=1.;f.P.Z=q.Z+.0025;
        auto open=f;
        const Z::Breeze air{wind,.5,0.,.5};
        motion(f,air,1./60.); Z::Move(open,air,1./60.);
        retained+=unsigned(f.Cling>open.Cling);
    }
    std::printf("STORM_FLOOR min_sun=%.8f max_sun=%.8f\n",low,peak);
    assert(low<peak);
    std::printf("STORM_SITE positions=%zu sheltered=%u reversed=%u retained=%u color8=%u above=%u\n",
                scene.Drift.size(),sheltered,reverse,retained,shaded,clear);
    std::fflush(stdout);
    assert(shaded==8 && sheltered==8 && retained==8 && reverse==1 && clear==scene.Drift.size());
}
}
