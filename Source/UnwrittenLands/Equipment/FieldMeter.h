#pragma once

#include <algorithm>
#include <cmath>
#include <optional>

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
