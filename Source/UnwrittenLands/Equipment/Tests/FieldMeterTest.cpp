#if !defined(UE_BUILD_DEVELOPMENT)
#include "../FieldMeter.h"
#include <cassert>
#include <limits>

int main()
{
    using namespace FieldKit;
    using Mode=ExposureMode;
    const ExposureSetting Base{4.,.25,1600.};
    const auto Same=[](double A,double B){return std::abs(A-B)<1.e-9;};
    assert(Same(Base.EV100(),6.) && Same(Base.EffectiveEV(),2.));
    for (auto S : {ExposureSetting{4.,.125,3200.},ExposureSetting{std::sqrt(32.),.25,3200.}})
        assert(Same(Base.EffectiveEV(),S.EffectiveEV()));
    for (const int Rate : ExposureDials::Rates)
    for (const int ISO : ExposureDials::Speeds)
    for (const double Iris : {1.8,4.,16.})
    for (const bool Gain : {false,true})
    for (const int Step : {-1,1})
    {
        ExposureDials Dials{Rate,ISO};
        assert(Dials.Valid());
        const ExposureSetting First{Iris,1./Rate,double(ISO)};
        Dials.Turn(Step,Gain);
        const ExposureSetting Last{Iris,1./Dials.Hz,double(Dials.ISO)};
        assert(Dials.Valid() && First.Valid() && Last.Valid());
        assert(Gain ? Rate==Dials.Hz : ISO==Dials.ISO);
        const bool Stop=Gain ? ISO==(Step>0 ? 12800 : 50) : Rate==(Step>0 ? 1 : 8000);
        const double GainEV=Step*(First.EffectiveEV()-Last.EffectiveEV());
        if (Stop) assert(GainEV==0.);
        else
        {
            assert(GainEV>.9 && GainEV<1.1);
            Dials.Turn(-Step,Gain);
            assert(Dials.Hz==Rate && Dials.ISO==ISO);
        }
    }
    ExposureDials Bad{0,100};
    Bad.Turn(1,false);
    assert(!Bad.Valid() && !ExposureDials(4,123).Valid());
    ExposureDials Normal;
    Normal.Turn(2,true);
    assert(Normal.Hz==4 && Normal.ISO==1600);
    auto Manual=Meter(Mode::Manual,Base,3.,0.,50.);
    assert(Manual && Manual->Residual==1. && Manual->Setting.ISO==Base.ISO);
    assert(!Meter(Mode::Manual,Base,3.,1.,50.));
    for (int I=-30; I<=51; ++I)
    for (int Third=-15; Third<=15; ++Third)
    for (double Mm : {24.,50.,200.})
    for (auto ModeId : {Mode::AperturePriority,Mode::ShutterPriority,Mode::Program,Mode::Auto})
    {
        const double Scene=I/3.,Bias=Third/3.;
        const auto Shot=Meter(ModeId,Base,Scene,Bias,Mm);
        assert(Shot && Shot->Setting.Valid());
        const auto S=Shot->Setting;
        if (ModeId==Mode::AperturePriority) assert(S.FStop==Base.FStop);
        if (ModeId==Mode::ShutterPriority) assert(S.Seconds==Base.Seconds);
        if (ModeId!=Mode::Auto) assert(S.ISO==Base.ISO);
        const double UnrealEV=std::log2(S.FStop*S.FStop*(1./S.Seconds)*100./S.ISO);
        assert(Same(UnrealEV,S.EffectiveEV()));
        assert(Same(UnrealEV+Shot->Residual,Scene-Bias));
        if (std::abs(Shot->Residual)>1.e-8)
        {
            if (ModeId==Mode::ShutterPriority) assert(S.FStop==1.8 || S.FStop==16.);
            else assert(S.Seconds==1./8000. || S.Seconds==30.);
        }
        if (ModeId==Mode::Auto && S.ISO>50. && S.ISO<12800.) assert(Same(S.Seconds,1./Mm));
    }
    assert(!Meter(Mode::Program,Base,std::numeric_limits<double>::quiet_NaN(),0.,50.));
    assert(!Meter(Mode::Auto,{4.,0.,100.},2.,0.,50.));
    assert(!Meter(Mode::Auto,Base,2.,0.,0.));
    assert(!Meter(static_cast<Mode>(12),Base,2.,0.,50.));
    const auto Bright=Meter(Mode::AperturePriority,Base,2.,1.,50.);
    assert(Bright && Same(Bright->Setting.Seconds,.5) && Same(Bright->Residual,0.));
}
#endif
