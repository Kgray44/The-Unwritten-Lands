#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include <cassert>
using namespace Unwritten::Hanami;
int main()
{
    TerrainRecipe T;T.HalfExtentM=256.;RegionAnchors A;
    A.First.Approach={-28.,0.,10.};A.First.Grove={-12.,0.,10.};A.First.Bank={2.,0.,10.};A.First.WetReach={6.,0.,9.8};
    A.First.Meadow={-12.,20.,11.};A.First.Found=A.First.MeadowFound=true;
    A.IslandCrown={30.,30.,10.};A.Ridge={-38.,60.,15.};A.OutletBank={40.,-25.,10.};
    A.ActualIslandDry=A.ActualRidgeDry=A.ActualOutletDry=true;
    const auto DrySample=[](double,double){TerrainSample Q;Q.Valid=true;Q.NormalZ=1.;Q.HeightM=10.;Q.Slope=.10;Q.Moisture=.6;Q.Exposure=.4;Q.CanopyPotential=.5;Q.RockPotential=.3;Q.DrainageDistanceM=8.;return Q;};
    const auto B=AuthorRosewaterMap(T,A,DrySample);assert(B&&B->Name=="rosewater-hollow"&&B->Size==7&&B->Fingerprint(T));
    std::stringstream Txt;WriteRecipe(Txt,*B);const auto Round=Map::Read(Txt);assert(Round&&Round->Fingerprint(T)==B->Fingerprint(T));
    const auto Wet=[&](double X,double Y){auto Q=DrySample(X,Y);if(X==A.IslandCrown.X&&Y==A.IslandCrown.Y){Q.Wet=true;Q.Pond=true;Q.WaterDepthM=.5;}return Q;};
    assert(!AuthorRosewaterMap(T,A,Wet));A.ActualIslandDry=false;const auto C=AuthorRosewaterMap(T,A,Wet);assert(C&&C->Size==6&&C->Fingerprint(T)!=B->Fingerprint(T));
}
