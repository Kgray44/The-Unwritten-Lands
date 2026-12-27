#pragma once
#include "Interior.h"
#include <limits>

namespace Echoes
{
// World metres in the supplied reach frame, including its translation.
// Convert both sets of owner strips before calling. A zero-length strip
// protects a point such as the meadow. No proposal may trim either route.
struct Strip
{
    Point A, B;
    double Radius;
};

// Conservative horizontal lower bound. Enclose each part in a disc and
// include foundations, rotating stock, gate travel and full passage width.
// A positive answer only addresses the supplied strips. Roots, occupancy,
// terrain and hydraulic contact stay with their respective owners.
inline std::optional<double> Clearance(const Site& S,const Room& Kit,std::span<const Strip> Walk)
{
    if (Walk.empty() || Kit.Pieces.empty() || S.Path.size()!=37 || S.Approach.empty()) return {};
    double Gap=std::numeric_limits<double>::infinity();
    for (const auto& Lane : Walk)
    {
        const auto A=Lane.A,B=Lane.B;
        const double X=B.X-A.X,Y=B.Y-A.Y,D2=X*X+Y*Y;
        if (!(Lane.Radius>0.) || !std::isfinite(Lane.Radius) || !std::isfinite(D2)) return {};
        const auto Disc=[&](Point P,double Radius)
        {
            const double DX=P.X-A.X,DY=P.Y-A.Y;
            const double T=D2>0. ? std::clamp((DX*X+DY*Y)/D2,0.,1.) : 0.;
            const double D=std::hypot(DX-X*T,DY-Y*T)-Lane.Radius-Radius;
            if (!std::isfinite(D) || !(Radius>0.)) Gap=-1.;
            else Gap=std::min(Gap,D);
        };
        for (const auto& M : Kit.Pieces)
            Disc({S.Floor.X+M.Centre.X,S.Floor.Y+M.Centre.Y,0.},.5*std::hypot(M.Size.X,M.Size.Y));
        Disc(S.Floor,std::hypot(2.,2.));
        Disc(S.Wheel,1.31);
        Disc({S.Wheel.X,S.Wheel.Y+1.87,0.},.72);
        // Half-station overlap includes the full width between samples.
        for (const auto& P : S.Path) Disc(P,.76);
        for (const auto& P : S.Approach) Disc(P,.60);
    }
    return std::isfinite(Gap) ? std::optional<double>{Gap} : std::nullopt;
}

inline bool PreservesWalks(const Site& S,const Room& Kit,
                           std::span<const Strip> Historical,std::span<const Strip> Current)
{
    const auto Old=Clearance(S,Kit,Historical),Now=Clearance(S,Kit,Current);
    return Old && Now && *Old>0. && *Now>0.;
}
}
