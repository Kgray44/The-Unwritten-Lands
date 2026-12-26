#include "WildwoodStudio/HanamiQualifiedHorizonGrass.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio;
namespace G=HanamiQualifiedHorizonGrass;namespace H=HanamiHorizonEcology;namespace A=ForestArt;
int main(){
 G::QualifiedSource S;S.Variant=0;S.SourceTriangles=68;S.ExactAlphaProjectionM2=.004;
 for(unsigned I=0;I<6;++I){const double X=.005*double(I);G::RootSupport Root{X,0.,0.,(double(I)+.5)/6.,.5,.004,{{X-.001,0.,0.},{X+.001,0.,0.}}};S.ActualRoots.push_back(Root);}
 assert(!G::Valid(S)); // unqualified native candidates never activate
 S.ExactNativeClosure=S.ExactSourceCornerOwner=S.AlphaMeasured=S.NativePivotDecoded=S.ActualOwnerWindVerified=S.NativeMotionVerified=true;
 assert(G::Valid(S)); // synthetic control only; not actual licensed roots or motion
 auto Stock=G::Stock{};assert(G::Spend(Stock,S,{3,136})&&G::Spend(Stock,S,{3,136})&&!G::Spend(Stock,S,{3,136}));assert(Stock.SourceTriangles==136&&Stock.SupportRays==24);
 const auto Flat=[](double,double){A::Site Q;Q.Valid=true;Q.HeightM=1.;Q.Moisture=.65;Q.Exposure=.9;Q.DrainageDistanceM=8.;Q.Biome.Active=true;Q.Biome.Grass=1.;return Q;};
 const auto Light=[](double,double,const A::Site&){return .9;};const auto Clear=[](double,double,double){return true;};
 G::Seat P{1,0,0.,0.,0.,.7};assert(G::SeatSource(S,P,Flat,Light,Clear)&&P.MaxRootResidualM<1.e-8&&P.Z==1.);
 const auto Wet=[&](double X,double Y){auto Q=Flat(X,Y);Q.Wet=true;return Q;};
 assert(!G::SeatSource(S,P,Wet,Light,Clear));
 const auto Shade=[](double,double,const A::Site&){return .2;};assert(!G::SeatSource(S,P,Flat,Shade,Clear));
 std::vector<H::Chunk> C;for(int Y=-12;Y<=12;++Y)for(int X=-12;X<=12;++X)C.push_back({X,Y,A::Key(X,Y,9,1),16,8,0,1.});
 const auto Chosen=G::Select(C,0.,0.,{24,24*68});assert(Chosen.size()==24);
 std::set<unsigned> Bands;for(const auto& Q:Chosen)Bands.insert(Q.Band);assert(Bands.size()==3);
 assert(G::Select(C,0.,0.,{1,67}).empty());
 const auto Moved=G::Select(C,72.,0.,{24,24*68});assert(Moved.size()==24&&Moved.front().Tile.Id!=Chosen.front().Tile.Id);
 std::printf("PASS synthetic fail-closed root-seat and signed multi-distance stock planning: %zu chunks, authored candidate native approval NOT_RUN\n",Chosen.size());
}
