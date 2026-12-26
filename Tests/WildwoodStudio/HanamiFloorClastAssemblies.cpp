#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiFloorClastAssemblies.h"
#include <cstdio>
#include <cstdlib>
namespace A=WildwoodStudio::ForestArt;namespace C=WildwoodStudio::HanamiFloorClastAssemblies;
static void Check(bool ok,const char* msg){if(!ok){std::fprintf(stderr,"FAIL %s\n",msg);std::exit(1);}}
int main(){
 // Native091d admitted exact real scanned bounds, NOT a native render cost;
 // intentionally synthetic 4k LOD0 price tests bounded pure planner only.
 const std::vector<C::Source> sources={
 {A::Role::Root,0,{1.73936,.82606,.14437},4000},{A::Role::Root,1,{1.62891,.99281,.14806},4000},
 {A::Role::Moss,0,{2.23763,3.36880,1.47270},4000},{A::Role::Moss,1,{2.65538,3.26372,1.26199},4000},
 {A::Role::Moss,2,{2.10858,2.07959,1.09969},4000},{A::Role::Moss,3,{2.12763,1.96474,1.76832},4000},
 {A::Role::Moss,4,{1.81732,2.99866,1.20545},4000},{A::Role::Moss,5,{2.12598,2.75730,1.26185},4000},{A::Role::Stone,0,{3.20147,1.65414,1.33862},4000}};
 std::vector<A::Placement> crowns;for(unsigned i=0;i<4;++i){A::Placement P;P.Id=i+1;P.Kind=A::Role::Yoshino;P.X=3.+8.*double(i%2);P.Y=3.+8.*double(i/2);P.HeelRadiusM=.45;P.Interaction=A::Contact::Trunk;crowns.push_back(P);}
 const auto dry=[](double x,double y){A::Site h;h.Valid=true;h.HeightM=.03*x+.02*y;h.NormalX=-.02998;h.NormalY=-.01999;h.NormalZ=.99935;h.Slope=.036;h.Moisture=.65;h.CanopyPotential=.75;h.RockPotential=.17;h.DrainageDistanceM=18.;h.Biome.Active=true;h.Biome.HanamiFloor=.7;return h;};
 const auto wet=[&](double x,double y){auto h=dry(x,y);h.Wet=true;h.WaterDepthM=.2;return h;};const auto clear=[](const auto& p){return p.X>1.5;};const auto block=[](const auto&){return false;};
 const auto plan=C::Build(0,0,0x48414e414d493031ull,dry,clear,sources,{},crowns),repeat=C::Build(0,0,0x48414e414d493031ull,dry,clear,sources,{},crowns);
 Check(plan.Groups>=2&&plan.Children.size()>=4&&plan.Children.size()<=C::MaxChildren&&plan.Triangles<=C::MaxLod0&&repeat.Children.size()==plan.Children.size(),"authentic source geometry planned in multiple real parent clusters");
 unsigned roots=0,clasts=0;for(std::size_t i=0;i<plan.Children.size();++i){const auto& x=plan.Children[i];Check(x.Pose==repeat.Children[i].Pose&&x.Crest>=.035&&x.Crest<=.115&&x.Pose.Interaction==A::Contact::None&&x.Pose.ParentId>0&&x.Pose.ParentId<=4,"deterministic actual source size/pose crest and no new collision claim");roots+=x.Pose.Kind==A::Role::Root;clasts+=x.Pose.Kind!=A::Role::Root;}
 Check(roots&&clasts&&C::Build(0,0,7,wet,clear,sources,{},crowns).Children.empty()&&C::Build(0,0,7,dry,block,sources,{},crowns).Children.empty()&&C::Build(0,0,7,dry,clear,sources,{},{}).Children.empty(),"root/clast mix, wet/route/no-parent negatives");
 std::printf("FLOOR_CLAST_SOURCE_DIMENSIONS eligible=%u groups=%u children=%zu roots=%u clasts=%u budget=%u actual_native_cost=0 synthetic_terrain=1 native=0 optical=0\n",plan.Eligible,plan.Groups,plan.Children.size(),roots,clasts,plan.Triangles);
}
