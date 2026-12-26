#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedWoodland.h"
#include <cassert>
#include <cstdio>
namespace A=WildwoodStudio::ForestArt;namespace W=WildwoodStudio::HanamiMappedWoodland;
int main(){A::Site P;P.Valid=true;P.NormalZ=.998891;P.Slope=.047143;P.Moisture=.980972;P.DrainageDistanceM=3.52188;P.CanopyPotential=.877;A::Site M=P;M.Biome.Active=true;M.CanopyPotential=.03443;M.Biome.Grass=.62012;M.Biome.Density=.22;M.Biome.Closure=.09;M.Biome.Pioneer=.61;assert(!W::Eligible(P,M));M.CanopyPotential=.65;M.Biome.Closure=.78;M.Biome.Density=.62;M.Biome.YoshinoShare=.4;assert(W::Eligible(P,M));P.Wet=true;assert(!W::Eligible(P,M));W::Count C;C.Add(4.,0.,1.,0.);C.Add(5.,2.,1.,0.);assert(!C.Suitable());C.Add(-5.,0.,1.,0.);assert(C.Suitable());C.Add(50.,0.,1.,0.);assert(C.Mature==3&&C.Forward==2);std::puts("MAPPED_WOODLAND exact anchor mismatch held; actual mapped rule and forward crown count synthetic only");}
