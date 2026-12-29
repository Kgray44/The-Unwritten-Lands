#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#if defined(TUL_PORTABLE_HYDROLOGY)
#include <array>
#include <optional>
#else
#include "CoreMinimal.h"
#endif

namespace Confluence::PortV1
{
// The standalone target binds only the ID and result representation.
// All units, admission, accounting and shaft ordering use the same code.
#if defined(TUL_PORTABLE_HYDROLOGY)
using StoreKey=std::array<std::uint32_t,4>;
inline bool HasKey(StoreKey K){return K!=StoreKey{};}
#else
using StoreKey=FGuid;
inline bool HasKey(StoreKey K){return K.IsValid();}
#endif
// Two vented, vertical-sided stores on a common elevation datum. Positive
// requests travel A -> B. One integer microlitre is 1e-9 cubic metres.
// Caller serializes one commit per edge, in stable order, on authority.
struct FStore
{
    StoreKey World, Id;
    std::uint64_t Revision=0;
    std::int64_t VolumeUL=0, CapacityUL=0;
    double FloorM=0., AreaM2=0.;
};

struct FRequest
{
    StoreKey World, A, B;
    std::uint64_t RevisionA=0, RevisionB=0;
    double Seconds=0., SignedM3s=0., LimitM3s=0., LossM=0., Efficiency=0.;
};

struct FReceipt
{
    StoreKey World, A, B;
    std::uint64_t RevisionA=0, RevisionB=0; // revisions after the transaction
    std::int64_t SignedUL=0;
    double SignedM3=0., SignedM3s=0., NetHeadM=0., AvailableJ=0.;
};

#if defined(TUL_PORTABLE_HYDROLOGY)
using FlowResult=std::optional<FReceipt>;
inline bool HasFlow(const FlowResult& Flow){return Flow.has_value();}
#else
using FlowResult=TOptional<FReceipt>;
inline bool HasFlow(const FlowResult& Flow){return Flow.IsSet();}
#endif

inline bool Valid(const FStore& Store)
{
    return HasKey(Store.World) && HasKey(Store.Id) && Store.Revision<UINT64_MAX &&
        Store.CapacityUL>0 && Store.CapacityUL<=(std::int64_t(1)<<52) &&
        Store.VolumeUL>=0 && Store.VolumeUL<=Store.CapacityUL &&
        std::isfinite(Store.FloorM) && std::isfinite(Store.AreaM2) && Store.AreaM2>0.;
}

// Unset rejects the transaction. A valid zero receipt has no side effects.
// No callbacks, allocation, island mutation, pressure network or pump.
inline FlowResult Commit(FStore& A,FStore& B,const FRequest& R)
{
    if (&A==&B || !Valid(A) || !Valid(B) || A.Id==B.Id ||
        R.World!=A.World || R.World!=B.World || R.A!=A.Id || R.B!=B.Id ||
        R.RevisionA!=A.Revision || R.RevisionB!=B.Revision ||
        !std::isfinite(R.Seconds) || R.Seconds<=0. || R.Seconds>1. ||
        !std::isfinite(R.SignedM3s) || !std::isfinite(R.LimitM3s) || R.LimitM3s<0. ||
        !std::isfinite(R.LossM) || R.LossM<0. || !std::isfinite(R.Efficiency) ||
        R.Efficiency<0. || R.Efficiency>1.) return {};
    FReceipt Out{R.World,R.A,R.B,A.Revision,B.Revision};
    const bool Reverse=R.SignedM3s<0.;
    FStore& Source=Reverse ? B : A;
    FStore& Sink=Reverse ? A : B;
    const double RisePerM3=1./Source.AreaM2+1./Sink.AreaM2;
    const double Start=(Source.FloorM-Sink.FloorM)+
        (double(Source.VolumeUL)/1.e9/Source.AreaM2-double(Sink.VolumeUL)/1.e9/Sink.AreaM2)-R.LossM;
    if (!std::isfinite(Start) || !std::isfinite(RisePerM3) || RisePerM3<=0.) return {};
    if (Start<=0.) return Out;
    const std::int64_t Space=std::min(Source.VolumeUL,Sink.CapacityUL-Sink.VolumeUL);
    const double Requested=std::min(std::abs(R.SignedM3s),R.LimitM3s)*R.Seconds;
    const double Bound=std::min(Requested,Start/RisePerM3);
    // Bound before conversion. Round down and leave sub-unit water at source.
    std::int64_t Units=std::int64_t(std::min(double(Space),Bound*1.e9));
    if (Units>0 && double(Units)/1.e9>Bound) --Units;
    if (Units<=0) return Out;
    // MAX is the invalid sentinel. The last valid snapshot must remain
    // readable, and neither participant may commit to an invalid revision.
    if (A.Revision==UINT64_MAX-1 || B.Revision==UINT64_MAX-1) return {};
    Out.SignedUL=Reverse ? -Units : Units;
    Out.SignedM3=double(Out.SignedUL)/1.e9;
    Out.SignedM3s=Out.SignedM3/R.Seconds;
    // Mean head over the accepted volume integrates both changing levels.
    Out.NetHeadM=Start-.5*std::abs(Out.SignedM3)*RisePerM3;
    Out.AvailableJ=9806.65*Out.NetHeadM*std::abs(Out.SignedM3)*R.Efficiency;
    if (!std::isfinite(Out.AvailableJ) || !std::isfinite(Out.SignedM3s)) return {};
    Source.VolumeUL-=Units;
    Sink.VolumeUL+=Units;
    Out.RevisionA=++A.Revision;
    Out.RevisionB=++B.Revision;
    return Out;
}
}
