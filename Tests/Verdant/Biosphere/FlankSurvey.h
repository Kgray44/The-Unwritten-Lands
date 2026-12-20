#pragma once
#include "Verdant/Biosphere/ProvinceFlank.h"
#include "Verdant/Biosphere/ThicketAccess.h"
#include <cassert>
#include <cstdio>
#include <memory>

#ifdef NDEBUG
#error Keep qualification assertions enabled
#endif
namespace FlankSurvey
{
namespace T=Verdant::Biosphere::ForestTiles;
namespace F=T::Flanks;
namespace U=T::Thickets;
namespace A=T::Individuals;
using Rim=F::Detail::Rim;

inline void Shapes()
{
    const auto sample=[](const Rim& t,double grade=.19,double nurse=0.,double sun=.81)
    {return t.Influence(.19,.73,.10,grade,.54,sun,.16,.22,.66,.16,nurse);};
    Rim one,ring;
    for (double y:{-3.,0.,3.})
    {
        one.Add(5.,y,2.934,.78,.61);
        ring.Add(5.,y,2.934,.78,.61);
        ring.Add(-5.,y,2.934,.78,.61);
    }
    const auto edge=sample(one),closed=sample(ring),bare=sample({}),log=sample(one,.19,.85);
    assert(edge.Edge>.075 && edge.TowardX>.99 && std::abs(edge.TowardY)<1.e-9);
    assert(bare.Room<closed.Room && closed.Room<edge.Room && log.Room>edge.Room);
    assert(!closed.Edge && !bare.Edge && !sample(one,.52).Edge && sample(one,.19,0.,.21).Room<edge.Room);
    // Verify the grade at which a broad stool would put uphill wood
    // into an ideal plane under the original guarded sweep criterion.
    const auto a=U::Pocket::Form(206);
    const double cutoff=(a.Branch-.02)/(a.Radius+T::GuardM/.90);
    assert(cutoff>.218 && cutoff<.220 && cutoff<a.Grade);
    assert(std::hypot(2.04,2.27)<U::Pocket::Reach);
    std::printf("Flank arithmetic open=%.6f ring=%.6f edge=%.6f nurse=%.6f broad_limit=%.6f\n",
        bare.Room,closed.Room,edge.Room,log.Room,cutoff);
}

// Closed signed supports, dry opportunity only. The tests never use
// a sightline or submit any of these coordinates as persistent roots.
inline void Shoulders()
{
    namespace P=T::Thickets::Pocket;
    const T::Ticket k{204,1,2,3,4,5};
    U::Key profile{k,6,7,true,false,true};
    assert(!profile.Valid());
    profile.Flank=true;
    assert(profile.Valid());
    auto ordinary=profile;
    ordinary.Spread=false;
    assert(ordinary!=profile);
    const P::Margin rim{.52,.47,1.,0.,3.,.32};
    assert(P::Extend(rim,.18,.77,.82,.55,.1));
    assert(!P::Extend(rim,.62,.77,.82,.55,0.));
    assert(!P::Extend({},.18,.77,.82,.55,0.));
    assert(!P::Extend(rim,.18,.21,.82,.55,0.));
    for (unsigned m:{1u,2u})
    for (double u:{0.,.5,1.})
    for (double v:{0.,.5,1.})
    {
        const auto d=P::Offset(m,u,v);
        assert((d.Along>0.)==(m==1) && d.Across>0.);
        assert(std::hypot(d.Along,d.Across)<P::Reach);
    }
    const auto a=P::Offset(1,.5,.5);
    const double free=std::hypot(a.Along,a.Across)-1.48-T::GuardM;
    assert(P::Companion(315,true,false,true,.15,1.,.15,.8,.7,.46,free)==206);
    assert(P::Companion(314,false,false,true,.15,1.,-.15,.8,.7,.46,free)==311);
    assert(P::Companion(113,true,true,false,.32,1.,-.55,.8,.7,.46,free)==112);
    assert(P::Companion(114,true,true,true,.45,1.,-.55,.8,.7,.46,free)==111);
    assert(P::Companion(314,true,false,true,.32,1.,.55,.8,.7,.46,free)==314);
    assert(P::Companion(113,true,true,true,.19,1.,-.30,.8,.7,.46,1.)==113);
    assert(!P::FitsPlane(206,.90,.22,free) && !P::FitsPlane(206,1.,0.,1.48+T::GuardM));
    assert(!P::FitsPlane(112,.90,.46,free) && !P::FitsPlane(311,.90,.52,free));
    for (double grade:{.15,.23,.32,.45,.52})
    {
        unsigned stool=0,leader=0,compact=0;
        for (double parent:{.90,1.,1.059})
        for (double size:{.90,1.,1.059})
        for (double u:{0.,.5,1.})
        for (double v:{0.,.5,1.})
        {
            const auto d=P::Offset(1,u,v);
            const double available=std::hypot(d.Along,d.Across)-1.48*parent-T::GuardM;
            const auto chosen=P::Companion(314,true,false,true,grade,size,0.,.8,.7,.46,available);
            assert(P::Form(chosen).Radius*size+T::GuardM<available);
            stool+=unsigned(chosen==206);
            leader+=unsigned(chosen==311);
            compact+=unsigned(chosen==314);
        }
        assert(stool+leader+compact==81);
        assert(stool==(grade<.20 ? 53u : 0u) && compact==(grade>.50 ? 81u : 0u));
    }
}

inline void Succession()
{
    namespace P=T::Thickets::Pocket;
    U::Key key{{204,1,2,3,4,5},6,7,true,true,false,true};
    assert(!key.Valid());
    key.Spread=true;
    assert(key.Valid());
    assert(P::Successor(113)==111 && P::Successor(314)==311);
    for (unsigned code:{111u,112u,114u,206u,311u,315u}) assert(!P::Successor(code));
    // One signed query crosses the seam. No read on flat ground, no
    // extrapolation from a missing owner, no effect from a wet ridge.
    struct Point
    {
        double X=-.5,Y=8.,ElevationM=9.,SmoothX=-.3,SmoothY=0.;
        double CoastM=47.,BankM=12.,Bedrock=.61;
    };
    struct TestLand
    {
        bool Missing=false;
        double Bank=12.;
        std::optional<Point> Sample(double x,double y) const
        {
            if (Missing) return {};
            Point q{};
            q.X=x;q.Y=y;q.ElevationM=9.+.30*(x+.5);q.BankM=Bank;
            return q;
        }
    };
    U::Counts tally{};
    Point p{};
    const auto low=P::Rise(TestLand{},p,tally);
    assert(low && std::abs(*low-2.4)<1.e-9 && tally.UphillReads==1);
    p.SmoothX=.3;
    assert(P::Rise(TestLand{},p,tally)==0.);
    p.SmoothX=-.3;
    assert(!P::Rise(TestLand{true},p,tally));
    assert(P::Rise(TestLand{false,1.},p,tally)==0.);
    p.SmoothX=0.;
    assert(P::Rise(TestLand{true},p,tally)==0. && tally.UphillReads==4);
    const auto score=[](double rise,double grade,double gap,double soil,double rock,double nurse)
    {
        return P::Response(rise,rock,soil,grade,.21,.5,.57,gap,.57,nurse);
    };
    const auto base=score(2.4,.3,.22,.7,.15,0.);
    assert(std::abs(base-.7938)<1.e-9 && score(2.4,.3,.22,.7,.15,.8)>base);
    assert(!score(0.,.3,.22,.7,.15,.8) && !score(2.4,.52,.22,.7,.15,.8));
    assert(!score(2.4,.3,.62,.7,.15,.8) && !score(2.4,.3,.22,.3,.15,.8));
    assert(!score(2.4,.3,.22,.7,.61,.8));
    assert(P::FitsPlane(111,1.,.39,1.25) && !P::FitsPlane(111,1.,.39,1.21));
    assert(P::FitsPlane(311,1.,.49,1.26) && !P::FitsPlane(311,1.,.49,1.25));
}

inline void Border()
{
    // Centre just west of the tile seam looking east to three A55 trees.
    // Both empty owners and valid paired serials are required.
    const T::Ticket k{204,1,2,3,4,5};
    const U::Key old{k,6,7,true},trial{k,6,8,true,true};
    std::array<T::Row,3> trees{};
    std::array<A::Record,3> plans{};
    for (int j=0;j<3;++j)
    {
        auto& r=trees[j];
        r.Tree={T::Id(k.Seed,1,j+2),101,4.,8.+3.2*j,8.,1.,30.};
        r.Mount=T::Seat::Canopy101;
        r.Growth={.2,.39};
        r.Solid=true;r.CrownM=2.91;r.RootM=1.15;r.HeightM=11.24;
        plans[j]=A::Model::Resolve({r.Tree.Id,101,1.,30.,.2,.39,0.,.76,.5,.5});
        assert(plans[j]);
    }
    bool withheld=false;
    const auto batches=[&](const T::Ticket& tag,int i,int j)->std::optional<A::Batch>
    {
        if (tag!=k || j || (i!=0 && i!=-1) || (withheld && i==0)) return {};
        if (i==-1) return A::Batch{k,i,j,{},{}};
        return A::Batch{k,i,j,trees,plans};
    };
    struct Prior
    {
        U::Key Token;
        std::optional<double> Decay=0.;
        bool Current(const U::Key& token) const {return token==Token;}
        std::optional<double> Nurse(const U::Key&,double,double) const {return Decay;}
        std::optional<bool> Bands(const U::Key&,const T::Row&,const Verdant::Arbor::CrownBands::Profile&) const
        {return true;}
    };
    Prior base{trial};
    const F::Adults parents{batches};
    auto rights=F::Rights{trial,old,base,parents};
    struct Site {double X=-1.,Y=11.2,Soil=.73,Bedrock=.1,Grade=.19,Moisture=.54,Exposure=.22;};
    struct Herbs {double Regrowth=.66;};
    Verdant::Biosphere::Woodland::Floor floor{};
    floor.Sun=.81;floor.Breakage=.16;
    const auto query=[&](){return rights.Flank(trial,Site{},floor,Herbs{},.19,.16,parents);};
    const auto good=query();
    assert(good && good->Edge>.075 && good->TowardX>.99);
    const auto copy=parents;
    assert(!rights.Paired(trial,copy));
    base.Decay.reset();assert(!query());
    base.Decay=1.001;assert(!query());
    base.Decay=0.;
    withheld=true;assert(!query());withheld=false;
    const auto exact=plans[1];
    plans[1].reset();assert(!query());
    plans[1]=plans[0];assert(!query());
    plans[1]=exact;plans[1]->Traits[6]^=1;assert(!query());
    plans[1]=exact;
    auto changed=trial;++changed.Events;
    assert(!rights.Current(changed));
    rights.Control.Lower=trial.Lower;assert(!query());
    rights.Control=old;
    const auto restored=query();
    assert(restored && restored->Room==good->Room);
    U::Shoot q{};
    q.Tree.X=6.7;q.Tree.Y=11.2;q.SweepM=.60;q.LowM=14.;q.HighM=17.;
    assert(U::Pocket::AdultClear(trial,rights,trees[1],q)==false);
}
}
