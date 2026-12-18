#include "../../Source/UnwrittenLands/Engineering/Channel.h"
#include <array>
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

// Standalone fixture only. Real receipt acceptance belongs to Confluence.
static FWaterStep Apply(FTanks& T, double Opening, double Dt, const ChannelSpec& Line={})
{
    const FTanks Before=T;
    const auto R=RequestChannel(T,Opening,Dt,Line);
    Check(R.Valid && R.SignedM3s*Before.HeadM()>=0. &&
          std::abs(R.SignedM3s)<=Line.LimitM3s,"valid passive request");
    auto Step=WaterDetail::Transfer(T,R.SignedM3s*Dt,Dt,R.AreaM2);
    Step.LossJ=-Step.DeltaPotentialJ;
    Check(T.Valid() && Step.LossJ>=0. && Step.ShaftJ==0. &&
          std::abs(PotentialJ(Before)-PotentialJ(T)-Step.LossJ)<1.e-9,"dissipation");
    Check(std::abs(T.UpperM3+T.LowerM3-Before.UpperM3-Before.LowerM3)<1.e-14 &&
          Before.HeadM()*T.HeadM()>=-1.e-14,"mass and equilibrium");
    return Step;
}

static void Diversion()
{
    // The first receiver fills, a stale diversion is skipped, then the
    // second valid branch drains only the remainder of the shared source.
    struct Link { int Id, Revision, Sink; };
    std::array Links={Link{30,1,2},Link{10,0,0},Link{20,0,1}};
    std::sort(Links.begin(),Links.end(),[](Link A, Link B){ return A.Id<B.Id; });
    double Source=.001, Sinks[]={.9998,0.,0.}, Dissipated=0.;
    int Revision=0;
    for (const auto& L : Links)
    {
        if (L.Revision!=Revision) continue;
        FTanks T{Source,Sinks[L.Sink]};
        const auto Receipt=Apply(T,1.,1.);
        if (Receipt.FlowM3s==0.) continue;
        Source=T.UpperM3;
        Sinks[L.Sink]=T.LowerM3;
        Dissipated+=Receipt.LossJ;
        ++Revision;
    }
    Check(Revision==2 && Source==0. && Sinks[0]==1. && Sinks[1]==0. &&
          std::abs(Sinks[2]-.0008)<1.e-14,"stable diversion, stale request and finite donor");
    const double Start=PotentialJ(FTanks{.001,.9998});
    const double End=PotentialJ(FTanks{Source,1.})+PotentialJ(FTanks{0.,Sinks[2]});
    Check(std::abs(Start-End-Dissipated)<1.e-9,"diversion energy");
}

int main()
{
    FTanks T{.15,.05,0.,0.}, Reverse{.05,.15,0.,0.};
    const ChannelSpec Spec{.2,10.};
    const auto R=RequestChannel(T,1.,.1,Spec);
    const double V=R.SignedM3s/.02;
    const double Manning=10.*std::pow(.025*V,2.)/std::pow(.05,4./3.);
    const double Sluice=std::pow(V/.6,2.)/(2.*9.80665);
    Check(R.Valid && R.SignedM3s>0. && std::abs(R.AreaM2-.02)<1.e-14 &&
          std::abs(R.FrictionM-Manning)<1.e-12 && std::abs(R.GateLossM-Sluice)<1.e-12 &&
          std::abs(Manning+Sluice-.1)<1.e-12,"Manning and gate head losses");
    auto Rough=Spec;
    Rough.ManningN*=2.;
    Check(RequestChannel(T,1.,.1,Rough).SignedM3s<R.SignedM3s &&
          RequestChannel(T,.5,.1,Spec).SignedM3s<R.SignedM3s &&
          RequestChannel(T,0.,.1,Spec).SignedM3s==0.,"roughness and gate response");
    const auto A=Apply(T,1.,.1,Spec), B=Apply(Reverse,1.,.1,Spec);
    Check(A.FlowM3s==-B.FlowM3s && A.LossJ==B.LossJ,"reverse flow");
    std::printf("Q %.9f m3/s, Manning %.9f m, gate %.9f m, dissipated %.9f J\n",
                A.FlowM3s,Manning,Sluice,A.LossJ);

    FTanks Dry{0.,.1}, Full{.9,1.}, Still{.6,.6,0.,0.}, Almost{.7,.699999,0.,0.};
    Check(Apply(Dry,1.,1.).FlowM3s==0. && Apply(Full,1.,1.).FlowM3s==0. &&
          Apply(Still,1.,1.).FlowM3s==0.,"dry, full and still");
    Check(Apply(Almost,1.,1.).FlowM3s>0. && std::abs(Almost.HeadM())<1.e-14,"no overshoot");
    ChannelSpec Elevated;
    Elevated.InvertM=2.;
    FTanks High{.9,.1}, Low{.4,.1};
    Check(std::abs(RequestChannel(High,1.,1.,Elevated).HeadM-.4)<1.e-14 &&
          Apply(Low,1.,1.,Elevated).FlowM3s==0.,"free fall and dry sill");
    for (int I=0; I<300; ++I) Apply(High,1.,.25,Elevated);
    Check(High.UpperM3>=.5-1.e-14 && High.UpperM3<.6,"no withdrawal below sill");
    auto Bad=Spec;
    Bad.LengthM=std::numeric_limits<double>::quiet_NaN();
    Check(!RequestChannel(T,1.,1.,Bad).Valid && !RequestChannel(T,-.1,1.).Valid &&
          !RequestChannel(T,1.,0.).Valid && !RequestChannel(FTanks{1.1,.1},1.,1.).Valid,"invalid input");
    Diversion();

    double Previous=0., CoarseDifference=0.;
    for (int Hz : {30,60,120})
    {
        FTanks Channel{.15,.05,0.,0.};
        for (int I=0; I<5*Hz; ++I) Apply(Channel,1.,1./Hz,Spec);
        const double Difference=std::abs(Channel.UpperM3-Previous);
        std::printf("%d Hz, donor after 5 s %.10f m3\n",Hz,Channel.UpperM3);
        if (Hz==60) CoarseDifference=Difference;
        if (Hz==120) Check(Difference<CoarseDifference,"time step refinement");
        Previous=Channel.UpperM3;
    }
}
