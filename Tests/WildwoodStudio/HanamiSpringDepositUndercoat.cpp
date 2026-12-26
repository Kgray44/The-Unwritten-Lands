#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiSpringDepositUndercoat.h"
#include <cassert>
#include <cstdio>
namespace C=Verdant::Zephyr::HanamiGround::SpringCarpet;
namespace U=C::DepositUndercoat;
namespace B=Verdant::Zephyr::HanamiGround::Bloom;
struct Site{
 bool Valid=true,Wet=false,Channel=false;double HeightM=0.,WaterDepthM=0.,Slope=.05,NormalZ=.99,NormalX=0.,NormalY=0.,RockPotential=.10,Moisture=.60,Exposure=.25,CanopyPotential=.8;
 struct Habitat{bool Active=true;double HanamiFloor=.8;} Biome;
};
int main(){
 const auto clear=[](double,double){return true;};const auto dry=[](double,double){return Site{};};B::CoverField empty({},{});
 std::vector<C::GroupToken> accepted;std::uint64_t id=1;
 for(int y=0;y<14;++y)for(int x=0;x<20;++x)accepted.push_back({id++,unsigned((x+y)%3),-16.+6.+x*.105,8.+y*.105,0.});
 const auto mask=U::Build(-1,0,accepted,dry,clear,empty);assert(mask&&mask->AcceptedGroups==280&&mask->Strong>100&&mask->WeightedAreaM2>1.);
 auto repeat=accepted;std::reverse(repeat.begin(),repeat.end());const auto again=U::Build(-1,0,repeat,dry,clear,empty);assert(again&&again->Pixels==mask->Pixels);
 assert(unsigned(std::count_if(mask->Pixels.begin(),mask->Pixels.end(),[](auto p){return p>0;}))==mask->Positive);
 assert(U::Build(-1,0,{},dry,clear,empty)->Positive==0);
 auto duplicate=accepted;duplicate.push_back(accepted[0]);assert(!U::Build(-1,0,duplicate,dry,clear,empty));
 const auto wet=[](double x,double){Site s;s.Wet=x<-9.;return s;};
 const auto clipped=U::Build(-1,0,accepted,wet,clear,empty);assert(clipped&&clipped->Positive<mask->Positive);
 for(int y=0;y<U::TilePixels;++y)for(int x=0;x<U::TilePixels;++x){const double px=-16.+(x+.5)*U::PixelM;if(px< -9.)assert(clipped->Pixels[y*U::TilePixels+x]==0);}
 B::CoverField hidden({{-12.,6.,-6.,11.}},{});assert(U::Build(-1,0,accepted,dry,clear,hidden)->Positive==0);
 for(bool ready:{false,true})for(bool physical:{false,true}){
  const auto w=U::Mix(.78,.65,.8,ready,physical);assert(w.Original+w.Deposit==1.);
  assert((ready&&physical)?w.Deposit>.3:w.Deposit==0.);
 }
 assert(U::Mix(.78,0.,1.,true,true).Deposit==0.&&U::Mix(.78,1.,0.,true,true).Deposit==0.);
 std::fprintf(stderr,"SPRING_DEPOSIT_MASK_SOURCE accepted=%u positive=%u strong=%u weighted_m2=%.6f native=0 optical=0\n",mask->AcceptedGroups,mask->Positive,mask->Strong,mask->WeightedAreaM2);
}
