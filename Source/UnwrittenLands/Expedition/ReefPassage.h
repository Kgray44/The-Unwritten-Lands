#pragma once
#include "ReefSweep.h"
#include <cstdint>

namespace Expedition::Reef
{
// All inputs in the approved island frame, cm and degrees. Supply actual
// signed rotation, not the end yaw. The box is centred about the keel in
// plan. Enclose pitch, heel and vertical excursion in the occupied bounds.
struct Passage
{
    Point StartKeelCm, EndKeelCm;
    double YawDegrees, TurnDegrees;
    double HalfLengthCm, HalfBeamCm, BelowCm, AboveCm;
    double PathErrorCm=0.; // horizontal deviation at equal time, zero for linear travel
};

// Linear interpolation error at time t is at most a*t*(T-t)/2. Supply
// a bound over the entire step, including current, not just the end sample.
// Split at impulses. Negative results fail closed in PassageHit.
inline double AccelerationErrorCm(double MaxPlanarCmPerSec2,double Seconds)
{
    if (!(std::isfinite(MaxPlanarCmPerSec2) && MaxPlanarCmPerSec2>=0. &&
          std::isfinite(Seconds) && Seconds>0.)) return -1.;
    return MaxPlanarCmPerSec2*Seconds*Seconds/8.;
}

// Constant angular speed about a fixed centre. This is the turn of the
// keel trajectory, independent of hull yaw. Split larger arcs. Using only
// the perpendicular distance to the chord can miss along-track timing.
inline double ArcErrorCm(Point Start,Point End,double SweepDegrees)
{
    if (!Local(Start) || !Local(End) || !(std::abs(SweepDegrees)<=180.)) return -1.;
    if (SweepDegrees==0.) return 0.;
    const double Chord=std::hypot(End.X-Start.X,End.Y-Start.Y);
    if (Chord==0.) return -1.;
    constexpr double Rad=3.14159265358979323846/180.;
    const double Angle=std::abs(SweepDegrees)*Rad;
    // R * angle^2 / 8 with chord = 2 R sin(angle/2).
    if (Angle<1.e-6) return Chord*Angle*.126;
    return Chord*Angle*Angle/(16.*std::sin(.5*Angle));
}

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
          P.PathErrorCm>=0. &&
          P.HalfLengthCm+P.HalfBeamCm+P.BelowCm+P.AboveCm+2.*P.PathErrorCm<=10000.)) return {};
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
        const Point Half{(Support(A,T,L,B)+P.PathErrorCm+.001)/CmPerUnit,
                         (Support(A,T,B,L)+P.PathErrorCm+.001)/CmPerUnit,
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
