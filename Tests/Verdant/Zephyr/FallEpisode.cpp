// C++20 functional fixture for one view switching between two live lips.
#include "Verdant/Zephyr/Plunge.h"
#include <cassert>
#include <vector>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace P=Verdant::Zephyr::Plunge;

struct Batch
{
    struct Drop { bool FallStrike; float Age; double X; };
    std::vector<Drop> Items;
    template<class Predicate>
    void RemoveAll(Predicate remove) {std::erase_if(Items,remove);}
};

int main()
{
    const P::Feed a{{-190.,0.,730.},{0.,0.,130.},{210.,0.,-850.},1.5,.72,
                    {true,130.,{0.,0.,1.},{40.,0.,0.}},true};
    auto b=a;
    b.LipCm.X+=500.;
    b.ImpactCm.X+=500.;
    P::Source gate;
    Batch drops;
    const auto emit=[&](double now,const P::Feed& f)
    {
        return gate.Emit(now,f,f.ImpactCm,1.,640,[&](const P::Launch& d)
        {
            assert(d.Age<=0.f);
            drops.Items.push_back({true,d.Age,d.Start.X});
        });
    };
    assert(emit(3.,a)==4);
    const auto sequence=gate.Sequence;
    const double next=gate.Next;
    assert(emit(2.99,b)==0 && emit(3.,a)==0);
    auto dry=b;
    dry.Inland=false;
    assert(emit(1.,dry)==0 && emit(3.,a)==0);
    assert(gate.Last==3. && gate.Next==next && gate.Sequence==sequence);
    assert(drops.Items.size()==4);

    drops.Items[0].Age=.01f; // detached before selection changed
    drops.Items[1].Age=0.f; // still pending at the exact boundary
    drops.Items.push_back({false,-.01f,17.}); // another emitter
    drops.Items.push_back({false,.01f,23.});
    gate.Retire(drops,false);
    gate.Retire(drops,false);
    assert(drops.Items.size()==3 && drops.Items[0].FallStrike && drops.Items[0].Age>0.f);
    assert(drops.Items[1].X==17. && drops.Items[2].X==23.);
    assert(gate.Sequence==sequence && gate.Next==next && gate.Last==3.);
    assert(!emit(3.,b) && !emit(2.99,b) && !emit(3.01,b));
    assert(emit(next,b)==4 && !emit(next,a));
    for (unsigned i=3;i<7;++i) assert(drops.Items.at(i).X>400.);
    gate.Retire(drops,true);
    assert(drops.Items.size()==2 && drops.Items[0].X==17. && drops.Items[1].X==23.);
    assert(gate.Last<0. && gate.Next==0. && gate.Sequence==P::Source{}.Sequence);
    assert(emit(0.,b)==4 && !emit(0.,b));
}
