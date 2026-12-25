#include "../../Source/UnwrittenLands/WildwoodStudio/StudioSurfaceWindField.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::SurfaceWind;
int main(){
    const Identity Id{1,2,3,4};
    const auto Admitted=[&](double X,double Y,double T){
        const double G=std::clamp((X-4.*T+40.)/64.,0.,1.);
        return Node{true,Y<8.,Id,T,X,Y,3.+G,1.,G,6.};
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
    assert(Compatible(A,B));double Blend=-1.;
    assert(BlendAt(A,B,2.75,Blend)&&std::abs(Blend-.5)<1.e-10);
    assert(!BlendAt(A,B,3.51,Blend));
    const auto Packed=Pixels(A);const auto& N=A.Nodes[0];
    assert(Packed[0][0]==float(N.WindX)&&Packed[0][1]==float(N.WindY)&&Packed[0][2]==float(N.FetchM)&&Packed[0][3]==1.f);
    const auto Gapped=Pixels(Gap);assert(Gapped[40][3]==0.f&&Gapped[40][0]==0.f);
    Field Shifted;assert(Shifted.Build(32.,0.,2.5,Admitted)&&!Compatible(A,Shifted));
    auto Replaced=B;Replaced.Id.Weather++;assert(!Compatible(A,Replaced));
    auto Wet=[](double X,double){return FetchContact{X>=-5.,2.};};
    assert(UpwindFetch(0.,0.,3.,0.,{true,2.},Wet)==5.);
    assert(UpwindFetch(0.,0.,0.,0.,{true,2.},Wet)==0.);
    assert(UpwindFetch(0.,0.,3.,0.,{false,2.},Wet)==0.);
    assert(UpwindFetch(0.,0.,3.,0.,{true,2.},[](double X,double){return FetchContact{true,X< -2.?1.:2.};})==2.);
    assert(UpwindFetch(0.,0.,3.,0.,{true,2.},[](double,double){return FetchContact{true,2.};})==24.);
    std::printf("STUDIO SURFACE WIND PORTABLE PASS cells=%u wet=%u front=%.6f behind=%.6f response_front=%.6f response_behind=%.6f\n",A.ValidCount,A.WetCount,Front.WindX,Behind.WindX,OpticalResponse(Front),OpticalResponse(Behind));
}
