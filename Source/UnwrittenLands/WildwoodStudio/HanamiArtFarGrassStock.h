#pragma once
#include "HanamiWildGrassPlan.h"
namespace WildwoodStudio::HanamiArtFarGrass {
namespace W=HanamiWildGrass;namespace A=W::A;
// Only residual stock of the existing shared physical/triangle limits.
// Far never reserves resources required for the primary ring.
inline constexpr unsigned MaxChunks=32,MaxAttemptedPerFocus=96;
inline constexpr W::Budget MaxFar{384,8192,250000,2400000},PerTile{12,420,12000,150000};
inline constexpr double CullStartM=120.,CullEndM=145.;
struct Key{int X=0,Y=0;};
inline unsigned Distance(Key L,Key R){return unsigned(std::max(std::abs(L.X-R.X),std::abs(L.Y-R.Y)));}
inline bool Primary(Key K,Key Focus,Key Ahead){return Distance(K,Focus)<=2||Distance(K,Ahead)<=1;}
inline bool Far(Key K,Key Focus,Key Ahead,double X,double Y){
 return K.X>=-16&&K.X<16&&K.Y>=-16&&K.Y<16&&!Primary(K,Focus,Ahead)&&Distance(K,Focus)<=7&&std::hypot((K.X+.5)*16.-X,(K.Y+.5)*16.-Y)<=CullEndM;
}
inline W::Budget Residual(W::Budget All,W::Budget AlreadyFar,unsigned CombinedUnitCap){
 if(All.Units>CombinedUnitCap||All.Roots>W::MaxRoots||All.Fallback>W::MaxFallback||All.Source>W::MaxSource||AlreadyFar.Units>MaxFar.Units||AlreadyFar.Roots>MaxFar.Roots||AlreadyFar.Fallback>MaxFar.Fallback||AlreadyFar.Source>MaxFar.Source)return {};
 return {std::min({PerTile.Units,CombinedUnitCap-All.Units,MaxFar.Units-AlreadyFar.Units}),std::min({PerTile.Roots,W::MaxRoots-All.Roots,MaxFar.Roots-AlreadyFar.Roots}),std::min({PerTile.Fallback,W::MaxFallback-All.Fallback,MaxFar.Fallback-AlreadyFar.Fallback}),std::min({PerTile.Source,W::MaxSource-All.Source,MaxFar.Source-AlreadyFar.Source})};
}
inline bool BlocksPrimary(W::Budget All,W::Budget AlreadyFar,W::Budget Demand,unsigned UnitCap){
 const auto Blocks=[](unsigned Used,unsigned FarUsed,unsigned Limit,unsigned Need){return Used>Limit||FarUsed>Used||std::min(Limit-Used,Need)<std::min(Limit-(Used-FarUsed),Need);};
 return Blocks(All.Units,AlreadyFar.Units,UnitCap,Demand.Units)||Blocks(All.Roots,AlreadyFar.Roots,W::MaxRoots,Demand.Roots)||Blocks(All.Fallback,AlreadyFar.Fallback,W::MaxFallback,Demand.Fallback)||Blocks(All.Source,AlreadyFar.Source,W::MaxSource,Demand.Source);
}
// Camera-yaw independent signed world candidate order. Interleave octants
// and distance bands so the first affordable field is not a single hillside.
inline std::vector<Key> Order(Key Focus,Key Ahead,double X,double Y,std::uint64_t Seed){
 struct Row{Key K;double D;std::uint64_t Id;};
 std::array<std::vector<Row>,24> Bands;
 for(int Y0=-7;Y0<=7;++Y0)for(int X0=-7;X0<=7;++X0){
  const Key K{Focus.X+X0,Focus.Y+Y0};if(!Far(K,Focus,Ahead,X,Y))continue;
  const double DX=(K.X+.5)*16.-X,DY=(K.Y+.5)*16.-Y,D=std::hypot(DX,DY);
  const unsigned Sector=unsigned(std::min(7.,std::floor((std::atan2(DY,DX)+A::Pi)/(2.*A::Pi)*8.))),Band=D<80.?0u:D<112.?1u:2u;
  Bands[Band*8+Sector].push_back({K,D,A::Key(K.X,K.Y,Seed,0x51fa420ull)});
 }
 for(auto& B:Bands)std::sort(B.begin(),B.end(),[](const Row& L,const Row& R){return L.D!=R.D?L.D<R.D:L.Id<R.Id;});
 std::vector<Key> Out;for(unsigned I=0;I<MaxAttemptedPerFocus&&Out.size()<MaxAttemptedPerFocus;++I)for(const auto& B:Bands)if(I<B.size()&&Out.size()<MaxAttemptedPerFocus)Out.push_back(B[I].K);
 return Out;
}
}
