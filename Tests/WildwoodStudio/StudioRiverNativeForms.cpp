#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRiverNativeForms.h"
#include <cassert>
namespace R=WildwoodStudio::RiverSuccession;
int main(){
 R::NativeEnvelope gravel{2.427,2.090,.06469,true};
 assert(R::ReferenceEnvelope(R::Form::GravelSheet,gravel));
 assert(!R::ReferenceEnvelope(R::Form::LowStoneAggregate,gravel));
 assert(R::ReferenceEnvelope(R::Form::MajorLandform,{6.028,12.477,1.858,true}));
 assert(!R::ReferenceEnvelope(R::Form::GravelSheet,{6.028,12.477,1.858,true}));
 assert(R::ReferenceEnvelope(R::Form::GrassTuft,{.621,.751,.512,true}));
 assert(R::ReferenceEnvelope(R::Form::FlowerStem,{.0988,.0814,.3427,true}));
 std::vector<R::OccupiedColumn> actualShape;
 for(int i=-2;i<=2;++i)for(int j=-2;j<=2;++j)actualShape.push_back({double(i)*.25,double(j)*.25,-.02,.04});
 const auto sample=[](double,double){WildwoodStudio::AdaptiveQuery q;q.Valid=true;q.NZ=1.;q.HeightM=3.;return q;};
 const auto clear=[](double,double){return true;};
 assert(R::SeatDryScan(gravel,R::Form::GravelSheet,actualShape,0.,0.,0.,sample,clear).Valid);
 const auto uneven=[](double x,double){WildwoodStudio::AdaptiveQuery q;q.Valid=true;q.NZ=1.;q.HeightM=3.+.15*x;return q;};
 assert(!R::SeatDryScan(gravel,R::Form::GravelSheet,actualShape,0.,0.,0.,uneven,clear).Valid);
 const auto wet=[](double x,double){WildwoodStudio::AdaptiveQuery q;q.Valid=true;q.NZ=1.;q.HeightM=3.;q.Wet=x>0.;return q;};
 assert(!R::SeatDryScan(gravel,R::Form::GravelSheet,actualShape,0.,0.,0.,wet,clear).Valid);
 assert(!R::SeatDryScan(gravel,R::Form::GravelSheet,actualShape,0.,0.,0.,sample,[](double x,double){return x<.2;}).Valid);
 R::Context c;c.Valid=true;c.FlowKnown=true;c.Drainage=2.;c.ChannelDistanceM=2.;c.Moisture=.8;c.Exposure=.6;c.Canopy=.2;
 const auto a=R::DryBankOpportunity(c,.9,0.);c.Canopy=.75;const auto b=R::DryBankOpportunity(c,.9,0.);
 assert(a.Grass>b.Grass&&a.Gravel==b.Gravel);c.Wet=true;assert(R::DryBankOpportunity(c,.9,0.).Grass==0.);
}
