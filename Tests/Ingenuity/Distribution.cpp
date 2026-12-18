#include "../../Source/UnwrittenLands/Engineering/Distribution.h"
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity;

namespace
{
constexpr double Dt=1./60.;
constexpr double NaN=std::numeric_limits<double>::quiet_NaN();

void Require(bool Ok,int Line)
{
    if (!Ok)
    {
        std::fprintf(stderr,"DC distribution check failed at line %d\n",Line);
        std::exit(1);
    }
}
#define CHECK(Expression) Require((Expression),__LINE__)

bool Near(double A,double B) { return std::abs(A-B)<1.e-9; }

double Verify(const DistributionStep& R,Wiring Layout,double Input,double Delta,double Seconds,
              const DCSpec& Spec={},double OhmA=14.4,double OhmB=14.4)
{
    const auto& E=R.Electric;
    CHECK(E.Valid && E.InputJ==Input && E.MotorJ==0. && Near(E.BatteryDeltaJ,Delta));
    CHECK(E.GeneratedJ<=Input*Spec.GeneratorEfficiency+1.e-10 && E.GeneratedJ<=Spec.GeneratorW*Seconds+1.e-10);
    CHECK(E.HeatJ>=0. && E.WireHeatJ>=0. && E.LoadJ>=0. && E.CurrentA>=0. && R.SourceV>=0.);
    CHECK(R.SourceV<=Spec.BusV+1.e-10 && E.CurrentA<=Spec.LimitA+1.e-10);
    CHECK(Near(E.VoltageV+Spec.WireOhm*E.CurrentA,R.SourceV));
    CHECK(Near(E.WireHeatJ,E.CurrentA*E.CurrentA*Spec.WireOhm*Seconds));
    CHECK(Near(E.LoadJ,E.VoltageV*E.CurrentA*Seconds) && Near(E.LoadJ,E.LampJ));
    CHECK(Near(E.LampJ,R.A.LampJ+R.B.LampJ));
    CHECK(Near(R.A.VoltageV,R.A.CurrentA*OhmA) && Near(R.B.VoltageV,R.B.CurrentA*OhmB));
    CHECK(Near(R.A.LampJ,R.A.VoltageV*R.A.CurrentA*Seconds));
    CHECK(Near(R.B.LampJ,R.B.VoltageV*R.B.CurrentA*Seconds));
    if (!R.Connected)
    {
        CHECK(E.CurrentA==0. && R.SourceV==0. && E.LoadJ==0. && Delta>=0.);
        CHECK(E.Tripped==(Layout!=Wiring::Off));
    }
    else
    {
        CHECK(!E.Tripped && Near(E.VoltageV,E.CurrentA*R.EquivalentOhm));
        if (Layout==Wiring::Parallel)
        {
            CHECK(Near(R.A.CurrentA+R.B.CurrentA,E.CurrentA));
            CHECK(Near(R.A.VoltageV,E.VoltageV) && Near(R.B.VoltageV,E.VoltageV));
        }
        else
        {
            CHECK(Near(R.A.VoltageV+R.B.VoltageV,E.VoltageV));
            CHECK(Near(R.A.CurrentA,E.CurrentA));
            CHECK(Near(R.B.CurrentA,Layout==Wiring::Series ? E.CurrentA : 0.));
        }
    }
    const double Error=Input-Delta-E.LampJ-E.HeatJ;
    CHECK(Near(Error,0.));
    return std::abs(Error);
}

void Rated()
{
    for (Wiring Layout : {Wiring::Off,Wiring::Single,Wiring::Series,Wiring::Parallel,Wiring::Fault})
    {
        Battery Cell{600.};
        const auto R=Distribute(Cell,0.,Layout,1.);
        Verify(R,Layout,0.,Cell.StoredJ-600.,1.);
        const double Ohm=Layout==Wiring::Single ? 14.4 : Layout==Wiring::Series ? 28.8 :
                         Layout==Wiring::Parallel ? 7.2 : 0.;
        CHECK(R.Connected==(Ohm>0.));
        CHECK(Near(R.EquivalentOhm,Ohm));
        const double Amps=Ohm>0. ? 24./(Ohm+.2) : 0.;
        CHECK(Near(R.Electric.CurrentA,Amps));
        CHECK(Near(600.-Cell.StoredJ,24.*Amps/.9));
        std::printf("Selector %d: terminal %.6f V %.6f A, A %.6f W, B %.6f W, wire %.6f W, "
                    "battery %.6f J/s, trip %d\n",int(Layout),R.Electric.VoltageV,R.Electric.CurrentA,
                    R.A.LampJ,R.B.LampJ,R.Electric.WireHeatJ,R.Electric.BatteryDeltaJ,int(R.Electric.Tripped));
    }
    DCSpec Ideal;
    Ideal.WireOhm=0.;
    Battery Cell{400.};
    const auto Series=Distribute(Cell,0.,Wiring::Series,1.,Ideal,12.,24.);
    Verify(Series,Wiring::Series,0.,Cell.StoredJ-400.,1.,Ideal,12.,24.);
    CHECK(Near(Series.A.VoltageV,8.) && Near(Series.B.VoltageV,16.));
    const double Before=Cell.StoredJ;
    const auto Parallel=Distribute(Cell,0.,Wiring::Parallel,1.,Ideal,12.,24.);
    Verify(Parallel,Wiring::Parallel,0.,Cell.StoredJ-Before,1.,Ideal,12.,24.);
    CHECK(Near(Parallel.A.CurrentA,2.) && Near(Parallel.B.CurrentA,1.));
    CHECK(Near(Parallel.A.LampJ,48.) && Near(Parallel.B.LampJ,24.));
}

void Protection()
{
    Battery Cell;
    auto R=Distribute(Cell,0.,Wiring::Single,Dt);
    CHECK(R.Connected && R.Electric.Valid && R.SourceV==0. && R.A.LampJ==0.);
    R=Distribute(Cell,200.,Wiring::Fault,1.);
    Verify(R,Wiring::Fault,200.,Cell.StoredJ,1.);
    CHECK(R.Electric.Tripped && Near(Cell.StoredJ,108.) && Near(R.Electric.DumpJ,30.));
    DCSpec Protected;
    Protected.LimitA=2.;
    R=Distribute(Cell,0.,Wiring::Parallel,1.,Protected);
    CHECK(R.Electric.Tripped && R.Electric.Valid && R.Electric.CurrentA==0. && Near(Cell.StoredJ,108.));
    R=Distribute(Cell,0.,Wiring::Single,1.,Protected);
    CHECK(R.Electric.Valid && !R.Electric.Tripped && R.A.LampJ>0.);
    Cell.StoredJ=BatteryCapacityJ;
    R=Distribute(Cell,200.,Wiring::Off,1.);
    CHECK(R.Electric.DumpJ==150. && R.Electric.HeatJ==200. && Cell.StoredJ==BatteryCapacityJ);

    // A regulated branch with insufficient energy must lower its voltage.
    Cell.StoredJ=.1;
    R=Distribute(Cell,0.,Wiring::Parallel,Dt);
    Verify(R,Wiring::Parallel,0.,Cell.StoredJ-.1,Dt);
    CHECK(Cell.StoredJ==0. && R.SourceV>0. && R.SourceV<24. && Near(R.SourceV,std::sqrt(.09*7.4/Dt)));
    R=Distribute(Cell,0.,Wiring::Parallel,Dt);
    CHECK(R.Electric.CurrentA==0. && R.Electric.LampJ==0.);
    R=Distribute(Cell,10.,Wiring::Single,1.);
    Verify(R,Wiring::Single,10.,Cell.StoredJ,1.);
    CHECK(Near(R.SourceV,std::sqrt(8.5*14.6)) && Near(Cell.StoredJ,0.));

    Cell.StoredJ=100.;
    for (double Bad : {NaN,-1.,std::numeric_limits<double>::infinity()})
    {
        CHECK(!Distribute(Cell,Bad,Wiring::Single,Dt).Electric.Valid);
        CHECK(!Distribute(Cell,1.,Wiring::Series,Bad).Electric.Valid);
        CHECK(!Distribute(Cell,1.,Wiring::Parallel,Dt,{},Bad,24.).Electric.Valid);
        CHECK(!Distribute(Cell,1.,Wiring::Series,Dt,{},12.,Bad).Electric.Valid);
        Protected.BusV=Bad;
        CHECK(!Distribute(Cell,1.,Wiring::Fault,Dt,Protected).Electric.Valid);
    }
    CHECK(!Distribute(Cell,1.,static_cast<Wiring>(5),Dt).Electric.Valid);
    CHECK(!Distribute(Cell,1.,Wiring::Single,Dt,{},0.).Electric.Valid);
    CHECK(!Distribute(Cell,1.,Wiring::Fault,0.).Electric.Valid && Cell.StoredJ==100.);
}

void Sweep()
{
    Battery Cell;
    double Peak=0., Input=0., Loss=0., Output=0.;
    for (int Tick=0; Tick<216000; ++Tick)
    {
        const Wiring Layout=static_cast<Wiring>((Tick/173)%5);
        const double A=1.+(Tick/7)%32, B=1.+(Tick/11)%35;
        const double Shaft=Tick%1800<900 ? 0. : (Tick%225)*Dt;
        const double Old=Cell.StoredJ;
        const auto R=Distribute(Cell,Shaft,Layout,Dt,{},A,B);
        CHECK(Cell.StoredJ>=0. && Cell.StoredJ<=BatteryCapacityJ);
        Peak=std::max(Peak,Verify(R,Layout,Shaft,Cell.StoredJ-Old,Dt,{},A,B));
        Input+=Shaft;
        Loss+=R.Electric.HeatJ;
        Output+=R.A.LampJ+R.B.LampJ;
    }
    const double Drift=Input-Loss-Output-Cell.StoredJ;
    CHECK(Output>0. && std::abs(Drift)<1.e-5);
    std::printf("3600 s: %.6f J in, %.6f J lamps, %.6f J losses, %.6f J cell, "
                "peak residual %.4g J, drift %.4g J\n",Input,Output,Loss,Cell.StoredJ,Peak,Drift);
}

// Independent active boards. Same number of steps for every batch size.
void Cost(int Count)
{
    std::array<double,5> Samples{};
    std::array<Battery,512> Cells{};
    double Total=0.;
    constexpr int Steps=512*256;
    for (double& Sample : Samples)
    {
        const auto Start=std::chrono::steady_clock::now();
        for (int N=0; N<Steps/Count; ++N)
        {
            for (int I=0; I<Count; ++I)
            {
                const int Phase=N+I;
                const auto Layout=static_cast<Wiring>(1+(Phase/24)%3);
                const auto R=Distribute(Cells[I],(Phase%151)*Dt,Layout,Dt);
                Total+=R.A.LampJ+R.B.LampJ+R.Electric.HeatJ;
            }
        }
        const auto Elapsed=std::chrono::steady_clock::now()-Start;
        Sample=std::chrono::duration<double,std::nano>(Elapsed).count()/Steps;
    }
    std::sort(Samples.begin(),Samples.end());
    std::printf("%d active boards: %.2f ns/board (%.2f..%.2f), %.3f us/batch, checksum %.6f\n",
                Count,Samples[2],Samples.front(),Samples.back(),Samples[2]*Count/1000.,Total);
}
}

int main()
{
    Rated();
    Protection();
    Sweep();
    for (int Count : {1,32,512}) Cost(Count);
}
