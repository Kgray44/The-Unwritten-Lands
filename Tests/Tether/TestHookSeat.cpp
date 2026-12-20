// Standalone C++20. A synthetic host supplies rated, fixed contact data.
// No terrain is promoted and the ordinary line never receives a load here.
#include "../../Source/UnwrittenLands/Tether/HookSeat.h"
#include "../../Source/UnwrittenLands/Tether/Shot.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace H=Tether::HookSeat;
namespace L=Ingenuity::LineV1;
namespace R=Ingenuity::Reel;
#define CHECK(X) do { if (!(X)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#X); std::exit(1); } } while(false)

// Synthetic underside of the existing pier. The host declaration
// independently identifies the brass receiver and supplies its rating.
struct Beam
{
    L::End Pin{0x50494552u,1,7,{0.,0.,-50.},{16.,0.,440.}};
    bool Covered(L::Point,double) const {return false;}
    L::Point Sight(L::Point,L::Point) const {return Pin.WorldCm;}
    bool ClearPath(L::Point,L::Point,bool) const {return true;}
    bool Sweep(L::Point From,L::Point To,double Radius,Tether::FImpact& Out) const
    {
        const L::Point Centre=Pin.WorldCm-L::Point{0.,0.,Radius};
        if (From.Z>Centre.Z || To.Z<Centre.Z) return false;
        Out={Centre,Pin.WorldCm,{0.,0.,-1.},false};
        return true;
    }
    bool Resolve(L::End& Out) const {Out=Pin; return true;}
};

static void Control(const R::Report& Kit)
{
    Beam Site;
    Tether::FShot Hook;
    const L::Point Start{16.,0.,194.};
    const L::Key Key{11,12,13,14,15};
    Hook.SetFocus(true);
    Hook.Raise(true);
    CHECK(Hook.Trigger(true));
    Hook.Launch(Site,Key,Tether::FFittedLine::Mount(Kit,11,Start),Start,{0.,0.,1.},-980.,Kit.ReachM);
    for (int I=0;I<12 && Hook.Mode==Tether::EStage::Flight;++I)
        Hook.Advance(Site,Start,Tether::FShot::Step);
    CHECK(Hook.Mode==Tether::EStage::Seated && Hook.Read().Current.B==Site.Pin);
    const auto Tag=Hook.Read().Current.Tag;
    const H::Support Brass{H::Kind::BrassBeam,55,Site.Pin,3200.,450.,Key,Tag.Route};
    H::Observation Now{Brass,Tag,true,true,{0.,0.,-1.},{0.,0.,1.}};
    CHECK(H::Check(Hook.Read(),Kit,Brass,Now)==H::Fit::Engaged);
    Now.Incoming={1.,0.,0.};
    CHECK(H::Check(Hook.Read(),Kit,Brass,Now)==H::Fit::Slips);
    Now.Incoming={0.,0.,1.};
    ++Now.Site.Feature;
    CHECK(H::Check(Hook.Read(),Kit,Brass,Now)==H::Fit::Stale);
    Now.Site=Brass;
    Now.FixedAndCurrent=false;
    CHECK(H::Check(Hook.Read(),Kit,Brass,Now)==H::Fit::Stale);
    Now.FixedAndCurrent=true;
    Now.ExitClear=false;
    CHECK(H::Check(Hook.Read(),Kit,Brass,Now)==H::Fit::Obstructed);
    Now.ExitClear=true;
    Hook.Trigger(false);
    CHECK(Hook.Up && !Hook.Held && Hook.Mode==Tether::EStage::Seated);
    Hook.Release();
    CHECK(H::Check(Hook.Read(),Kit,Brass,Now)==H::Fit::Missing);
    for (int I=0;I<12 && Hook.Mode==Tether::EStage::Recall;++I)
        Hook.Advance(Site,Start,Tether::FShot::Step);
    CHECK(Hook.Mode==Tether::EStage::Ready);
    Hook.SetFocus(false);
    CHECK(!Hook.Up && !Hook.Trigger(true));
    Hook.SetFocus(true);
    Hook.Raise(true);
    CHECK(!Hook.Trigger(true) && !Hook.Pending);
    Hook.Trigger(false);
    CHECK(Hook.Trigger(true));
    auto Again=Key;
    ++Again.Line;
    Hook.Launch(Site,Again,Tether::FFittedLine::Mount(Kit,11,Start),Start,{0.,0.,1.},-980.,Kit.ReachM);
    for (int I=0;I<12 && Hook.Mode==Tether::EStage::Flight;++I)
        Hook.Advance(Site,Start,Tether::FShot::Step);
    CHECK(Hook.Mode==Tether::EStage::Seated);
    Now.Seen=Hook.Read().Current.Tag;
    CHECK(H::Check(Hook.Read(),Kit,Brass,Now)==H::Fit::Stale);
    Now.Site.Shot=Again;
    CHECK(H::Check(Hook.Read(),Kit,Now.Site,Now)==H::Fit::Engaged);
    Hook.Release();
}

