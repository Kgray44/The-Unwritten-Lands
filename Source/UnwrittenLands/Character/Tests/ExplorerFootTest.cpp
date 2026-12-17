// Standalone C++17 check. Compile with EXPLORER_TEST_MAIN.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerFoot.h"
#include "../../CoastSwash.h"

#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace ExplorerDynamics;
    const double Invalid = std::numeric_limits<double>::quiet_NaN();
    // Dry tread with a wet heel, and the opposite foot on a rock.
    assert(HeelDepth(false,true,10.,0.,0.)<0.);
    assert(HeelDepth(true,true,10.,0.,7.)<0.);
    assert(HeelDepth(true,true,10.,Invalid,0.)<0.);
    assert(HeelDepth(true,true,10.,0.,Invalid)<0.);
    assert(HeelDepth(true,true,Invalid,0.,.5)==0.);
    assert(HeelDepth(true,false,10.,.5,1.)==0.);
    assert(HeelDepth(true,true,1.,0.,1.5)==0.);
    assert(HeelDepth(true,true,1.,1.5,0.)==0.);
    for (bool Left : {false,true})
    {
        FBootStance Test;
        FBootPair None;
        FWetLine Line;
        float A=0.f,B=0.f;
        const double Depth=HeelDepth(true,true,6.5,1.,2.);
        assert(Depth==4.5);
        assert(Test.BeginProbe(0.,-4.,true));
        Test.Record(0.,-4.,Left ? Depth : 0.,Left ? 0. : Depth,true);
        for (int i=0;i<3;++i)
            Test.Sample(None,Line,A,B,-4.,0.,.1,.16,.02,true);
        assert((Left ? A : B)>.5f && (Left ? B : A)==0.f);
        assert((Left ? Line.Left : Line.Right)==Depth && (Left ? Line.Right : Line.Left)==0.);
        assert(Test.NeedsWater() && !Test.BeginProbe(.3,-4.,true));
        Test.UpdateWater(0.,0.);
        const float Before=std::max(A,B);
        assert(Test.Sample(None,Line,A,B,-4.,0.,.1,.16,.02,true)<Before);
    }
    std::puts("PASS heel immersion, exposed toe, clearance and drainage");
    FBootPair Touch;
    for (bool WetLeft : {false, true})
    for (double Centre : {-4., 2.5})
    for (double Rain : {0., .68})
    {
        FBootStance Stance;
        FWetLine Mark;
        float L = 0.f, R = 0.f;
        int Checks = 0;
        for (int I = 0; I < 100; ++I)
        {
            const double Now = I * .1;
            if (Stance.BeginProbe(Now, Centre, true))
            {
                ++Checks;
                Stance.Record(Now, Centre, WetLeft ? 8. : 0., WetLeft ? 0. : 8.);
            }
            const float Aggregate = Stance.Sample(Touch, Mark, L, R, Centre, Rain, .1, .16, .02, true);
            const float Wet = WetLeft ? L : R;
            const float Dry = WetLeft ? R : L;
            assert(Aggregate == Wet);
            assert(std::abs(Wet - Wetness(0., 1., Now+.1, 3., .02)) < 1.e-6);
            assert(std::abs(Dry - Wetness(0., Rain, Now+.1, .16, .02)) < 1.e-6);
        }
        assert(Checks == 25);
        assert((WetLeft ? Mark.Left : Mark.Right) == 8.);
        assert((WetLeft ? Mark.Right : Mark.Left) == 0.);
        assert(Stance.BeginProbe(10., -4., true));
        Stance.Record(10., -4., 0., 0.);
        assert(!Stance.BeginProbe(10.99, -4., true));
        const float Previous = std::max(L,R);
        assert(Stance.Sample(Touch, Mark, L, R, -4., 0., .1, .16, .02, true) < Previous);
        assert(std::max(Mark.Left,Mark.Right) < 8.);
    }

    for (bool WetLeft : {false,true})
    {
        FBootStance Pivot;
        FWetLine Cuff;
        float A=0., B=0.;
        assert(Pivot.BeginProbe(0.,2.5,true));
        Pivot.Record(0.,2.5,WetLeft ? 5. : 0., WetLeft ? 0. : 5.);
        Pivot.Sample(Touch,Cuff,A,B,2.5,0.,.1,.16,.02,true);
        assert(!Pivot.BeginProbe(.1,2.5,true));
        const float First = std::max(A,B);
        assert(Pivot.BeginProbe(.1,2.5,true,true));
        Pivot.Record(.1,2.5,WetLeft ? 0. : 5., WetLeft ? 5. : 0.);
        Pivot.Sample(Touch,Cuff,A,B,2.5,0.,.1,.16,.02,true);
        assert((WetLeft ? A : B)<First && (WetLeft ? B : A)==First);
        assert(!Pivot.BeginProbe(.2,2.5,true));
    }
    // A real Core run-up crosses two planted toes on a 12% slope.
    // Clock and coordinates are test inputs. No copy of the wave formula.
    for (bool Mirror : {false,true})
    {
        FBootStance Shore, Earlier;
        FWetLine Stamp;
        FBootPair None;
        float A = 0.f, B = 0.f;
        int Traces=0, Changes=0, Retreat=0, Misses=0, Asymmetric=0;
        for (int Step=0;Step<300;++Step)
        {
            const double Now=Step*.1;
            auto At=[&](double Distance)
            {
                const double Height=11.-12.*Distance;
                const auto W=Coast::ShorePoint(119.+Distance,0.,Now,-Height*.01,.76,.55,true,1.);
                return SoleDepth(W.Wet,100.*W.Height,Height);
            };
            const double Centre=At(0.);
            const double L=At(Mirror ? .15 : -.15), R=At(Mirror ? -.15 : .15);
            const double PrevLeft=Shore.Left, PrevRight=Shore.Right;
            const bool Probe=Shore.BeginProbe(Now,Centre>0. ? Centre : -4.,true);
            const bool OldProbe=Earlier.BeginProbe(Now,Centre>0. ? Centre : -4.,true);
            assert(Probe==OldProbe);
            if (Probe)
            {
                ++Traces;
                assert(!Shore.NeedsWater());
                Shore.Record(Now,Centre>0. ? Centre : -4.,L,R,true);
                Earlier.Record(Now,Centre>0. ? Centre : -4.,L,R);
            }
            else
            {
                assert(Shore.NeedsWater() && !Earlier.NeedsWater());
                Shore.UpdateWater(L,R);
                if ((L>0.)!=(Earlier.Left>0.) || (R>0.)!=(Earlier.Right>0.)) ++Misses;
                if ((PrevLeft==0. && L>0.) || (PrevRight==0. && R>0.)) ++Changes;
                if ((PrevLeft>0. && L==0.) || (PrevRight>0. && R==0.)) ++Retreat;
            }
            assert(Shore.Left==L && Shore.Right==R);
            const float BeforeA=A, BeforeB=B;
            Shore.Sample(None,Stamp,A,B,Centre>0.?Centre:-4.,0.,.1,.16,.02,true);
            if ((L>0.)!=(R>0.))
            {
                ++Asymmetric;
                assert(L>0. ? A>BeforeA && B<=BeforeB : B>BeforeB && A<=BeforeA);
            }
            assert(Stamp.Left>=L && Stamp.Right>=R && Shore.NextProbe==Earlier.NextProbe);
        }
        assert(Changes>=2 && Retreat>=2 && Misses>0 && Asymmetric>0 && Traces<80);
        std::printf("EXPLORER_SWASH mirror=%d checks=%d rises=%d retreats=%d stale=%d split=%d\n",
                    Mirror,Traces,Changes,Retreat,Misses,Asymmetric);
        assert(!Shore.BeginProbe(30.,0.,false) && !Shore.NeedsWater());
        assert(Shore.BeginProbe(31.,0.,true));
        Shore.Record(31.,0.,0.,0.,true);
        assert(Shore.NeedsWater() && Shore.BeginProbe(31.1,0.,true,true));
        assert(!Shore.NeedsWater());
        Shore.Record(31.1,0.,0.,0.,true);
        Shore.UpdateWater(2.,Invalid);
        assert(!Shore.NeedsWater() && Shore.Left<0. && Shore.Right<0.);
        Shore.Record(31.2,0.,2.,2.,true);
        assert(!Shore.BeginProbe(31.3,36.,true) && !Shore.NeedsWater());
    }

    // A final walking contact can arrive on the first standing sample.
    FBootStance Stance;
    FWetLine Mark;
    float L = 0.f, R = 0.f;
    assert(Stance.BeginProbe(0., -4., true));
    Stance.Record(0., -4., 0., 4.);
    Touch.Record(true, 2.);
    Stance.Sample(Touch, Mark, L, R, -4., 0., .1, .16, .02, true);
    assert(L == .06f && R > .2f && Mark.Left == 2. && Mark.Right == 4.);
    Stance.Sample(Touch, Mark, L, R, -4., 0., .1, .16, .02, true);
    assert(L < .06f && R > .4f && Mark.Left < 2.);

    // Unsupported pose, invalid input or deep immersion returns both boots
    // to the same flow as the original capsule-based model.
    assert(!Stance.BeginProbe(.2, -4., false));
    assert(Stance.Left < 0. && Stance.Right < 0.);
    assert(!Stance.BeginProbe(.3, Invalid, true));
    assert(!Stance.BeginProbe(.4, 36., true));
    assert(Stance.BeginProbe(.5, 4., true));
    Stance.Record(.5, 4., 8., Invalid);
    assert(Stance.Left < 0. && Stance.Right < 0.);
    for (double Depth : {-4., -3., 4., 36., 50.})
    {
        FWetLine Reference = Mark;
        FBootPair Other = Touch;
        float A = L, B = R;
        Reference.Update(Other, Depth, .1, .02, true);
        const auto Expected = Other.Sample(A, B, Depth >= -3. ? 1. : .55, .1,
                                           Depth >= -3. ? 3. : .16, .02, true);
        const auto Result = Stance.Sample(Touch, Mark, L, R, Depth, .55, .1, .16, .02, true);
        assert(Result == Expected && L == A && R == B);
        assert(Reference.Left == Mark.Left && Reference.Right == Mark.Right);
    }
    assert(Mark.Left == 44. && Mark.Right == 44.);
    L = R = 0.f;
    Stance.Record(1., -4., 5., 0.);
    Touch.Record(true, 4.);
    Stance.Sample(Touch, Mark, L, R, -4., 0., .1, .16, .02, false);
    assert(L == 0.f && R == 0.f && Touch.Left.Minimum == 0.);
    std::printf("EXPLORER_FOOT PASS both banks, rain, cadence, pickup, fallback, cuff and opt-out\n");
}
#endif
