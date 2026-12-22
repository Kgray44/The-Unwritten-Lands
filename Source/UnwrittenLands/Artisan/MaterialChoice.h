#pragma once
#include "FirstPaddle.h"
namespace Artisan
{
enum class Family : std::uint8_t {Timber,Bark,Fibre,Reed,Rope,Canvas,Leather,Stone,Clay,Sand,Ore,Metal,Conductor,Resin,Pigment,Coating,Composite};
struct MaterialProperties
{
    Family Type=Family::Timber;
    double DryDensityKgM3=0,AlongPa=0,AcrossPa=0,Workability=0,Damping=0;
};
inline bool ValidMaterial(const MaterialProperties& P)
{
    const auto In=[](double x,double a,double b){return std::isfinite(x)&&x>=a&&x<=b;};
    return static_cast<unsigned>(P.Type)<=static_cast<unsigned>(Family::Composite)&&
        In(P.DryDensityKgM3,10,25000)&&In(P.AlongPa,1e5,3e11)&&In(P.AcrossPa,1e5,3e11)&&
        In(P.Workability,0,1)&&In(P.Damping,0,1);
}
struct OrientationComparison{bool Valid=false;double EffectivePa=0;};
// Bounded interpolation of directional compliance for game coupon
// comparisons. Not a full orthotropic failure tensor or certified strength.
inline OrientationComparison CompareOrientation(const MaterialProperties& P,double GrainAngleDegrees)
{
    if(!ValidMaterial(P)||!std::isfinite(GrainAngleDegrees)||GrainAngleDegrees<0||GrainAngleDegrees>90)return {};
    const auto A=GrainAngleDegrees*3.14159265358979323846/180.;
    const auto C=std::cos(A),S=std::sin(A);
    return {true,1./(C*C/P.AlongPa+S*S/P.AcrossPa)};
}
struct MaterialMassResult {bool Valid=false;std::int64_t DryGrams=0,WaterGrams=0;};
inline MaterialMassResult MaterialMass(const MaterialProperties& P,double VolumeM3,std::int64_t Ppm)
{
    if(!ValidMaterial(P)||!std::isfinite(VolumeM3)||VolumeM3<=0||VolumeM3>10||
        !Quartermaster::MoisturePpmValid(Ppm))return {};
    const auto Dry=std::llround(P.DryDensityKgM3*VolumeM3*1000.);
    if(Dry<=0||Dry>1000000000)return {};
    return {true,Dry,(Dry*Ppm+500000)/1000000};
}
struct PaddleSuggestion {bool Valid=false;PaddleShape Shape{};PaddleAssessment Result{};};
inline PaddleSuggestion SuggestPaddle(const Billet& B,bool LocalAllowed)
{
    if(!LocalAllowed)return {};
    auto P=DefaultPaddle(B);
    if(!P.Count)return {};
    // Preserve the same full-length side strip and grip. Only narrow the
    // blade in 5 mm steps inside the observed sound stock; deterministic.
    for(int I=0;I<32&&P.Parts[0].WidthMm>=70;++I,P.Parts[0].WidthMm-=5){
        const auto G=AssessPaddle(B,P,true);
        if(G.Status==FitStatus::Ready)return {true,P,G};
        if(G.Status!=FitStatus::Defect&&G.Status!=FitStatus::DoesNotFit)break;
    }
    return {};
}
}
