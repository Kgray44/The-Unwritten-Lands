#include "ReelAssembly.h"
#include "../../Source/UnwrittenLands/Engineering/Strand.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace
{
using namespace TetherBench;
int Checks=0;
void Check(bool Pass, int Line)
{
    if (!Pass) { std::fprintf(stderr,"Failed at line %d\n",Line); std::exit(1); }
    ++Checks;
}
#define VERIFY(X) Check((X),__LINE__)
bool Near(double A, double B) { return std::abs(A-B)<1.e-8; }
constexpr Pair Gears[]={
    {1,{30,.2,3.},{60,.2,3.},.90}, {2,{18,.2,3.},{72,.2,3.},.90},
    {3,{18,.2,3.},{60,.2,3.},.90}, {4,{18,.2,.5},{72,.2,.5},.90}};
constexpr Drum Drums[]={{10,.028,.035,.100,.001},{11,.018,.025,.100,.0006},
                         {12,.028,.035,.020,.001}};
constexpr Cord Cords[]={{20,.004,2.,100.},{21,.006,2.,35.},{22,.008,2.,200.},
                         {23,.006,2.,100.}};
constexpr Catalog Parts{Gears,Drums,Cords,1};
constexpr Frame Tool{9.,.0005,.5,120.,3.};
constexpr Build Original{101,1,1,1,10,20};

void Row(const char* Name, const Report& R)
{
    std::printf("%-15s drive %6.2f N | free %.3f m/s | 40 N %.3f m/s | in %.3f J | out %.3f J\n",
                Name,R.DriveN,R.FreeMps,R.SpeedMps,R.InputJ,R.UsefulJ);
}
}

int main()
{
    Build B=Original;
    auto Test=[&](){return Inspect(Parts,Tool,B,40.,1.,50.);};
    const auto Base=Test();
    VERIFY(Base.State==Result::Stall && Near(Base.DriveN,30.) && Base.InputJ==0.);
    VERIFY(Near(Base.FreeMps,1.8) && Near(Base.Reduction,2.));
    Row("2:1 stalled",Base);
    const Change Lower{101,1,2,10,20};
    VERIFY(Refit(Parts,Tool,B,Lower,false,true)==Result::Busy);
    VERIFY(Refit(Parts,Tool,B,Lower,true,false)==Result::Busy);
    VERIFY(Refit(Parts,Tool,B,{102,1,2,10,20},true,true)==Result::Stale);
    VERIFY(B==Original);
    VERIFY(Refit(Parts,Tool,B,Lower,true,true)==Result::Ready);
    const auto Low=Test();
    VERIFY(B.Device==Original.Device && B.Revision==2 && B.Spool==10 && B.Line==20);
    VERIFY(Refit(Parts,Tool,B,Lower,true,true)==Result::Stale);
    VERIFY(Low.State==Result::Ready && Near(Low.DriveN,60.) && Near(Low.SpeedMps,.3));
    VERIFY(Near(Low.FreeMps,.9) && Near(Low.InertiaKgM2,.0005625));
    VERIFY(Near(Low.UsefulJ,40.) && Near(Low.InputJ,40./.9));
    VERIFY(Near(Low.HeatJ,Low.InputJ-Low.UsefulJ));
    VERIFY(Inspect(Parts,Tool,B,40.,1.,44.).State==Result::Energy);
    VERIFY(Inspect(Parts,Tool,B,40.,2.,100.).State==Result::Range);
    Row("4:1 pulls",Low);

    auto Swap=[&](Id Gear, Id Spool, Id Line){
        return Refit(Parts,Tool,B,{B.Device,B.Revision,Gear,Spool,Line},true,true);
    };
    const auto Saved=B;
    VERIFY(Swap(3,10,20)==Result::Fit);
    VERIFY(Swap(2,10,22)==Result::Fit);
    VERIFY(Swap(2,12,20)==Result::Capacity);
    VERIFY(Swap(2,10,99)==Result::Invalid);
    VERIFY(B==Saved);
    VERIFY(Swap(4,10,20)==Result::Ready && Test().State==Result::GearLimit);
    VERIFY(Swap(2,10,21)==Result::Ready && Test().State==Result::LineLimit);
    VERIFY(Swap(2,10,23)==Result::Ready && Test().State==Result::Ready);
    VERIFY(Near(Test().RadiusM,.031) && Test().ReachM<Low.ReachM);
    VERIFY(Swap(2,11,20)==Result::Ready);
    const auto Small=Test();
    Row("4:1 small drum",Small);
    VERIFY(Near(Small.DriveN,90.) && Near(Small.FreeMps,.6));
    VERIFY(Near(Small.SpeedMps,1./3.) && Near(Small.UsefulJ,40.));
    VERIFY(Inspect(Parts,Tool,B,90.,1.,120.).State==Result::Stall);
    VERIFY(Inspect(Parts,Tool,B,89.99,1.,120.).State==Result::Ready);
    VERIFY(Inspect(Parts,Tool,B,90.01,1.,120.).State==Result::Stall);
    auto Weak=Tool;
    Weak.BrakeNm=.5;
    VERIFY(Inspect(Parts,Weak,B,40.,1.,100.).State==Result::BrakeLimit);
    auto Bad=Parts;
    Bad.Version=2;
    VERIFY(Inspect(Bad,Tool,B,40.,1.,100.).State==Result::Invalid);
    constexpr Cord Dup[]={Cords[0],Cords[0]};
    Bad=Parts; Bad.Lines=Dup;
    VERIFY(Inspect(Bad,Tool,B,40.,1.,100.).State==Result::Invalid);
    VERIFY(Inspect(Parts,Tool,B,std::numeric_limits<double>::quiet_NaN(),1.,100.).State==Result::Invalid);
    VERIFY(Swap(1,10,20)==Result::Ready && Test().State==Result::Stall);
    VERIFY(B.Device==101 && B.Revision==7);

    // Exercise the unmodified span at the actual endpoint units (cm).
    // This verifies presentation handoff only. There is no player constraint here.
    Ingenuity::Flex::Span<16> Span;
    const double PaidCm=100.*Low.ReachM;
    VERIFY(Span.Advance(0.,{0.,0.,0.},{100.,0.,0.},PaidCm));
    VERIFY(Span.ArcCm()>100. && std::isfinite(Span.ArcCm()));
    VERIFY(Span.Advance(1./60.,{0.,0.,0.},{100.,0.,0.},100.));
    VERIFY(Span.ArcCm()<PaidCm);
    std::printf("PASS %d checks\n",Checks);
}
