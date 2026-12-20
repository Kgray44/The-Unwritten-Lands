#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "TrunkPoseUE.h"
#include "../Relics/TrialHostUE.h"

namespace Verdant::Zephyr::TrunkAir
{
// Separate physical-only control for V6 65400f72. Never substitute this
// for a failed fitted community. Core passes its current approved Pair,
// including the registered standing spruce, rights and terrain receipt.
inline std::optional<Borrow> ReadBody(AIsland& island,const Relics::World& w,
    const Relics::Canopy& trees,const Relics::Bodies::FTrial& trial,
    const Relics::Survivor::Pair* current)
{
    namespace B=Relics::Bodies;
    static const bool enabled=Verdant::Wildwood::ReviewLayer(TEXT("ZephyrTrunkAir")) &&
        Verdant::Wildwood::ReviewLayer(TEXT("ZephyrBoleOnly"));
    if (!enabled || !IsInGameThread() || !B::Trial3303::Selected ||
        island.GetNetMode()!=NM_Standalone || !trial.Requested || !trial.Sites ||
        !trial.OwnerId.IsValid() || trial.OwnerId!=island.WorldId ||
        !trial.Ticket || !current || trial.Ticket!=current->Generation ||
        !island.GetActorScale3D().Equals(FVector::OneVector,.0001)) return {};
    const auto& packet=*trial.Sites;
    const auto& host=trial.Host;
    if (!trial.Storm || current!=&*trial.Storm) return {};
    const bool pine=trial.PineStudy();
    const auto& event=current->Fallen;
    if (host.HostIsland.Get()!=&island || host.Generation!=trial.Ticket ||
        host.Receipt!=Receipt || packet.Frame.Expected!=Receipt ||
        packet.Token>=trial.Ticket || packet.Frame.Snapshot!=trees.Snapshot() ||
        event.Id!=(pine ? Relics::Survivor::SpruceLog : Event) || event.Code!=Relics::Uprooted || !event.RootPit ||
        current->Standing.Id!=event.Neighbour || current->Standing.Id!=(pine ? 876185976927ull : 876186304598ull) ||
        current->Standing.Form!=(pine ? 101 : 102) || !Relics::Current(w,trees,packet.Token,event)) return {};
    const auto& pose=event.Bed.Pose;
    const FTransform local=B::Local(pose);
    unsigned found=0;
    for (const auto& group:host.Groups)
    for (int32 i=0;i<int32(group.Items.size());++i)
    {
        const auto& item=group.Items[i];
        if (item.Event!=event.Id) continue;
        auto* c=group.Component.Get();
        FTransform actual;
        if (++found!=1 || item.Pose!=pose || item.Form!=Relics::Uprooted ||
            !c || c->GetOwner()!=&island || !c->IsRegistered() || !c->IsVisible() ||
            !c->GetStaticMesh() || c->GetAttachParent()!=island.GetRootComponent() ||
            !c->GetRelativeTransform().Equals(FTransform::Identity,.0001) ||
            !c->GetInstanceTransform(i,actual) || !actual.Equals(local,.01)) return {};
    }
    if (found!=1) return {};
    return Detail::FromPose(island,trees,event,pine);
}
}
#endif
