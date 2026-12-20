// C++20, V6 65400f72 numeric 451 layout. No fitted mesh or live claim.
#include "Verdant/Zephyr/TrunkAir.h"
#include "Verdant/Relics/Bodies.h"
#include <cassert>
#ifdef NDEBUG
#error Keep assertions
#endif

namespace A=Verdant::Zephyr::TrunkAir;
namespace B=Verdant::Relics::Bodies;
using Verdant::Zephyr::V;

int main()
{
    constexpr auto pad=A::RootPad::Read(B::OverturnBody);
    static_assert(B::OverturnBody.Count==56);
    static_assert(pad.Parts[0].Radius==.01*6.8 && pad.Parts[7].Radius==.01*6.2);
    assert(std::abs(pad.Low.X+.29308)<1.e-9 && std::abs(pad.High.Y-1.45308)<1.e-9);
    assert(!pad.Reached({-.21,.24,.18},{0.,-1.,0.}));
    assert(!pad.Reached({-.21,-2.6,.18},{0.,1.,0.}));
    assert(pad.Reached({-.21,.24,.18},{0.,1.,0.}));
    assert(pad.Reached(pad.Low,{0.,0.,1.}));
    const auto vec=[](Verdant::Relics::Point p){return V{p.X,p.Y,p.Z};};
    A::Sample base{{},{1.,0.,0.},{0.,1.,0.},{0.,0.,1.},{}};
    for (unsigned i=0;i<base.Bole.size();++i)
    {
        const auto& s=B::OverturnBody.Segments[i];
        base.Bole[i]={vec(s.A),vec(s.B),s.Radius};
    }
    auto all=pad;
    all.Low={-10.,-10.,-10.};
    all.High={10.,10.,10.};
    auto trial=base,reference=base;
    trial.Roots=&pad;
    reference.Roots=&all;
    const V origin{-.21,.24,.18};
    const auto key=V{0.,1.,.1}.Unit();
    assert(base.Transmission(origin,key)==1. && trial.Transmission(origin,key)==0.);
    unsigned changed=0;
    for (int x=-4;x<=8;++x) for (int y=-2;y<=8;++y)
    for (double z:{.05,.26,.52,.81}) for (V direction:std::array<V,8>{{
        {1,0,.1},{-1,0,.1},{0,1,.1},{0,-1,.1},{0,0,1},
        {1,-1,.53},{-1,.7,.12},{-.2,-1,.04}}})
    {
        const auto d=direction.Unit();
        const V p{.25*x,.25*y,z};
        assert(base.Shelter(p,d)==trial.Shelter(p,d));
        const double old=base.Transmission(p,d),q=trial.Transmission(p,d);
        assert(q==reference.Transmission(p,d) && q<=old && q>=0.);
        changed+=unsigned(q<old);
    }
    assert(changed>0);
}
