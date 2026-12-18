#pragma once

// Read-only adapter for Optimization's First Expedition pilot. No call site
// can demote an authority animal, mute a call, or retire an active proxy here.
#if __has_include("Performance/Perception/Expansion.h")
#include "Performance/Perception/Expansion.h"

namespace Wilds
{
template <class Region>
Unwritten::Perception::Expansion::FSubject Subject(const Region& R,std::uint64_t WorldEpoch)
{
    using namespace Unwritten::Perception::Expansion;
    const auto Pair=[](std::uint32_t A,std::uint32_t B)
    {
        return (std::uint64_t(A)<<32)|B;
    };
    FSubject S;
    // The caller resolves WorldId to a validated nonzero session epoch.
    S.Key={WorldEpoch,Pair(R.Id.C,R.Id.D),Pair(R.Terrain,R.Serial),Pair(R.Id.A,R.Id.B)};
    S.Kind=ESubject::Wildlife;
    const double M=R.RadiusCm*.01;
    S.Bounds={{R.Center.X*.01,R.Center.Y*.01,R.Center.Z*.01},{M,M,M},0.};
    S.State.Known=R.World.IsValid() && R.Serial && R.Members>0 && std::isfinite(R.Clock) && R.Clock>=0.;
    S.State.EventDue=R.bAlarm;
    // Retain causal activity until a certified future contact horizon exists.
    S.State.MayAdvanceAbstractly=false;
    S.CoarseReady=R.bCovered;
    if (R.HearingCm>0.)
    {
        const double H=M+R.HearingCm*.01;
        S.Influence=Unwritten::Perception::FBounds{S.Bounds.Center,{H,H,H},0.};
    }
    return S;
}
}
#endif
