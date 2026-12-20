// C++20 with 0d093bf7 Zephyr and V6 Bodies.h at dd64a023.
// Borrow only the numeric body geometry. No island, planting or live claim.
#include "Verdant/Zephyr/TrunkAir.h"
#include "Verdant/Relics/Bodies.h"
#include <cassert>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace A=Verdant::Zephyr::TrunkAir;
namespace Z=Verdant::Zephyr;
using Z::V;

int main()
{
    const auto vec=[](Verdant::Relics::Point p){return V{p.X,p.Y,p.Z};};
    A::Sample s{{4.,5.,1.},{0.,1.,0.},{-1.,0.,0.},{0.,0.,1.},{}};
    for (unsigned i=0;i<s.Bole.size();++i)
    {
        const auto& p=Verdant::Relics::Bodies::OverturnBody.Segments[i];
        s.Bole[i]={vec(p.A),vec(p.B),p.Radius};
    }
    A::Borrow view{s,&s,14,100};
    assert(view.For(&s,14,100)==&view.Shape && !view.For(&s,15,100));
    assert(!view.For(&s,14,101) && !view.For(&view,14,100));
    const A::Motion row{&s};
    for (double x:{1.1,2.8,4.17,5.21})
    {
        const auto point=s.Origin+s.Forward*x+s.Side*.48+s.Up*.14;
        const auto wind=s.Side*4.;
        assert(s.Shelter(point,wind)>.8 && s.Shelter(point,wind*(-1.))==0.);
        assert(s.Shelter(point,{})==0. && s.Shelter(point+s.Up*1.8,wind)==0.);
        const Z::Sunbeam low{(s.Side*(-1.)+s.Up*.18).Unit(),.74};
        const Z::Sunbeam high{(s.Side*(-1.)+s.Up*1.8).Unit(),.74};
        Z::Flake f;
        f.P=point;f.Life=5.;f.Length=.08;f.SunAccess=.62;f.Type=Z::Kind::Pollen;
        assert(row.Filter(f,low).Scatter(f)<.01);
        assert(row.Filter(f,high).Scatter(f)==high.Scatter(f));
        assert(A::Motion{}.Filter(f,low).Scatter(f)==low.Scatter(f));
        for (auto kind:{Z::Kind::Maple,Z::Kind::Drop,Z::Kind::Tuft})
        {
            f.Type=kind;
            auto a=f,b=f;
            Z::Move(a,{wind,.4},1./60.);
            row(b,{wind,.4},1./60.);
            assert(A::Dot(a.Velocity-b.Velocity,wind)>0.);
            // The original tuft flight derives its loft and pulse from
            // speed. Drop gravity and maple fall are wind-independent.
            if (kind==Z::Kind::Tuft)
            {
                auto expected=f;
                const auto reduced=wind*(1.-.44*s.Shelter(point,wind));
                Z::Move(expected,{reduced,.4},1./60.);
                assert(b.P.Z<a.P.Z && b.P.Z==expected.P.Z && b.Velocity.Z==expected.Velocity.Z);
            }
            else assert(a.P.Z==b.P.Z);
        }
        f.Type=Z::Kind::Birch;
        f.State=Z::Phase::Rest;
        f.Cling=1.8;
        auto a=f,b=f;
        const Z::Breeze damp{wind,.5,0.,.5};
        for (int i=0;i<60;++i){Z::Move(a,damp,1./60.);row(b,damp,1./60.);}
        assert(a.Cling<b.Cling && b.Cling<1.4 && b.State==Z::Phase::Rest);
        A::Effect evidence{};
        const A::Motion measured{&s,&evidence};
        auto observed=f;
        for (int i=0;i<60;++i) measured(observed,damp,1./60.);
        assert(observed.Cling==b.Cling && observed.Age==b.Age && observed.State==b.State);
        assert(evidence.Sheltered==60 && evidence.Retained==60 && evidence.PeakLee>.8);
        assert(std::abs((b.Cling-a.Cling)-60.*evidence.PeakCling)<1.e-10);
        auto rainy=f;
        rainy.LocalRain=.8;
        measured(rainy,damp,1./60.);
        assert(rainy.Cling==f.Cling && evidence.Retained==60);
        f.State=Z::Phase::Float;
        f.Velocity={.3,-.5,0.};
        a=f;b=f;
        Z::Move(a,damp,1./60.);row(b,damp,1./60.);
        assert((a.P-b.P).Squared()==0. && (a.Velocity-b.Velocity).Squared()==0.);
        f.State=Z::Phase::Air;
        f.Type=Z::Kind::Dust;
        row(f,damp,1./60.);
        assert(!f.Active());
    }
}
