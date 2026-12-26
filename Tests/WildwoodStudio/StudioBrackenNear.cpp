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
 std::printf("Bracken progressive-frond gated canonical 6/24 replacement, dry terrain, source-width and motion negative controls; synthetic only\n");
}
