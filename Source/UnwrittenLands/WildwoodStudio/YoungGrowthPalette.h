#pragma once
#include "ForestArt.h"
namespace WildwoodStudio::YoungGrowthPalette {
// Independent experimental layer D intent. No native source admission, default
// ForestArt mutation, collision override or synthetic age claims here.
enum class Family:unsigned char { Maple,Beech,Aspen,Hazel,Rowan };
enum class Proof:unsigned char { MetadataOnly,SourceGeometry,RuntimeFresh,OpticalAndPhysicalApproved };
struct Profile {
 Family Species;unsigned Variant=0;std::uint64_t SourceId=0,ReceiptToken=0;
 ForestArt::ScanDimensions Bounds{};double RootRadiusM=0.,EmbedM=0.,RootHeelM=0.;Proof Stage=Proof::MetadataOnly;
 bool Eligible()const{return Stage==Proof::OpticalAndPhysicalApproved&&SourceId&&ReceiptToken&&Bounds.Valid()&&Bounds.HeightM>=.5&&Bounds.HeightM<=5.5&&RootRadiusM>0.&&RootRadiusM<=.45&&EmbedM>=0.&&EmbedM<=.20&&RootHeelM>=0.&&RootHeelM<=.15;}
};
struct Proposal {ForestArt::Placement Seat;std::uint64_t SourceId=0;Family Species=Family::Maple;unsigned Variant=0;double HeightM=0.,CrownWidthM=0.,CrownDepthM=0.;bool ReplacesAnchor=false;};
inline double Habitat(Family f,const ForestArt::Site& s,double light,double disturbance){
 if(!ForestArt::Safe(s,.49,1.8)||s.Wet||s.WaterDepthM>.001||light<.10||light>1.||disturbance<0.||disturbance>1.)return 0.;
 const double m=s.Moisture,e=s.Exposure,rock=s.RockPotential;
 if(rock>.55)return 0.;
 const double hardwood=s.Biome.Active?std::clamp(s.Biome.Hardwood+s.Biome.Pioneer,0.,1.):.75;
 if(hardwood<=0.)return 0.;
 double w=0.;
 switch(f){
 case Family::Maple: w=(.25+.75*m)*(1.-std::abs(light-.48))*(1.-.50*e);break;
 case Family::Beech: w=(.30+.70*m)*(1.-light)*(.85-.50*disturbance);break;
 case Family::Aspen: w=light*disturbance*(.40+.60*e);break;
 case Family::Hazel: w=(.25+.75*m)*(.45+.55*disturbance)*(1.-std::abs(light-.62));break;
 case Family::Rowan: w=(.40+.60*light)*(.25+.75*disturbance)*(1.-.45*rock);break;
 }
 return std::clamp(w*hardwood,0.,1.);
}
inline bool IsAnchor(const ForestArt::Placement& p){using namespace ForestArt;return p.Interaction==Contact::Trunk&&(p.Kind==Role::AspenYoung||p.Kind==Role::AlderYoung)&&(p.Group==Assembly::Midstory||p.Group==Assembly::GapSuccession);}
// Actual owner callbacks: lighting from canonical crowns; clearance must prove
// entire measured source envelope and route/player shape; support must prove
// actual root seat. No default callbacks. Halo is original canonical neighbor
// plan, not a resident-dependent list. Caller must pass complete halo.
template<class Sample,class Light,class Clear,class Support>
std::vector<Proposal> Plan(const ForestArt::TilePlan& tile,const std::vector<ForestArt::Placement>& halo,const std::vector<Profile>& profiles,std::uint64_t seed,bool privateApproved,bool haloComplete,const Sample& sample,const Light& light,const Clear& clear,const Support& support){
 using namespace ForestArt;
 std::vector<Proposal> out;if(!privateApproved||!haloComplete)return out;
 std::vector<const Profile*> roster;
 for(const auto& f:profiles)if(f.Eligible())roster.push_back(&f);
 std::sort(roster.begin(),roster.end(),[](const auto* a,const auto* b){return a->SourceId<b->SourceId;});
 if(roster.empty())return out;
 for(std::size_t i=1;i<roster.size();++i)if(roster[i-1]->SourceId==roster[i]->SourceId)return {};
 std::vector<const Placement*> anchors;
 for(const auto& p:tile.Items)if(IsAnchor(p)&&Owns(p,tile.X,tile.Y))anchors.push_back(&p);
 std::sort(anchors.begin(),anchors.end(),[](auto* a,auto* b){return a->Id<b->Id;});
 // Reuse existing deterministic early-growth opportunity, with optional two
 // locally coherent companions. Never replace mature or unrelated IDs.
 for(const auto* a:anchors){
  if(out.size()>=12)break;
  const auto& anchor=*a;const auto base=Mix(anchor.Id^seed^0x594f554e474752ull);
  for(unsigned child=0;child<3&&out.size()<12;++child){
   if(child&&Unit(Mix(base^child^0x51ull))>.50)continue;
   Placement p=anchor;
   if(child){const double turn=2.*Pi*Unit(Mix(base^child^0x71ull)),distance=1.8+1.2*Unit(Mix(base^child^0x43ull));
    p.X+=distance*std::cos(turn);p.Y+=distance*std::sin(turn);p.Id=Mix(base^child^0x594348ull);p.AssemblyId=anchor.AssemblyId;p.ParentId=anchor.Id;
    if(!Owns(p,tile.X,tile.Y))continue;
    // Child roots never straddle the signed tile boundary, so independent
    // adjacent proposal batches cannot overlap each other at the seam.
    const double localX=p.X-tile.X*TileM,localY=p.Y-tile.Y*TileM;
    if(localX<1.||localX>TileM-1.||localY<1.||localY>TileM-1.)continue;
   }
   const auto site=sample(p.X,p.Y);const double l=light(p.X,p.Y,site),d=Region(p.X,p.Y,18.,seed,0x5944495354ull);
   const double desired=child?(.9+1.5*Unit(Mix(base^child^0x99ull))):(1.5+2.6*Unit(Mix(base^0x48ull)));
   std::vector<std::pair<double,const Profile*>> ranks;
   for(const auto* f:roster){
    const double h=Habitat(f->Species,site,l,d);
    if(h<=.15||std::abs(f->Bounds.HeightM-desired)>2.2)continue;
    if(f->Species==Family::Hazel&&child&&f->Bounds.HeightM>3.5)continue; // broad thickets remain larger anchors
    const double rank=h-.15*std::abs(f->Bounds.HeightM-desired)+.15*Unit(Mix(base^f->SourceId^child));
    ranks.emplace_back(rank,f);
   }
   std::sort(ranks.begin(),ranks.end(),[](const auto& x,const auto& y){return x.first!=y.first?x.first>y.first:x.second->SourceId<y.second->SourceId;});
   for(const auto& candidate:ranks){
    const auto& f=*candidate.second; p.Scale=1.;p.Yaw=anchor.Yaw;p.HeelRadiusM=std::max(.30,f.RootRadiusM);p.EmbedM=f.EmbedM;p.Z=site.HeightM-p.EmbedM;p.NX=site.NormalX;p.NY=site.NormalY;p.NZ=site.NormalZ;
    Proposal q{p,f.SourceId,f.Species,f.Variant,f.Bounds.HeightM,f.Bounds.WidthM,f.Bounds.DepthM,child==0};
    if(!support(q,f,site)||!clear(q,f))continue;
    bool blocked=false;
    const auto conflict=[&](const Placement& other){return (child==0&&other.Id==anchor.Id)?false:(other.Id==p.Id||PhysicalConflict(p,other));};
    for(const auto& other:tile.Items)if(conflict(other)){blocked=true;break;}
    for(const auto& other:halo)if(!blocked&&conflict(other)){blocked=true;break;}
    for(const auto& other:out)if(!blocked&&(other.Seat.Id==p.Id||PhysicalConflict(p,other.Seat)))blocked=true;
    if(blocked)continue;
    out.push_back(q);break;
   }
  }
 }
 return out;
}
}
