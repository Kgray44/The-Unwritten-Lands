#pragma once
#include "Verdant/Biosphere/ProvinceRecruitment.h"
#include <cassert>
#include <cstdio>

// One crossing fixture, isolated from the terrain and the production
// manifests. These explicit test answers must never reach the game.
namespace ForestSurvey::Debris
{
namespace R=Verdant::Biosphere::ForestTiles::Recruitment;
namespace V=Verdant::Relics::Province;
namespace E=V::Granted;

struct Host
{
    R::L::Key Expected;
    std::optional<bool> Free=true;
    bool Current(const R::U::Key& k) const {return Expected.Upper==k;}
    bool Current(const R::L::Key& k) const {return Expected==k;}
    template<class Key>
    std::optional<bool> Clear(const Key& k,const R::U::Shoot&) const
    {
        if (!Current(k)) return {};
        return Free;
    }
};

inline void Crossing()
{
    const E::Stamp stamp{{232,18,19,20,21,22},23};
    const R::U::Key k{stamp.Forest,stamp.Events,24,true,true};
    const R::L::Key herbKey{k,25,0x53};
    const V::Cell west{-1,0},east{0,0};
    V::Claim log{{{-1,32},0},-.5,32.5,{},V::Bed{{-3.,32.5,4.},{2.,32.5,4.},.9}};
    for (int n=0;n<=20;++n)
        assert(log.Add({-3.+n*.25,32.5,.2,3.95,4.4}));
    const auto expected=[&](E::Stamp s,V::Cell cell,std::span<const V::Claim> rows)
    {
        if (s!=stamp) return false;
        if (cell==east) return rows.empty();
        return cell==west && rows.size()==1 && rows.front()==log;
    };
    auto a=E::Block::Bind(stamp,west,std::span<const V::Claim>(&log,1),expected);
    auto b=E::Block::Bind(stamp,east,{},expected);
    assert(a && b && !E::Block::Bind(stamp,west,{},expected));
    bool missing=false,current=true;
    const auto read=[&](E::Stamp s,V::Cell p)->const E::Block*
    {
        if (s!=stamp) return nullptr;
        if (p==west && !missing) return &*a;
        if (p==east) return &*b;
        return nullptr;
    };
    const auto sealed=[&](E::Stamp s){return current && s==stamp;};
    assert(a->Consistent(read) && b->Consistent(read));
    Host fixed{herbKey};
    const R::Rights rights{stamp,fixed,read,sealed};
    R::U::Shoot shoot{};
    shoot.RootM=.34;shoot.SweepM=.60;shoot.LowM=3.77;shoot.HighM=6.15;
    shoot.Tree={0x000000e852000001ull,113,1.,33.5,4.,1.,0.};
    const double x=shoot.Tree.X,y=shoot.Tree.Y;
    const auto response=rights.Nurse(k,x,y);
    const double q=6./7.;
    assert(response && std::abs(*response-.9*q*q*(3.-2.*q))<1.e-12);
    assert(response==rights.Nurse(herbKey,x,y));
    assert(rights.Nurse(k,x,32.5)==0. && rights.Nurse(k,x,36.5)==0.);
    assert(rights.Clear(k,shoot)==true && rights.Clear(herbKey,shoot)==true);
    shoot.Tree.Y=32.5+.2+shoot.HoldM();
    assert(rights.Nurse(k,x,shoot.Tree.Y)>0. && rights.Clear(k,shoot)==false);
    assert(rights.Clear(herbKey,shoot)==false);
    missing=true;
    fixed.Free=false;
    assert(!rights.Clear(k,shoot) && !rights.Nurse(herbKey,x,y));
    missing=false;
    shoot.Tree.Y=y;
    assert(rights.Clear(k,shoot)==false && rights.Clear(herbKey,shoot)==false);
    fixed.Free.reset();
    assert(!rights.Clear(k,shoot) && !rights.Clear(herbKey,shoot));
    fixed.Free=true;
    auto wrong=herbKey;
    ++wrong.Colonies;
    assert(!rights.Clear(wrong,shoot));
    ++wrong.Upper.Events;
    assert(!rights.Nurse(wrong.Upper,x,y));
    current=false;
    assert(!rights.Clear(k,shoot) && !rights.Nurse(herbKey,x,y));
    std::printf("cross-tile nurse at 1m=%.8f tangent veto held on both layers\n",*response);
}
}
