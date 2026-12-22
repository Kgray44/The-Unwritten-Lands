#pragma once
#include "CraftDelivery.h"
#include "../Quartermaster/TransformationHistory.h"
namespace Artisan
{
template<class PhysicalPlan>
struct HistoricalPhysicalPlan{
    bool Ready=false;
    PhysicalPlan Physical{};
    Quartermaster::TransformationHistoryPlan History{};
};
// The native transaction owner receives physical outputs, consumed claim,
// and provenance together. A failed bind returns no candidate to commit.
// Source and destination identities come from the actual measured physical
// transform, not a second standalone recipe or synthetic stack.
template<class PhysicalPlan>
HistoricalPhysicalPlan<PhysicalPlan> BindPhysicalCraftHistory(const PhysicalPlan& Physical,
    const Quartermaster::PackGraph& Before,const Quartermaster::ItemHistory& Source,
    const Quartermaster::TransformationHistoryOrder& Event,
    std::span<const Quartermaster::OutputHistorySpec> Outputs,bool Authorized,bool FreshIds)
{
    using namespace Quartermaster;
    if(Physical.Status!=CutStatus::Ready||!ValidClaims(Physical.Claims)||
       Physical.Claims.World!=Before.World||Physical.Claims.Last.Step!=ClaimStep::Consume)return {};
    bool Consumed=false;
    for(const auto& C:Physical.Claims.Entries)
        if(C.Id==Physical.Claims.Last.Id&&C.Project==Physical.Claims.Last.Project&&
           C.Piece==Source.Item&&C.Status==ClaimStatus::Consumed)Consumed=true;
    if(!Consumed)return {};
    const auto History=BindTransformationHistory(Before,Physical.Graph,Physical.Transform,Source,Event,Outputs,Authorized,FreshIds);
    if(!History.Ready)return {};
    return {true,Physical,History};
}
}
