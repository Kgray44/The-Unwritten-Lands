#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiCrownFallFloor.h"
#include <cassert>
#include <cstdio>
namespace S=Verdant::Zephyr::HanamiGround::SpringCarpet;
namespace U=S::DepositUndercoat;
namespace C=U::CrownFall;
namespace G=Verdant::Zephyr::HanamiGround;
struct Soil{
 bool Valid=true,Wet=false,Channel=false;
 double HeightM=0.,WaterDepthM=0.,Slope=.05,NormalZ=.99,NormalX=0.,NormalY=0.,RockPotential=.10,Moisture=.60,Exposure=.25,CanopyPotential=.8,DrainageDistanceM=3.;
 struct Habitat{bool Active=true;double HanamiFloor=.8;} Biome;
};
int main(){
 const auto dry=[](double,double){return Soil{};};const auto clear=[](double,double){return true;};G::Bloom::CoverField cover({},{});
 std::vector<G::Crown> roots{{1,3.,3.,true},{2,7.,7.,true},{3,12.,12.,true},{4,12.,4.,true}};
 const auto prior=S::Build(0,0,roots,dry,clear,cover),next=S::Build(0,0,roots,dry,clear,cover,true);
 assert(!prior.Groups.empty()&&prior.Backup.empty()&&!next.Backup.empty()&&next.Backup.size()<=S::BackfillAttemptCap);
 assert(prior.Groups.size()==next.Groups.size());
 for(std::size_t i=0;i<prior.Groups.size();++i)assert(prior.Groups[i].Id==next.Groups[i].Id);
 for(const auto& b:next.Backup)for(const auto& p:next.Groups)assert(b.Id!=p.Id&&std::hypot(b.X-p.X,b.Y-p.Y)>=S::MinCentreM);
 struct Accepted{std::vector<S::GroupToken> Groups;unsigned Triangles=0,Rejected=0,Skipped=0;};
 const auto prepare=[](const S::Plan& p){
   Accepted a;unsigned Attempt=0;const auto use=[&](const auto& list){
     for(const auto& g:list){if(!S::CanAdmitSeat(unsigned(a.Groups.size()),a.Triangles,g.Variant)){++a.Skipped;continue;}
       // Deterministic synthetic rejection witness, NOT native physics.
       if((Attempt++%4)==0){++a.Rejected;continue;}a.Groups.push_back(g);a.Triangles+=S::NativeTriangles[g.Variant];
     }};
   use(p.Groups);use(p.Backup);return a;
 };
 const auto A=prepare(prior),B=prepare(next);
 assert(B.Groups.size()>A.Groups.size()&&B.Groups.size()<=S::GroupCap&&B.Triangles<=S::TriangleCap);
 assert(B.Groups.size()+B.Skipped+B.Rejected==next.Groups.size()+next.Backup.size());
 std::vector<C::CrownFootprint> crowns{{1,7.,7.,6.84,6.925,0.,7.,7.,true}};
 const auto flat=C::Build(0,0,{},crowns,dry,clear,cover);
 const auto trace=C::Build(0,0,{},crowns,dry,clear,cover,true);
 const auto actual=C::Build(0,0,B.Groups,crowns,dry,clear,cover,true);
 assert(flat&&trace&&actual&&trace->PhysicalMantle&&actual->PhysicalMantle);
 assert(flat->CrownStrong>0&&trace->CrownStrong==0&&trace->Strong==0&&trace->CrownWeightedAreaM2<flat->CrownWeightedAreaM2*.15);
 assert(actual->AcceptedGroups==B.Groups.size()&&actual->Strong>0&&actual->CrownStrong==0);
 for(int y=0;y<U::TilePixels;++y)for(int x=0;x<U::TilePixels;++x)if(actual->Pixels[y*U::TilePixels+x]>=128){
  const double X=(x+.5)*U::PixelM,Y=(y+.5)*U::PixelM;
  assert(std::any_of(B.Groups.begin(),B.Groups.end(),[&](const auto& g){return std::hypot(X-g.X,Y-g.Y)<U::PhysicalKernelRadiusM;}));
 }
 const auto wet=[](double x,double){Soil h;h.Wet=x<8.;return h;};
 const auto clipped=C::Build(0,0,B.Groups,crowns,wet,clear,cover,true);assert(clipped);
 for(int y=0;y<U::TilePixels;++y)for(int x=0;x<64;++x)assert(clipped->Pixels[y*U::TilePixels+x]==0);
 std::printf("PHYSICAL_PETAL_MANTLE_PURE primary=%zu backup=%zu prior_accepted=%zu backfill_accepted=%zu prior_strong=%u trace_strong=%u supported_strong=%u triangles=%u same_caps=1 synthetic_seat_rejection=1 native=0 optical=0\n",next.Groups.size(),next.Backup.size(),A.Groups.size(),B.Groups.size(),flat->Strong,trace->Strong,actual->Strong,B.Triangles);
}
