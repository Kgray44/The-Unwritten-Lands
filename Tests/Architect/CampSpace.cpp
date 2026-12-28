#include "Architect/CampSpace.h"
#include "Architect/BearingProbe.h"
#include "Architect/AimGuide.h"
#include "Homestead/HomeIntent.h"

namespace
{
using namespace Architect::Camp;
using Architect::Aim::Socket;
using Architect::Aim::CentreAxes;
static_assert(Socket(71,80,false)==1 && Socket(71,77,false,0)==0 && Socket(71,78,false,0)==1);
static_assert(Socket(-180,0,false)==2 && Socket(0,-180,false)==3 && Socket(180,0,false)==0);
static_assert(Socket(1,-1,true)==3 && Socket(-1,-1,true,3)==3 && Socket(-4,-1,true,3)==2);
static_assert(Socket(-1,1,true)==1 && Socket(1,1,true)==0);
static_assert(CentreAxes(3.,-4.)==3 && CentreAxes(-8.,5.,1)==1 && CentreAxes(9.,1.,3)==2);
constexpr HomeSpan::Seat Lip{1500,1620,0,160,2560};
constexpr HomeSpan::Timber Member{3240,80,80};
constexpr auto Centre=Architect::Mill::PatchOnSeat(Lip,{Member},1);
constexpr auto Right=Architect::Mill::PatchOnSeat(Lip,{Member,-40},-1);
constexpr auto Partial=Architect::Mill::PatchOnSeat(Lip,{Member,60},1);
static_assert(Centre.Valid() && Centre.X0==-39 && Centre.X1==39 && Centre.Y0==1501 && Centre.Y1==1619);
static_assert(Right.Valid() && Right.X0==-79 && Right.X1==-1 && Right.Y0==-1619 && Right.Y1==-1501);
static_assert(Partial.Valid() && Partial.X0==21 && Partial.X1==79);
static_assert(!Architect::Mill::PatchOnSeat(Lip,{Member,121},1).Valid());
static_assert(!Architect::Mill::PatchOnSeat(Lip,{Member,0,0,1},1).Valid());
static_assert(!Architect::Mill::PatchOnSeat(Lip,{{3000,80,80}},-1).Valid());
static_assert(Architect::Mill::ClearanceCm<.025);
static_assert(Side(148,0)==0 && Side(0,212)==1 && Side(-180,10)==2 && Side(60,-179)==3);
static_assert(Side(0,0)==NoSide && Side(148,148)==NoSide && Side(212.1,0)==NoSide);
static_assert(DX(0)==360 && DX(2)==-360 && DY(1)==360 && DY(3)==-360);
static_assert(Level(120,120.5) && !Level(120,120.51) && !Level(121,120));
static_assert(HomePhysics::Site(60,true,false,false) && !HomePhysics::Site(60.1,true,false,false));
static_assert(HomePhysics::DoorHalf-Radius==27 && HomePhysics::DoorTop-Height==26);
static_assert(!Passage(0,0,0,94,27,27,1,0));
static_assert(!Passage(-122.9,0,0,94,27,27,1,0) && Passage(123,0,0,94,27,27,1,0));
static_assert(!Passage(0,68.9,0,94,27,27,1,0) && Passage(0,-69,0,94,27,27,1,0));
static_assert(!Passage(0,92,0,158,22,60,1,0) && Passage(0,92,0,158,22,60,0,1));
static_assert(!Passage(54,42,0,53,104,54,.8,.6) && Passage(-340,0,0,53,104,54,.8,.6));
static_assert(Passage(0,0,196,222,104,54,1,0) && Passage(0,0,-18,0,180,180,1,0));
static_assert(HomePhysics::RoofBearing(5,0) && !HomePhysics::RoofBearing(4,0));
static_assert(HomePhysics::BeamBearing(9,0) && !HomePhysics::BeamBearing(1,0));
constexpr bool BearingCases()
{
    std::array<HomePhysics::FBearing,HomePhysics::MaxPieces> Plan{};
    Plan[0]={-1,30,240,true};
    Plan[1]={0,5,5,false};
    Plan[2]={1,1,0,false};
    Plan[3]={1,4,0,false};
    HomePhysics::FLoads Measured{};
    if (!HomePhysics::HoldsLoad(Plan,4,&Measured) || Measured[0]!=10 || Measured[1]!=5) return false;
    Plan[3].Demand=5;
    if (HomePhysics::HoldsLoad(Plan,4,&Measured) || Measured[0]!=10 || Measured[1]!=5) return false;
    Plan[3]={1,5,155,true};
    if (!HomePhysics::HoldsLoad(Plan,4,&Measured) || Measured[0]!=6 || Measured[1]!=1) return false;
    Plan[3]={0,235,0,false};
    if (HomePhysics::HoldsLoad(Plan,4)) return false; // 241 through the table
    Plan[3].Demand=234;
    if (!HomePhysics::HoldsLoad(Plan,4)) return false;
    Plan[0].Parent=1;
    if (HomePhysics::HoldsLoad(Plan,4)) return false;
    Plan[0].Parent=4;
    return !HomePhysics::HoldsLoad(Plan,4);
}
static_assert(BearingCases());
}

#include <cassert>
#include <cstdio>
#include <cmath>

int main()
{
    using namespace Architect::Camp;
    assert(BearingCases());
    // A continuous sweep around the perimeter must select the correct
    // non-corner face without ambiguous jumps to a neighbouring bay.
    for(int t=-147;t<=147;++t){
        assert(Side(180,t)==0 && Side(t,180)==1);
        assert(Side(-180,t)==2 && Side(t,-180)==3);
    }
    for(int t=148;t<=212;++t) assert(Side(t,t)==NoSide);
    // Exact readback on accepted graph; failed graph leaves output unchanged.
    std::array<HomePhysics::FBearing,HomePhysics::MaxPieces> plan{};
    plan[0]={-1,30,10,true};plan[1]={0,8,0,false};
    HomePhysics::FLoads measured{};
    assert(HomePhysics::HoldsLoad(plan,2,&measured)&&measured[0]==8);
    auto prior=measured;plan[1].Demand=11;
    assert(!HomePhysics::HoldsLoad(plan,2,&measured)&&measured==prior);
    plan[1].Demand=8;plan[0].Parent=1;
    assert(!HomePhysics::HoldsLoad(plan,2,&measured)&&measured==prior);
    // Rotated world frame preserves local projected length; this is model
    // geometry, not a collision hit, structural certification or stock grant.
    for(int turn=0;turn<24;++turn){
        const HomeSpan::Frame f{{100.,-200.,30.},turn};
        const auto a=f.Local(0.,0.,0.),b=f.Local(1000.,0.,0.);
        assert(std::abs(std::hypot(b.X-a.X,b.Y-a.Y)-100.)<1.e-8);
    }
    std::puts("PASS camp geometry: edge/door/seat rules, 24 rotations and transactional load readback; no native contact");
}
