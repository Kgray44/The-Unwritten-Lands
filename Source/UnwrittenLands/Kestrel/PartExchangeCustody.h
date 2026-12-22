#pragma once
#include "AssemblyEdit.h"
#include <span>
namespace Kestrel
{
struct ComponentHistoryRef{
    std::uint64_t Item=0,History=0;
    bool operator==(const ComponentHistoryRef&)const=default;
};
struct ComponentExchangeEvidence{
    std::uint64_t World=0,Rig=0,AssemblyRevision=0,Sequence=0,Receipt=0;
    PartRole Role=PartRole::LeftSpar;
    ComponentHistoryRef InstalledBefore{},IncomingBefore{},ReturnedAfter{},InstalledAfter{};
    bool OwnerVerified=false;
};
struct BoundExchange{
    EditResult Status=EditResult::Invalid;
    Assembly Next{};
    std::array<ComponentExchangeEvidence,6> Custody{};
    std::size_t Count=0;
};
// Read-only bind of a valid assembly proposal to the canonical, owner-verified
// physical item exchange. The host must resolve and validate the actual
// removal/installation events and commit both materials and assembly revision
// atomically. This contract does not issue a second history identity.
inline BoundExchange BindAssemblyExchange(const Assembly& A,const AssemblyEdit& E,EditAccess Access,
    std::span<const ComponentExchangeEvidence> Custody)
{
    const auto Refuse=[&](EditResult R){BoundExchange P;P.Status=R;P.Next=A;return P;};
    const auto Proposed=PlanAssemblyEdit(A,E,Access);
    if(Proposed.Status!=EditResult::Ready)return Refuse(Proposed.Status);
    if(Custody.size()!=E.Count)return Refuse(EditResult::Invalid);
    BoundExchange P;P.Next=Proposed.Next;P.Count=E.Count;
    std::array<std::uint64_t,24> AllHistory{};std::size_t N=0;
    for(std::size_t I=0;I<E.Count;++I){
        const ComponentExchangeEvidence* F=nullptr;
        for(const auto& C:Custody)if(C.InstalledBefore.Item==Proposed.Removed[I]){if(F)return Refuse(EditResult::Invalid);F=&C;}
        if(!F||!F->OwnerVerified||!F->Receipt)return Refuse(EditResult::Denied);
        if(F->World!=E.World||F->Rig!=E.RigId||F->AssemblyRevision!=E.Revision||F->Sequence!=E.Sequence)return Refuse(EditResult::Stale);
        if(F->Role!=E.Replacements[I].Replacement.Role||F->IncomingBefore.Item!=Proposed.Installed[I]||
           F->ReturnedAfter.Item!=Proposed.Removed[I]||F->InstalledAfter.Item!=Proposed.Installed[I])
            return Refuse(EditResult::Invalid);
        for(const auto Ref:{F->InstalledBefore,F->IncomingBefore,F->ReturnedAfter,F->InstalledAfter}){
            if(!Ref.Item||!Ref.History||std::find(AllHistory.begin(),AllHistory.begin()+N,Ref.History)!=AllHistory.begin()+N)
                return Refuse(EditResult::Invalid);
            AllHistory[N++]=Ref.History;
        }
        P.Custody[I]=*F;
    }
    P.Status=EditResult::Ready;return P;
}
}
