#pragma once
#include "../Quartermaster/TimberPattern.h"
#include <algorithm>
#include <cmath>
#include <limits>
namespace Artisan
{
struct KneeRequest
{
    std::size_t Elbow=0;
    std::int32_t ScalePermille=1000,AllowanceMm=0,MaxSpacingMm=0;
    double GrainDeviationDegrees=0;
    bool MirrorAllowed=false;
};
struct KneeFit
{
    Quartermaster::PatternFit Status=Quartermaster::PatternFit::Invalid;
    bool Mirrored=false;
    std::int32_t RotationDegrees=0;
    double MinimumMarginMm=0;
};
// Bounded local planar template search. Only host-resolved corresponding
// survey points; no sampling the undiscovered world, no material claim and
// no strength proof. Quartermaster performs the underlying sound fit.
inline KneeFit FitKnee(std::span<const Quartermaster::PatternSection> Pattern,
    std::span<const Quartermaster::TimberSection> Wood,const KneeRequest& Q,bool LocalAllowed)
{
    using namespace Quartermaster;
    if(!LocalAllowed)return {PatternFit::Denied};
    if(Pattern.size()!=Wood.size()||Pattern.size()<3||Pattern.size()>128||Q.Elbow==0||Q.Elbow>=Pattern.size()-1||
        Q.ScalePermille<500||Q.ScalePermille>2000||Q.AllowanceMm<0||Q.AllowanceMm>1000||Q.MaxSpacingMm<=0||Q.MaxSpacingMm>10000||!std::isfinite(Q.GrainDeviationDegrees)||Q.GrainDeviationDegrees<0||Q.GrainDeviationDegrees>90)return {};
    for(std::size_t I=0;I<Pattern.size();++I){
        for(auto V:Pattern[I].CenterMm)if(std::abs(double(V))>500000)return {};
        for(auto V:Wood[I].CenterMm)if(std::abs(double(V))>500000)return {};
        if(Pattern[I].RadiusMm<=0||Pattern[I].RadiusMm>50000||Wood[I].SoundRadiusMm<=0)return {};
    }
    const auto O=Pattern[Q.Elbow].CenterMm,W=Wood[Q.Elbow].CenterMm;
    KneeFit Best{PatternFit::TooThin};double Score=-std::numeric_limits<double>::infinity();
    for(int Mirror=0;Mirror<=(Q.MirrorAllowed?1:0);++Mirror)for(int A=0;A<360;A+=15){
        const double Angle=A*3.14159265358979323846/180.,Scale=Q.ScalePermille/1000.;
        const auto C=std::cos(Angle),S=std::sin(Angle);
        std::array<PatternSection,128> Fit{};
        double Margin=std::numeric_limits<double>::infinity();bool Range=true;
        for(std::size_t I=0;I<Pattern.size();++I){
            const auto D=Difference(Pattern[I].CenterMm,O);const auto X=(Mirror?-D[0]:D[0])*Scale,Y=D[1]*Scale;
            std::array<double,3> V{W[0]+X*C-Y*S,W[1]+X*S+Y*C,W[2]+D[2]*Scale};
            for(std::size_t K=0;K<3;++K){
                if(std::abs(V[K])>1e6){Range=false;break;}
                Fit[I].CenterMm[K]=static_cast<std::int32_t>(std::llround(V[K]));
            }
            if(!Range)break;
            Fit[I].RadiusMm=static_cast<std::int32_t>(std::llround(Pattern[I].RadiusMm*Scale));
            const auto Delta=Difference(Fit[I].CenterMm,Wood[I].CenterMm);
            Margin=std::min(Margin,Wood[I].SoundRadiusMm-Fit[I].RadiusMm-Q.AllowanceMm-std::sqrt(PatternDot(Delta,Delta)));
        }
        if(!Range)continue;
        const auto R=AssessTimberPattern({Fit.data(),Pattern.size()},Wood,Q.AllowanceMm,Q.MaxSpacingMm,Q.GrainDeviationDegrees,true);
        const bool FitKnown=R.Status==PatternFit::FitsSampled,Unknown=R.Status==PatternFit::InteriorUnknown;
        if(!FitKnown&&!Unknown)continue;
        if((Best.Status!=PatternFit::FitsSampled&&FitKnown)||
           (Best.Status==R.Status&&Margin>Score)|| (Best.Status!=PatternFit::FitsSampled&&Best.Status!=PatternFit::InteriorUnknown&&Unknown)){
            Best={R.Status,Mirror!=0,A,Margin};Score=Margin;
        }
    }
    return Best;
}
}
