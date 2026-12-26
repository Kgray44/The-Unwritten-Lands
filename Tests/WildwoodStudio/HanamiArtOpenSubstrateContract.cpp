#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiArtOpenSubstrate.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio;
int main(){
 using HanamiTerrainSubstrate::Site;
 Site Open{true,true,.71,.10,.96,.24,4.,.12,.62,.20};
 assert(HanamiArtOpenSubstrate::Meadow(Open)>.9);
 Site Wet=Open;Wet.Dry=false;assert(HanamiArtOpenSubstrate::Meadow(Wet)==0.);
 Site Shade=Open;Shade.Canopy=.85;assert(HanamiArtOpenSubstrate::Meadow(Shade)==0.);
 Site Cliff=Open;Cliff.Slope=1.2;Cliff.NormalZ=.50;assert(HanamiArtOpenSubstrate::Meadow(Cliff)==0.);
 Site Stone=Open;Stone.Rock=.85;assert(HanamiArtOpenSubstrate::Meadow(Stone)==0.);
 Site Dry=Open;Dry.Moisture=.08;assert(HanamiArtOpenSubstrate::Meadow(Dry)==0.);
 Site Untyped=Open;Untyped.Mapped=false;assert(HanamiArtOpenSubstrate::Meadow(Untyped)==0.);
 Site Margin=Open;Margin.DrainageM=.8;assert(HanamiArtOpenSubstrate::Meadow(Margin)>.2&&HanamiArtOpenSubstrate::Meadow(Margin)<.8);
 std::puts("PORTABLE_ART_OPEN_SUBSTRATE_PHYSICAL_ROLE_CONTRACT_NO_NATIVE_OR_OPTICAL");
}
