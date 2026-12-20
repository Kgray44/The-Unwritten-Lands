// Compare the same airborne arrivals at the installed spruce geometry.
// Original sphere and folded treatment each keep their own velocity history.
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
using Fan=std::array<Z::Vertex,Z::Stride>;

struct Run
{
    int Arrivals{},Steps{},Contacts{};
    double Worst{},Total{};
};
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
    const auto local=[&](V p){return site.Axes(p-site.Origin);};
    // Independent point-to-axis distance on full-size submitted vertices.
    const auto gap=[&](V p){
        double margin=100.;
        for(const auto& s:site.Bole)
        {
            const V q=local(p)-s.A,d=s.B-s.A;
            const V delta=q-d*std::clamp(A::Dot(q,d)/d.Squared(),0.,1.);
            margin=std::min(margin,std::sqrt(delta.Squared())-s.Radius);
        }
        return margin;
    };
    const auto verify=[&](const Fan& from,const Fan& to){
        double least=100.;
        for(int i=0;i<Z::Stride;++i)
        {
            least=std::min(least,gap(to[i].Point));
            // Test moving edges and triangle interiors between poses.
            const auto j=i==Z::Rim ? 1 : i+1;
            const auto inside=[&](const Fan& fan){
                return (fan[i].Point+fan[j].Point+fan[0].Point)*(1./3.);
            };
            assert(gap((from[i].Point+to[i].Point)*.5)>=-1.e-8);
            assert(gap((inside(from)+inside(to))*.5)>=-1.e-8);
            assert(gap((to[i].Point+to[j].Point)*.5)>=-1.e-8);
        }
        assert(least>=-1.e-8);
        return least;
    };
    Run runs[2]{};
    for (int mode:{0,1})
    {
        auto& stats=runs[mode];
        for (const auto& s:site.Bole)
        for (double along:{0.,.01,.5,.99,1.})
        for (int sign:{-1,1})
        for (int k=0;k<4;++k)
        for (int rate:{24,60,120})
        for (int phase:{0,1,2,3})
        {
            Z::Flake f{};
            f.Life=5.;f.Parent=123;f.Type=Z::Kind(k);
            f.Length=k==0?.13:k==1?.09:k==2?.017:.04;
            f.P=world(s.A+(s.B-s.A)*along+V{0.,.55*sign,.03});
            f.Velocity=site.Side*(-3.*sign)+site.Forward*.4;
            f.PhaseRad=1.37*phase;
            f.Angle=phase*.87;
            f.Tint=.31*phase;
            auto fan=Z::Blade(f,1.);
            bool caught=false;
            for(int step=0;step<rate/4;++step)
            {
                const auto old=f;
                f.P=f.P+f.Velocity*(1./rate);
                f.Age+=1./rate;
                f.Angle+=(k==3 ? 19. : 3.2)/rate;
                const auto result=mode ? L::Fit(site,old,f) : L::Deflect(site,old.P,f);
                assert(result!=L::Result::Embedded && f.Velocity.Squared()<=old.Velocity.Squared()+1.e-10);
                const auto next=Z::Blade(f,1.);
                const double nearest=verify(fan,next);
                ++stats.Steps;
                fan=next;
                if (result!=L::Result::Slide) continue;
                ++stats.Contacts;
                stats.Worst=std::max(stats.Worst,nearest);
                stats.Total+=nearest;
                caught=true;
            }
            assert(caught);
            ++stats.Arrivals;
        }
        std::printf("%s arrivals %d steps %d contacts %d mean_mm %.4f worst_mm %.4f\n",
            mode ? "fold" : "sphere",stats.Arrivals,stats.Steps,stats.Contacts,
            1000.*stats.Total/stats.Contacts,1000.*stats.Worst);
    }
    assert(runs[1].Worst<runs[0].Worst && runs[1].Total/runs[1].Contacts<runs[0].Total/runs[0].Contacts);
    // Independent oblique approaches include genuine misses, shallow
    // glances and end caps. Do not require the sphere's false hits.
    for (int mode:{0,1})
    {
        Run stats{};
        unsigned seed=1231234;
        const auto draw=[&](){seed=1664525*seed+1013904223;return double(seed)/4294967296.;};
        constexpr int rates[]={24,30,60,90,120};
        for (int i=0;i<4500;++i)
        {
            const auto& section=site.Bole[i%6];
            const double along=draw();
            const double phase=draw()*3.2;
            const int k=(i/6)%4,rate=rates[i%5],sign=i%7<3 ? -1 : 1;
            Z::Flake leaf{};
            leaf.Velocity=site.Forward*(draw()*4.-2.);
            leaf.Velocity=leaf.Velocity+site.Side*(-sign*(1.+draw()*4.));
            leaf.Velocity=leaf.Velocity+site.Up*(draw()*3.-1.5);
            leaf.P=world(section.A+(section.B-section.A)*along+V{0.,sign*.55,draw()*.8-.4});
            leaf.Parent=789;leaf.Life=5.;leaf.Type=Z::Kind(k);
            leaf.Length=k==0?.13:k==1?.09:k==2?.017:.04;
            leaf.PhaseRad=1.37*phase;leaf.Angle=.87*phase;leaf.Tint=.31*phase;
            auto fan=Z::Blade(leaf,1.);
            bool hit=false;
            for (int j=0;4*j<rate;++j)
            {
                const auto prior=leaf;
                leaf.P=leaf.P+leaf.Velocity*(1./rate);
                leaf.Age+=1./rate;
                leaf.Angle+=(k==3 ? 19. : 3.2)/rate;
                auto result=mode ? L::Fit(site,prior,leaf) : L::Deflect(site,prior.P,leaf);
                assert(result!=L::Result::Embedded && leaf.Velocity.Squared()<=prior.Velocity.Squared()+1.e-10);
                const auto drawn=Z::Blade(leaf,1.);
                const double nearest=verify(fan,drawn);
                fan=drawn;
                if (result!=L::Result::Slide) continue;
                hit=true;
                ++stats.Contacts;
                stats.Total+=nearest;
                stats.Worst=std::max(stats.Worst,nearest);
            }
            if (hit) ++stats.Arrivals;
        }
        assert(stats.Arrivals>0 && stats.Arrivals<4500);
        std::printf("oblique %s contacts %d of 4500 mean_mm %.4f worst_mm %.4f\n",
            mode ? "fold" : "sphere",stats.Arrivals,1000.*stats.Total/stats.Contacts,1000.*stats.Worst);
    }
    Z::Flake f{};
    f.Length=.13;f.Life=5.;f.Parent=123;
    const auto& s=site.Bole[2];
    const V mid=(s.A+s.B)*.5;
    f.P=world(mid+V{0.,2.,0.});
    auto next=f;
    next.P=world(mid-V{0.,2.,0.});
    assert(L::Fit(site,f,next)==L::Result::Slide && local(next.P).Y>0.);
    f.P=world(mid);
    assert(L::Fit(site,f,next)==L::Result::Embedded);
    f.P=world(mid+V{0.,.26,0.});
    f.Velocity=site.Side*(-3.);
    A::Effect effect{};
    A::Motion{&site,&effect,true,true}(f,{},1./24);
    assert(effect.Sliding==1 && f.Active());
    Z::Framing view{f.P-V{3.,0.,0.},{1.,0.,0.},{0.,1.,0.},{0.,0.,1.},1.};
    const auto fan=Z::Blade(f,.71);
    effect.ObserveFan(f,fan,view,&site);
    double nearest=100.;
    for (auto& v:fan) nearest=std::min(nearest,gap(v.Point));
    assert(effect.Framed==1 && std::abs(nearest-effect.NearestM)<1.e-9 && effect.FarthestM==effect.NearestM);
    f.State=Z::Phase::Rest;
    effect.ObserveFan(f,Z::Blade(f,1.),view,&site);
    assert(effect.Drawn==1);
    for (auto kind:{Z::Kind::Twig,Z::Kind::Bee,Z::Kind::Drop})
    {
        f.Type=kind;f.State=Z::Phase::Air;
        auto control=f;
        A::Motion{&site,&effect,true,true}(f,{},1./24);
        A::Motion{&site}(control,{},1./24);
        assert((control.P-f.P).Squared()==0. && (control.Velocity-f.Velocity).Squared()==0.);
    }
}
