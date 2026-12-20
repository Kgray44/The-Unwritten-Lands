#include "ReelAssembly.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace
{
using namespace Ingenuity::Reel;
namespace L=Ingenuity::LineV1;
unsigned Checks=0;
void Verify(bool Good,int Row,const char* Test)
{
    if (!Good) {std::fprintf(stderr,"Reel check %d failed: %s\n",Row,Test);std::exit(1);}
    ++Checks;
}
#define REQUIRE(X) Verify((X),__LINE__,#X)
bool Near(double X,double Y,double Tolerance=1.e-8) {return std::abs(X-Y)<Tolerance;}

// The design review's small bench, with separate instances, gear phases
// and catalog versions. The original shaft inertias already include gears.
constexpr Gear Blanks[]={
    {30,1,{30,.2,3.},.6,0.,200.},{60,1,{60,.2,3.},.6,0.,200.},
    {18,1,{18,.2,3.},.6,0.,200.},{72,1,{72,.2,3.},.6,0.,200.},
    {118,1,{18,.2,.5},.6,0.,200.},{172,1,{72,.2,.5},.6,0.,200.}};
constexpr Drum Barrels[]={{10,1,.028,.035,.100,.001,.6},{11,1,.018,.025,.100,.0006,.6},
                          {12,1,.028,.035,.020,.001,.6}};
constexpr Cord Cords[]={{20,1,.004,2.,100.},{21,1,.006,2.,35.},
                         {22,1,.008,2.,200.},{23,1,.006,2.,100.}};
constexpr Catalog Small{7,{9.,.6,3.,.04,.1,.01,.0005,.5,120.,15.,.90,3.,250.,20.,2.4,1.,.1,500.},
    Blanks,Barrels,Cords};
Build Original()
{
    auto B=Stock(101,9,{201,202,203,204},50.);
    B.CatalogVersion=Small.Version;
    return B;
}
Selection PairChange()
{
    return {Slot::Pair,Make(205,18),Make(206,72)};
}
void Reject(const Catalog& C,const Build& B,Selection Choice,Result Code)
{
    Build Next=B;
    REQUIRE(Preview(C,B,Choice,Next).State==Code && Next==B);
}

void Trace(const Report& R,double Distance)
{
    std::printf("  measured %.7f m in %.6f s, %.8f J in = %.8f J load + %.8f J heat, %s\n",
        R.DistanceM,R.Seconds,R.InputJ,R.UsefulJ,R.HeatJ,R.Why);
    REQUIRE(R.State==Result::Ready && R.Seconds>0. && Near(R.DistanceM,Distance));
    REQUIRE(Near(R.InputJ,R.UsefulJ+R.HeatJ) && R.HeatJ>=0. && R.Samples>=2);
    REQUIRE(R.TravelAt(0.)==0. && R.TravelAt(R.Seconds)==Distance);
    for (int I=0;I<60;++I)
        REQUIRE(R.TravelAt(R.Seconds*I/60.)<=R.TravelAt(R.Seconds*(I+1)/60.)+1.e-8);
}

void Reference()
{
    const auto StockBuild=Original();
    const auto Base=Inspect(Small,StockBuild,40.,1.);
    REQUIRE(Base.State==Result::Stall && Near(Base.DriveN,30.) && !Base.InputJ);
    REQUIRE(Near(Base.FreeMps,1.8) && Near(Base.Reduction,2.) && Near(Base.Ratio,-.5));
    const auto Stop=Trial(Small,StockBuild,40.,1.);
    REQUIRE(Stop.State==Result::Stall && !Stop.InputJ && !Stop.DistanceM);
    Build B;
    REQUIRE(Preview(Small,StockBuild,PairChange(),B).State==Result::Ready);
    REQUIRE(B.Device==101 && B.Revision==2 && B.Spool==StockBuild.Spool && B.Line==StockBuild.Line);
    const auto Low=Inspect(Small,B,40.,1.);
    REQUIRE(Low.State==Result::Ready && Near(Low.DriveN,60.) && Near(Low.SpeedMps,.3));
    REQUIRE(Near(Low.FreeMps,.9) && Near(Low.InertiaKgM2,.0005625));
    REQUIRE(Near(Low.UsefulJ,40.) && Near(Low.InputJ,40./.9) && Near(Low.HeatJ,Low.InputJ-Low.UsefulJ));
    REQUIRE(Near(Low.Motor.InertiaKgM2,.009));
    std::printf("40 N: stock %.6f N stalled, replacement %.6f N at %.8f m/s steady, %.9f J quoted\n",
        Base.DriveN,Low.DriveN,Low.SpeedMps,Low.InputJ);
    Trace(Trial(Small,B,40.,1.),1.);
    auto Poor=B;
    Poor.EnergyJ=44.;
    REQUIRE(Inspect(Small,Poor,40.,1.).State==Result::Energy);
    REQUIRE(Trial(Small,Poor,40.,1.).InputJ==0.);
    REQUIRE(Inspect(Small,B,40.,2.).State==Result::Range);
    auto BadPair=PairChange();
    BadPair.Second=Make(211,60);
    Reject(Small,StockBuild,BadPair,Result::Fit);
    BadPair=PairChange();
    BadPair.Second.AngleRad=0.;
    Reject(Small,StockBuild,BadPair,Result::Fit);
    BadPair=PairChange();
    BadPair.First.Instance=BadPair.Second.Instance;
    Reject(Small,StockBuild,BadPair,Result::Invalid);
    Reject(Small,B,{Slot::Cord,Make(310,22)},Result::Fit);
    Reject(Small,B,{Slot::Drum,Make(311,12)},Result::Capacity);
    Reject(Small,B,{Slot::Cord,Make(312,99)},Result::Invalid);
    Reject(Small,B,{Slot::Cord,Make(312,20),Make(314,21)},Result::Invalid);
    Reject(Small,B,{Slot::Cord,Make(205,20)},Result::Invalid);
    Build Option;
    auto Thin=PairChange();
    Thin.First={213,118,1,0.};Thin.Second.Definition=172;
    REQUIRE(Preview(Small,StockBuild,Thin,Option).State==Result::Ready);
    REQUIRE(Inspect(Small,Option,40.,1.).State==Result::GearLimit);
    REQUIRE(Preview(Small,B,{Slot::Cord,Make(215,21)},Option).State==Result::Ready);
    REQUIRE(Trial(Small,Option,40.,1.).State==Result::LineLimit);
    REQUIRE(Preview(Small,B,{Slot::Cord,Make(215,23)},Option).State==Result::Ready);
    const auto Thick=Inspect(Small,Option,40.,1.);
    REQUIRE(Thick.State==Result::Ready && Near(Thick.RadiusM,.031) && Thick.ReachM<Low.ReachM);
    REQUIRE(Preview(Small,B,{Slot::Drum,Make(216,11)},Option).State==Result::Ready);
    const auto Fast=Inspect(Small,Option,40.,1.);
    REQUIRE(Near(Fast.DriveN,90.) && Near(Fast.FreeMps,.6) && Near(Fast.SpeedMps,1./3.));
    REQUIRE(Near(Fast.UsefulJ,40.) && Near(Fast.RadiusM,.020));
    std::printf("40 N: small drum %.6f N at %.8f m/s steady\n",Fast.DriveN,Fast.SpeedMps);
    Trace(Trial(Small,Option,40.,1.),1.);
    Option.EnergyJ=120.;
    REQUIRE(Inspect(Small,Option,90.,1.).State==Result::Stall);
    REQUIRE(Inspect(Small,Option,89.99,1.).State==Result::Ready);
    REQUIRE(Inspect(Small,Option,90.01,1.).State==Result::Stall);
    auto Bad=Small;
    Bad.Chassis.BrakeNm=.5;
    REQUIRE(Inspect(Bad,Option,40.,1.).State==Result::BrakeLimit);
    Bad=Small; ++Bad.Version;
    REQUIRE(Inspect(Bad,B).State==Result::Stale);
    Bad=Small;
    constexpr Cord Twice[]={Cords[0],Cords[0]};
    Bad.Lines=Twice;
    REQUIRE(Inspect(Bad,B).State==Result::Invalid);
    REQUIRE(Inspect(Small,B,std::numeric_limits<double>::quiet_NaN()).State==Result::Invalid);
    auto Missing=B;
    ++Missing.Line.Version;
    REQUIRE(Inspect(Small,Missing).State==Result::Invalid);
    auto Wrap=B;
    Wrap.Revision=~Id(0);
    Reject(Small,Wrap,{Slot::Drum,Make(219,11)},Result::Invalid);
    Build Restore;
    REQUIRE(Preview(Small,B,{Slot::Pair,StockBuild.Driver,StockBuild.Driven},Restore).State==Result::Ready);
    REQUIRE(Trial(Small,Restore,40.,1.).State==Result::Stall && Restore.Device==StockBuild.Device);
    Ingenuity::Flex::Span<16> Span;
    const double PaidCm=100.*Low.ReachM;
    REQUIRE(Span.Advance(0.,{0.,0.,0.},{100.,0.,0.},PaidCm));
    REQUIRE(Span.ArcCm()>100. && std::isfinite(Span.ArcCm()));
    REQUIRE(Span.Advance(1./60.,{0.,0.,0.},{100.,0.,0.},100.));
    REQUIRE(Span.ArcCm()<PaidCm);
}
void DrivenStock()
{
    const auto& C=Field();
    auto StockBuild=Stock(51,23,{101,102,103,104},12000.);
    const auto Source=Inspect(C,StockBuild);
    REQUIRE(Source.State==Result::Ready && Near(Source.ReachM,24.));
    REQUIRE(Near(Source.RadiusM,.028) && Near(Source.DriveN,1760.) && Near(Source.HoldN,3200.));
    REQUIRE(Source.GearN>3200. && Source.Motor.BrakeN>=3199. && Source.AllowedN>80.*9.80665);
    REQUIRE(Trial(C,StockBuild).State==Result::Stall);
    REQUIRE(Trial(C,StockBuild,80.*9.80665,1.).State==Result::Ready);
    Build B=StockBuild;
    auto Fit=[&](Selection Change)
    {
        Build Next;
        REQUIRE(Preview(C,B,Change,Next).State==Result::Ready);
        REQUIRE(Next.Device==StockBuild.Device && Next.Owner==StockBuild.Owner &&
            Next.EnergyJ==B.EnergyJ && Next.Revision==B.Revision+1);
        B=Next;
    };
    auto Retry=[&]()
    {
        const auto Before=B;
        auto R=Trial(C,B);
        std::printf("Device %llu rev %llu radius %.2f mm, reach %.5f m, stall %.2f N, rated %.2f N\n",
            (unsigned long long)R.Device,(unsigned long long)R.Revision,1000.*R.RadiusM,R.ReachM,R.DriveN,R.AllowedN);
        Trace(R,TrialM);
        REQUIRE(B==Before && Near(R.UsefulJ,TrialN*TrialM,1.e-5));
        REQUIRE(R.InputJ>R.UsefulJ && R.InputJ<=B.EnergyJ);
        B.EnergyJ-=R.InputJ; // stand-in for the owner's one accepted debit
        return R;
    };
    Fit(PairChange());
    const auto Low=Retry();
    REQUIRE(Near(Low.Reduction,4.) && Near(Low.DriveN,3520.) && Near(Low.Ratio,-.25));
    Fit({Slot::Drum,Make(207,11)});
    const auto Wide=Retry();
    REQUIRE(Wide.RadiusM>Low.RadiusM && Wide.DriveN<Low.DriveN && Wide.FreeMps>Low.FreeMps);
    Fit({Slot::Cord,Make(208,23)});
    const auto Braid=Retry();
    REQUIRE(Braid.DiameterM>Wide.DiameterM && Braid.ReachM<Wide.ReachM && Braid.RadiusM>Wide.RadiusM);
    Fit({Slot::Cord,Make(209,21)});
    const auto Held=B;
    const auto Weak=Trial(C,B);
    REQUIRE(Weak.State==Result::LineLimit && !Weak.InputJ && !Weak.DistanceM && B==Held);
    Fit({Slot::Cord,StockBuild.Line});
    Fit({Slot::Drum,StockBuild.Spool});
    Fit({Slot::Pair,StockBuild.Driver,StockBuild.Driven});
    const auto Restored=Trial(C,B);
    REQUIRE(B.Revision==8 && B.EnergyJ==Held.EnergyJ && B.Device==StockBuild.Device);
    REQUIRE(Restored.State==Result::Stall && Restored.DriveN==Source.DriveN &&
        Restored.ReachM==Source.ReachM && Restored.InertiaKgM2==Source.InertiaKgM2);
    std::printf("Original restored, stall %.3f N, %.8f J remaining\n",Restored.DriveN,B.EnergyJ);
    // No device or component may inherit a live motor from another revision.
    L::Line Line;
    L::Sample S{{{21,1,1,2,1},1,1},{B.Owner,B.Device,B.Revision,{},{}},{1029,11,13,{},{0.,0.,200.}},2.5};
    REQUIRE(Line.Create(S,Restored.ReachM).Ok);
    ++S.Tag.Step;
    REQUIRE(Line.Latch(S).Ok);
    L::Drive Drive;
    REQUIRE(!Drive.Attach(Line,Source.Motor).Ok && Drive.Attach(Line,Restored.Motor).Ok);
    L::Body A{},Z{};
    A.Motion=Z.Motion=L::Mobility::Fixed;
    A.Mount=S.A;Z.Mount=S.B;
    ++S.Tag.Step;
    const auto Spin=Drive.Propose(Line,{S.Tag,A,Z,L::MaxStepS,10.,L::Command::Wind,true});
    REQUIRE(Spin.InputJ>0. && !Spin.BodyJ && !Spin.TensionN && Spin.RotorJ>0.);
    REQUIRE(!Drive.Commit(Line,{S.Tag,Spin.Ticket,Spin.A,Spin.B,0.}).Ok);
    REQUIRE(Drive.Commit(Line,{S.Tag,Spin.Ticket,Spin.A,Spin.B,Spin.InputJ}).Ok);
    REQUIRE(std::abs(Drive.Read().BalanceJ())<1.e-9 && Drive.Read().RotorJ>0.);
    REQUIRE(Drive.Release(Line,S.Tag).Ok && !Drive.Read().RotorJ && Near(Drive.Read().HeatJ,Spin.InputJ));
}

#ifndef UNWRITTEN_FUNCTIONAL_ONLY
void Timing()
{
    using Clock=std::chrono::steady_clock;
    auto B=Stock(51,23,{101,102,103,104},12000.);
    Build Geared;
    REQUIRE(Preview(Field(),B,PairChange(),Geared).State==Result::Ready);
    std::array<double,100> US{};
    double Checksum=0.;
    for (int I=-5;I<100;++I)
    {
        const auto Start=Clock::now();
        const auto R=Trial(Field(),Geared);
        const auto Finish=Clock::now();
        REQUIRE(R.State==Result::Ready);
        Checksum+=R.InputJ;
        if (I>=0) US[I]=std::chrono::duration<double,std::micro>(Finish-Start).count();
    }
    std::sort(US.begin(),US.end());
    std::printf("100 complete field trials in us: median %.3f p95 %.3f p99 %.3f max %.3f checksum %.4f\n",
        US[49],US[94],US[98],US[99],Checksum);
}
#endif
}
int main()
{
    Reference();
    DrivenStock();
#ifndef UNWRITTEN_FUNCTIONAL_ONLY
    Timing();
#endif
    std::printf("PASS %u checks: bench, field, closed work, restoration and idle spin\n",Checks);
}
