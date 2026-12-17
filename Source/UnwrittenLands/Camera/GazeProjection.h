#pragma once

#include "../Performance/Perception/Relevance.h"

namespace FreeGaze
{
// The renderer uses centimetres, O11 evaluates bounds in metres. Retain
// the actual row-vector, reverse-Z projection including any off-axis crop.
struct FCameraFrustum
{
    using FProjection = Unwritten::Perception::FProjection;
    using FPoint = Unwritten::Perception::FPoint;
    FProjection::FMatrix MetresToClip{};
    FProjection Frustum{};
    FPoint EyeMetres{};

    template<typename Matrix>
    bool Set(const Matrix& WorldCmToClip, FPoint EyeCm)
    {
        *this = {};
        if (!EyeCm.Valid()) return false;
        for (int Row=0; Row<4; ++Row)
            for (int Col=0; Col<4; ++Col)
                MetresToClip[Row][Col] = WorldCmToClip[Row][Col]*(Row==3 ? 1. : 100.);
        EyeMetres = {EyeCm.X*.01,EyeCm.Y*.01,EyeCm.Z*.01};
        Frustum = FProjection::From(MetresToClip);
        return Frustum.Valid;
    }
};

struct FViewPair
{
    FCameraFrustum Current, Predicted;
    std::uint64_t Frame = 0;
    bool Cut = true;
};

// Change the focal scales together so an aspect-constrained crop and
// principal point survive a zoom. An invalid pair must never drive rejection.
inline double ZoomScale(double FromDegrees, double ToDegrees)
{
    constexpr double HalfRad = .008726646259971648;
    if (!(FromDegrees>0. && FromDegrees<180. && ToDegrees>0. && ToDegrees<180.)) return 0.;
    return std::tan(HalfRad*FromDegrees)/std::tan(HalfRad*ToDegrees);
}
}
