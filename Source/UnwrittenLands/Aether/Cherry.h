#pragma once
#include "../Artisan/MarkedTree.h"
#include "../Quartermaster/FieldStack.h"

namespace Aether {
// v1 accepts a complete detached staff-sized member only. A larger log
// needs an owner cut receipt and cannot be shrunk into this socket.
struct CherryDelivery {
    Artisan::TreeSurvey tree;
    Artisan::HarvestProposal preview;
    Artisan::FallEvidence access;
    Artisan::SettledEvidence settled;
    std::uint64_t stockRevision=0;
    bool cherry=false,reachable=false;
    Artisan::HarvestProposal verifySettlement(std::uint64_t world,std::uint64_t revision)const{
        using namespace Artisan;
        if(!cherry||!reachable||!world||world!=tree.World||revision!=stockRevision||
           settled.NewId!=103||tree.Member<=900||!settled.SettledSupport)return {};
        auto current=PreviewHarvest(tree,preview.Order,access);
        if(current.Status!=HarvestStatus::Ready||current!=preview)return {};
        auto result=AcceptFall(tree,preview.Order,current,settled);
        if(result.Status!=HarvestStatus::Ready||result.TrunkDry+result.TrunkWater!=720||
           tree.Stations[tree.Count-1].AtMm-preview.Order.CutHeightMm-preview.Order.KerfMm!=1400)return {};
        return result;
    }
};
}
