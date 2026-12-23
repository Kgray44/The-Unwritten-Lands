#pragma once

#include "TravelFit.h"
#include <cmath>
#include <span>

namespace Quartermaster
{
// Corresponding sections of a locally surveyed, already aligned physical
// centerline. This is deliberately a sampled pattern fit, not a strength,
// harvest/fall, species classifier or hidden woodland search.
struct PatternSection { Extents CenterMm{}; std::int32_t RadiusMm=0; };
struct TimberSection { Extents CenterMm{}; std::int32_t SoundRadiusMm=0; bool InteriorKnown=false; };
enum class PatternFit : std::uint8_t { FitsSampled,TooThin,GrainMismatch,InteriorUnknown,InsufficientSamples,Denied,Invalid };
struct PatternAssessment { PatternFit Status=PatternFit::Invalid; std::size_t Section=0; };
inline std::array<double,3> Difference(const Extents& A,const Extents& B)
{
    return {static_cast<double>(A[0])-B[0],static_cast<double>(A[1])-B[1],static_cast<double>(A[2])-B[2]};
}
inline double PatternDot(const std::array<double,3>& A,const std::array<double,3>& B)
{return A[0]*B[0]+A[1]*B[1]+A[2]*B[2];}
inline PatternAssessment AssessTimberPattern(std::span<const PatternSection> Pattern,
    std::span<const TimberSection> Timber,std::int32_t AllowanceMm,std::int32_t MaxSpacingMm,
    double GrainDeviationDegrees,bool LocalSurveyAllowed)
{
    if(!LocalSurveyAllowed)return {PatternFit::Denied};
    if(Pattern.size()!=Timber.size()||Pattern.size()<3||Pattern.size()>128||AllowanceMm<0||AllowanceMm>1000||
        MaxSpacingMm<=0||MaxSpacingMm>10000||!std::isfinite(GrainDeviationDegrees)||
        GrainDeviationDegrees<0.||GrainDeviationDegrees>90.)return {};
    const auto Limit=std::cos(GrainDeviationDegrees*3.14159265358979323846/180.);
    std::size_t Unknown=Pattern.size();
    for(std::size_t I=0;I<Pattern.size();++I) {
        const auto& P=Pattern[I];const auto& T=Timber[I];
        if(P.RadiusMm<=0||P.RadiusMm>100000||T.SoundRadiusMm<=0||T.SoundRadiusMm>100000)return {};
        for(std::size_t K=0;K<3;++K)if(std::abs(static_cast<double>(P.CenterMm[K]))>1e6||
            std::abs(static_cast<double>(T.CenterMm[K]))>1e6)return {};
        if(!T.InteriorKnown&&Unknown==Pattern.size())Unknown=I;
        if(I) {
            const auto A=Difference(P.CenterMm,Pattern[I-1].CenterMm);
            const auto B=Difference(T.CenterMm,Timber[I-1].CenterMm);
            const auto AL=std::sqrt(PatternDot(A,A)),BL=std::sqrt(PatternDot(B,B));
            if(AL<=0||BL<=0)return {};
            if(AL>MaxSpacingMm||BL>MaxSpacingMm)return {PatternFit::InsufficientSamples,I};
            // Grain is an axis, not an oriented vector. Use absolute alignment.
            if(std::abs(PatternDot(A,B))/(AL*BL)+1e-12<Limit)return {PatternFit::GrainMismatch,I};
        }
        const auto Offset=Difference(P.CenterMm,T.CenterMm);
        if(std::sqrt(PatternDot(Offset,Offset))+P.RadiusMm+AllowanceMm>T.SoundRadiusMm)
            return {PatternFit::TooThin,I};
    }
    return Unknown==Pattern.size()?PatternAssessment{PatternFit::FitsSampled,0}:
        PatternAssessment{PatternFit::InteriorUnknown,Unknown};
}
}
