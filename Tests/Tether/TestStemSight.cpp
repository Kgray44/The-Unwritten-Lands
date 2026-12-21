#include "../../Source/UnwrittenLands/Tether/StemSight.h"
#include <cstdio>
#include <cstdlib>

namespace
{
namespace S=Tether::StemSight;
using S::Cue;
using Tether::Point;
using Tether::FShot;
constexpr double TreeScale=.9948992097071496;
constexpr double TrunkRadius=16.*TreeScale;
#define CHECK_SIGHT(...) do { if (!(__VA_ARGS__)) { std::fprintf(stderr,"sight %d\n",__LINE__); std::exit(1); } } while (false)

// Independent bisection on the straight substep used by the actual shot.
// Refuse all seats, even in the positive aiming band.
struct TestScene
{
    Point Target{};
    double Measured=0.;
    Point Sight(Point,Point) const {return Target;}
    bool Covered(Point,double) const {return false;}
    bool ClearPath(Point,Point,bool) const {return true;}
    bool Resolve(Tether::End&) const {return false;}
    bool Sweep(Point Start,Point Finish,double Radius,Tether::FImpact& Out)
    {
        const auto Inside=[&](Point P){return std::hypot(P.X,P.Y)<=TrunkRadius+Radius;};
        if (!Inside(Finish)) return false;
        CHECK_SIGHT(!Inside(Start));
        for (int I=0;I<50;++I)
        {
            const auto Mid=(Start+Finish)*.5;
            if (Inside(Mid)) Finish=Mid;
            else Start=Mid;
        }
        const auto Axis=Point{Finish.X,Finish.Y,0.}*(1./std::hypot(Finish.X,Finish.Y));
        Out={Finish,Finish-Axis*Radius,Axis,false};
        Measured=Finish.Z;
        return true;
    }
};

void Compare(double Height,Point Muzzle,double Hz,Cue Expected)
{
    TestScene Scene{{0.,TrunkRadius,Height}};
    const auto Suggest=S::Range(202,1,false,TreeScale,Muzzle,Scene.Target,-980.,24.);
    CHECK_SIGHT(Suggest.Hint==Expected);
    const auto Offset=Scene.Target-Muzzle;
    FShot Original;
    Original.SetFocus(true);
    Original.Raise(true);
    CHECK_SIGHT(Original.Trigger(true));
    Original.Launch(Scene,{1,2,3,4,5},{4,7,1,{},Muzzle},Muzzle,Offset*(1./Offset.Size()),-980.,24.);
    CHECK_SIGHT(Original.Mode==Tether::EStage::Flight);
    for (int I=0;I<40 && Original.Mode==Tether::EStage::Flight;++I)
        Original.Advance(Scene,Muzzle,1./Hz);
    CHECK_SIGHT(Original.Cue==Tether::ECue::Glanced && !Original.Claimed());
    CHECK_SIGHT(Scene.Measured>0. && Scene.Measured<=Suggest.StrikeCm+1.e-7 &&
                Suggest.StrikeCm-Scene.Measured<=980.*FShot::Step*FShot::Step*.125+1.e-7);
}

void Limits()
{
    const Point Muzzle{0.,148.,175.},Spot{0.,TrunkRadius,215.};
    CHECK_SIGHT(S::Range(202,2,false,TreeScale,Muzzle,Spot,-980.,24.).Hint==Cue::Other);
    CHECK_SIGHT(S::Range(302,0,false,TreeScale,Muzzle,Spot,-980.,24.).Hint==Cue::Other);
    CHECK_SIGHT(S::Range(202,1,true,TreeScale,Muzzle,Spot,-980.,24.).Hint==Cue::Other);
    CHECK_SIGHT(S::Range(202,1,false,TreeScale,Muzzle,Spot,-980.,.9).Hint==Cue::Nearer);
    CHECK_SIGHT(S::Range(202,1,false,TreeScale,{0.,30.,200.},Spot,-980.,24.).Hint==Cue::StepBack);
    CHECK_SIGHT(S::Range(202,1,false,TreeScale,Muzzle,{0.,20.,215.},-980.,24.).Hint==Cue::None);
    CHECK_SIGHT(S::Range(202,1,false,TreeScale,Muzzle,Spot,1.,24.).Hint==Cue::None);
}
}
int main()
{
    Limits();
    for (double Hz:{24.,30.,60.,120.})
        for (auto Tip:{Point{0.,148.,175.},Point{-38.,148.,159.},Point{38.,148.,159.}})
        {
            Compare(100.,Tip,Hz,Cue::Higher);
            Compare(222.,Tip,Hz,Cue::Band);
            Compare(275.,Tip,Hz,Cue::Lower);
        }
    std::printf("36 projected vs swept trunk heights, all denied a seat\n");
}
