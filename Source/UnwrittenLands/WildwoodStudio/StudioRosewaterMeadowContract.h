#pragma once
#include "StudioTerrain.h"
namespace WildwoodStudio::RosewaterMeadowExperiment
{
// Reserved explicit new-world geography recipe, not a Preview02 material bit.
// No existing world/rule/owner is redirected by this pure contract.
enum class Macro:unsigned char {Off,WideMeadow};
struct Request{
    Macro Requested=Macro::Off;
    bool Explicit=false,SeparateDestination=false,NewPhysicalRecipe=false,ReviewedFixture=false;
    bool GroundMeso=false,Hummocks=false,RockShelf=false,ExistingSave=false;
};
inline constexpr Macro Admit(const Request& R){
    return R.Requested==Macro::WideMeadow&&R.Explicit&&R.SeparateDestination&&R.NewPhysicalRecipe&&R.ReviewedFixture&&
        !R.GroundMeso&&!R.Hummocks&&!R.RockShelf&&!R.ExistingSave?Macro::WideMeadow:Macro::Off;
}
inline bool Select(TerrainRecipe& Terrain,const Request& R){
    if(Admit(R)!=Macro::WideMeadow||Terrain.Version!=RosewaterTerrainVersion)return false;
    auto Next=Terrain;Next.Version=RosewaterWideMeadowTerrainVersion;
    if(!Next.Valid())return false;Terrain=Next;return true;
}
}
