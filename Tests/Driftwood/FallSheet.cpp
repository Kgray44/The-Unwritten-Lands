// Portable test. The design profile comes from Terra's 204 main drop.
// Synthetic kinematics exercise the interface. This is not a live sample.
#include "../../Source/UnwrittenLands/Driftwood/FallSheet.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace F=Driftwood::Falls;
using F::P;
struct Ground
{
    struct DropData {int Upper,Lower,Pool,Tail;};
    struct Node {double X{},Y{},RightM{},LeftM{};};
    std::array<Node,101> Line{};
    Ground()
    {
        Line[91]={245.28916,188.99200,2.,2.};
        Line[92]={241.95378,188.14558,4.,4.};
        Line[94]={236.,186.65,5.,5.};
        Line[100]={222.,183.,3.,3.};
    }
    bool Valid() const {return true;}
    std::uint64_t ChartSignature() const {return 0x0d00d8c533d6926bull;}
    std::uint64_t Digest() const {return 0x11d2968f1251e085ull;}
    auto Drop(int r) const {return r==0 ? std::optional<DropData>{DropData{91,92,94,100}} : std::nullopt;}
    const auto& Course(int) const {return Line;}
};
struct Wet
{
    bool Valid=true,IsCreek=true;
    P ParticleVelocity{},Normal{0.,0.,1.};
    double SurfaceZ=3794.619;
};

int main()
{
    const auto cm=[](double x,double y,double z){return P{100.*x,100.*y,100.*z};};
    Ground g;
    const auto site=F::locate(g,0,12,77,cm);
    assert(site && !F::locate(g,1,12,77,cm) && !F::locate(g,0,0,77,cm));
    const auto s=*site;
    const auto a=s.LipAxis+P{0.,0.,4727.782},b=s.FootAxis+P{0.,0.,3794.619};
    const P d=s.FootAxis-s.LipAxis;
    const P side=P{-d.Y,d.X,0.}*(1./d.length());
    const double time=std::sqrt(2.*(a.Z-b.Z)/981.);
    const P initial=d*(1./time),incoming=initial+P{0.,0.,-981.*time};
    F::Feed f{s.Id,8.,.35,time,{a-side*155.,a+side*155.},{b-side*165.,b+side*165.},
              initial,incoming,true,true,true};
    F::Sheet result;
    Wet water;
    int count=0;
    const auto run=[&](const F::Feed& flow){
        return F::present(s,s.Id,8.,flow,water,result,P{},.63,
            [&](double t,P,P lip,P impact,P velocity,double q,double h,const Wet& hit)
            {
                assert(t==8. && (lip-a).length()<1.e-7 && (impact-b).length()<1.e-7);
                assert(velocity.Z==incoming.Z && q==flow.RateM3s && h==.63 && &hit==&water);
                ++count;
            });
    };
    assert(run(f) && result.Ready && count==1);
    const auto& v=result.Vertices;
    assert((v.front().PositionCm-f.Lip.MinusCm).length()==0.);
    assert((v.back().PositionCm-f.Impact.PlusCm).length()==0.);
    const double watt=result.NormalWattsPerM;
    const double froth=v.back().Foam;
    for (const auto& p:v)
    {
        assert(std::abs(p.Normal.length()-1.)<1.e-9 && p.Opacity>=0. && p.Opacity<=1.);
        assert(p.Foam>=0. && p.Foam<=1. && p.ThicknessCm>0.);
    }
    assert(v.front().ThicknessCm>v.back().ThicknessCm);
    auto high=f;
    high.RateM3s*=2.;
    assert(run(high) && result.NormalWattsPerM==2.*watt && v.back().Foam>froth && count==2);
    auto flush=f;
    flush.Lip={a-side*200.,a+side*200.};
    assert(run(flush) && count==3);
    flush.Lip.MinusCm=flush.Lip.MinusCm-side*.001;
    assert(!run(flush) && !result.Ready && count==3);
    for (int i=0;i<14;++i)
    {
        auto bad=f;
        water=Wet{};
        switch(i)
        {
        case 0: bad.PoolWet=false;break;
        case 1: bad.Id.Terrain++;break;
        case 2: bad.Seconds+=.01;break;
        case 3: bad.CorridorClear=false;break;
        case 4: bad.RateM3s=0.;break;
        case 5: bad.Id.WaterRevision++;break;
        case 6: bad.IncomingCmS.Z=0.;break;
        case 7: bad.FlightSeconds=std::numeric_limits<double>::quiet_NaN();break;
        case 8: std::swap(bad.Impact.MinusCm,bad.Impact.PlusCm);break;
        case 9: water.Valid=false;break;
        case 10: water.IsCreek=false;break;
        case 11: water.SurfaceZ+=10.;break;
        case 12: bad.Id.World++;break;
        case 13: bad.ReleaseCmS=initial*10.;break;
        }
        assert(!run(bad) && !result.Ready && count==3);
    }
    std::printf("Vertex count %zu, toe load %.2f W/m. All invalid inputs withheld.\n",v.size(),watt);
}
