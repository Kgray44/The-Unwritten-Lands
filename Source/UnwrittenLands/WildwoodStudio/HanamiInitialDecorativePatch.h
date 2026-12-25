#pragma once
#include "HanamiThe8PopulationAdmission.h"
#include "../Verdant/Zephyr/HanamiGroundDeposit.h"
#include <set>

namespace WildwoodStudio::HanamiThe8Ground
{
// Future existing GroundLife initial-stock owner only. No new stock pool,
// timer, player-contact owner or renderer registration from this planner.
// Exact private source geometry and native receipt are supplied by the owner.
inline constexpr unsigned DecorativeCarpetBudget=37,DecorativeCloverBudget=32;
struct InitialCarpetInput
{
    std::uint64_t Patch=0;unsigned FirstReserveOrdinal=0;
    std::vector<CarpetPoint> ActualComponentPoints; // exact approved native source footprint and actual physical support
};
struct InitialCarpetProposal
{
    CarpetClaim Claim{};std::vector<AcceptedPetal> InitialStock; // only existing finite reserve IDs
};
struct InitialCarpetPlan
{
    std::vector<InitialCarpetProposal> Patches;
    std::vector<std::uint64_t> ReservedIds; // not a committed exclusion until actual owner installs complete groups
};
inline std::uint64_t InitialReserveId(std::uint64_t tree,unsigned ordinal)
{
    if(!tree||ordinal>=Verdant::Zephyr::HanamiGround::InitialSeasonReserve)return 0;
    // Exact existing initial-deposit ID recipe. No new cohort or identity namespace.
    return WildwoodStudio::Mix64(tree^WildwoodStudio::Mix64(0x48414e414d49ull+ordinal));
}
template<class Query> InitialCarpetPlan PrepareInitialCarpets(const SourceAdmission& a,
    const Verdant::Zephyr::HanamiGround::Crown& crown,int TX,int TY,bool InitialOwnerNotYetCommitted,
    const std::vector<std::uint64_t>& ExistingOrDisturbedIds,const std::vector<InitialCarpetInput>& proposals,Query ActualHabitat)
{
    InitialCarpetPlan out;
    // Variant7 in native source roster -> carpet C (index2), exact count/shape/contact not inferred from components.
    if(!InitialOwnerNotYetCommitted||!crown.Tree||!crown.ActualRegistered||!a.Carpet(2)||a.IndependentlyCountedPetals[2]!=29||
       proposals.empty()||proposals.size()>DecorativeCarpetBudget||ExistingOrDisturbedIds.size()>Verdant::Zephyr::HanamiGround::InitialSeasonReserve)return out;
    const auto Bounds=Verdant::Zephyr::HanamiGround::SignedTileM;
    std::set<std::uint64_t> ids(ExistingOrDisturbedIds.begin(),ExistingOrDisturbedIds.end()),patches;
    if(ids.size()!=ExistingOrDisturbedIds.size()||ids.contains(0))return {};
    for(const auto& input:proposals){
        if(!input.Patch||!patches.insert(input.Patch).second||input.ActualComponentPoints.size()!=29||input.FirstReserveOrdinal>Verdant::Zephyr::HanamiGround::InitialSeasonReserve-29)return {};
        InitialCarpetProposal item;
        for(unsigned i=0;i<29;++i){const auto& point=input.ActualComponentPoints[i];
            if(!point.ActualTerrainSupport||!point.ActualClearance||!std::isfinite(point.X+point.Y+point.Z)||std::floor(point.X/Bounds)!=TX||std::floor(point.Y/Bounds)!=TY||std::hypot(point.X-crown.X,point.Y-crown.Y)<.55||std::hypot(point.X-crown.X,point.Y-crown.Y)>7.)return {};
            const auto h=ActualHabitat(point.X,point.Y);
            // Fallen petals occupy damp sheltered local ground, not a grass-density rule.
            if(!h.Valid||!h.ActualSeat||h.Wet||h.Channel||h.WaterM>.001||h.Slope>.24||h.Moisture<.18||h.Moisture>.94||h.Rock>.6||h.HanamiStrength<.25||h.Light<.1||h.Light>.92)return {};
            const auto id=InitialReserveId(crown.Tree,input.FirstReserveOrdinal+i);if(!id||!ids.insert(id).second)return {};
            // Reject ambiguous coincident component positions between proposals;
            // original within-source geometry is left untouched and separately proven.
            for(const auto& prior:out.Patches)for(const auto& old:prior.InitialStock)if(std::hypot(point.X-old.X,point.Y-old.Y)<.0065-1.e-8)return {};
            item.InitialStock.push_back({id,crown.Tree,point.X,point.Y,point.Z,true,true,false});out.ReservedIds.push_back(id);
        }
        item.Claim=ClaimExactCarpet(crown.Tree,input.Patch,2,a,item.InitialStock,input.ActualComponentPoints,{});
        if(item.Claim.ExistingTokens.size()!=29)return {};out.Patches.push_back(std::move(item));
    }
    if(out.ReservedIds.size()>Verdant::Zephyr::HanamiGround::TileVisualCap)return {};
    std::sort(out.ReservedIds.begin(),out.ReservedIds.end());return out;
}
// Low living clover is not grass or petals, and occupies only independently
// cleared native dry ecotone. No canonical accepted role is replaced here.
struct CloverSite {double X=0.,Y=0.,Z=0.,Yaw=0.;bool AllActualRootSupports=false,ActualCanonicalClearance=false;};
struct CloverChoice {std::uint64_t Id=0,Source=0;CloverSite Site;};
template<class Query> std::vector<CloverChoice> PrepareCloverEdge(const SourceAdmission& a,std::uint64_t seed,const std::vector<CloverSite>& sites,Query ActualHabitat)
{
    if(!a.Rooted(3)||!seed||sites.empty()||sites.size()>DecorativeCloverBudget)return {};
    std::vector<CloverChoice> out;
    for(unsigned i=0;i<sites.size();++i){const auto& p=sites[i];if(!p.AllActualRootSupports||!p.ActualCanonicalClearance||!std::isfinite(p.X+p.Y+p.Z+p.Yaw))return {};
        const auto h=ActualHabitat(p.X,p.Y);
        if(!h.Valid||!h.ActualSeat||h.Wet||h.Channel||h.WaterM>.001||h.Slope>.28||h.Light<.18||h.Light>.64||h.Moisture<.22||h.Moisture>.88||h.Rock>.48||h.HanamiStrength<.25||h.Patch<.30)return {};
        for(const auto& prior:out)if(std::hypot(prior.Site.X-p.X,prior.Site.Y-p.Y)<.075-1.e-8)return {};
        const auto id=Hash(seed^Hash(0x434c4f564552ull+i));if(!id||std::any_of(out.begin(),out.end(),[&](const auto& q){return q.Id==id;}))return {};
        out.push_back({id,a.RootedPlantIdentity[3],p});
    }
    return out;
}
}
