#pragma once

#include <algorithm>
#include <cmath>
#include <optional>
#include <iterator>

namespace FieldKit
{
// Seconds affects the physical exposure multiplier. Temporal integration is
// a separate operation. Never derive a light reading from a tonemapped PNG.
struct ExposureSetting
{
    double FStop,Seconds,ISO;
    bool Valid() const
    {
        return FStop>=1.8 && FStop<=16. && Seconds>=1./8000. && Seconds<=30. &&
               ISO>=50. && ISO<=12800.;
    }
    double EV100() const { return std::log2(FStop*FStop/Seconds); }
    double EffectiveEV() const { return EV100()-std::log2(ISO/100.); }
};

// Actual reciprocal seconds and ISO values, also stored verbatim with
// manual photographs. These control light response, never motion samples.
struct ExposureDials
{
    int Hz=4, ISO=1600;
    static constexpr int Rates[]={1,2,4,8,15,30,60,125,250,500,1000,2000,4000,8000};
    static constexpr int Speeds[]={50,100,200,400,800,1600,3200,6400,12800};

    bool Valid() const
    {
        return std::binary_search(std::begin(Rates),std::end(Rates),Hz) &&
            std::binary_search(std::begin(Speeds),std::end(Speeds),ISO);
    }

    // Wheel up always admits more light. Never wrap at the ends.
    void Turn(int Step,bool Sensitivity)
    {
        if (!Valid() || (Step!=1 && Step!=-1)) return;
        if (Sensitivity)
        {
            const auto Index=std::lower_bound(std::begin(Speeds),std::end(Speeds),ISO)-Speeds;
            ISO=Speeds[std::clamp(int(Index)+Step,0,int(std::size(Speeds))-1)];
        }
        else
        {
            const auto Index=std::lower_bound(std::begin(Rates),std::end(Rates),Hz)-Rates;
            Hz=Rates[std::clamp(int(Index)-Step,0,int(std::size(Rates))-1)];
        }
    }
};

enum class ExposureMode { Manual, AperturePriority, ShutterPriority, Program, Auto };

struct MeterSolution
{
    ExposureSetting Setting;
    // Signed residual after reaching a limit, positive means brighter.
    double Residual;
};

// SceneEV must come from a calibrated, pre-tonemap light meter. The
// compensation is solved here once, never added again by an adapter.
// Program holds ISO and favours the reciprocal focal length for hand holding.
// Auto may then change sensitivity to keep that shutter time.
inline std::optional<MeterSolution> Meter(ExposureMode Mode,ExposureSetting S,
                                          double SceneEV,double Compensation,double Mm)
{
    if (!S.Valid() || !(SceneEV>=-32. && SceneEV<=32.) ||
        !(Compensation>=-5. && Compensation<=5.) || !(Mm>=24. && Mm<=200.)) return {};
    const double Target=SceneEV-Compensation;
    const double Rate=std::exp2(Target)*S.ISO/100.;
    const auto Iris=[&](double Duration){return std::clamp(std::sqrt(Duration*Rate),1.8,16.);};
    const auto Time=[&]{return std::clamp(S.FStop*S.FStop/Rate,1./8000.,30.);};
    switch (Mode)
    {
        case ExposureMode::Manual:
            if (Compensation!=0.) return {};
            break;
        case ExposureMode::AperturePriority:
            S.Seconds=Time();
            break;
        case ExposureMode::ShutterPriority:
            S.FStop=Iris(S.Seconds);
            break;
        case ExposureMode::Program:
        case ExposureMode::Auto:
            S.FStop=Iris(1./Mm);
            S.Seconds=Time();
            if (Mode==ExposureMode::Auto)
            {
                S.ISO=std::clamp(100.*Mm*S.FStop*S.FStop/std::exp2(Target),50.,12800.);
                S.Seconds=std::clamp(100.*S.FStop*S.FStop/(S.ISO*std::exp2(Target)),1./8000.,30.);
            }
            break;
        default: return {};
    }
    return MeterSolution{S,Target-S.EffectiveEV()};
}
}
