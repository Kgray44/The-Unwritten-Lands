#include "../../Source/UnwrittenLands/Architect/PlacementRuler.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <cmath>
using namespace Architect::Ruler;
using Keystone::Microns;
namespace K=Keystone;

int main()
{
    assert(K::ReadLength(.001,K::Unit::Millimetres)==1);
    assert(K::ReadLength(.125,K::Unit::Inches)==3175);
    assert(K::ReadLength(2.,K::Unit::Metres)==2'000'000);
    assert(!K::ReadLength(.0005,K::Unit::Millimetres));
    assert(!K::ReadLength(std::numeric_limits<double>::infinity(),K::Unit::Metres));
    assert(!K::ReadLength(1.,static_cast<K::Unit>(99)));
    assert(!K::ReadLength(1001.,K::Unit::Metres));
    const auto Mixed=K::Display(1,K::Unit::Inches);
    assert(Mixed && Mixed->Original==1 && Mixed->Approximate);
    const auto Exact=K::Display(3175,K::Unit::Inches);
    assert(Exact && !Exact->Approximate && Exact->Text=="1/8 in");
    assert(K::Display(3175,K::Unit::Millimetres)->Text=="3.175 mm");
    assert(K::Compare(10000,100,10000,100)==K::Fit::Within);
    assert(K::Compare(10100,100,10000,100)==K::Fit::Measure);
    assert(K::Compare(10201,100,10000,100)==K::Fit::Outside);
    assert(K::Compare(10000,-1,10000,100)==K::Fit::Invalid);
    Number Dial;
    assert(Dial.Begin(1,true) && !Dial.Inches && Dial.Value()==1);
    Dial={}; assert(Dial.Begin(-3175,true) && Dial.Inches);
    assert(Dial.Edit(Action::Next) && Dial.Edit(Action::More) && Dial.Value()==-6350);
    Dial={}; assert(Dial.Begin(Limit,false));
    Dial.Cursor=1; assert(Dial.Edit(Action::More) && !Dial.Within() && Dial.Value()==3'000'000);
    assert(Dial.Edit(Action::Less) && Dial.Within() && Dial.Value()==Limit);
    Dial.Ticks=std::numeric_limits<Microns>::max();const auto Invalid=Dial;
    assert(!Dial.Within() && !Dial.Edit(Action::More) && Dial==Invalid && Dial.Value()==0);
    Dial.Ticks=-1; assert(!Dial.Within() && !Dial.Edit(Action::Less));
    Dial={}; assert(Dial.Begin(3175,true)); Dial.Ticks=799; assert(Dial.Representable() && !Dial.Within());
    Dial.Ticks=800; assert(!Dial.Representable() && !Dial.Edit(Action::More));
    std::size_t Cases=0;
    for (unsigned Metric=0;Metric<4;++Metric) for (unsigned Imperial=0;Imperial<4;++Imperial)
    for (int Sign:{-1,1}) for (Field Axis:{Field::Along,Field::Across})
    {
        Position P; assert(!P.Offset(Sign,false));P.Active=true;P.Focus=Axis;P.Step=Metric;
        const Microns M=Distance(Metric,false),I=Distance(Imperial,true);
        assert(P.Offset(Sign,false));P.Step=Imperial;assert(P.Offset(-Sign,true));
        auto& V=Axis==Field::Along ? P.Along : P.Across;
        assert(V==Sign*(M-I));assert(P.Offset(Sign,true));P.Step=Metric;assert(P.Offset(-Sign,false)&&V==0);
        V=Sign*(Limit-M);assert(P.Offset(Sign,false) && V==Sign*Limit);
        const auto Before=P;assert(!P.Offset(Sign,false) && P==Before);
        assert(P.Entry.Begin(V,false));assert(!P.Offset(-Sign,false));
        ++Cases;
    }
    std::printf("PASS %zu exact metric/imperial axis reversals, two metre limit, digit correction, measurement uncertainty and invalid dial refusal\n",Cases);
}
