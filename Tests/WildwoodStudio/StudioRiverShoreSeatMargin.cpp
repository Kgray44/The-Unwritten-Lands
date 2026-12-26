#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRiverOpenGravel.h"
#include <cassert>
#include <cstdio>
namespace R=WildwoodStudio::RiverSuccession;
using WildwoodStudio::AdaptiveQuery;
int main(){
 const R::NativeEnvelope E{2.85,2.09,.08,true};std::vector<R::OccupiedColumn> Hits;
 for(int J=0;J<19;++J)for(int I=0;I<19;++I){const double X=(I-9)*E.SpanXM/19.,Y=(J-9)*E.SpanYM/19.;if(X*X/1.8+Y*Y/.9<=1.)Hits.push_back({X,Y,0.,0.});}
 const auto P=R::MarkNativeSheetRim(Hits,E);assert(P.size()==Hits.size());
 const auto Flat=[](double,double){AdaptiveQuery Q;Q.Valid=true;Q.NZ=1.;Q.DrainageM=2.;Q.HeightM=3.;return Q;};
 const auto Clear=[](double,double){return true;};
 const auto Base=R::SeatOpenGravel(E,P,0.,0.,0.,Flat,Clear,{1.,false,false});const auto Safe=R::SeatOpenGravel(E,P,0.,0.,0.,Flat,Clear,{1.,true,false});
 assert(Base.Valid&&Safe.Valid&&std::abs(Base.MaxRimGap-.01)<1.e-8&&std::abs(Safe.MaxRimGap-.0099)<1.e-8&&std::abs(Base.Z-Safe.Z-R::ShoreSeatInteriorMarginM)<1.e-8);
 // Exact boundary formerly just satisfied both rim and burial limits.
 // No new candidate can enter merely due to the margin.
 const auto Step=[](double X,double Y){AdaptiveQuery Q;Q.Valid=true;Q.NZ=1.;Q.DrainageM=2.;Q.HeightM=X>0.&&Y>0.?.04:0.;return Q;};
 const auto Held=R::SeatOpenGravel(E,P,0.,0.,0.,Step,Clear,{1.,true,false});assert(!Held.Valid&&Held.Reject==R::ThinSheetReject::SupportInterval);
 const auto Wet=[](double,double){AdaptiveQuery Q;Q.Valid=true;Q.NZ=1.;Q.DrainageM=2.;Q.Wet=true;return Q;};assert(!R::SeatOpenGravel(E,P,0.,0.,0.,Wet,Clear,{1.,true,false}).Valid);
 std::printf("SHORE_SEAT_SOURCE_MARGIN_PASS ordinary_rim_m=%.8f shore_rim_m=%.8f margin_m=%.8f no_native_gate_change=1\n",Base.MaxRimGap,Safe.MaxRimGap,R::ShoreSeatInteriorMarginM);
}
