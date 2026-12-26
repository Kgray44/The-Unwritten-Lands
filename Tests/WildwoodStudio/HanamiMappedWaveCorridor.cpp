#include "../../Source/UnwrittenLands/WildwoodStudio/StudioMappedWaveCorridor.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include <cassert>
#include <cstdio>
namespace W=WildwoodStudio;
namespace M=W::MappedWaveCorridor;
int main(){
 for(auto Seed:{UINT64_C(0x48414e414d493031),UINT64_C(0x48414e414d493032)})for(bool Valley:{false,true}){
  W::TerrainRecipe T;T.Seed=Seed;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
  W::TerrainField Historic;assert(Historic.Build(T));T.ContinuousDryValley=Valley;
  W::TerrainField Field;assert(Field.Build(T));const auto& L=Field.GetRosewaterLayout();
  W::AdaptiveMesh Mesh;W::AdaptivePlan MP;W::PhysicalGroundRelief::Stats Macro;W::ForestHummocks::Stats SignedGround;
  assert(W::BuildStudioAdaptive(Field,Mesh,MP,W::StudioAdaptiveTriangleBudget,&Macro,nullptr,nullptr,&SignedGround,Valley?&Historic:nullptr));
  const auto Q=[&](double X,double Y){const auto V=Mesh.Query(X,Y);return M::Surface{V.Valid,V.Wet,V.Channel,V.HeightM,V.WaterM,V.DepthM,V.NZ};};
  const auto P=M::Find(L.LakeCenter.X,L.LakeCenter.Y,L.Stage,Q);
  std::printf("HANAMI_MAPPED_WAVE_CORRIDOR seed=%llx valley=%d found=%d\n",static_cast<unsigned long long>(Seed),int(Valley),int(bool(P)));std::fflush(stdout);
  assert(P&&P->Valid&&P->WetCells>=36&&M::Dry(Q(P->Eye.X,P->Eye.Y)));
  for(const auto& S:P->WetStations)assert(M::Wet(Q(S.X,S.Y),L.Stage));
  std::printf("HANAMI_MAPPED_WAVE_SITE seed=%llx valley=%d origin=%.6f,%.6f center=%.6f,%.6f eye=%.6f,%.6f,%.6f stage=%.6f wet_cells=%u sight_m=%.6f actual_native=0\n",static_cast<unsigned long long>(Seed),int(Valley),P->OriginX,P->OriginY,P->Center.X,P->Center.Y,P->Eye.X,P->Eye.Y,P->Eye.Z,L.Stage,P->WetCells,P->SightDistance);
 }
}
