#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <cstdio>
#include <set>
namespace A=WildwoodStudio::ForestArt;
static A::Site Flat(double x,double y){return {true,10.+.02*x+.01*y,0.,-.02/std::sqrt(1.0005),-.01/std::sqrt(1.0005),1./std::sqrt(1.0005),.022361,.75,.25,.8,.65,.1,9.,false,false};}
int main(){
    constexpr std::uint64_t Seed=UINT64_C(0x57494c44574f4f44);
    auto metrics=NativeGroundReadbackFixture();PopulateCC0ActualBounds(metrics);
    metrics.CC0Production=true;metrics.RootLitterAprons=true;metrics.SpatialLayers=true;metrics.GeologicalLayers=true;
    // Exact actual f838/d19f young and Alder source bounds, not old design fixture approximations.
    metrics.Scans[unsigned(A::Role::SpruceYoung)][0]={3.21357,3.74560,7.70675};metrics.Scans[unsigned(A::Role::AspenYoung)][0]={1.78753,1.78271,4.99879};
    metrics.Scans[unsigned(A::Role::AlderYoung)][0]={.89097,.77872,.97941};metrics.Scans[unsigned(A::Role::AlderYoung)][1]={1.35825,1.59319,1.02252};metrics.Scans[unsigned(A::Role::AlderYoung)][2]={.37996,.38006,.41616};
    std::setvbuf(stdout,nullptr,_IONBF,0);
    metrics.Scans[unsigned(A::Role::Root)][0]={1.73936,.82606,.14437};metrics.Scans[unsigned(A::Role::Root)][1]={1.62891,.99281,.14806};
    std::vector<A::Placement> parents;
    for(unsigned i=0;i<4;++i){A::Placement p;p.Id=i+500;p.Kind=A::Role::Spruce;p.Interaction=A::Contact::Trunk;p.X=4.+double(i%2)*8.;p.Y=4.+double(i/2)*8.;p.HeelRadiusM=.25;parents.push_back(p);}
    A::TilePlan p;A::AppendRootAprons(p,Seed,Flat,A::NoExtraClearance{},metrics,parents,{});
    assert(p.RootApronAccepted>0&&p.RootApronAccepted<=A::RootApronCap&&p.RootApronEnvelopeM2>0.);
    A::TilePlan replay;A::AppendRootAprons(replay,Seed,Flat,A::NoExtraClearance{},metrics,parents,{});assert(p.Items==replay.Items);
    std::set<std::uint64_t> ids;
    for(const auto& item:p.Items){const auto* d=metrics.Scan(item.Kind,item.Variant);assert(d&&item.Group==A::Assembly::RootApron&&item.ParentId&&item.Interaction==A::Contact::None&&ids.insert(item.Id).second);
        assert(item.Scale>=.78&&item.Scale<=1.&&A::RootApronSupport(item,*d,Flat));assert(d->HeightM*item.Scale-item.EmbedM<=.050001);assert(item.X-item.HeelRadiusM>=0.&&item.X+item.HeelRadiusM<=16.);}
    const auto wet=[](double x,double y){auto h=Flat(x,y);h.Wet=true;return h;};
    const auto bright=[](double x,double y){auto h=Flat(x,y);h.Exposure=.95;return h;};
    A::TilePlan rejected;A::AppendRootAprons(rejected,Seed,wet,A::NoExtraClearance{},metrics,parents,{});A::AppendRootAprons(rejected,Seed,bright,A::NoExtraClearance{},metrics,parents,{});assert(rejected.Items.empty());
    A::AppendRootAprons(rejected,Seed,Flat,[](const A::Placement&){return false;},metrics,parents,{});assert(rejected.Items.empty());
    // Real local relief: the entire native-size plate follows a fitted slope
    // and buries its base. A severe discontinuity cannot be bridged.
    const auto uneven=[](double x,double y){auto h=Flat(x,y);h.HeightM+=.022*std::cos((x-8.)*3.);return h;};
    A::Placement fitted;fitted.X=8.;fitted.Y=8.;fitted.Scale=.9;fitted.Yaw=.3;A::RootApronSeat support;
    assert(A::FitRootApron(fitted,*metrics.Scan(A::Role::Root,0),uneven,&support));assert(support.Samples==25&&support.Exposed>=6&&support.MaxCrestM<=.043001&&support.MinBurialM>=.020&&A::RootApronSupport(fitted,*metrics.Scan(A::Role::Root,0),uneven));
    const auto step=[](double x,double y){auto h=Flat(x,y);if(x>8.1)h.HeightM+=.25;return h;};
    assert(!A::FitRootApron(fitted,*metrics.Scan(A::Role::Root,0),step));
    auto ordinary=metrics;ordinary.RootLitterAprons=false;A::AppendRootAprons(rejected,Seed,Flat,A::NoExtraClearance{},ordinary,parents,{});assert(rejected.Items.empty());
    WildwoodStudio::TerrainRecipe recipe;recipe.HalfExtentM=256.;recipe.CellM=4.;recipe.ReliefM=84.;recipe.FineReliefM=.055;
    WildwoodStudio::TerrainField field;assert(field.Build(recipe,true,true));WildwoodStudio::AdaptiveMesh mesh;WildwoodStudio::AdaptivePlan plan;assert(WildwoodStudio::BuildStudioAdaptive(field,mesh,plan));
    const auto physical=[&](double x,double y){const auto q=mesh.Query(x,y);if(!q.Valid)return A::Site{};return A::Site{true,q.HeightM,q.DepthM,q.NX,q.NY,q.NZ,std::hypot(q.NX,q.NY)/q.NZ,q.Moisture,q.Exposure,q.Canopy,q.Fern,q.Rock,q.DrainageM,q.Channel,q.Wet};};
    // Actual Forest/Bank anchors and actual continuous woodland station signed tile neighborhoods.
    const std::pair<int,int> tiles[]={{-4,-7},{-3,-7},{-5,-7},{-4,-6},{-4,-8},{0,11},{-1,11},{1,11},{0,10},{0,12},{7,-5},{8,-5},{9,-5},{7,-4},{8,-4},{9,-4},{7,-3},{8,-3},{9,-3}};
    unsigned total=0,requested=0,support=0,clear=0,reserve=0,budget=0;double envelope=0.;for(const auto& tile:tiles){const int x=tile.first,y=tile.second;
        const auto old=A::PlanTile(Seed,x,y,physical,A::NoExtraClearance{},&ordinary);const auto next=A::PlanTile(Seed,x,y,physical,A::NoExtraClearance{},&metrics);
        auto retained=next.Items;std::erase_if(retained,[](const auto& a){return a.Group==A::Assembly::RootApron;});assert(retained==old.Items&&next.Truncated==old.Truncated&&next.Items.size()<=A::TileBudget);
        assert(next.RootApronRequested==next.RootApronAccepted+next.RootApronSupportRejected+next.RootApronClearRejected+next.RootApronReserveRejected+next.RootApronBudgetRejected);
        std::printf("actual tile=%d,%d canonical=%zu requested=%u support_reject=%u clear_reject=%u reserve_reject=%u budget_reject=%u seats=%u envelope=%.4f m2\n",x,y,old.Items.size(),next.RootApronRequested,next.RootApronSupportRejected,next.RootApronClearRejected,next.RootApronReserveRejected,next.RootApronBudgetRejected,next.RootApronAccepted,next.RootApronEnvelopeM2);
        total+=next.RootApronAccepted;requested+=next.RootApronRequested;support+=next.RootApronSupportRejected;clear+=next.RootApronClearRejected;reserve+=next.RootApronReserveRejected;budget+=next.RootApronBudgetRejected;envelope+=next.RootApronEnvelopeM2;
    }
    std::printf("actual aggregate requested=%u support_reject=%u clear_reject=%u reserve_reject=%u budget_reject=%u accepted=%u\n",requested,support,clear,reserve,budget,total);assert(total>0);std::printf("root aprons actual terrain portable seats=%u bounding envelopes=%.4f m2 (NOT occupied projected area or native render)\n",total,envelope);
}
