#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRiverSedimentFragments.h"
#include <cassert>
#include <cstdio>
#include <set>
namespace W=WildwoodStudio;
namespace S=WildwoodStudio::RiverSuccession::SedimentFragments;
namespace R=WildwoodStudio::RiverSuccession;
int main(){
 W::AdaptiveMesh M;std::vector<W::AdaptiveIntent> Intents(16);const auto Plan=W::MakeAdaptivePlan(4,Intents,32);
 assert(Plan.Valid()&&M.Build(Plan,[](double,double,W::AdaptiveVertex& V){V.HeightM=0.f;V.WaterM=-8.f;V.DrainageM=20.f;V.Rock=.1f;return true;}));
 const auto Base=M.Indices().size();W::AdaptiveMesh::MicroStats Stats;
 assert(M.RefineDrySourceMicro(123,[](const auto&,const auto&,const auto&,const auto&,double,double,double){return std::pair<double,double>{.015,1.};},Stats)&&Stats.Refined>0);
 const auto& I=M.Indices();const auto& V=M.Vertices();const auto& A=M.CellFaceOffsets();const auto& B=M.CellExtraFaceOffsets();
 assert(A.front()==0&&A.back()==Base&&B.front()==Base&&B.back()==I.size()&&B.size()==A.size()&&I.size()==Base+6*Stats.Refined);
 std::vector<unsigned> Hit(I.size()/3,0);std::set<std::pair<unsigned,unsigned>> BaseEdges;
 for(std::size_t C=0;C+1<A.size();++C)for(unsigned Pass=0;Pass<2;++Pass){const auto& Q=Pass?B:A;for(std::size_t K=Q[C];K<Q[C+1];K+=3){++Hit[K/3];if(!Pass)for(unsigned J=0;J<3;++J){auto X=I[K+J],Y=I[K+(J+1)%3];if(X>Y)std::swap(X,Y);BaseEdges.emplace(X,Y);}}}
 assert(std::all_of(Hit.begin(),Hit.end(),[](unsigned N){return N==1;}));
 unsigned ExactOnlyExtra=0;
 // Each new internal sibling edge absent in base ranges must appear at its
 // exact asymmetric line-crossing parameter, not just a midpoint.
 for(std::size_t K=Base;K<I.size();K+=3)for(unsigned J=0;J<3;++J){
  auto IA=I[K+J],IB=I[K+(J+1)%3];if(IA>IB)std::swap(IA,IB);
  if(BaseEdges.contains({IA,IB}))continue;
  const double AX=M.X(V[IA]),AY=M.Y(V[IA]),BX=M.X(V[IB]),BY=M.Y(V[IB]),DX=BX-AX,DY=BY-AY,L=std::hypot(DX,DY);
  assert(L>0.);const double X=.5*(AX+BX),Y=.5*(AY+BY),NX=-DY/L,NY=DX/L;
  const R::ThinSheetAxis Start{X-.031*NX,Y-.031*NY,0.},End{X+.079*NX,Y+.079*NY,0.};
  if(std::min(Start.X,End.X)<=-M.HalfExtent()||std::min(Start.Y,End.Y)<=-M.HalfExtent()||std::max(Start.X,End.X)>=M.HalfExtent()||std::max(Start.Y,End.Y)>=M.HalfExtent())continue;
  bool Exact=false;assert(S::VisitTerrainEdge(M,Start,End,[&](double PX,double PY,double){if(std::hypot(PX-X,PY-Y)<1.e-9)Exact=true;return true;}));
  assert(Exact);++ExactOnlyExtra;
 }
 assert(ExactOnlyExtra>0);
 std::printf("ALL_FINAL_FACE_CLOSURE synthetic_refined=%zu all_faces=%zu appended_only_edge_crossings=%u\n",Stats.Refined,Hit.size(),ExactOnlyExtra);
}
