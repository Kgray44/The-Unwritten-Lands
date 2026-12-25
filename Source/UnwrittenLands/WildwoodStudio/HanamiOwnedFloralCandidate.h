#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace Unwritten::Hanami::OwnedFloral
{
// A catalogue of investigation lanes, not a runtime placement table. Reference
// bounds on a procedural assembly can differ markedly from assembled bounds.
enum class Family : std::uint8_t { Yoshino, BeachRose, WoodAnemone, Dandelion, Lavender, Heather, Medlar, RowanMature, RowanSapling };
enum class Habit : std::uint8_t { CherryCanopy, CherryCompact, PinkEdgeShrub, WhiteWoodlandHerb, SunnyHerb, DryEdgeHerb, AcidEdgeShrub, CompanionTree };
enum class Gate : std::uint8_t { NativeReadback, HardClosureRepair, ExistingMatureOwner };
struct Candidate { Family Identity; Habit IntendedHabit; char VariantFirst,VariantLast; Gate Next; bool CherryLineage; };
inline constexpr std::array<Candidate,10> Catalog{{
    {Family::Yoshino,Habit::CherryCanopy,'A','A',Gate::ExistingMatureOwner,true},
    {Family::Yoshino,Habit::CherryCompact,'B','D',Gate::NativeReadback,true},
    {Family::BeachRose,Habit::PinkEdgeShrub,'A','D',Gate::NativeReadback,false},
    {Family::WoodAnemone,Habit::WhiteWoodlandHerb,'A','D',Gate::HardClosureRepair,false},
    {Family::Dandelion,Habit::SunnyHerb,'A','R',Gate::NativeReadback,false},
    {Family::Lavender,Habit::DryEdgeHerb,'A','H',Gate::NativeReadback,false},
    {Family::Heather,Habit::AcidEdgeShrub,'A','F',Gate::HardClosureRepair,false},
    {Family::Medlar,Habit::CompanionTree,'A','D',Gate::NativeReadback,false},
    {Family::RowanMature,Habit::CompanionTree,'A','G',Gate::HardClosureRepair,false},
    {Family::RowanSapling,Habit::CompanionTree,'A','D',Gate::NativeReadback,false}
}};
inline const Candidate* Find(Family F,char Variant)
{
    for(const auto& C:Catalog)if(C.Identity==F&&Variant>=C.VariantFirst&&Variant<=C.VariantLast)return &C;
    return nullptr;
}
struct NativeProof
{
    std::uint64_t AssetId=0;
    double WidthM=0,DepthM=0,HeightM=0;
    bool ExactOwnedBytes=false,HardClosure=false,AssembledBounds=false,ActualBranchRig=false,
         ActualRootSeat=false,ActualCollisionEnvelope=false,ActualWindRaster=false,ActualMaterialRaster=false,
         ActualHabit=false,ActualBlossomAppearance=false,ActualGrowthStage=false;
};
inline bool ReviewComplete(const Candidate& C,const NativeProof& P)
{
    // No new mature-Yoshino owner. Existing owner is authoritative. A compact
    // silhouette cannot be advertised as a young tree merely because it is short.
    return C.Next!=Gate::ExistingMatureOwner && P.AssetId && P.ExactOwnedBytes && P.HardClosure &&
           P.AssembledBounds && P.ActualBranchRig && P.ActualRootSeat && P.ActualCollisionEnvelope &&
           P.ActualWindRaster && P.ActualMaterialRaster && P.ActualHabit && P.ActualBlossomAppearance &&
           (!C.CherryLineage||P.ActualGrowthStage) && std::isfinite(P.WidthM) && P.WidthM>0. &&
           std::isfinite(P.DepthM) && P.DepthM>0. && std::isfinite(P.HeightM) && P.HeightM>0.;
}
struct Habitat
{
    bool Valid=false,Dry=false,ExistingSeatReserved=false,ActualClearance=false;
    double Canopy=0.,Moisture=0.,Exposure=0.,Stone=0.,Slope=0.;
};
inline bool HabitatReview(const Candidate& C,const Habitat& H)
{
    if(!H.Valid||!H.Dry||!H.ExistingSeatReserved||!H.ActualClearance||
       !std::isfinite(H.Canopy+H.Moisture+H.Exposure+H.Stone+H.Slope)||
       H.Canopy<0.||H.Canopy>1.||H.Moisture<0.||H.Moisture>1.||H.Exposure<0.||H.Exposure>1.||
       H.Stone<0.||H.Stone>1.||H.Slope<0.||H.Slope>.6)return false;
    // Review-only habitat ranges; calibrated actual population adoption remains
    // the shared biome owner's decision. No random placement stream, scaling,
    // harvest type, pigment replacement, flower stage or wetland mutation.
    switch(C.IntendedHabit){
    case Habit::CherryCanopy: return false;
    case Habit::CherryCompact:return H.Canopy<.68&&H.Moisture>.18&&H.Stone<.55;
    case Habit::PinkEdgeShrub:return H.Canopy<.48&&H.Exposure>.48&&H.Moisture<.75&&H.Stone<.55;
    case Habit::WhiteWoodlandHerb:return H.Canopy>.35&&H.Canopy<.88&&H.Moisture>.36&&H.Stone<.45;
    case Habit::SunnyHerb:return H.Canopy<.42&&H.Exposure>.48&&H.Stone<.55;
    case Habit::DryEdgeHerb:return H.Canopy<.32&&H.Exposure>.62&&H.Moisture<.44&&H.Stone<.55;
    case Habit::AcidEdgeShrub:return false; // no measured substrate chemistry
    case Habit::CompanionTree:return H.Stone<.55&&H.Canopy<.65&&H.Moisture>.20;
    }
    return false;
}
}
