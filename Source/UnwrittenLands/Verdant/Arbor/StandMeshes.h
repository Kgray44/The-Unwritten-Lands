#pragma once

#include "Stand.h"
#include <string_view>

namespace Verdant::Arbor::Stand
{
// One material section per tier. One masked surface per species. Development
// estimates until a native receipt confirms each row. Padding is local cm.
struct MeshRecord
{
    std::uint32_t Code, Revision;
    const char *Variant, *MeshStem, *MaterialStem, *WindProfile, *Licence;
    double Compliance;
    int MinCm[3], MaxCm[3];
    double ScreenSize[4];
    std::uint32_t Triangles[4];
};

// Reproduce the rows with Tools/Verdant/Arbor/StandTable.py.
inline constexpr MeshRecord Meshes[] = {
    {101,3,"Spire","RedSpruceD","RedSpruceC","CoastSpruceV1","Arbor-A1-Original",
     0.93,{-235,-217,-85},{276,207,1124},{1.0,0.66,0.225,0.072},{21296,6797,2599,460}},
    {102,3,"Gale","RedSpruceD","RedSpruceC","CoastSpruceV1","Arbor-A1-Original",
     0.76,{-172,-282,-85},{368,298,994},{1.0,0.66,0.225,0.072},{21545,6969,2614,428}},
    {103,3,"Break","RedSpruceD","RedSpruceC","CoastSpruceV1","Arbor-A1-Original",
     0.82,{-222,-304,-84},{284,290,864},{1.0,0.66,0.225,0.072},{15812,5224,1882,286}},
    {201,1,"Whip","SugarMaple","SugarMaple","CoastMapleV1","Arbor-A2-Original",
     0.96,{-114,-107,-15},{122,108,220},{1.0,0.42,0.145,0.055},{17253,4283,1607,717}},
    {202,1,"Vault","SugarMaple","SugarMaple","CoastMapleStandV1","Arbor-A2-Original",
     0.68,{-303,-289,-61},{297,319,1195},{1.0,0.42,0.145,0.055},{25314,7308,2594,518}},
    {203,1,"Reach","SugarMaple","SugarMaple","CoastMapleStandV1","Arbor-A2-Original",
     0.78,{-281,-363,-62},{413,297,1015},{1.0,0.42,0.145,0.055},{24742,6272,2244,464}},
    {204,1,"Elder","SugarMaple","SugarMaple","CoastMapleV1","Arbor-A2-Original",
     0.49,{-811,-759,-149},{656,781,1429},{1.0,0.42,0.145,0.055},{22397,6701,2295,421}},
    {205,1,"Windfall","SugarMaple","SugarMaple","RigidWoodV1","Arbor-A2-Original",
     0.0,{-361,-93,-26},{347,138,76},{1.0,0.42,0.145,0.055},{737,481,192,130}},
    {301,1,"Switch","PaperBirch","PaperBirch","CoastBirchV1","Arbor-A3-Original",
     0.98,{-83,-91,-17},{102,94,281},{1.0,0.52,0.18,0.06},{13660,1287,926,508}},
    {302,1,"Lantern","PaperBirch","PaperBirch","CoastBirchV1","Arbor-A3-Original",
     0.74,{-261,-316,-56},{317,293,1411},{1.0,0.52,0.18,0.06},{15350,4827,2145,501}},
    {303,1,"Coppice","PaperBirch","PaperBirch","CoastBirchV1","Arbor-A3-Original",
     0.84,{-345,-329,-47},{342,354,854},{1.0,0.52,0.18,0.06},{16832,5732,2541,673}},
};

constexpr const MeshRecord* MeshFor(std::uint32_t Code)
{
    for (const auto& Row : Meshes)
        if (Row.Code==Code) return &Row;
    return nullptr;
}

constexpr bool Consistent()
{
    for (const auto& Form : Forms)
    {
        const auto* Row=MeshFor(Form.Code);
        if (!Row || !Row->Revision || std::string_view(Row->Variant)!=Form.Variant) return false;
        for (const auto& Other : Forms)
            if (&Other!=&Form && Other.Code==Form.Code) return false;
    }
    for (const auto& Row : Meshes)
        if (!Find(Row.Code) || MeshFor(Row.Code)!=&Row) return false;
    return true;
}
static_assert(Consistent());
}
