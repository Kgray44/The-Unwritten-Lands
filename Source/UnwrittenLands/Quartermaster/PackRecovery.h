#pragma once
#include "PackGraph.h"
#include <span>

namespace Quartermaster
{
// Last committed support persists even when its physical pose becomes invalid.
// Core resolves the local recovery region, distance and actual clearance;
// a valid pack is not a free teleport or remotely accessible destination.
struct RecoverySupport
{
    std::uint64_t Support=0,Region=0;
    std::int64_t DistanceMm=0;
    bool HostQualified=false;
};
struct RecoveryRequest
{
    std::uint64_t World=0,Revision=0,Item=0,LastSupport=0,Region=0;
    std::int64_t MaxDistanceMm=0;
    bool ConfirmedInvalidPose=false,Authorized=false;
};
enum class RecoveryResult : std::uint8_t {Proposed,NotNeeded,NoSafeSupport,Denied,Stale,Invalid};
struct RecoveryPlan {RecoveryResult Status=RecoveryResult::Invalid;PackGraph Graph{};std::uint64_t Support=0;};
inline RecoveryPlan RecoverPack(const PackGraph& G,const RecoveryRequest& R,
    std::span<const RecoverySupport> Options)
{
    const auto Refuse=[&](RecoveryResult S){return RecoveryPlan{S,G,0};};
    if(R.World!=G.World||R.Revision!=G.Revision)return Refuse(RecoveryResult::Stale);
    if(!R.Authorized)return Refuse(RecoveryResult::Denied);
    if(!R.ConfirmedInvalidPose)return Refuse(RecoveryResult::NotNeeded);
    if(ValidateGraph(G)!=PackResult::Ready||!R.Region||R.MaxDistanceMm<=0||R.MaxDistanceMm>20000||
        Options.size()>64)return Refuse(RecoveryResult::Invalid);
    const auto Item=FindPack(G,R.Item);
    if(Item==MaxPackNodes||!R.LastSupport||G.Nodes[Item].Parent!=R.LastSupport)
        return Refuse(RecoveryResult::Invalid);
    auto Best=Refuse(RecoveryResult::NoSafeSupport);
    std::int64_t Distance=0;
    for(std::size_t I=0;I<Options.size();++I) {
        const auto& O=Options[I];
        if(!O.Support||!O.Region||O.DistanceMm<0)return Refuse(RecoveryResult::Invalid);
        for(std::size_t J=0;J<I;++J)if(Options[J].Support==O.Support)return Refuse(RecoveryResult::Invalid);
        if(!O.HostQualified||O.Region!=R.Region||O.DistanceMm>R.MaxDistanceMm||O.Support==R.LastSupport)continue;
        const auto Move=MovePack(G,{R.World,R.Revision,R.Item,O.Support,true,true,true});
        if(Move.Status!=PackResult::Ready)continue;
        if(Best.Status!=RecoveryResult::Proposed||O.DistanceMm<Distance||
            (O.DistanceMm==Distance&&O.Support<Best.Support)) {
            Best={RecoveryResult::Proposed,Move.Graph,O.Support};Distance=O.DistanceMm;
        }
    }
    return Best;
}
}
