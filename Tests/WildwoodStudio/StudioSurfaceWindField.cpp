#include "../../Source/UnwrittenLands/WildwoodStudio/StudioSurfaceWindField.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::SurfaceWind;
int main(){
    const Identity Id{1,2,3,4};
    const auto Admitted=[&](double X,double Y,double T){
        const double G=std::clamp((X-4.*T+40.)/64.,0.,1.);
        return Node{true,Y<8.,Id,T,X,Y,3.+G,1.,G};
    };
    Field A,B;assert(A.Build(0.,0.,2.,Admitted)&&B.Build(0.,0.,2.5,Admitted));
    assert(A.ValidCount==81&&A.WetCount>0&&A.OriginX==-32.&&A.OriginY==-32.);
    const auto Front=A.Query(8.,-8.,2.,Id),Behind=A.Query(-24.,-8.,2.,Id);
    assert(Front.Valid&&Behind.Valid&&Front.WindX>Behind.WindX&&OpticalResponse(Front)>OpticalResponse(Behind));
    const auto Off=A.Query(4.,-4.,2.,Id);
    assert(Off.Valid&&std::abs(Off.WindX-Admitted(4.,-4.,2.).WindX)<1.e-10);
    const auto Next=B.Query(4.,-4.,2.5,Id);const auto Mid=Interpolate(Off,Next,2.25);
    assert(Mid.Valid&&std::abs(Mid.WindX-(Off.WindX+Next.WindX)*.5)<1.e-10);
    assert(!A.Query(4.,-4.,3.01,Id).Valid&&!A.Query(4.,-4.,1.99,Id).Valid&&!A.Query(4.,-4.,2.,{1,2,4,4}).Valid);
    auto Calm=Off;Calm.WindX=Calm.WindY=0.;Calm.Gust=1.;assert(OpticalResponse(Calm)==0.);
    auto G2=Off;G2.Gust=0.;assert(OpticalResponse(G2)==OpticalResponse(Off));
    Field Bad;assert(!Bad.Build(0.,0.,2.,[&](double X,double Y,double T){auto N=Admitted(X,Y,T);if(X==0.)N.Id.Weather++;return N;}));
    Field Gap;assert(Gap.Build(0.,0.,2.,[&](double X,double Y,double T){auto N=Admitted(X,Y,T);if(X==0.&&Y==0.)N.Valid=false;return N;}));
    assert(!Gap.Query(-4.,-4.,2.,Id).Valid);
    assert(!Interpolate(Off,G2,2.).Valid);
    std::printf("STUDIO SURFACE WIND PORTABLE PASS cells=%u wet=%u front=%.6f behind=%.6f response_front=%.6f response_behind=%.6f\n",A.ValidCount,A.WetCount,Front.WindX,Behind.WindX,OpticalResponse(Front),OpticalResponse(Behind));
}
