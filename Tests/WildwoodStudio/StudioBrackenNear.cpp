#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBrackenNearPlan.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio;
int main(){
 ForestArt::TilePlan t;
 for(unsigned i=0;i<24;++i){ForestArt::Placement p;p.Id=i+1;p.Kind=ForestArt::Role::Fern;p.Group=ForestArt::Assembly::FernBed;p.Interaction=ForestArt::Contact::Rooted;p.HeelRadiusM=.30;p.X=double(i);t.Items.push_back(p);}
 BrackenNear::Form f;f.Certificate.Kind=BotanicalFamily::Family::Bracken;f.Certificate.Variant=0;f.Certificate.Bones=15;f.Certificate.ExactSource=true;f.Certificate.FreshGraph=true;f.Certificate.ActualProvider=true;f.Certificate.ActualAssembledBounds=true;f.Certificate.RootSourceEnvelope=true;f.Certificate.ActualTestFloor=true;f.Certificate.PrivateReviewed=true;f.Certificate.NoCollisionNoNav=true;f.Certificate.NativeWidth=.065;f.Certificate.NativeDepth=.541;f.Certificate.NativeHeight=1.016;f.Certificate.RootReserve=.03;f.Certificate.VisibleMotion=BotanicalFamily::Motion::ProgressiveFrond;f.EnvelopeRadiusM=.28;
 auto sample=[](double,double){ForestArt::Site s;s.Valid=true;s.Moisture=.62;s.Exposure=.22;s.RockPotential=.15;s.DrainageDistanceM=5.;return s;};
 auto light=[](double,double,const ForestArt::Site&){return .42;};auto clear=[](const auto&,const auto& form){return form.EnvelopeRadiusM<=.30;};auto support=[](const auto&,const auto&){return true;};
 auto plan=BrackenNear::Plan(t,{f},sample,light,clear,support);assert(plan.size()==6&&t.Items.size()==24);auto again=BrackenNear::Plan(t,{f},sample,light,clear,support);for(unsigned i=0;i<plan.size();++i)assert(plan[i].Original.Id==again[i].Original.Id&&plan[i].Original.Kind==ForestArt::Role::Fern);
 f.Certificate.VisibleMotion=BotanicalFamily::Motion::LeafContextOnly;assert(BrackenNear::Plan(t,{f},sample,light,clear,support).empty());f.Certificate.VisibleMotion=BotanicalFamily::Motion::ProgressiveFrond;
 auto no=[](const auto&,const auto&){return false;};assert(BrackenNear::Plan(t,{f},sample,light,clear,no).empty());assert(BrackenNear::Plan(t,{f},sample,light,no,support).empty());
 auto wet=[&](double X,double Y){auto s=sample(X,Y);s.Wet=true;s.WaterDepthM=.01;return s;};assert(BrackenNear::Plan(t,{f},wet,light,clear,support).empty());
 auto open=[](double,double,const ForestArt::Site&){return .95;};assert(BrackenNear::Plan(t,{f},sample,open,clear,support).empty());f.EnvelopeRadiusM=.40;assert(BrackenNear::Plan(t,{f},sample,light,clear,support).empty());
 // Actual isolated B/D optical measurements, native resource bounds. The
 // B source is deliberately ineligible for old fern replacement at 1.19m
 // radius; D retains the old native-size reserve and actual support gates.
 auto pilot=f;pilot.Certificate.Variant=3;pilot.Certificate.Bones=12;pilot.Certificate.NativeWidth=.66260727;pilot.Certificate.NativeDepth=.57890495;pilot.Certificate.NativeHeight=.480188536;pilot.EnvelopeRadiusM=.59;pilot.Certificate.VisibleMotion=BotanicalFamily::Motion::VisibleArticulatedFrond;pilot.VisiblePilot={29,29,12,41,.75,.0065281,2.855722,.0656632,1.980058,4.424935,true};
 const auto* d=BotanicalFamily::Find(BotanicalFamily::Family::Bracken,3);assert(d&&BrackenNear::VisiblePilotQualified(*d,pilot)&&BrackenNear::Eligible(pilot)&&!BotanicalFamily::SourceQualified(*d,pilot.Certificate)&&!BotanicalFamily::ActualWorldQualified(*d,pilot.Certificate));
 assert(BrackenNear::Plan(t,{pilot},sample,light,clear,support).empty());auto wide=[](const auto&,const auto& form){return form.EnvelopeRadiusM<=.65;};assert(BrackenNear::Plan(t,{pilot},sample,light,wide,support).size()==6);assert(BrackenNear::Plan(t,{pilot},sample,light,wide,no).empty());
 auto b=pilot;b.Certificate.Variant=1;b.Certificate.Bones=15;b.Certificate.NativeWidth=1.3646814;b.Certificate.NativeDepth=1.5379425;b.Certificate.NativeHeight=1.07733139;b.EnvelopeRadiusM=1.20;b.VisiblePilot={26,20,28,46,0.,.00633356,1.669466,.0788714,3.180176,5.539024,true};const auto* bc=BotanicalFamily::Find(BotanicalFamily::Family::Bracken,1);assert(bc&&BrackenNear::VisiblePilotQualified(*bc,b)&&!BrackenNear::Eligible(b));
 // Even malformed supplemental proposals cannot consume the original FernBed replacement budget.
 auto supplementary=t;for(auto& P:supplementary.Items){P.HabitatRecoveryTriangles=1;P.HabitatLushRoot=true;P.HorizonRoot=true;}
 assert(BrackenNear::Plan(supplementary,{pilot},sample,light,wide,support).empty());
 for(unsigned i=0;i<12;++i){auto& P=supplementary.Items[i];P.HabitatRecoveryTriangles=0;P.HabitatLushRoot=false;P.HorizonRoot=false;}
 auto originalOnly=BrackenNear::Plan(supplementary,{pilot},sample,light,wide,support);assert(originalOnly.size()==3);
 for(const auto& P:originalOnly)assert(P.Original.Id<=12&&!P.Original.HabitatRecoveryTriangles&&!P.Original.HabitatLushRoot&&!P.Original.HorizonRoot);
 // Actual D source native bounds relative to the true source support
 // anchor; largest existing mature Fernandez fan source B readback.
 const BrackenNear::NativeEnvelope Box{{-.33177059,-.47606754,-.00031052647},{.33083668,.10283741,.47987801},{0.,0.,-.00031052647}};
 const ForestArt::ScanDimensions Large{.98975,.89369,.42769},Small{.55194,.61342,.28680};
 ForestArt::Placement Original;Original.Scale=1.1;Original.NZ=1.;Original.Yaw=0.;
 assert(.5*.89369*1.2626<.59); // proves prior circular rule impossible at every FernBed root
 assert(BrackenNear::FitsOriginalFernEnvelope(Original,Large,Box));
 Original.Yaw=1.23;assert(BrackenNear::FitsOriginalFernEnvelope(Original,Large,Box)); // same yaw on both real sources
 assert(!BrackenNear::FitsOriginalFernEnvelope(Original,Small,Box));
 Original.Scale=.9;assert(!BrackenNear::FitsOriginalFernEnvelope(Original,Large,Box));
 Original.Scale=1.1;auto Oversize=Box;Oversize.Min[1]=-.60;assert(!BrackenNear::FitsOriginalFernEnvelope(Original,Large,Oversize));
 Original.NX=.5;Original.NZ=.866;assert(!BrackenNear::FitsOriginalFernEnvelope(Original,Large,Box)); // existing slope safety
 // Distinct counters diagnose a real rejected gate without inventing acceptance.
 BrackenNear::PlanEvidence ev;auto measured=BrackenNear::Plan(t,{pilot},sample,light,wide,support,&ev);
 assert(measured.size()==6&&ev.AllFernRoots==24&&ev.CanonicalFernBedRoots==24&&ev.FormTrials==6&&ev.Certified==6&&ev.Habitat==6&&ev.RootReserve==6&&ev.EnvelopeAndClear==6&&ev.ActualSupport==6&&ev.Accepted==6);
 BrackenNear::PlanEvidence rejected;assert(BrackenNear::Plan(t,{pilot},sample,light,wide,no,&rejected).empty()&&rejected.FormTrials==24&&rejected.EnvelopeAndClear==24&&rejected.ActualSupport==0&&rejected.Accepted==0);
 auto bad=pilot;bad.VisiblePilot.RootRangePx=1.1;assert(!BrackenNear::Eligible(bad));bad=pilot;bad.VisiblePilot.BreezeRelativeMinPx=.8;assert(!BrackenNear::Eligible(bad));bad=pilot;bad.VisiblePilot.BreezeRigidResidualMinPx=.9;assert(!BrackenNear::Eligible(bad));bad=pilot;bad.VisiblePilot.ExactNativeMatched=false;assert(!BrackenNear::Eligible(bad));bad=pilot;bad.Certificate.Variant=2;assert(!BrackenNear::Eligible(bad));
 std::printf("Bracken progressive-frond gated canonical 6/24 replacement, dry terrain, source-width and motion negative controls; synthetic only\n");
}
