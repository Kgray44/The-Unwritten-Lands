#include "Hearth/BackrestFit.h"
#include <array>
#include <cassert>
#include <iostream>
#include <limits>
using namespace Hearth::Cushion;
int main(){
    const auto nan=std::numeric_limits<double>::quiet_NaN();
    const Point hip{0.,0.,14.5},low{3.,0.,22.},high{3.,0.,38.};
    const double angle=Fit(hip,low,high);
    assert(angle>=7.&&angle<=11.);
    assert(Fit({3.,0.,14.5},low,high)==0.);
    assert(Fit(hip,{nan,0.,22.},high)==0.);
    assert(Fit(hip,low,{-8.,0.,38.})==0.);
    assert(Fit(hip,low,{3.,0.,47.})==0.);
    unsigned fits=0;
    for(int x=-8;x<=10;++x)for(int z=26;z<=46;++z){
        const Point H{double(x),0.,double(z)};
        const double a=Fit(hip,low,H);
        assert(a==0.||(a>=7.&&a<=11.));
        if(a>0.)for(const auto P:{low,H}){
            const double radius=std::hypot(P.Z-hip.Z,P.X-hip.X)+3.;
            assert(a*radius/57.29577951308232<=P.X+8.+1.e-10);
        }
        ++fits;
    }
    assert(Remaining(11.,10.,5.)==6.&&Remaining(11.,5.,10.)==11.);
    assert(Remaining(11.,20.,1.)==0.&&Remaining(nan,10.,5.)==0.);
    assert(!Settled(1.17,0.,false,-1.)&&Settled(1.18,0.,false,-1.));
    assert(!Settled(1.2,0.,false,.5)&&Settled(1.2,0.,true,.5));
    assert(Ease(0.,0.,0.,11.)==0.&&Ease(2.,0.,0.,11.)==11.&&Ease(2.,0.,11.,0.)==0.);
    double prior=0.;for(int i=0;i<=115;++i){const auto a=Ease(i*.01,0.,0.,11.);assert(a>=prior&&a<=11.);prior=a;}
    struct Solid{double X,Z,W,Span,H;};std::array<Solid,2> solids{};unsigned n=0;
    ChairSolids([&](double x,double z,double w,double span,double h){assert(n<2);solids[n++]={x,z,w,span,h};});
    assert(n==2&&solids[0].W==54.&&solids[1].W==8.&&solids[1].Span==53.);
    unsigned cuts=0;for(int style:{1,2}){
        std::array<double,4> top{};
        const bool ok=CutLegs(style,[&](bool,double x,double y,double z,double w,double h,double turn){
            const unsigned idx=(x>0?2u:0u)+(y>0?1u:0u);
            assert(std::abs(x)==20.&&std::abs(y)==20.&&h>0.&&w>0.&&w<=7.&&std::abs(turn)<=45.);
            assert(std::abs(z-h/2.-top[idx])<1.e-10);
            top[idx]=z+h/2.;++cuts;
        });
        assert(ok);for(auto z:top)assert(std::abs(z-42.)<1.e-10);
    }
    assert(!CutLegs(0,[](auto...){assert(false);}));
    unsigned stitches=0;for(int style:{0,1,2}){
        unsigned faces[2]{};
        Embroider([&](Thread,double x,double y,double z,double w,double h,double roll){
            assert(std::isfinite(x+y+z+w+h+roll)&&w>0.&&h>0.);
            assert(std::abs(std::abs(x+23.)-3.08)<.5&&std::abs(y)<=17.&&z>=56.&&z<=92.);
            ++faces[x> -23.];++stitches;
        },style);
        assert(faces[0]==faces[1]&&faces[0]>20);
    }
    Embroider([](auto...){assert(false);},-1);Embroider([](auto...){assert(false);},3);
    std::cout<<"PASS "<<fits<<" bounded game chair fit samples, "<<cuts<<" contiguous leg segments, "<<stitches<<" mirrored ornamental stitch placements, two solid envelopes, malformed/style refusal\n";
}
