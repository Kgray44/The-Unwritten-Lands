#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiFloralHabitat.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Unwritten::Hanami;
int main(int argc,char** argv)
{
    // Explicit synthetic owner fixture tests the rules only, not a real scene.
    TerrainRecipe t;t.HalfExtentM=256.;
    auto sample=[](double x,double y){TerrainSample s;s.Valid=true;s.NormalZ=1.;s.HeightM=10.;s.Slope=.10;s.Moisture=.60;s.Exposure=.4;s.CanopyPotential=.55;s.RockPotential=.3;s.DrainageDistanceM=8.;if(y>10.&&y<22.){s.Wet=true;s.Channel=true;s.WaterDepthM=.4;s.WaterSurfaceM=9.8;}if(x>14.){s.CanopyPotential=.2;s.Exposure=.7;s.HeightM=10.5;}return s;};
    const auto a=Discover(t,sample);assert(a.Found&&!a.NativeTraversal&&!a.LakeQualified&&!a.IslandQualified);
    const auto recipe=AuthorRecipe(t,a);assert(recipe);std::stringstream text;WriteRecipe(text,*recipe);const auto again=Map::Read(text);assert(again&&again->Fingerprint(t)==recipe->Fingerprint(t));
    auto noWater=[&](double x,double y){auto q=sample(x,y);q.Wet=q.Channel=false;q.WaterDepthM=0.;return q;};assert(!Discover(t,noWater).Found);
    auto q=sample(0.,0.);const auto under=Ground(q,.9,2.,.85,true);const auto gap=Ground(q,.1,2.,.1,true);assert(under.Fern>gap.Fern&&under.Moss>gap.Moss&&under.PetalCatch>gap.PetalCatch&&gap.FlowerPatch>under.FlowerPatch);
    assert(Ground(q,.9,2.,.85,false).PetalCatch==0.);assert(Ground(sample(0.,14.),.5,2.,.4,true).WetSurface);
    AssetForm adult{Stage::Mature,41,9.,8.,10.,true,true,true,true,true},young{Stage::Young,42,3.,3.,4.,true,true,true,true,true};
    StandRequest request{17,YoshinoLineage,Stage::Young,.4,true,true,true};assert(Admit(request,adult,young));young.ActualBranchMotion=false;assert(!Admit(request,adult,young));young.ActualBranchMotion=true;young.VariantIdentity=adult.VariantIdentity;assert(!Admit(request,adult,young));
    ShedOpportunity o{17,1,2,3,2,.9,.12,4.,.8,true,true,true,false};const auto grant=PotentialRelease(o);assert(grant.ReleaseId&&grant.Count>0&&grant.Count<=2&&PotentialRelease(o).ReleaseId==grant.ReleaseId);o.AlreadyReleased=true;assert(PotentialRelease(o).Count==0);o.AlreadyReleased=false;o.Wetness=.9;assert(!PotentialRelease(o).Count);
    // Optional source-terrain survey mode. Output is generated existing biome
    // author data, NOT a native world, actual route or cherry asset admission.
    if(argc==2){WildwoodStudio::TerrainField field;TerrainRecipe spec;spec.HalfExtentM=256.;spec.FineReliefM=.055;assert(field.Build(spec));const auto plan=Discover(spec,[&](double x,double y){return field.SampleMesh(x,y,1.);});if(!plan.Found){std::cout<<"HOLD: no source-terrain stream grove\n";return 2;}const auto mapped=AuthorRecipe(spec,plan);assert(mapped);std::ofstream out(argv[1]);assert(out);WriteRecipe(out,*mapped);std::cout<<"Source terrain candidate, not actual native route: approach "<<plan.Approach.X<<','<<plan.Approach.Y<<" grove "<<plan.Grove.X<<','<<plan.Grove.Y<<" bank "<<plan.Bank.X<<','<<plan.Bank.Y<<" water "<<plan.WetReach.X<<','<<plan.WetReach.Y<<" meadow "<<plan.MeadowFound<<'\n';}
}
