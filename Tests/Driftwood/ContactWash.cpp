#include "../../Source/UnwrittenLands/Driftwood/ContactWake.h"
#include "../../Source/UnwrittenLands/Verdant/Zephyr/Wash.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace D=Driftwood::Contact;
namespace Z=Verdant::Zephyr::Wading;

// Vertical two-foot landings, no horizontal force to mask a lost strike.
// Count actual allocations by the same Zephyr contact method used by Shore.
static unsigned drop(int hz,int offset,double speed,bool immediate)
{
    D::Impacts impacts;
    Z::Trail wash;
    Z::Water water{true,0.,{0.,0.,1.},{}};
    for (auto& foot:impacts.limb)
        foot.sample(.8,false,.08,0.,-.08,.3);
    int accepted=0;
    unsigned bursts=0;
    for (int frame=0;frame<=hz/8;++frame)
    {
        const double time=1.+double(frame)/hz;
        const double d=.5+speed*(frame+.01*offset)/hz;
        const double w=Z::Ease(0.,3.5,d);
        double entry[2]{};
        for (int i=0;i<2;++i)
        {
            auto& foot=impacts.limb[i];
            entry[i]=100.*(immediate ? foot.update(true,-.01*d,.01*speed) :
                foot.sample(time,true,-.01*d,.01*speed,.01*d,.30));
        }
        const int side=impacts.choose(time,w>.03 ? entry[0]:0.,w>.03 ? entry[1]:0.);
        if (side>=0)
        {
            ++accepted;
            assert(time<=1.060 && std::abs(entry[side]-speed)<.001);
        }
        for (int i=0;i<2;++i)
        {
            const auto count=wash.Contact(time,unsigned(i),{0.,i ? 13.:-13.,0.},{0.,0.,-speed},{0.,0.,-speed},
                                          side==i ? entry[i]:0.,std::min(30.,d),w,1.,water);
            if (side==i) impacts.record(time,count);
            if (count) ++bursts;
        }
    }
    assert(!impacts.waiting() && accepted<=1 && bursts<=1);
    if (!immediate) assert(accepted==1 && bursts==1);
    return bursts;
}

static void shallows()
{
    D::Impacts contacts;
    Z::Trail wash;
    Z::Water water{true,0.,{0.,0.,1.},{}};
    auto& left=contacts.limb[0];
    auto& right=contacts.limb[1];
    left.sample(.98,false,.06,0.,-.06,.01);
    right.sample(.98,false,.09,0.,-.09,.04);
    const auto edge=D::Impacts::score(320.,Z::Ease(0.,3.5,1.),.01);
    const auto pool=D::Impacts::score(230.,Z::Ease(0.,3.5,3.),.03);
    assert(contacts.choose(.99,edge,pool)==1 && contacts.choose(.99,pool,edge)==0);
    // Zephyr also retains fast skims. Use a real, low-energy strike
    // below both optical gates to exercise an empty allocation.
    const auto skim=left.sample(1.,true,-.01,.65,.01,.01);
    assert(contacts.choose(1.,skim,0.)==0);
    contacts.record(1.,wash.Contact(1.,0,{},{},{},100.*skim,1.,Z::Ease(0.,3.5,1.),1.,water));
    assert(wash.Live==0);
    // Opposite sole stops 1 cm above the bed before reaching 3.5 cm.
    assert(!right.sample(1.02,true,-.012,2.3,.012,.04));
    assert(!right.sample(1.03,true,-.030,1.8,.030,.04));
    const auto stamp=right.sample(1.04,true,-.030,0.,.030,.04);
    assert(stamp==2.3 && contacts.choose(1.04,0.,stamp)==1);
    contacts.record(1.04,wash.Contact(1.04,1,{},{},{},100.*stamp,3.,Z::Ease(0.,3.5,3.),1.,water));
    assert(wash.Live>0 && contacts.choose(1.07,2.,0.)<0);
    assert(!right.sample(1.05,true,-.030,0.,.030,.04));
}

int main()
{
    shallows();
    unsigned old=0,now=0;
    for (int rate:{24,30,60,120}) for (double speed:{140.,230.,320.})
    for (int phase=0;phase<100;++phase)
    {
        old+=drop(rate,phase,speed,true);
        now+=drop(rate,phase,speed,false);
    }
    assert(now==1200 && old<now);
    D::Crossing toe;
    toe.sample(.9,false,.04,0.,-.04,.20);
    assert(toe.sample(1.,true,-.006,2.1,.006,.2)==0.);
    assert(toe.sample(1.02,true,-.04,.75,.04,.2)==2.1);
    assert(toe.sample(1.03,true,-.05,2.,.05,.2)==0.);
    toe.sample(2.,true,.04,0.,-.04,.02);
    assert(toe.sample(2.01,true,-.02,1.9,.02,.02)==1.9);
    for (int reason=0;reason<6;++reason)
    {
        toe.sample(3.,false,.04,0.,-.04,.2);
        toe.sample(3.01,true,-.006,2.,.006,.2);
        assert(toe.pending==2.);
        const double time=reason==0 ? 3.08:reason==1 ? 3.005:3.02;
        const double closing=reason==2 ? -.4:reason==3 ? std::numeric_limits<double>::quiet_NaN():1.;
        assert(!toe.sample(time,reason!=4,-.04,closing,.04,reason==5 ? 0.:.2));
        assert(!toe.pending);
        assert(!toe.sample(3.09,true,-.06,2.,.06,.2));
    }
    std::printf("Vertical contacts producing a single burst %u -> %u of 1200.\n",old,now);
}
