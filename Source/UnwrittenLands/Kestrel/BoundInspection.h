#pragma once
#include "Inspection.h"
namespace Kestrel
{
struct InstalledPartView{
    PartRole Role=PartRole::LeftSpar;
    PartObservation Observation{};
};
struct InstalledRigView{
    std::uint64_t World=0,Rig=0,AssemblyRevision=0,CustodyRevision=0;
    std::array<InstalledPartView,6> Parts{};
};
enum class BoundInspectionStatus:std::uint8_t{Ready,Stale,Denied,Invalid};
struct BoundInspection{BoundInspectionStatus Status=BoundInspectionStatus::Invalid;RigInspection Inspection{};};
// Read-only, stable ownership boundary: both the assembly and material
// custody revision must describe the same committed rig. Condition is never
// inferred from a history ID; its observation comes from the inventory owner.
inline BoundInspection InspectInstalledRig(const Assembly& A,const InstalledRigView& V,
    std::uint64_t ExpectedCustodyRevision,double LoadN,bool Authorized)
{
    if(!Authorized)return {BoundInspectionStatus::Denied,{}};
    if(V.World!=A.World||V.Rig!=A.Id||V.AssemblyRevision!=A.Revision||
       V.CustodyRevision!=ExpectedCustodyRevision)return {BoundInspectionStatus::Stale,{}};
    if(!ExpectedCustodyRevision||!Derive(A).Valid)return {};
    std::array<PartObservation,6> Facts{};
    for(std::size_t I=0;I<A.Parts.size();++I){
        const auto& Part=A.Parts[I];const InstalledPartView* Match=nullptr;
        for(const auto& F:V.Parts)if(F.Role==Part.Role){if(Match)return {};Match=&F;}
        if(!Match||Match->Observation.Item!=Part.Id)return {};
        Facts[I]=Match->Observation;
    }
    const auto Inspection=InspectRig(A,Facts,LoadN,true);
    if(Inspection.Status==InspectionStatus::Invalid||Inspection.Status==InspectionStatus::Denied)return {};
    return {BoundInspectionStatus::Ready,Inspection};
}
}
