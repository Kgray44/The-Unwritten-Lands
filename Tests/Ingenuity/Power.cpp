#include "../../Source/UnwrittenLands/Engineering/Power.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity;

static void Require(bool Condition, int Line)
{
    if (!Condition)
    {
        std::fprintf(stderr, "DC check failed at line %d\n", Line);
        std::exit(1);
    }
}
#define CHECK(Condition) Require((Condition), __LINE__)

static bool Near(double A, double B)
{
    return std::abs(A - B) < 1.e-10;
}

int main()
{
    constexpr double Dt = 1. / 60.;
    constexpr double NaN = std::numeric_limits<double>::quiet_NaN();
    Battery Cell;
    const auto Dark = RunDC(Cell, 0., DCLoad::Lamp, Dt);
    CHECK(Dark.Valid && Dark.VoltageV == 0. && Dark.CurrentA == 0. && Dark.LampJ == 0.);
    const auto Charge = RunDC(Cell, 200., DCLoad::Off, 1.);
    CHECK(Charge.Valid && Charge.GeneratedJ == 150. && Charge.LoadJ == 0.);
    CHECK(Charge.DumpJ == 30. && Near(Cell.StoredJ, 108.) && Near(Charge.HeatJ, 92.));
    const auto Lamp = RunDC(Cell, 0., DCLoad::Lamp, 1.);
    CHECK(Near(Lamp.LampJ, 40.) && Lamp.MotorJ == 0. && Lamp.WireHeatJ > 0.);
    CHECK(Near(Lamp.VoltageV, 24. - .2 * Lamp.CurrentA));
    CHECK(Near(-Lamp.BatteryDeltaJ * .9, Lamp.LampJ + Lamp.WireHeatJ));
    const auto Dim = RunDC(Cell, 0., DCLoad::Motor, 1.);
    CHECK(Dim.MotorJ > 0. && Dim.MotorJ < 80. && Near(Dim.MotorJ, .8 * Dim.LoadJ));
    CHECK(Near(Cell.StoredJ, 0.) && Near(-Dim.BatteryDeltaJ, Dim.MotorJ + Dim.HeatJ));
    Cell.StoredJ = BatteryCapacityJ;
    const auto Full = RunDC(Cell, 200., DCLoad::Motor, 1.);
    CHECK(Near(Full.MotorJ, 80.) && Full.DumpJ > 0. && Full.BatteryDeltaJ == 0.);
    DCSpec Limited;
    Limited.WireOhm = 0.;
    Limited.LimitA = 1.;
    const auto Low = RunDC(Cell, 0., DCLoad::Lamp, 1., Limited);
    CHECK(Low.VoltageV == 24. && Low.CurrentA == 1. && Low.LampJ == 24. && Low.WireHeatJ == 0.);

    const double Before = Cell.StoredJ;
    for (double Bad : {-1., NaN, std::numeric_limits<double>::infinity(), 11000.})
    {
        CHECK(!RunDC(Cell, Bad, DCLoad::Motor, Dt).Valid);
        CHECK(!RunDC(Cell, 0., DCLoad::Motor, Bad).Valid);
        Battery Broken{Bad};
        CHECK(!RunDC(Broken, 0., DCLoad::Motor, Dt).Valid);
        CHECK(WindPowerW(Bad) == 0.);
    }
    CHECK(!RunDC(Cell, 0., DCLoad::Off, 0.).Valid);
    const auto Fault=RunDC(Cell,0.,DCLoad::ShortCircuit,Dt);
    CHECK(Fault.Valid && Fault.Tripped && Fault.LoadJ==0. && Fault.CurrentA==0. && Cell.StoredJ==Before);
    CHECK(!RunDC(Cell, 0., static_cast<DCLoad>(4), Dt).Valid);
    Limited.WireOhm = 1.;
    Limited.BusV = 6.; // infeasible 100 W demand
    CHECK(!RunDC(Cell, 0., DCLoad::Lamp, Dt, Limited).Valid);
    Limited = {};
    Limited.MotorEfficiency = NaN;
    CHECK(!RunDC(Cell, 0., DCLoad::Motor, Dt, Limited).Valid);
    CHECK(Cell.StoredJ == Before);

    CHECK(WindPowerW(1.99) == 0. && WindPowerW(25.) == 0.);
    CHECK(Near(WindPowerW(5.), 24.5) && Near(WindPowerW(4.), 8. * WindPowerW(2.)));
    CHECK(WindPowerW(20.) == 180.);

    Cell = {};
    double PeakErrorJ = 0., SumInputJ = 0., SumOutputJ = 0.;
    for (int Step = 0; Step < 36000; ++Step)
    {
        const auto Mode = static_cast<DCLoad>((Step / 480) % 3);
        const double ShaftJ = WindPowerW((Step / 60) % 27) * Dt;
        const double OldJ = Cell.StoredJ;
        const auto Out = RunDC(Cell, ShaftJ, Mode, Dt);
        CHECK(Out.Valid && Cell.StoredJ >= 0. && Cell.StoredJ <= BatteryCapacityJ);
        CHECK(Out.HeatJ >= 0. && Out.LampJ >= 0. && Out.MotorJ >= 0.);
        CHECK(Near(Out.LoadJ, Out.CurrentA * Out.VoltageV * Dt));
        CHECK(Near(Out.BatteryDeltaJ, Cell.StoredJ - OldJ));
        const double SpentJ = Out.HeatJ + Out.LampJ + Out.MotorJ;
        const double ResidualJ = ShaftJ - Out.BatteryDeltaJ - SpentJ;
        CHECK(Near(ResidualJ, 0.));
        PeakErrorJ = std::max(PeakErrorJ, std::abs(ResidualJ));
        SumInputJ += ShaftJ;
        SumOutputJ += SpentJ;
    }
    const double DriftJ = SumInputJ - SumOutputJ - Cell.StoredJ;
    CHECK(std::abs(DriftJ) < 1.e-6);
    std::printf("DC 600 s: input %.6f J, output + losses %.6f J, stored %.6f J, "
                "peak residual %.3g J, drift %.3g J\n",
                SumInputJ, SumOutputJ, Cell.StoredJ, PeakErrorJ, DriftJ);
}
