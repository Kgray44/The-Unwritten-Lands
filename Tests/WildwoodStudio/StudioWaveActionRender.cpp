#include "WildwoodStudio/StudioWaveActionRender.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio;
int main(){
    auto D=WaveAction::BuildDomain(1,2,4,0.,0.,1.,[](double,double){return WaveAction::Hydro{true,true,3.,10.};}).value();
    WaveActionPreview::Output O;O.Side=4;O.Width=40;O.Height=4;O.DomainId=D.GeometryIdentity();O.Seconds=1.;O.WetMask.assign(16,1.f);O.SpectralRGBA.assign(640,0.f);
    O.SpectralRGBA[0]=.2f;auto A=WaveActionRender::Pack(D,O).value();O.Seconds=2.;O.SpectralRGBA[0]=.4f;
    auto B=WaveActionRender::Pack(D,O).value();auto P=WaveActionRender::Sample(D,A,B,.5,.5,1.5).value();
    assert(std::abs(P[0]*P[0]-.10)<1.e-7);assert(!WaveActionRender::Sample(D,A,B,.5,.5,2.1));assert(!WaveActionRender::Sample(D,A,B,-.1,.5,1.5));
    const auto Close=WaveActionRender::Shade(P,.25,.3,1.,0.,0.,0.,0.).value();const auto Far=WaveActionRender::Shade(P,.25,.3,1.,1.,0.,0.,1.).value();
    assert(std::abs(Close.ResolvedVariance-.05)<1.e-7&&Close.UnresolvedVariance==0.);assert(Far.ResolvedVariance==0.&&std::abs(Far.UnresolvedVariance-.05)<1.e-7&&Far.X==0.&&Far.Y==0.);
    D.Cells[0].EastOpen=false;O.DomainId=D.GeometryIdentity();O.Seconds=3.;O.SpectralRGBA[40]=1.f;A=WaveActionRender::Pack(D,O).value();O.Seconds=4.;B=WaveActionRender::Pack(D,O).value();
    P=WaveActionRender::Sample(D,A,B,.99,.5,3.5).value();assert(std::abs(P[0]-.4)<1.e-7);
    std::puts("PASS wave-action render contract: wet topology, causal convex slope energy and pixel variance partition");
}
