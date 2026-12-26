#include "../../Source/UnwrittenLands/WildwoodStudio/StudioSurfaceWindField.h"
#include <cassert>
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioControlledGustFront.h"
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
    // Actual initial f8ad anchor and serial-1 clock are source evidence.
    // Wet boundary and later wind values below are synthetic test inputs,
    // not reconstructed native samples or a claim of observed gust.
    constexpr double WetX=6.059606,WetY=-80.926886,FirstClock=.000500;
    const auto FixedShore=[&](double X,double Y,double T){
        return Node{true,Y>=-82.,Id,T,X,Y,6.+.2*T,2.,.3,6.};
    };
    assert(FixedShore(WetX,WetY,FirstClock).Wet&&!FixedShore(.1,-87.9,FirstClock).Wet);
    Field PreviousFixed;assert(PreviousFixed.Build(WetX,WetY,FirstClock,FixedShore));
    for(int I=1;I<=12;++I){
        const double Clock=FirstClock+.5*I;Field CurrentFixed;
        assert(CurrentFixed.Build(WetX,WetY,Clock,FixedShore));
        assert(CurrentFixed.OriginX==-32.&&CurrentFixed.OriginY==-120.&&CurrentFixed.WetCount>=2);
        assert(Compatible(PreviousFixed,CurrentFixed));
        const auto Sample=CurrentFixed.Query(WetX,WetY,Clock,Id);
        assert(Sample.Valid&&Sample.Wet&&Sample.WindX>6.);
        double FixedBlend=0.;assert(BlendAt(PreviousFixed,CurrentFixed,Clock+.25,FixedBlend)&&std::abs(FixedBlend-.5)<1e-10);
        PreviousFixed=CurrentFixed;
    }
    Field DetailA,DetailB;
    assert(DetailA.Build(20.,8.,2.,Admitted,4.)&&DetailB.Build(20.,8.,2.25,Admitted,4.));
    assert(DetailA.OriginX==4.&&DetailA.OriginY==-8.&&DetailA.GridSpacingM==4.&&DetailA.DisplayDelayS==.25&&DetailA.ValidCount==81);
    assert(DetailA.Query(14.,6.,2.,Id).Valid&&DetailA.Query(29.179,11.060,2.,Id).Valid);
    assert(!Compatible(A,DetailB)&&Compatible(DetailA,DetailB)&&BlendAt(DetailA,DetailB,2.375,Blend)&&std::abs(Blend-.5)<1.e-10);
    Field Invalid;assert(!Invalid.Build(20.,8.,2.,Admitted,3.));
    // Controlled pulse at the same actual wet-station coordinates, ideal
    // snapshot cadence only. Compare reconstruction against shared input,
    // not an optical/rendered claim.
    namespace Pulse=WildwoodStudio::ControlledGustFront;
    const auto PulseRead=[&](double X,double Y,double T){
        const double G=Pulse::Envelope(X,Y,T);return Node{true,true,Id,T,X,Y,3.*(1.+.12*G),1.*(1.+.12*G),G,24.};
    };
    auto Error=[&](double Spacing,double Period,double CX,double CY){
        double Sum=0.;
        for(int K=5;K<240;++K){
            const double T=.1*K,Delayed=T-Period,Previous=std::floor(Delayed/Period)*Period,NextT=Previous+Period;
            Field P0,P1;assert(P0.Build(CX,CY,Previous,PulseRead,Spacing)&&P1.Build(CX,CY,NextT,PulseRead,Spacing));
            const double BlendT=(Delayed-Previous)/Period;
            for(int J=0;J<3;++J){
                const double X=14.+8.*J*Pulse::Ux,Y=6.+8.*J*Pulse::Uy;
                const auto V0=P0.Query(X,Y,Previous,Id),V1=P1.Query(X,Y,NextT,Id);
                assert(V0.Valid&&V1.Valid);
                const double Err=V0.Gust*(1.-BlendT)+V1.Gust*BlendT-Pulse::Envelope(X,Y,T);
                Sum+=Err*Err;
            }
        }
        return Sum;
    };
    assert(Error(4.,.25,20.,8.)<.5*Error(8.,.5,32.,24.));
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
