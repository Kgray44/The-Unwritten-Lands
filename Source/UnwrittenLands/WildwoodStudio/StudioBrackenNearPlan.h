#pragma once
#include "ForestArt.h"
#include "BotanicalFamilyHabitat.h"
#include <vector>
namespace WildwoodStudio::BrackenNear {
using namespace ForestArt;
// Separate private rendered-motion research certificate. This does not pass
// general ProgressiveFrond or ActualWorldQualified. It requires repeatable
// articulated visible surface evidence from two native magnifications.
struct VisibleFrondEvidence {unsigned CommonLowerStalkRows=0,ProximalMatches=0,MiddleMatches=0,DistalMatches=0;double RootRangePx=0.,CalmRelativePx=0.,BreezeRelativeMinPx=0.,CalmRigidResidualPx=0.,BreezeRigidResidualMinPx=0.,DistalBreezeMinPx=0.;bool ExactNativeMatched=false;};
struct Form {BotanicalFamily::Certificate Certificate;double EnvelopeRadiusM=0.;VisibleFrondEvidence VisiblePilot;};
inline bool VisiblePilotQualified(const BotanicalFamily::Form& canonical,const Form& f){
 const auto& c=f.Certificate;const auto& v=f.VisiblePilot;
 return canonical.Kind==BotanicalFamily::Family::Bracken&&(canonical.Variant==1||canonical.Variant==3)&&canonical.Role==BotanicalFamily::Guild::SingleFrond&&BotanicalFamily::SourceIdentityQualified(canonical,c)&&c.VisibleMotion==BotanicalFamily::Motion::VisibleArticulatedFrond&&c.NoCollisionNoNav&&v.ExactNativeMatched&&v.CommonLowerStalkRows>=8&&v.ProximalMatches>=8&&v.MiddleMatches>=8&&v.DistalMatches>=8&&std::isfinite(v.RootRangePx)&&v.RootRangePx>=0.&&v.RootRangePx<=1.&&std::isfinite(v.CalmRelativePx)&&v.CalmRelativePx>=0.&&v.CalmRelativePx<=.5&&std::isfinite(v.CalmRigidResidualPx)&&v.CalmRigidResidualPx>=0.&&v.CalmRigidResidualPx<=.5&&std::isfinite(v.BreezeRelativeMinPx)&&v.BreezeRelativeMinPx>std::max(1.25,v.CalmRelativePx+.5)&&std::isfinite(v.BreezeRigidResidualMinPx)&&v.BreezeRigidResidualMinPx>std::max(1.25,v.CalmRigidResidualPx+.5)&&std::isfinite(v.DistalBreezeMinPx)&&v.DistalBreezeMinPx>1.25;
}
struct Proposal {Placement Original;unsigned SourceVariant=0;};
struct NativeEnvelope {std::array<double,3> Min{},Max{},Anchor{};};
// Exact projected containment in the original native source BOUNDING box,
// not a circular surrogate and not a claim of leaf-by-leaf occupancy.
// Old native Transform makes Z=terrain normal and X=projected yaw; the
// source heel is centered on the old bottom face. New source remains upright
// at the same root and yaw. A projected 3D box is a 2D zonotope: its boundary
// normals are perpendicular to the three projected half-axis generators.
// Testing every new corner against all three support intervals is complete.
inline bool FitsOriginalFernEnvelope(const Placement& p,const ScanDimensions& d,const NativeEnvelope& b){
 if(!d.Valid()||!std::isfinite(p.Scale+p.TargetLengthM+p.NX+p.NY+p.NZ+p.Yaw)||p.Scale<=0.||p.NZ<.90)return false;
 for(unsigned i=0;i<3;++i)if(!std::isfinite(b.Min[i]+b.Max[i]+b.Anchor[i])||b.Min[i]>b.Max[i]||b.Anchor[i]<b.Min[i]-.002||b.Anchor[i]>b.Max[i]+.002)return false;
 const double sc=p.TargetLengthM>0.?std::min(2.,p.TargetLengthM/std::max({d.WidthM,d.DepthM,d.HeightM})):p.Scale;
 if(sc<=0.||!std::isfinite(sc)||b.Max[2]-b.Min[2]>d.HeightM*sc+.10)return false;
 const double norm=std::sqrt(p.NX*p.NX+p.NY*p.NY+p.NZ*p.NZ);if(norm<=0.)return false;
 const std::array<double,3> n{p.NX/norm,p.NY/norm,p.NZ/norm};
 const double cs=std::cos(p.Yaw),sn=std::sin(p.Yaw),dot=cs*n[0]+sn*n[1];
 std::array<double,3> x{cs-dot*n[0],sn-dot*n[1],-dot*n[2]};
 const double len=std::sqrt(x[0]*x[0]+x[1]*x[1]+x[2]*x[2]);if(len<=1.e-9)return false;
 for(auto& v:x)v/=len;
 const std::array<double,3> y{n[1]*x[2]-n[2]*x[1],n[2]*x[0]-n[0]*x[2],n[0]*x[1]-n[1]*x[0]};
 const std::array<std::array<double,2>,3> g{{{{.5*d.WidthM*sc*x[0],.5*d.WidthM*sc*x[1]}},{{.5*d.DepthM*sc*y[0],.5*d.DepthM*sc*y[1]}},{{.5*d.HeightM*sc*n[0],.5*d.HeightM*sc*n[1]}}}};
 // Projection center is half the old upright/tilted height above its heel.
 const auto center=g[2];
 for(unsigned i=0;i<8;++i){
  const double dx=((i&1u)?b.Max[0]:b.Min[0])-b.Anchor[0],dy=((i&2u)?b.Max[1]:b.Min[1])-b.Anchor[1];
  const std::array<double,2> q{cs*dx-sn*dy-center[0],sn*dx+cs*dy-center[1]};
  for(const auto& a:g){const double l=std::hypot(a[0],a[1]);if(l<=1.e-10)continue;
   const auto project=[&](const std::array<double,2>& v){return (-a[1]*v[0]+a[0]*v[1])/l;};
   const double support=std::abs(project(g[0]))+std::abs(project(g[1]))+std::abs(project(g[2]));
   if(std::abs(project(q))>support+1.e-9)return false;
  }
 }
 return true;
}
struct PlanEvidence {unsigned AllFernRoots=0,CanonicalFernBedRoots=0,FormTrials=0,Certified=0,Habitat=0,RootReserve=0,EnvelopeAndClear=0,ActualSupport=0,Accepted=0;};
inline bool Eligible(const Form& f){
 const auto* canonical=BotanicalFamily::Find(BotanicalFamily::Family::Bracken,f.Certificate.Variant);
 return canonical&&(BotanicalFamily::SourceQualified(*canonical,f.Certificate)||VisiblePilotQualified(*canonical,f))&&f.Certificate.NativeHeight<=1.25&&std::isfinite(f.EnvelopeRadiusM)&&f.EnvelopeRadiusM>0.&&f.EnvelopeRadiusM<=.75&&f.EnvelopeRadiusM>=.5*std::max(f.Certificate.NativeWidth,f.Certificate.NativeDepth);
}
template<class Sample,class Light,class Clear,class Support>
std::vector<Proposal> Plan(const TilePlan& tile,const std::vector<Form>& forms,Sample sample,Light light,Clear clear,Support support,PlanEvidence* Evidence=nullptr){
 std::vector<Proposal> out;std::vector<const Placement*> roots;
 for(const auto& p:tile.Items)if(p.Id&&p.Kind==Role::Fern&&p.Interaction==Contact::Rooted&&!FarLayer(p)){
  if(Evidence)++Evidence->AllFernRoots;
  if(p.Group==Assembly::FernBed&&!p.HabitatRecoveryTriangles&&!p.HabitatLushRoot&&!p.HorizonRoot)roots.push_back(&p);
 }
 if(Evidence)Evidence->CanonicalFernBedRoots=unsigned(roots.size());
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
   if(Evidence)++Evidence->FormTrials;
   if(!Eligible(f)||!canonical)continue;if(Evidence)++Evidence->Certified;
   if(BotanicalFamily::Habitat(*canonical,site)<=0.)continue;if(Evidence)++Evidence->Habitat;
   if(f.Certificate.RootReserve>p->HeelRadiusM)continue;if(Evidence)++Evidence->RootReserve;
   if(!clear(*p,f))continue;if(Evidence)++Evidence->EnvelopeAndClear;
   const Proposal row{*p,f.Certificate.Variant};if(!support(row,f))continue;if(Evidence)++Evidence->ActualSupport;
   out.push_back(row);if(Evidence)++Evidence->Accepted;break;
  }
 }
 return out;
}
}
