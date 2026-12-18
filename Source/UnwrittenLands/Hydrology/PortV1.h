#pragma once

#include "CoreMinimal.h"

namespace Confluence::PortV1
{
// Two vented, vertical-sided stores on a common elevation datum. Positive
// requests travel A -> B. One integer microlitre is 1e-9 cubic metres.
// Caller serializes one commit per edge, in stable order, on authority.
struct FStore
{
    FGuid World, Id;
    uint64 Revision=0;
    int64 VolumeUL=0, CapacityUL=0;
    double FloorM=0., AreaM2=0.;
};

struct FRequest
{
    FGuid World, A, B;
    uint64 RevisionA=0, RevisionB=0;
    double Seconds=0., SignedM3s=0., LimitM3s=0., LossM=0., Efficiency=0.;
};

struct FReceipt
{
    FGuid World, A, B;
    uint64 RevisionA=0, RevisionB=0; // revisions after the transaction
    int64 SignedUL=0;
    double SignedM3=0., SignedM3s=0., NetHeadM=0., AvailableJ=0.;
};

inline bool Valid(const FStore& Store)
{
    return Store.World.IsValid() && Store.Id.IsValid() && Store.Revision<MAX_uint64 &&
        Store.CapacityUL>0 && Store.CapacityUL<=(int64(1)<<52) &&
        Store.VolumeUL>=0 && Store.VolumeUL<=Store.CapacityUL &&
        FMath::IsFinite(Store.FloorM) && FMath::IsFinite(Store.AreaM2) && Store.AreaM2>0.;
}

// Unset rejects the transaction. A valid zero receipt has no side effects.
// No callbacks, allocation, island mutation, pressure network or pump.
inline TOptional<FReceipt> Commit(FStore& A,FStore& B,const FRequest& R)
{
    if (&A==&B || !Valid(A) || !Valid(B) || A.Id==B.Id ||
        R.World!=A.World || R.World!=B.World || R.A!=A.Id || R.B!=B.Id ||
        R.RevisionA!=A.Revision || R.RevisionB!=B.Revision ||
        !FMath::IsFinite(R.Seconds) || R.Seconds<=0. || R.Seconds>1. ||
        !FMath::IsFinite(R.SignedM3s) || !FMath::IsFinite(R.LimitM3s) || R.LimitM3s<0. ||
        !FMath::IsFinite(R.LossM) || R.LossM<0. || !FMath::IsFinite(R.Efficiency) ||
        R.Efficiency<0. || R.Efficiency>1.) return {};
    FReceipt Out{R.World,R.A,R.B,A.Revision,B.Revision};
    const bool Reverse=R.SignedM3s<0.;
    FStore& Source=Reverse ? B : A;
    FStore& Sink=Reverse ? A : B;
    const double RisePerM3=1./Source.AreaM2+1./Sink.AreaM2;
    const double Start=(Source.FloorM-Sink.FloorM)+
        (double(Source.VolumeUL)/1.e9/Source.AreaM2-double(Sink.VolumeUL)/1.e9/Sink.AreaM2)-R.LossM;
    if (!FMath::IsFinite(Start) || !FMath::IsFinite(RisePerM3) || RisePerM3<=0.) return {};
    if (Start<=0.) return Out;
    const int64 Space=FMath::Min(Source.VolumeUL,Sink.CapacityUL-Sink.VolumeUL);
    const double Requested=FMath::Min(FMath::Abs(R.SignedM3s),R.LimitM3s)*R.Seconds;
    const double Bound=FMath::Min(Requested,Start/RisePerM3);
    // Bound before conversion. Round down and leave sub-unit water at source.
    int64 Units=int64(FMath::Min(double(Space),Bound*1.e9));
    if (Units>0 && double(Units)/1.e9>Bound) --Units;
    if (Units<=0) return Out;
    // MAX is the invalid sentinel. The last valid snapshot must remain
    // readable, and neither participant may commit to an invalid revision.
    if (A.Revision==MAX_uint64-1 || B.Revision==MAX_uint64-1) return {};
    Out.SignedUL=Reverse ? -Units : Units;
    Out.SignedM3=double(Out.SignedUL)/1.e9;
    Out.SignedM3s=Out.SignedM3/R.Seconds;
    // Mean head over the accepted volume integrates both changing levels.
    Out.NetHeadM=Start-.5*FMath::Abs(Out.SignedM3)*RisePerM3;
    Out.AvailableJ=9806.65*Out.NetHeadM*FMath::Abs(Out.SignedM3)*R.Efficiency;
    if (!FMath::IsFinite(Out.AvailableJ) || !FMath::IsFinite(Out.SignedM3s)) return {};
    Source.VolumeUL-=Units;
    Sink.VolumeUL+=Units;
    Out.RevisionA=++A.Revision;
    Out.RevisionB=++B.Revision;
    return Out;
}
}
