// Standalone C++17 check. Compile with EXPLORER_TEST_MAIN.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerFoot.h"

#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace ExplorerDynamics;
    const double Invalid = std::numeric_limits<double>::quiet_NaN();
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