int main()
{
    const auto Kit=R::Inspect(R::Field(),R::Stock(22,11,{31,32,33,34},12000.));
    CHECK(Kit.State==R::Result::Ready);
    Control(Kit);
    L::Line Rope;
    const L::Point Hit{20400.,-50200.,1740.};
    L::Sample S{{{11,12,13,14,15},1,1},Tether::FFittedLine::Mount(Kit,11,Hit-L::Point{0.,0.,300.}),
        {101,201,301,{1.,2.,3.},Hit},3.75};
    CHECK(Rope.Create(S,Kit.ReachM).Ok);
    ++S.Tag.Step;
    CHECK(Rope.Latch(S).Ok);
    const auto Before=Rope.Read();
    H::Evidence Seat{};
    Seat.Seen=S.Tag;
    Seat.Anchor=S.B;
    Seat.Feature=91;
    Seat.NoseAxis={0.,0.,1.};
    Seat.UpAxis={-1.,0.,0.};
    Seat.DeploymentClear=true;
    // Independent rounded survey in world cm, with the nose pointing up.
    Seat.Pads[0]={101,201,301,91,Hit+L::Point{-5.219,0.,-6.255},{0.,0.,1.}};
    Seat.Pads[1]={101,201,301,91,Hit+L::Point{2.609,-4.520,-6.255},{0.,0.,1.}};
    const H::Support Original{H::Kind::Shoulder,91,S.B,Kit.Motor.BrakeN,Kit.Motor.CatchLimitNs,
        S.Tag.Identity,S.Tag.Route};
    H::Observation Now{Original,S.Tag,true,true,{0.,0.,-1.},{0.,0.,1.}};
    auto Fit=[&](const H::Evidence& E){return H::Check(Rope.Read(),Kit,Original,Now,&E);};
    CHECK(Fit(Seat)==H::Fit::Engaged);
    CHECK(H::Check(Before,Kit,Original,Now)==H::Fit::Missing);
    // The terrain classification wins even if handed inflated strengths
    // and the same synthetic contact pattern as the positive case.
    H::Observation Rim=Now;
    Rim.Site.Shape=H::Kind::TerrainRim;
    Rim.Site.ContinuousN=25.;
    CHECK(H::Check(Before,Kit,Rim.Site,Rim,&Seat)==H::Fit::Unrated);
    Rim.Site.ContinuousN=3200.;
    CHECK(H::Check(Before,Kit,Rim.Site,Rim,&Seat)==H::Fit::Unrated);
    Rim=Now; Rim.Site.ShockNs-=.001;
    CHECK(H::Check(Before,Kit,Rim.Site,Rim,&Seat)==H::Fit::Unrated);
    Rim=Now; Rim.Site.ContinuousN=std::numeric_limits<double>::infinity();
    CHECK(H::Check(Before,Kit,Rim.Site,Rim,&Seat)==H::Fit::Unrated);
    auto Bad=Seat;
    ++Bad.Feature;
    CHECK(Fit(Bad)==H::Fit::Stale);
    Bad=Seat; ++Bad.Seen.Identity.WorldRevision;
    CHECK(Fit(Bad)==H::Fit::Stale);
    Bad=Seat; ++Bad.Anchor.Generation;
    CHECK(Fit(Bad)==H::Fit::Stale);
    Bad=Seat; Bad.Anchor.LocalCm.X+=.1;
    CHECK(Fit(Bad)==H::Fit::Stale);
    Bad=Seat; Bad.DeploymentClear=false;
    CHECK(Fit(Bad)==H::Fit::Obstructed);
    Bad=Seat; Bad.UpAxis=Bad.NoseAxis;
    CHECK(Fit(Bad)==H::Fit::Obstructed);
    Bad=Seat; Bad.Pads[1]=Seat.Pads[0];
    CHECK(Fit(Bad)==H::Fit::Slips);
    Bad=Seat; ++Bad.Pads[1].Component;
    CHECK(Fit(Bad)==H::Fit::Slips);
    Bad=Seat; ++Bad.Pads[1].Feature;
    CHECK(Fit(Bad)==H::Fit::Slips);
    Bad=Seat; Bad.Pads[1].WorldCm.Z-=.1;
    CHECK(Fit(Bad)==H::Fit::Slips);
    Bad=Seat; Bad.Pads[1].Normal={0.,0.,-1.};
    CHECK(Fit(Bad)==H::Fit::Slips);
    Bad=Seat; Bad.Pads[1].Normal={0.,1.,0.};
    CHECK(Fit(Bad)==H::Fit::Slips);
    Bad=Seat; Bad.Pads[0].WorldCm.X=std::numeric_limits<double>::quiet_NaN();
    CHECK(Fit(Bad)==H::Fit::Slips);
    Bad=Seat; Bad.Pads[1]={};
    Bad.Pads[2]={101,201,301,91,Hit+L::Point{2.609,4.520,-6.255},{0.,0.,1.}};
    CHECK(Fit(Bad)==H::Fit::Engaged);
    CHECK(Rope.Read()==Before);
    ++S.Tag.Step;
    S.A.WorldCm=Hit-L::Point{300.,0.,0.};
    CHECK(Rope.Idle(S).Ok);
    CHECK(Fit(Seat)==H::Fit::Stale);
    Now.Seen=S.Tag;
    CHECK(Fit(Seat)==H::Fit::Stale);
    Seat.Seen=S.Tag;
    CHECK(Fit(Seat)==H::Fit::Slips);
    CHECK(Rope.Release(S.Tag).Ok);
    CHECK(Fit(Seat)==H::Fit::Missing);
    std::puts("PASS rated terminal contacts, light stone veto, expiry, withdrawal and release");
}
