#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiCrownFallFloor.h"
#include <cassert>
#include <cstdio>
namespace U=Verdant::Zephyr::HanamiGround::SpringCarpet::DepositUndercoat;
namespace C=U::CrownFall;
namespace B=Verdant::Zephyr::HanamiGround::Bloom;
struct Site {
 bool Valid=true,Wet=false,Channel=false;double HeightM=0.,WaterDepthM=0.,Slope=.05,NormalZ=.99,NormalX=0.,NormalY=0.,RockPotential=.10,Moisture=.60,Exposure=.25,CanopyPotential=.8;
 struct Habitat {bool Active=true;double HanamiFloor=.8;} Biome;
};
int main(){
 // Actual historical forest root XY (ten logged registered Yoshino A) and
 // measured reference native width. Yaw=0 and centre=root are only this
 // analytic source fixture idealization; native path reads true poses/bounds.
 std::vector<C::CrownFootprint> crowns;
 const double X[]={-71.75,-54.25,-43.75,-68.25,-64.75,-57.75,-52.5,-36.75,-38.5,-54.25};
 const double Y[]={-96.25,-103.25,-96.25,-85.75,-92.75,-85.75,-94.5,-92.75,-80.5,-78.75};
 for(unsigned i=0;i<10;++i)crowns.push_back({i+1,X[i],Y[i],6.84,6.925,0.,X[i],Y[i],true});
 const int tile[][2]={{-4,-6},{-4,-7},{-5,-6},{-3,-6},{-4,-5},{-5,-7},{-3,-7},{-5,-5}};
 const auto dry=[](double,double){return Site{};};const auto clear=[](double,double){return true;};B::CoverField empty({},{});
 unsigned elig=0,pos=0,strong=0;double weighted=0.;unsigned nonzero=0;
 for(const auto& t:tile){
  const auto q=C::Build(t[0],t[1],{},crowns,dry,clear,empty);assert(q&&q->AcceptedGroups==0);
  elig+=q->CrownEligible;pos+=q->CrownPositive;strong+=q->CrownStrong;weighted+=q->CrownWeightedAreaM2;nonzero+=q->CrownPositive>0;
 }
 const double ratio=double(pos)/elig;assert(elig>30000&&nonzero>=6&&ratio>.35&&ratio<.65&&strong>5000&&weighted>100.);
 const auto dryMask=C::Build(-4,-6,{},crowns,dry,clear,empty);assert(dryMask&&dryMask->CrownPositive>0);
 auto reversed=crowns;std::reverse(reversed.begin(),reversed.end());const auto same=C::Build(-4,-6,{},reversed,dry,clear,empty);assert(same&&same->Pixels==dryMask->Pixels);
 const auto wet=[](double x,double){Site s;s.Wet=x<-56.;return s;};const auto clipped=C::Build(-4,-6,{},crowns,wet,clear,empty);assert(clipped&&clipped->CrownPositive<dryMask->CrownPositive);
 for(int y=0;y<U::TilePixels;++y)for(int x=0;x<U::TilePixels;++x)if(-64.+(x+.5)*U::PixelM< -56.)assert(clipped->Pixels[y*U::TilePixels+x]==0);
 assert(C::Build(-4,-6,{},crowns,[](double,double){Site s;s.Biome.HanamiFloor=0.;return s;},clear,empty)->Positive==0);
 assert(C::Build(-4,-6,{},crowns,dry,[](double,double){return false;},empty)->Positive==0);
 assert(C::Build(8,8,{},crowns,dry,clear,empty)->Positive==0);
 assert(C::Build(-4,-6,{}, {},dry,clear,empty)->Positive==0);
 crowns[0].ActualNative=false;assert(!C::Build(-4,-6,{},crowns,dry,clear,empty));
 std::fprintf(stderr,"HANAMI_CROWN_FALL_ANALYTIC eligible=%u positive=%u strong=%u ratio=%.6f weighted_m2=%.6f native=0 optical=0\n",elig,pos,strong,ratio,weighted);
}
