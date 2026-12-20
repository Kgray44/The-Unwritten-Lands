// No synthetic log placement. Exercise the actual six-section shape
// in isolation with prescribed leaf arrivals and a rotated island basis.
#include "Verdant/Zephyr/TrunkAir.h"
#include "Verdant/Relics/Bodies.h"
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error Keep assertions
#endif

namespace Z=Verdant::Zephyr;
namespace A=Z::TrunkAir;
namespace L=Z::LeafSlide;
using Z::V;

int main()
{
    const auto vec=[](Verdant::Relics::Point p){return V{p.X,p.Y,p.Z};};
    A::Sample site{{-204.,127.,58.},{0.,1.,0.},{-.8,0.,.6},{.6,0.,.8},{}};
    for (unsigned i=0;i<site.Bole.size();++i)
    {
        const auto& c=Verdant::Relics::Bodies::OverturnBody.Segments[i];
        site.Bole[i]={vec(c.A),vec(c.B),c.Radius};
    }
    const auto world=[&](V v){return site.Origin+site.Forward*v.X+site.Side*v.Y+site.Up*v.Z;};
    const auto gap=[&](V p){
        double margin=100.;
        for(const auto& s:site.Bole)
        {
            const V q=site.Axes(p-site.Origin)-s.A,d=s.B-s.A;
            const V delta=q-d*std::clamp(A::Dot(q,d)/d.Squared(),0.,1.);
            margin=std::min(margin,std::sqrt(delta.Squared())-s.Radius);
        }
        return margin;
    };
    int samples=0,slides=0;
    for (const auto& segment:site.Bole)
    for (double t:{0.,.01,.5,.99,1.})
    for (int sign:{-1,1})
    for (int k=0;k<4;++k)
    for (int rate:{24,60,120})
    {
        const V centre=segment.A+(segment.B-segment.A)*t;
        Z::Flake leaf{};
        leaf.Life=5.;leaf.Parent=123;leaf.Type=Z::Kind(k);
        leaf.Length=k==0?.13:k==1?.09:k==2?.017:.04;
        leaf.P=world(centre+V{0.,.55*sign,.03});
        leaf.Velocity=site.Side*(-3.*sign)+site.Forward*.4;
        bool caught=false;
        for(int i=0;i<rate/4;++i)
        {
            const V prior=leaf.P;
            leaf.P=leaf.P+leaf.Velocity*(1./rate);
            leaf.Age+=1./rate;
            leaf.Angle+=.17;
            const double v2=leaf.Velocity.Squared();
            const auto hit=L::Deflect(site,prior,leaf);
            assert(hit!=L::Result::Embedded && leaf.Velocity.Squared()<=v2+1.e-12);
            caught|=hit==L::Result::Slide;
            assert(gap(leaf.P)>=.59*leaf.Length-1.e-9);
            for(const auto& vertex:Z::Blade(leaf,1.)) assert(gap(vertex.Point)>0.);
            ++samples;
        }
        assert(caught);
        ++slides;
    }
    Z::Flake leaf{};
    leaf.Parent=1;leaf.Life=4.;leaf.Length=.08;
    const auto& rod=site.Bole[2];
    V mid=(rod.A+rod.B)*.5;
    const V start=world(mid+V{0.,2.,0.});
    leaf.P=world(mid-V{0.,2.,0.});
    const auto saved=leaf;
    assert(L::Deflect(site,start,leaf)==L::Result::Slide && gap(leaf.P)>.04);
    for(auto type:{Z::Kind::Drop,Z::Kind::Bee,Z::Kind::Gnat,Z::Kind::Twig})
    {
        auto other=saved;
        other.Type=type;
        assert(L::Deflect(site,start,other)==L::Result::Free && (other.P-saved.P).Squared()==0.);
    }
    leaf=saved;
    leaf.State=Z::Phase::Float;
    assert(L::Deflect(site,start,leaf)==L::Result::Free);
    leaf=saved;
    leaf.P=world(mid+V{0.,0.,1.});
    assert(L::Deflect(site,start,leaf)==L::Result::Free);
    A::Effect effect{};
    A::Motion trial{&site,&effect,true};
    leaf.P=world(mid);
    trial(leaf,{},1./24);
    assert(!leaf.Active() && effect.Embedded==1);
    leaf=saved;
    leaf.P=world(mid+V{0.,.26,0.});
    leaf.Velocity=site.Side*(-3.);
    auto control=leaf;
    A::Motion{&site}(control,{},1./24);
    trial(leaf,{},1./24);
    assert(gap(control.P)<0. && gap(leaf.P)>.04 && effect.Sliding==1 && leaf.Parent==1);
    const auto fan=Z::Blade(leaf,1.);
    Z::Framing view{leaf.P-V{3.,0.,0.},{1.,0.,0.},{0.,1.,0.},{0.,0.,1.},1.};
    auto twin=leaf;
    effect.ObserveFan(twin,fan,view);
    assert(!effect.Drawn);
    effect.ObserveFan(leaf,fan,view);
    assert(effect.Drawn==1 && effect.Framed==1 && effect.FirstParent==leaf.Parent);
    view.Forward=view.Forward*(-1.);
    assert(!view.Contains(fan));
    std::printf("PASS %d arrivals, %d moving samples, %d fan vertices, control gap %.4f m, slide %.4f m\n",
                slides,samples,samples*Z::Stride,gap(control.P),gap(leaf.P));
}
