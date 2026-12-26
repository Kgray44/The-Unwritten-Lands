#include "YoungGrowthPalette.h"
#include <cassert>
#include <cstdio>
namespace A=WildwoodStudio::ForestArt;namespace Y=WildwoodStudio::YoungGrowthPalette;
int main(){
 A::TilePlan p;p.X=0;p.Y=0;A::Placement tree;tree.Id=1;tree.Kind=A::Role::Aspen;tree.Interaction=A::Contact::Trunk;tree.X=2.;tree.Y=2.;tree.HeelRadiusM=.6;p.Items.push_back(tree);
 auto a=tree;a.Id=2;a.AssemblyId=2;a.X=10.;a.Y=10.;a.Kind=A::Role::AspenYoung;a.Group=A::Assembly::Midstory;p.Items.push_back(a);
 const auto before=p.Items;std::vector<Y::Profile> profiles;
 for(unsigned i=0;i<5;++i){Y::Profile f{static_cast<Y::Family>(i),0,100+i,200+i,{1.2,1.1,1.7},.08,.02,.01,Y::Proof::MetadataOnly};profiles.push_back(f);}
 auto site=[](double,double){A::Site s;s.Valid=true;s.NormalZ=1.;s.Moisture=.65;s.Exposure=.5;s.CanopyPotential=.5;s.DrainageDistanceM=6.;return s;};
 auto light=[](double,double,const A::Site&){return .6;};
 auto clear=[](const Y::Proposal& q,const Y::Profile&){return q.Seat.X>4.&&q.Seat.Y>4.;};
 auto support=[](const Y::Proposal&,const Y::Profile&,const A::Site&){return true;};
 assert(Y::Plan(p,{},profiles,31,true,true,site,light,clear,support).empty());
 for(auto& f:profiles)f.Stage=Y::Proof::OpticalAndPhysicalApproved;
 const auto out=Y::Plan(p,{},profiles,31,true,true,site,light,clear,support);assert(!out.empty()&&p.Items==before);
 assert(Y::Plan(p,{},profiles,31,false,true,site,light,clear,support).empty());
 assert(Y::Plan(p,{},profiles,31,true,false,site,light,clear,support).empty());
 std::reverse(profiles.begin(),profiles.end());const auto repeat=Y::Plan(p,{},profiles,31,true,true,site,light,clear,support);assert(out.size()==repeat.size());
 for(std::size_t i=0;i<out.size();++i){assert(out[i].Seat==repeat[i].Seat&&out[i].SourceId==repeat[i].SourceId&&out[i].Seat.Id!=1&&out[i].Seat.Scale==1.);}
 auto wet=[&](double x,double y){auto s=site(x,y);s.Wet=true;return s;};assert(Y::Plan(p,{},profiles,31,true,true,wet,light,clear,support).empty());
 auto noSupport=[](const Y::Proposal&,const Y::Profile&,const A::Site&){return false;};assert(Y::Plan(p,{},profiles,31,true,true,site,light,clear,noSupport).empty());
 std::printf("YOUNG_GROWTH_SYNTHETIC_POLICY_ONLY proposals=%zu mature_unchanged=1 native=0\n",out.size());
}
