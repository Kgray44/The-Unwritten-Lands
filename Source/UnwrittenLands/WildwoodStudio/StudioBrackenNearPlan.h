#pragma once
#include "ForestArt.h"
#include "BotanicalFamilyHabitat.h"
#include <vector>
namespace WildwoodStudio::BrackenNear {
using namespace ForestArt;
struct Form {BotanicalFamily::Certificate Certificate;double EnvelopeRadiusM=0.;};
struct Proposal {Placement Original;unsigned SourceVariant=0;};
inline bool Eligible(const Form& f){
 const auto* canonical=BotanicalFamily::Find(BotanicalFamily::Family::Bracken,f.Certificate.Variant);
 return canonical&&BotanicalFamily::SourceQualified(*canonical,f.Certificate)&&f.Certificate.NativeHeight<=1.25&&std::isfinite(f.EnvelopeRadiusM)&&f.EnvelopeRadiusM>0.&&f.EnvelopeRadiusM<=.75&&f.EnvelopeRadiusM>=.5*std::max(f.Certificate.NativeWidth,f.Certificate.NativeDepth);
}
template<class Sample,class Light,class Clear,class Support>
std::vector<Proposal> Plan(const TilePlan& tile,const std::vector<Form>& forms,Sample sample,Light light,Clear clear,Support support){
 std::vector<Proposal> out;std::vector<const Placement*> roots;
 for(const auto& p:tile.Items)if(p.Id&&p.Kind==Role::Fern&&p.Interaction==Contact::Rooted&&!FarLayer(p)&&p.Group==Assembly::FernBed)roots.push_back(&p);
 if(roots.size()<4||forms.empty()||tile.Truncated)return out;
 std::sort(roots.begin(),roots.end(),[](const auto* a,const auto* b){const auto A=Mix(a->Id^0x425241434b4e3031ull),B=Mix(b->Id^0x425241434b4e3031ull);return A!=B?A<B:a->Id<b->Id;});
 const unsigned count=unsigned(forms.size());if(count<1||count>4)return out;
 const unsigned cap=std::min(6u,unsigned(roots.size()/4));
 for(const auto* p:roots){
  if(out.size()>=cap)break;
  const auto h=sample(p->X,p->Y);BotanicalFamily::Site site;site.Valid=h.Valid;site.Wet=h.Wet;site.Channel=h.Channel;site.ReservedRoute=false;site.WaterDepth=h.WaterDepthM;site.Slope=h.Slope;site.Moisture=h.Moisture;site.Exposure=h.Exposure;site.GroundLight=light(p->X,p->Y,h);site.CanopyLight=site.GroundLight;site.Rock=h.RockPotential;site.DrainageDistance=h.DrainageDistanceM;
  const unsigned start=unsigned(Mix(p->Id^0xa484b04aull)%count);
  for(unsigned n=0;n<count;++n){const auto& f=forms[(start+n)%count];const auto* canonical=BotanicalFamily::Find(BotanicalFamily::Family::Bracken,f.Certificate.Variant);
   // Preserve canonical root, existing physical reserve and original plant count.
   if(!Eligible(f)||!canonical||BotanicalFamily::Habitat(*canonical,site)<=0.||f.EnvelopeRadiusM>p->HeelRadiusM||!clear(*p,f))continue;
   const Proposal row{*p,f.Certificate.Variant};if(!support(row,f))continue;
   out.push_back(row);break;
  }
 }
 return out;
}
}
