#pragma once
#include "ReefSweep.h"
#include <cstdint>

namespace Expedition::Reef
{
// All inputs in the approved island frame, cm and degrees. Supply actual
// signed rotation, not the end yaw. The box is centred about the keel in
// plan. Enclose pitch, heel and any non-linear travel in these bounds.
struct Passage
{
    Point StartKeelCm, EndKeelCm;
    double YawDegrees, TurnDegrees;
    double HalfLengthCm, HalfBeamCm, BelowCm, AboveCm;
};

struct Contact
{
    Hit Impact{};                    // normal in island space, overlap in cm
    std::uint64_t SiteKey=0;
};

// Maximum support on one axis over the full yaw interval. Checking the
// endpoints alone misses a diagonal between equal start and end widths.
inline double Support(double Start,double Turn,double L,double B)
{
    const auto Project=[=](double A){return L*std::abs(std::cos(A))+B*std::abs(std::sin(A));};
    constexpr double Pi=3.14159265358979323846;
    const double Lo=std::min(Start,Start+Turn),Hi=std::max(Start,Start+Turn);
    const double Peak=std::atan2(B,L);
    const auto Inside=[=](double Angle)
    {
        return Angle+Pi*std::ceil((Lo-Angle)/Pi)<=Hi;
    };
    if (Hi-Lo>=Pi || Inside(Peak) || Inside(-Peak)) return std::hypot(L,B);
    return std::max(Project(Lo),Project(Hi));
}

// Sites are from a validated authority snapshot for this world and recipe.
// Empty/unavailable snapshots require a caller decision, never a free pass.
template<class Site,class Prism>
Contact PassageHit(std::span<const Site> Sites,std::span<const Prism> Arch,
                   std::span<const Prism> Stack,const Passage& P)
{
    if (Sites.empty() || Sites.size()>4 || !Local(P.StartKeelCm) || !Local(P.EndKeelCm) ||
        !(std::abs(P.YawDegrees)<=360. && std::abs(P.TurnDegrees)<=360. &&
          P.HalfLengthCm>0. && P.HalfBeamCm>0. && P.BelowCm>=0. && P.AboveCm>0. &&
          P.HalfLengthCm+P.HalfBeamCm+P.BelowCm+P.AboveCm<=10000.)) return {};
    constexpr double Rad=3.14159265358979323846/180.;
    Contact Best{{State::Clear,1.},0};
    for (std::size_t I=0;I<Sites.size();++I)
    {
        const auto& S=Sites[I];
        if (!S.Key || S.ScaleThousandths<500 || S.ScaleThousandths>2000 ||
            S.YawMilliDegrees< -180000 || S.YawMilliDegrees>180000 ||
            std::abs(double(S.Xcm))>120000. || std::abs(double(S.Ycm))>120000.) return {};
        for (std::size_t J=0;J<I;++J) if (Sites[J].Key==S.Key) return {};
        const double Yaw=S.YawMilliDegrees*.001*Rad;
        const double C=std::cos(Yaw),D=std::sin(Yaw);
        const double CmPerUnit=S.ScaleThousandths*.01;
        const auto LocalCentre=[&](Point K)
        {
            const double X=K.X-S.Xcm,Y=K.Y-S.Ycm;
            return Point{(C*X+D*Y)/CmPerUnit,(C*Y-D*X)/CmPerUnit,
                         (K.Z+.5*(P.AboveCm-P.BelowCm))/CmPerUnit};
        };
        const double A=P.YawDegrees*Rad-Yaw,T=P.TurnDegrees*Rad;
        const double L=P.HalfLengthCm,B=P.HalfBeamCm;
        // Inflate by 0.01 mm to cover transform roundoff at exact tangency.
        const Point Half{(Support(A,T,L,B)+.001)/CmPerUnit,(Support(A,T,B,L)+.001)/CmPerUnit,
                         (.5*(P.AboveCm+P.BelowCm)+.001)/CmPerUnit};
        auto H=First<Prism>(S.Arch ? Arch : Stack,{LocalCentre(P.StartKeelCm),LocalCentre(P.EndKeelCm),Half});
        if (H.Result==State::Invalid) return {};
        if (H.Result!=State::Blocked || (Best.SiteKey &&
            (H.Time>Best.Impact.Time || (H.Time==Best.Impact.Time && S.Key>Best.SiteKey)))) continue;
        H.InitialOverlap*=CmPerUnit;
        const auto N=H.Outward;
        H.Outward={C*N.X-D*N.Y,D*N.X+C*N.Y,N.Z};
        Best={H,S.Key};
    }
    return Best;
}
}
