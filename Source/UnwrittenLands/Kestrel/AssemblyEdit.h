#pragma once
#include "Assembly.h"
#include "Snapshot.h"
namespace Kestrel
{
struct PartReplacement{std::uint64_t OldId=0;Part Replacement{};};
struct AssemblyEdit
{
    std::uint64_t World=0,RigId=0,Revision=0,Sequence=0;
    std::array<PartReplacement,6> Replacements{};
    std::size_t Count=0;
};
struct EditAccess{bool Authorized=false,Folded=false,AtBench=false,OwnsParts=false;};
enum class EditResult:std::uint8_t{Ready,Stale,Denied,Invalid,Incompatible};
struct EditPlan{
    EditResult Status=EditResult::Invalid;Assembly Next{};
    std::array<std::uint64_t,6> Removed{},Installed{};
};
// No resource grant. Core checks actual custody for every replacement and
// must atomically exchange exactly the returned identities and revision.
// Stale retries never write; the host's durable command receipt owns replay.
inline EditPlan PlanAssemblyEdit(const Assembly& A,const AssemblyEdit& E,EditAccess Access)
{
    const auto Refuse=[&](EditResult R){EditPlan P;P.Status=R;P.Next=A;return P;};
    if(E.World!=A.World||E.RigId!=A.Id||E.Revision!=A.Revision)return Refuse(EditResult::Stale);
    if(!Access.Authorized||!Access.Folded||!Access.AtBench||!Access.OwnsParts)return Refuse(EditResult::Denied);
    if(!Derive(A).Valid||!E.Sequence||!E.Count||E.Count>E.Replacements.size()||
       A.Revision==std::numeric_limits<std::uint64_t>::max())return Refuse(EditResult::Invalid);
    EditPlan P;P.Next=A;
    for(std::size_t I=0;I<E.Count;++I){
        const auto& Change=E.Replacements[I];
        const auto& N=Change.Replacement;
        std::size_t Slot=A.Parts.size();
        for(std::size_t J=0;J<A.Parts.size();++J){
            if(A.Parts[J].Id==N.Id)return Refuse(EditResult::Invalid);
            if(A.Parts[J].Id==Change.OldId)Slot=J;
        }
        if(Slot==A.Parts.size()||!N.Id||N.Id==A.Id||A.Parts[Slot].Role!=N.Role)
            return Refuse(EditResult::Invalid);
        for(std::size_t J=0;J<I;++J)
            if(P.Removed[J]==Change.OldId||P.Installed[J]==N.Id)return Refuse(EditResult::Invalid);
        P.Removed[I]=Change.OldId;P.Installed[I]=N.Id;P.Next.Parts[Slot]=N;
    }
    ++P.Next.Revision;
    if(!Derive(P.Next).Valid)return Refuse(EditResult::Incompatible);
    P.Status=EditResult::Ready;return P;
}
// Versioned 64-bit word format; Core owns little-endian byte encoding,
// authentication and monotonic revision. Invalid input leaves Out unchanged.
using AssemblyPacket=std::array<std::uint64_t,144>;
inline AssemblyPacket EncodeAssembly(const Assembly& A)
{
    if(!Derive(A).Valid)return {};
    AssemblyPacket P{};std::size_t I=0;
    const auto Put=[&](std::uint64_t X){P[I++]=X;};
    const auto D=[&](double X){Put(std::bit_cast<std::uint64_t>(X));};
    const auto V=[&](Vec X){D(X.x);D(X.y);D(X.z);};
    Put(0x3141544b);Put(A.World);Put(A.Id);Put(A.Revision);
    D(A.PilotKg);D(A.PayloadKg);D(A.Efficiency);D(A.OpenSeconds);
    V(A.PilotM);V(A.PayloadM);
    Put(A.Curve.Count);Put(A.Curve.TotalDrag);D(A.Curve.StallRad);
    for(std::size_t J=0;J<A.Curve.Points.size();++J){
        const auto C=J<A.Curve.Count?A.Curve.Points[J]:Coefficient{};
        D(C.AlphaRad);D(C.CL);D(C.CD);
    }
    for(const auto& C:A.Parts){
        Put(C.Id);Put(static_cast<unsigned>(C.Role));D(C.Kg);D(C.SpanM);D(C.AreaM2);
        D(C.RatedN);D(C.RatedMomentNm);V(C.CenterM);V(C.InertiaKgM2);
    }
    if(I!=P.size()-1)return {};
    P.back()=SnapshotChecksum({P.data(),P.size()-1});return P;
}
inline bool DecodeAssembly(const AssemblyPacket& P,std::uint64_t World,std::uint64_t RigId,std::uint64_t Revision,Assembly& Out)
{
    if(!World||!RigId||!Revision||P[0]!=0x3141544b||P[1]!=World||P[2]!=RigId||P[3]!=Revision||
       P.back()!=SnapshotChecksum({P.data(),P.size()-1}))return false;
    Assembly A;A.World=World;A.Id=RigId;A.Revision=Revision;
    std::size_t I=4;
    const auto D=[&](){return std::bit_cast<double>(P[I++]);};
    const auto V=[&](){return Vec{D(),D(),D()};};
    A.PilotKg=D();A.PayloadKg=D();A.Efficiency=D();A.OpenSeconds=D();A.PilotM=V();A.PayloadM=V();
    const auto Count=P[I++],Drag=P[I++];
    if(Count>A.Curve.Points.size()||Drag>1)return false;
    A.Curve.Count=static_cast<std::size_t>(Count);A.Curve.TotalDrag=Drag!=0;A.Curve.StallRad=D();
    for(std::size_t J=0;J<A.Curve.Points.size();++J){
        auto& C=A.Curve.Points[J];C={D(),D(),D()};
        if(J>=Count&&C!=Coefficient{})return false;
    }
    for(auto& C:A.Parts){
        C.Id=P[I++];const auto Role=P[I++];if(Role>static_cast<unsigned>(PartRole::Harness))return false;
        C.Role=static_cast<PartRole>(Role);C.Kg=D();C.SpanM=D();C.AreaM2=D();C.RatedN=D();
        C.RatedMomentNm=D();C.CenterM=V();C.InertiaKgM2=V();
    }
    if(I!=P.size()-1||!Derive(A).Valid)return false;
    Out=A;return true;
}
}
