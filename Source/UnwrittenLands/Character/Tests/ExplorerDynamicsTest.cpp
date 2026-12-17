// Standalone C++17 check. Build this translation unit with EXPLORER_TEST_MAIN.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerDynamics.h"

#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace ExplorerDynamics;
    const double Invalid = std::numeric_limits<double>::quiet_NaN();
    assert(Wetness(-1, 0, 0, 1, 1) == 0);
    assert(Wetness(2, 0, 0, 1, 1) == 1);
    assert(Wetness(.5, 1, -1, 1, 1) == .5);
    assert(Wetness(.5, 1, Invalid, 1, 1) == .5);
    assert(Wetness(.5, Invalid, 1, 1, 1) == .5);
    assert(Wetness(.5, 1, 1, 0, 0) == .5);
    assert(Wetness(1, 0, 1e7, .16, .02) == 0);
    assert(Wetness(0, 1, 1e7, .16, 0) == 1);
    assert(std::abs(Wetness(0, 1, 1e7, .16, .02) - 8./9.) < 1e-12);
    assert(Wetness(0, .5, 1e-13, .16, .02) > 0);
    int Trials = 0;
    double Worst = 0.;
    for (int Hz : {15, 30, 60, 120, 240})
    for (double Rain : {0., .1, .6, 1.})
    for (double Initial : {0., .3, 1.})
    {
        double Wet = Initial;
        for (int Step = 0; Step < 12*Hz; ++Step)
        {
            Wet = Wetness(Wet, Rain, 1./Hz, .16, .02);
            assert(Wet >= 0. && Wet <= 1.);
        }
        Worst = std::max(Worst, std::abs(Wet - Wetness(Initial, Rain, 12., .16, .02)));
        ++Trials;
    }
    assert(Worst < 1e-12);
    for (int Hz : {15, 30, 60, 120})
    {
        FFootPlant Foot;
        int Contacts = 0;
        for (int I = 0; I <= Hz*4; ++I)
        {
            const double Z = 4. + 8. * (1. - std::cos(I*4.*3.141592653589793/Hz));
            Contacts += Foot.Update(Z, true, 1./Hz);
        }
        assert(Contacts == 8);
    }
    FFootPlant Foot;
    for (double Bad : {-12., Invalid})
    {
        assert(!Foot.Update(14, true, .02));
        assert(!Foot.Update(Bad, true, .02));
        assert(!Foot.Update(3, true, .02));
    }
    assert(!Foot.Update(18, true, .016));
    assert(!Foot.Update(3, false, .016));
    assert(!Foot.Update(3, true, .016));
    assert(!Foot.Update(18, true, .016));
    assert(!Foot.Update(3, true, .5));
    assert(Cadence(430., 500., 1.2, true) == 1.);
    assert(Cadence(760., 500., 1.2, true) == 1.2);
    assert(Cadence(760., 500., 1.2, false) == 1.);
    assert(Cadence(760., 0., 1.2, true) == 1.);
    std::printf("EXPLORER_DYNAMICS PASS wetness_trials=%d worst_error=%.3g contact_rates=4\n", Trials, Worst);
}
#endif
