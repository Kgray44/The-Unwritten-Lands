#include "../../Source/UnwrittenLands/Driftwood/ContactWake.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace C=Driftwood::Contact;
static void strike()
{
    C::Impacts hit;
    auto& foot=hit.limb[0];
    // A newly revealed submerged foot, a bobbing wet foot and a
    // character moving with a crest must all remain silent.
    assert(foot.update(false,-.10,2.)==0.);
    assert(foot.update(true,-.06,2.)==0.);
    assert(foot.update(true,.02,0.)==0.);
    assert(foot.update(true,-.01,0.)==0.);
    assert(foot.update(true,.006,-.1)==0.);
    assert(foot.update(true,-.01,1.2)==0.);
    assert(foot.update(true,.12,-.3)==0.);
    assert(foot.update(true,.003,1.)==0.);
    assert(foot.update(true,-.02,1.32)==1.32);
    assert(foot.update(true,-.07,1.32)==0.);
    assert(hit.choose(1.,132.,186.)==1);
    hit.record(1.,0);
    assert(hit.choose(1.,132.,186.)==1);
    hit.record(1.,2);
    assert(hit.choose(1.01,110.,0.)==-1);
    assert(hit.choose(1.28,152.,0.)==0);
    assert(hit.choose(1.5,0.,0.)==-1);
    assert(foot.update(true,.11,1.)==0.);
    assert(foot.update(false,-.10,3.)==0.);
    assert(foot.update(true,.11,1.)==0.);
    assert(foot.update(true,-.01,std::numeric_limits<double>::quiet_NaN())==0.);
}

static void bank()
{
    for (const bool dry:{false,true})
    for (const bool follow:{false,true})
    for (const double gap:{.018,.044,std::numeric_limits<double>::quiet_NaN()})
    {
        C::Crossing sole;
        sole.leave(dry);
        sole.approach(follow,gap);
        const double first=sole.sample(2.,follow,-.04,2.,.04,.09);
        assert(first==(dry && follow && gap>.018 ? 2. : 0.));
        sole.approach(true,.05);
        assert(sole.sample(2.01,true,-.06,2.,.06,.09)==0.);
    }
    C::Crossing thin;
    thin.leave(true);
    thin.approach(true,.026);
    assert(thin.sample(3.,true,-.009,1.,.009,.14)==0.);
    assert(thin.sample(3.03,true,-.039,1.,.039,.14)==1.);
    thin.leave(true);
    thin.approach(true,.05);
    assert(thin.sample(4.,true,-.04,.60,.04,.1)==0.);
}

int main()
{
    bank();
    strike();
    assert(C::torso(.64,-.64,false)==0.);
    assert(C::torso(.96,-.36,false)==1.);
    assert(C::torso(.60,0.,true)>.90);
    assert(C::exposed(.4)==0. && C::exposed(.11)==1.);
    assert(C::exposed(.25)<C::exposed(.16));
    assert(C::pin(1.,0,0.,1.)==0);
    assert(C::pin(.7,0,0.,1.)==1);
    assert(C::pin(.9,1,1.,1.)==1);
    assert(C::pin(1.,-1,0.,1.)==1);
    assert(C::torso(.9,-.4,true)==0.);
    C::Streak t;
    assert(!t.live() && t.weight()==0.);
    t.release(0.,0.,.85,0.,0.,0.,.09,1.,.4,true);
    assert(!t.live()); // comoving
    t.release(0.,0.,.85,0.,.85,0.,.09,1.,.001,true);
    assert(!t.live()); // nearly dry
    for (int rate:{24,30,60,120})
    {
        for (int sign:{-1,1})
        {
            int probes=0;
            const double flow=.75*sign;
            t.release(0.,0.,flow,0.,flow,0.,.222,1.,.9,true);
            assert(t.live() && t.weight()==0.);
            const auto wet=[&](double,double,double& u,double&,double& depth,bool& creek)
            {
                ++probes;
                depth=.7;
                assert(creek && u==flow);
                return true;
            };
            for (int i=1;i<=rate;++i)
            {
                t.advance(1./rate,wet);
                if (i<=rate/2) assert(std::abs(t.x-flow*i/rate)<1.e-9);
                assert(t.weight()>=0. && t.weight()<=.26);
                if (i==rate/6) assert(t.weight()>.24);
            }
            assert(probes>0 && probes<=8 && !t.live());
        }
    }
    t.release(0.,0.,0.,0.,-1.,0.,.09,1.,.3,false);
    assert(t.live() && t.separation(.01,.09)==0. && t.separation(.22,.09)==1.);
    int calls=0;
    const auto bank=[&](double,double,double&,double&,double&,bool&){++calls;return false;};
    t.advance(.1,bank);
    assert(calls==1 && !t.live());
    t.release(0.,0.,-.72,0.,-.72,0.,.12,1.,.4,true);
    t.advance(.25,bank);
    assert(calls==1 && !t.live());
    std::puts("Single contact, pooling, chest, submersion, both flow signs, bank and hitch passed.");
}
