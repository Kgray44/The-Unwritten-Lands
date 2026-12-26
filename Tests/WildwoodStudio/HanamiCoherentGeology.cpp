#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <cstdio>
#include <set>
namespace W=WildwoodStudio;namespace A=W::ForestArt;
int main(){
 const auto steep=[](double X,double){const double G=.80,N=std::sqrt(1.+G*G);return A::Site{true,40.+G*X,0.,-G/N,0.,1./N,G,.5,.8,.2,.3,.9,40.,false,false};};
 const auto wet=[&](double X,double Y){auto H=steep(X,Y);H.Wet=true;H.WaterDepthM=.05;return H;};
 constexpr auto Seed=0x48414e414d493031ull;
 unsigned Eligible=0,Total=0;
 for(int Y=-48;Y<48;++Y)for(int X=-48;X<48;++X){
   const auto H=steep(double(X),double(Y));const bool Got=A::CoherentCliffPatch(steep,H,X,Y,Seed);
   assert(Got==A::CoherentCliffPatch(steep,H,X,Y,Seed));assert(!A::CoherentCliffPatch(wet,H,X,Y,Seed));
   auto Shallow=H;Shallow.Slope=.50;assert(!A::CoherentCliffPatch(steep,Shallow,X,Y,Seed));
   ++Total;Eligible+=unsigned(Got);}
 assert(Eligible>0&&Eligible*10<Total);
 W::TerrainRecipe R;R.Seed=Seed;R.Version=W::RosewaterTerrainVersion;R.HalfExtentM=256.;R.ReliefM=84.;R.MicroReliefM=.42;R.FineReliefM=.055;
 W::TerrainField Old,Field;assert(Old.Build(R));R.ContinuousDryValley=true;assert(Field.Build(R));
 W::AdaptiveMesh Mesh;W::AdaptivePlan Plan;W::PhysicalGroundRelief::Stats Relief;W::ForestHummocks::Stats Hummocks;
 assert(W::BuildStudioAdaptive(Field,Mesh,Plan,W::StudioAdaptiveTriangleBudget,&Relief,nullptr,nullptr,&Hummocks,&Old));
 const auto Sample=[&](double X,double Y){const auto Q=Mesh.Query(X,Y);A::Site H;if(!Q.Valid)return H;H.Valid=true;H.HeightM=Q.HeightM;H.WaterDepthM=Q.DepthM;H.Wet=Q.Wet;H.Channel=Q.Channel;H.NormalX=Q.NX;H.NormalY=Q.NY;H.NormalZ=Q.NZ;H.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;H.Moisture=Q.Moisture;H.Exposure=Q.Exposure;H.CanopyPotential=Q.Canopy;H.FernPotential=Q.Fern;H.RockPotential=Q.Rock;H.DrainageDistanceM=Q.DrainageM;return H;};
 auto Before=NativeGroundReadbackFixture();PopulateCC0ActualBounds(Before);Before.SpatialLayers=true;Before.GeologicalLayers=true;
 auto After=Before;After.HanamiCoherentGeology=true;
 unsigned OldCliff=0,NewCliff=0,OldRock=0,NewRock=0,Tiles=0;
 std::set<std::uint64_t> Seen;
 for(int Y=-10;Y<=-4;++Y)for(int X=-3;X<=2;++X){
   const auto A0=A::PlanTile(Seed,X,Y,Sample,A::NoExtraClearance{},&Before,false,true,true);
   const auto A1=A::PlanTile(Seed,X,Y,Sample,A::NoExtraClearance{},&After,false,true,true);
   const auto A2=A::PlanTile(Seed,X,Y,Sample,A::NoExtraClearance{},&After,false,true,true);
   assert(A1.Items==A2.Items);++Tiles;
   std::set<std::uint64_t> OldMature,NewMature;
   for(const auto& P:A0.Items){if(A::Mature(P.Kind))OldMature.insert(P.Id);OldCliff+=unsigned(P.Kind==A::Role::Cliff);OldRock+=unsigned(P.Group==A::Assembly::Bedrock);}
   for(const auto& P:A1.Items){
      if(A::Mature(P.Kind))NewMature.insert(P.Id);
      if(P.Group==A::Assembly::Bedrock){++NewRock;const auto S=Sample(P.X,P.Y);assert(A::Owns(P,X,Y)&&Seen.insert(P.Id).second&&S.Valid&&!S.Wet&&!S.Channel&&S.WaterDepthM<=.001&&P.Interaction==A::Contact::Obstacle&&A::FittedLong(P)&&std::abs(P.Z+P.EmbedM-S.HeightM)<1.e-7);}
      if(P.Kind==A::Role::Cliff){++NewCliff;assert(P.Group==A::Assembly::Bedrock&&A::CoherentCliffPatch(Sample,Sample(P.X,P.Y),P.X,P.Y,Seed));}
   }
   assert(OldMature==NewMature);
 }
 std::printf("HANAMI_COHERENT_GEOLOGY actual_adaptive_tiles=%u old_cliff=%u new_cliff=%u old_rock=%u new_rock=%u synthetic_exposed_patch=%u/%u same_physical_mesh=1 native=0\n",Tiles,OldCliff,NewCliff,OldRock,NewRock,Eligible,Total);
 assert(OldCliff>0&&NewCliff*3<OldCliff&&NewRock>0&&OldRock>0);
}
