#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRiverOpenGravel.h"
#include <cassert>
namespace R=WildwoodStudio::RiverSuccession;
int main(){
 R::NativeEnvelope e{2.85,2.09,.08,true};std::vector<R::OccupiedColumn> hits;
 for(int j=0;j<19;++j)for(int i=0;i<19;++i){
  const double x=(i-9)*e.SpanXM/19.,y=(j-9)*e.SpanYM/19.;
  if(x*x/1.8+y*y/.9>1.)continue;
  const double z=.04*(1.-x*x/1.8-y*y/.9);
  hits.push_back({x,y,z,z});
 }
 const auto points=R::MarkNativeSheetRim(hits,e);assert(points.size()==hits.size());
 auto flat=[](double,double){WildwoodStudio::AdaptiveQuery q;q.Valid=true;q.NZ=1.;q.HeightM=3.;return q;};
 auto clear=[](double,double){return true;};
 auto seated=R::SeatOpenGravel(e,points,0.,0.,0.,flat,clear);
 assert(seated.Valid&&seated.VisibleInterior*2>=seated.Interior&&seated.MaxRimGap<=.01000001);
 auto tilted=[](double x,double){WildwoodStudio::AdaptiveQuery q;q.Valid=true;q.NX=-.1/std::sqrt(1.01);q.NZ=1./std::sqrt(1.01);q.HeightM=3.+.1*x;return q;};
 assert(R::SeatOpenGravel(e,points,0.,0.,.5,tilted,clear).Valid);
 auto ridge=[](double x,double y){WildwoodStudio::AdaptiveQuery q;q.Valid=true;q.NZ=1.;q.HeightM=3.+((x>0.&&y>0.)?.2:0.);return q;};
 assert(!R::SeatOpenGravel(e,points,0.,0.,0.,ridge,clear).Valid);
 assert(!R::SeatOpenGravel(e,points,0.,0.,0.,flat,[](double x,double){return x<.2;}).Valid);
 auto wet=[](double x,double){WildwoodStudio::AdaptiveQuery q;q.Valid=true;q.NZ=1.;q.HeightM=3.;q.Wet=x>0.;return q;};
 assert(!R::SeatOpenGravel(e,points,0.,0.,0.,wet,clear).Valid);
}
