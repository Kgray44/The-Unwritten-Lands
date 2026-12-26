#pragma once
#include "HanamiTerrainGeomorphology.h"
namespace WildwoodStudio::HanamiHumanLandforms {
namespace G=HanamiTerrainGeomorphology;
// A dry-ground curvature enhancement of the *actual prior* macro surface.
// No camera-relative mesh, new noise, water modification or material displacement.
// The source coordinates are the previously actual native, full width dry
// field route of this specific mapped seed. The new human relief must not
// change that existing physical corridor (not an artificially leveled path).
inline constexpr std::uint64_t FrozenFieldSeed=UINT64_C(0x48414e414d493031);
inline constexpr G::XY FrozenFieldOpen{30.963747530,98.519214984};
inline constexpr double FrozenFieldDX=-.9238795325112867,FrozenFieldDY=-.3826834323650898;
inline constexpr G::XY FrozenFieldStart{FrozenFieldOpen.X-16.*FrozenFieldDX,FrozenFieldOpen.Y-16.*FrozenFieldDY};
inline double FrozenFieldFade(double x,double y){
 return WildwoodStudio::Smooth(8.,12.,G::Distance({x,y},FrozenFieldStart,FrozenFieldOpen));
}
struct Cell {double Delta=0.;bool Eligible=false;};
struct Design {
 G::RouteProtection Route;
 bool PreserveFrozenField=false;
 double Pitch=2.;int Lo=0,Hi=0,Side=0;
 std::vector<Cell> Cells;
 std::size_t Forest=0,Open=0;
 double operator()(double x,double y)const{return Route(x,y)*(PreserveFrozenField?FrozenFieldFade(x,y):1.);}
 double GradeCeiling(double x,double y)const{return Route.GradeCeiling(x,y);}
 const Cell& At(int x,int y)const{return Cells[std::size_t(y-Lo)*std::size_t(Side)+std::size_t(x-Lo)];}
 double HumanScaleDisplacement(double x,double y,double)const{
   const auto ix=int(std::floor(x/Pitch)),iy=int(std::floor(y/Pitch));
   if(ix<Lo||iy<Lo||ix>=Hi||iy>=Hi)return 0.;
   const double u=x/Pitch-ix,v=y/Pitch-iy;
   return std::lerp(std::lerp(At(ix,iy).Delta,At(ix+1,iy).Delta,u),std::lerp(At(ix,iy+1).Delta,At(ix+1,iy+1).Delta,u),v);
 }
};
inline bool Dry(const AdaptiveQuery& q){
 return q.Valid&&!q.Wet&&!q.Channel&&q.NZ>0.&&q.DrainageM>=12.&&q.HeightM-q.WaterM>=1.&&std::hypot(q.NX,q.NY)/q.NZ<=.44&&q.Rock<.62;
}
inline Design Prepare(const AdaptiveMesh& mesh,const G::RouteProtection& route,std::uint64_t seed=0){
 Design D;D.Route=route;D.PreserveFrozenField=seed==FrozenFieldSeed;D.Lo=int(std::floor(-mesh.HalfExtent()/D.Pitch));D.Hi=int(std::ceil(mesh.HalfExtent()/D.Pitch));
 D.Side=D.Hi-D.Lo+1;D.Cells.resize(std::size_t(D.Side)*std::size_t(D.Side));
 if(!route.Valid)return D;
 for(int j=D.Lo;j<=D.Hi;++j)for(int i=D.Lo;i<=D.Hi;++i){
   const double x=i*D.Pitch,y=j*D.Pitch;const auto q=mesh.Query(x,y);
   if(!Dry(q))continue;
   double residual=0.;bool valid=true;
   // Equal opposite samples cancel any affine plane exactly. On a dry old
   // hillock/hollow, the residual has the sign of that actual source curvature.
   for(double r:{2.,4.}){
      double average=0.;
      for(const auto& uv:std::array<std::array<double,2>,8>{{{{1.,0.}},{{-1.,0.}},{{0.,1.}},{{0.,-1.}},{{.7071067811865475,.7071067811865475}},{{-.7071067811865475,.7071067811865475}},{{.7071067811865475,-.7071067811865475}},{{-.7071067811865475,-.7071067811865475}}}}){
         const auto n=mesh.Query(x+r*uv[0],y+r*uv[1]);if(!Dry(n)){valid=false;break;}average+=double(n.HeightM)/8.;
      }
      if(!valid)break;
      residual+=(r==2.?1.15:.75)*(double(q.HeightM)-average);
   }
   if(!valid)continue;
   const double forest=WildwoodStudio::Smooth(.28,.65,q.Canopy),soil=1.-WildwoodStudio::Smooth(.32,.62,q.Rock);
   // Forest and open dry meadow remain distinct in relief depth; no vegetation changes.
   const double maxRaise=std::lerp(.24,.40,forest),maxCut=std::lerp(.16,.28,forest);
   auto& c=D.Cells[std::size_t(j-D.Lo)*std::size_t(D.Side)+std::size_t(i-D.Lo)];
   c.Eligible=true;c.Delta=std::clamp(residual*soil,-maxCut,maxRaise);
   if(forest>=.5)++D.Forest;else ++D.Open;
 }
 return D;
}
// Locks output to dry center *and* old source neighborhood; the shared exact
// face-gradient solver additionally disallows changes to all protected wet faces.
inline bool Apply(AdaptiveMesh& mesh,std::uint64_t seed,const Design& design,G::Stats& stats){
 return design.Route.Valid&&design.Forest>0&&design.Open>0&&G::Apply(mesh,seed,design,stats);
}
}
