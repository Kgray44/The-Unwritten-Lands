#pragma once
#include <cmath>

namespace WildwoodStudio::GrassBoundsTrial
{
// The admitted root-anchored source caps bent=36cm, side<=0.46*bent,
// downward<=0.26*bent. 45cm is the exact authored displacement cap.
constexpr double AuthoredWPOCm=45.;
constexpr double AnalyticUpperCm=41.;
constexpr float ExistingScale=1.55f;
constexpr float TightScale=1.f;
struct Input
{
    bool Scope=false,Request=false,ExactRootedGrass=false,ExactMaterial=false;
    bool MaterialWPO=false,ComponentWPO=false,DynamicShadow=false,AutoInvalidation=false;
    double EffectiveWPOCm=0.;
};
inline bool Eligible(const Input& I)
{
    return I.Scope&&I.ExactRootedGrass&&I.ExactMaterial&&I.MaterialWPO&&I.ComponentWPO&&
        I.DynamicShadow&&I.AutoInvalidation&&std::isfinite(I.EffectiveWPOCm)&&
        std::abs(I.EffectiveWPOCm-AuthoredWPOCm)<.01&&I.EffectiveWPOCm>AnalyticUpperCm;
}
inline float Scale(const Input& I){return I.Request&&Eligible(I)?TightScale:ExistingScale;}
}
