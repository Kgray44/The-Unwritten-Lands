#pragma once
#include "Verdant/Biosphere/Arrival.h"
#include <cassert>
#include <chrono>
#include <cstdio>

namespace ArrivalChecks
{
using namespace Verdant::Biosphere::Regional;

inline void Geometry()
{
    // Independent quarter-turn reference in metres, including scale on
    // both the lateral shift and the offset above the planted pivot.
    Tree p{};
    p.X=143.90; p.Y=12.; p.Z=5.; p.Scale=.9; p.Radius=.144; p.Height=4.203;
    const double shifts[][2]={{.036,-.018},{.018,.036},{-.036,.018},{-.018,-.036}};
    for (int i=0;i<4;++i)
    {
        p.Yaw=90.*i;
        const auto t=ArrivalDetail::Body(p);
        assert(std::abs(t.X-143.90-shifts[i][0])<1.e-12 && std::abs(t.Y-12.-shifts[i][1])<1.e-12);
        assert(std::abs(t.Z-6.791)<1.e-12 && std::abs(t.HalfHeight-2.1015)<1.e-12);
        assert(ArrivalDetail::Gap(t,{144.02,t.Y,6.12,.43,.99})<0.);
    }

    // Cap against cap, including a 3-4-5 diagonal tangent and a short
    // capsule reduced to a sphere. An XY-only exclusion fails this case.
    const ArrivalCapsule tube{0.,0.,0.,.2,1.2};
    assert(ArrivalDetail::Gap(tube,{.3,0.,1.4,.3,.3})==0.);
    assert(ArrivalDetail::Gap(tube,{.3,0.,1.399999,.3,.3})<0.);
    assert(ArrivalDetail::Gap(tube,{.3,0.,1.400001,.3,.3})>0.);
    assert(ArrivalDetail::Gap(tube,{0.,0.,-2.2,.2,1.})==0.);
}

template<class Stand>
void Exercise(const PilotBatch& batch,const Ticket& live,const Stand& s)
{
    Geometry();
    constexpr auto clear=ArrivalState::Clear,blocked=ArrivalState::Blocked;
    const ArrivalCapsule origin{0.,0.,s.Ground(0.,0.)+1.12,.43,.99};
    const auto unavailable=[&](const PilotBatch* input,const Ticket& now,ArrivalCapsule pawn,ArrivalStamp stamp){
        const auto q=CheckArrival(input,now,pawn,stamp);
        assert(q.State==ArrivalState::Unavailable && !q.Tested && !q.Nearest);
    };
    unavailable(nullptr,live,origin,CoveStamp);
    const PilotBatch missing;
    unavailable(&missing,live,origin,CoveStamp);
    for (int i=0;i<5;++i)
    {
        auto stamp=CoveStamp;
        if (i==0) ++stamp.Ids;
        if (i==1) ++stamp.Trunks;
        if (i==2) ++stamp.Full;
        if (i==3) ++stamp.Producer;
        if (i==4) ++stamp.Terrain;
        unavailable(&batch,live,origin,stamp);
    }
    for (int i=0;i<8;++i)
    {
        auto stale=live;
        if (i==0) ++stale.World[1];
        if (i==1) ++stale.Epoch;
        if (i==2) ++stale.Serial;
        if (i==3) ++stale.Edits;
        if (i==4) ++stale.Terrain;
        if (i==5) stale.TerrainRevision=Terra::Valley::Revision;
        if (i==6) ++stale.Tile.X;
        if (i==7) stale.Forms=Palette::Spruce;
        unavailable(&batch,stale,origin,CoveStamp);
    }
    auto broken=batch;
    --broken.Physical;
    unavailable(&broken,live,origin,CoveStamp);
    ++broken.Physical;
    broken.HabitatMix[95].Revision=0;
    unavailable(&broken,live,origin,CoveStamp);
    const double nan=std::numeric_limits<double>::quiet_NaN();
    for (auto q:std::array<ArrivalCapsule,6>{{{nan,0.,0.,.43,.99},{0.,0.,nan,.43,.99},
        {0.,0.,0.,0.,.99},{0.,0.,0.,.43,.42},{0.,0.,0.,.43,nan},{513.,0.,0.,.43,.99}}})
        unavailable(&batch,live,q,CoveStamp);

    const auto query=[&](ArrivalCapsule q,ArrivalState state){
        const auto a=CheckArrival(&batch,live,q,CoveStamp);
        assert(a.State==state && a.Tested==23 && a.Nearest && (a.GapM>0.)==(state==clear));
        return a;
    };
    query(origin,clear);
    // Off the signed centreline. Both locations sit on the same dry
    // shoulder. Their stock-only tests cannot see the later birch.
    const auto landing=[&](double y,ArrivalState expected){
        const double x=18.44,z=s.Ground(x,y);
        double gap=0.;
        s.Cover(x,y,gap);
        assert(z>2. && gap>1. && !s.OnStone(x,y,.43) && s.BankDistance(x,y)>4.78);
        const auto a=query({x,y,z+1.12,.43,.99},expected);
        assert(a.Nearest==0x4253047ffe800600ull);
        std::fprintf(stderr,"birch x=%.2f y=%.2f centre=%.6f gap=%.6f\n",x,y,z+1.12,a.GapM);
    };
    landing(-4.94,blocked);
    landing(-4.15,clear);
    int physical=0,decorative=0,across=0;
    for (const auto& p:batch.Trees())
    {
        if (p.Intent==Collision::Decorative)
        {
            ++decorative;
            query({p.X,p.Y,p.Z+1.12,.43,.99},clear);
            continue;
        }
        ++physical;
        const auto t=ArrivalDetail::Body(p);
        const auto hit=query({t.X,t.Y,p.Z+1.12,.43,.99},blocked);
        assert(hit.Nearest==p.Id && std::abs(hit.GapM+.43+t.Radius)<1.e-10);
        // Probe radial tangency, immediately inside/outside and both
        // vertical ends of the full body at actual resolved poses.
        const double x=t.X+t.Radius+.43;
        assert(query({x,t.Y,t.Z,.43,.99},blocked).GapM==0.);
        query({x-1.e-6,t.Y,t.Z,.43,.99},blocked);
        query({x+1.e-6,t.Y,t.Z,.43,.99},clear);
        for (double sign:{-1.,1.})
        {
            const double z=t.Z+sign*(t.HalfHeight+.99);
            assert(query({t.X,t.Y,z,.43,.99},blocked).GapM==0.);
            query({t.X,t.Y,z+sign*1.e-6,.43,.99},clear);
        }
        if (p.X>72. && t.X<72.+t.Radius+.42)
        {
            // Pivot in tile 6, pawn centre in tile 5.
            assert(query({71.999,t.Y,s.Ground(71.999,t.Y)+1.12,.43,.99},blocked).Nearest==p.Id);
            ++across;
        }
    }
    assert(physical==23 && decorative==5 && across>0);
    for (double shift:{-.001,0.,.001})
    {
        // These only test the deferred bodies. No terrain admission here.
        query({shift,0.,5.,.43,.99},clear);
        query({144.+shift,0.,5.,.43,.99},clear);
        query({67.,48.+shift,4.,.43,.99},clear);
        query({67.,-48.+shift,4.,.43,.99},clear);
        // A wider test capsule reaches a real proxy across the outside edge.
        query({67.,-48.+shift,4.,2.5,2.5},blocked);
    }
    std::array<double,481> height{};
    for (int i=0;i<=480;++i) height[i]=s.Ground(i*.1,0.)+1.12;
    const auto start=std::chrono::steady_clock::now();
    double minGap=1.e9;
    for (int i=0;i<=480;++i)
    {
        const double x=i*.1;
        const auto a=query({x,0.,height[i],.43,.99},clear);
        minGap=std::min(minGap,a.GapM);
    }
    const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    assert(minGap>4.34 && minGap<4.36);
    std::fprintf(stderr,"arrival physical=%d decorative=%d cross_tile=%d path_samples=481 min_m=%.6f query_us=%.3f\n",
                 physical,decorative,across,minGap,ms*1000./481.);
}
}
