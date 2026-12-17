// Standalone C++17 check. Never starts or links Unreal.
#include "../../../../Source/UnwrittenLands/Performance/Experience/ChartWindow.h"
#include <cstdio>

using Unwritten::Experience::FChartWindow;
enum class Fault { None, Hidden, Duplicate, Extra, Stale, Skip, Clock, Late, Early };

static bool Run(Fault Inject)
{
    constexpr int Conditions[] = {0,1,2, 1,2,0, 2,0,1};
    FChartWindow Audit;
    int Failures = 0;
    for (int I = 0; I < 9; ++I)
    {
        const bool Chart = Conditions[I] == 2;
        double Sum = 0.;
        for (int K = 0; K < 225; ++K)
        {
            const int N = 225*I+K;
            const unsigned long long Frame = 1000u + unsigned(N) + (Inject == Fault::Skip && N == 590);
            const bool Test = I == 2 && K == 105;
            const bool Suppressed = (Test && Inject == Fault::Hidden)
                || (I == 2 && K == 44 && Inject == Fault::Early)
                || (I == 2 && K == 224 && Inject == Fault::Late);
            if (Chart && K > 43 && !Suppressed)
                Audit.Stamp(Frame - (Test && Inject == Fault::Stale));
            if ((Test && Inject == Fault::Duplicate) || (I == 1 && K == 120 && Inject == Fault::Extra))
                Audit.Stamp(Frame);
            const double Time = 20. + (N - (Test && Inject == Fault::Clock))/60.;
            const double Delta = Audit.Step(Frame, K, Chart, Time);
            if (K >= 45) Sum += Delta;
        }
        Failures += Audit.Faults;
        if (Inject == Fault::None)
        {
            if (Audit.Checked != 181 || Audit.Submitted != (Chart ? 181 : 0) ||
                Audit.First != 1044u+225u*unsigned(I) || Audit.Last != Audit.First+180 ||
                Audit.Micros() != 3000000 || !(Sum >= 2999.999 && Sum <= 3000.001)) return false;
            std::printf("GENESIS_METER window=%d condition=%d first=%llu last=%llu checked=%d submitted=%d faults=%d wall_us=%llu\n",
                I, Conditions[I], Audit.First, Audit.Last, Audit.Checked, Audit.Submitted, Audit.Faults, Audit.Micros());
        }
    }
    return (Failures == 0) == (Inject == Fault::None);
}

int main()
{
    for (int I = 0; I <= int(Fault::Early); ++I)
        if (!Run(Fault(I))) return I+1;
    return 0;
}
