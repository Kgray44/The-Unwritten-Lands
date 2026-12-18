#include "../../Source/UnwrittenLands/Engineering/Hydraulics.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity;

static void Check(bool Pass, const char* Reason)
{
    if (!Pass)
    {
        std::fprintf(stderr,"FAIL: %s\n",Reason);
        std::exit(1);
    }
}

static void Balance(const FTanks& Before, const FTanks& After, const FWaterStep& Step, double Dt)
{
    Check(Step.Valid && After.Valid(),"storage bounds");
    Check(std::abs(Before.UpperM3-After.UpperM3-Step.FlowM3s*Dt)<1.e-14 &&
          std::abs(Before.LowerM3-After.LowerM3+Step.FlowM3s*Dt)<1.e-14,"signed transfer");
    Check(std::abs(Step.FlowM3s)<=.025 && Step.LossJ>=0. && Step.ShaftJ>=0. && Step.PumpJ>=0.,"limits");
    const double Change=PotentialJ(After)-PotentialJ(Before);
    Check(std::abs(Change-Step.DeltaPotentialJ)<1.e-9 &&
          std::abs(Change+Step.ShaftJ+Step.LossJ-Step.PumpJ)<1.e-9,"energy");
}

int main()
{
    FTanks T, Reverse{.1,.9,0.,1.5}, Partial, Closed;
    const FTanks Start=T, ReverseStart=Reverse;
    const auto A=Turbine(T,1.,.02);
    const auto B=Turbine(Reverse,1.,.02);
    const auto C=Turbine(Partial,.5,.02);
    Balance(Start,T,A,.02);
    Balance(ReverseStart,Reverse,B,.02);
    Check(A.FlowM3s>.020 && A.FlowM3s<.021 && A.VelocityMs==A.FlowM3s/.01,"line flow");
    Check(B.FlowM3s==-A.FlowM3s && B.ShaftJ==A.ShaftJ && B.NetHeadM==-A.NetHeadM,"backflow");
    Check(C.FlowM3s>0. && C.FlowM3s<A.FlowM3s && C.ShaftJ<A.ShaftJ,"throttling");
    Check(std::abs(A.ShaftJ/.02-9806.65*A.FlowM3s*A.NetHeadM*.7)<1.e-10,"net head");
    Check(Turbine(Closed,0.,1.).ShaftJ==0. && Closed.UpperM3==.9,"sealed");
    Check(Turbine(Closed,1.,1.,0.).ShaftJ==0. && Closed.UpperM3<.9,"bypass");
    std::printf("20 ms: Q %.8f m3/s head %.6f m net %.6f m shaft %.5f W\n",
                A.FlowM3s,A.HeadM,A.NetHeadM,A.ShaftJ/.02);

    FTanks Dry{0.,.2}, Full{.4,1.}, Almost{.51,.50999,0.,0.}, Claim{.003,.5};
    Check(Turbine(Dry,1.,1.).FlowM3s==0. && Turbine(Full,1.,1.).FlowM3s==0.,"dry/full");
    Check(Turbine(Almost,1.,1.).FlowM3s>0. && std::abs(Almost.HeadM())<1.e-14,"equalization");
    Check(Turbine(Claim,1.,1.).FlowM3s==.003 && Turbine(Claim,1.,1.).FlowM3s==0.,"two claims");
    FTanks Crest{.6,.2,0.,0.}, Drowned{.6,.59,0.,0.};
    Check(Overflow(Crest,.6,.1,.1).FlowM3s==0.,"dry crest");
    const FTanks Before=Crest;
    const auto Free=Overflow(Crest,.5,.1,.1);
    Balance(Before,Crest,Free,.1);
    const auto Wet=Overflow(Drowned,.5,.1,.1);
    Check(Wet.FlowM3s>0. && Wet.FlowM3s<Free.FlowM3s && Free.ShaftJ==0.,"drowned crest");

    FTanks Return;
    Check(Pump(Return,0.,1.).FlowM3s==0. && Pump(Full,10000.,1.).FlowM3s==-.015,"pump bounds");
    const auto Lift=Pump(Return,1.,.02);
    Balance(Start,Return,Lift,.02);
    Check(Lift.FlowM3s<0. && Lift.PumpJ>.999999 && Lift.PumpJ<=1.,"work limited return");
    FTanks Cycle{0.,1.};
    const auto Up=Pump(Cycle,10.,.02);
    const auto Down=Turbine(Cycle,1.,.1);
    Check(Up.PumpJ>0. && Down.ShaftJ>0. && Down.ShaftJ<Up.PumpJ &&
          Cycle.UpperM3<1.e-14 && Cycle.LowerM3==1.,"round trip loss");

    FTanks Bad, Broken{1.01,.1};
    const double Nan=std::numeric_limits<double>::quiet_NaN();
    Check(!Turbine(Bad,Nan,1.).Valid && !Turbine(Bad,.5,0.).Valid &&
          !Turbine(Bad,1.,1.,1.01).Valid && !Turbine(Broken,1.,1.).Valid &&
          !Pump(Bad,-1.,1.).Valid && !Pump(Bad,Nan,1.).Valid &&
          !Overflow(Bad,Nan,1.,1.).Valid && Bad.UpperM3==.9 && Bad.LowerM3==.1,"invalid input");

    // Integrate the same gate cycle at three tick rates, then drain fully.
    double ReferenceJ=0.;
    for (int Hz : {30,60,120})
    {
        FTanks Loop;
        double ShaftJ=0., LossJ=0.;
        for (int i=0;i<120*Hz;++i)
        {
            const auto Prev=Loop;
            const auto Step=Turbine(Loop,i<10*Hz ? .5 : 1.,1./Hz);
            Balance(Prev,Loop,Step,1./Hz);
            ShaftJ+=Step.ShaftJ;
            LossJ+=Step.LossJ;
        }
        const double MassError=1000.*(Loop.UpperM3+Loop.LowerM3-1.);
        const double EnergyError=PotentialJ(Start)-PotentialJ(Loop)-ShaftJ-LossJ;
        std::printf("%d Hz: shaft %.9f J residuals %.3g kg %.3g J\n",Hz,ShaftJ,MassError,EnergyError);
        Check(Loop.UpperM3<1.e-12 && std::abs(MassError)<1.e-9 && std::abs(EnergyError)<1.e-7,"finite drain");
        if (Hz==30) ReferenceJ=ShaftJ;
        Check(std::abs(ShaftJ-ReferenceJ)<1.e-7,"fixed-step agreement");
    }
}
