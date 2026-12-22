#pragma once
#include "Assembly.h"
#include <span>
namespace Kestrel
{
// Host resolves the canonical item history head and measured/inspected
// condition using Quartermaster's eventual integrated history authority.
// This is only a read-only per-component projection, not a duplicate store.
struct PartObservation{std::uint64_t Item=0,History=0;double Condition=0;bool Known=false;};
enum class InspectionStatus:std::uint8_t{Ready,OverLimit,Unknown,Denied,Invalid};
struct PartInspection{
    std::uint64_t Item=0,History=0;
    PartRole Role=PartRole::LeftSpar;
    bool Known=false;
    double Condition=0,ForceMargin=0,BendMargin=0;
};
struct RigInspection{
    InspectionStatus Status=InspectionStatus::Invalid;
    std::array<PartInspection,6> Parts{};
};
// A conservative game balance policy: condition scales in-game rated load.
// Not an engineering certification of real materials, joints or airframes.
// Actual owner chooses the applied limits and whether to permit deployment.
inline RigInspection InspectRig(const Assembly& A,std::span<const PartObservation> Facts,double LoadN,bool Authorized)
{
    if(!Authorized){RigInspection P;P.Status=InspectionStatus::Denied;return P;}
    const auto D=Derive(A);
    if(!D.Valid||Facts.size()!=A.Parts.size()||!std::isfinite(LoadN)||LoadN<=0||LoadN>1e6)return {};
    RigInspection Out;Out.Status=InspectionStatus::Ready;
    bool Unknown=false,Over=false;
    for(std::size_t I=0;I<A.Parts.size();++I){
        const auto& P=A.Parts[I];const PartObservation* F=nullptr;
        for(const auto& Candidate:Facts)if(Candidate.Item==P.Id){if(F)return {};F=&Candidate;}
        if(!F||!F->History||!std::isfinite(F->Condition)||F->Condition<0||F->Condition>1)return {};
        for(std::size_t J=0;J<I;++J)if(Out.Parts[J].History==F->History)return {};
        auto& Item=Out.Parts[I];Item={P.Id,F->History,P.Role,F->Known,F->Known?F->Condition:0,0,0};
        if(!F->Known){Unknown=true;continue;}
        Item.ForceMargin=P.RatedN*F->Condition/LoadN;
        const bool Spar=P.Role==PartRole::LeftSpar||P.Role==PartRole::RightSpar;
        Item.BendMargin=Spar?P.RatedMomentNm*F->Condition/(LoadN*D.R.SpanM/8.):0;
        if(Item.ForceMargin<1||(Spar&&Item.BendMargin<1))Over=true;
    }
    Out.Status=Over?InspectionStatus::OverLimit:Unknown?InspectionStatus::Unknown:InspectionStatus::Ready;
    return Out;
}
}
