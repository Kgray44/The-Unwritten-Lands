#include "Composer.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#undef assert
#define assert(X) do { if (!(X)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#X); std::exit(1); } } while(false)
using namespace Ingenuity::Forge;

static void Add(Composer& J,Kind K)
{
    J.Pick(K);
    assert(J.Commit());
}
static void Axle(Composer& J)
{
    Add(J,Kind::Bearing);
    Add(J,Kind::Shaft);
}
static void Run(Composer& J,int Count=240)
{
    J.Turn();
    assert(J.Power.Turning);
    for (int I=0;I<Count;++I)
    {
        assert(J.Power.Advance(J.Built,J.Network,1./60.));
        assert(std::abs(J.Power.Balance(J.Network))<1.e-8 && J.Power.HeatJ>=0.);
    }
}
int main()
{
    Composer J;
    Add(J,Kind::Gear);
    J.Pick(Kind::Gear);
    J.Variant(1);J.Variant(1);
    J.Translate({0.,60.,0.});
    assert(J.Blocked && !J.Commit()); // tooth against tooth
    J.Raw.Spin=Tau/80.;
    J.PlacePreview();
    assert(!J.Magnet && J.Signal==State::Good);
    const double Max=J.Contacts[0].Contact.ForceN;
    J.Translate({4.,0.,0.});
    assert(J.Signal==State::Limited && J.Contacts[0].Contact.ForceN==.5*Max);
    J.Translate({0.,-1.,0.});
    assert(J.Signal==State::Block && !J.Commit());
    J.Translate({0.,11.,0.});
    assert(!J.Contacts[0].Connected());
    J.Translate({0.,-10.,0.});
    assert(J.Commit());
    Axle(J);
    Add(J,Kind::Generator);
    J.Select(0);
    Add(J,Kind::Crank);
    J.Turn();
    assert(!J.Power.Turning); // driver has no support
    Axle(J);
    Run(J);
    assert(J.Network.Ratios[1]==-.5 && J.Power.LightJ>0.);
    std::printf("Unsnapped partial %.2f N, output %.5f W, ratio %.3f, energy %.5f J, losses %.5f J\n",
        Max*.5,J.Power.OutputW,J.Network.Ratios[1],J.Power.LightJ,J.Power.HeatJ);
    J.Select(1);
    J.Edit();
    const auto Stable=J.Ghost.Id;
    J.Translate({8.,0.,0.});
    assert(J.Commit() && J.Built.Parts[1].Id==Stable);
    J.Turn();
    assert(J.Power.Turning && J.Network.Ratios[1]==0.);
    J.History(false);
    assert(J.Built.Parts[1].Id==Stable);
    Run(J);
    assert(J.Power.OutputW>0.);
    J.History(true);
    assert(J.Built.Parts[1].Pos.X==12.);
    J.History(false);
    J.Select(1);
    J.Remove();
    J.Pick(Kind::Gear);
    J.Variant(1);J.Variant(1);
    J.Magnet=true;
    J.PlacePreview();
    assert(J.Candidates>=1);
    assert(J.Commit() && J.Built.Parts[J.Active].Id>Stable);
    Run(J);
    assert(J.Power.OutputW>0.);
    // A 20:40 followed by another 20:40 on a second axial plane.
    J.Magnet=false;
    J.Pick(Kind::Gear);
    J.Translate({15.,0.,0.});
    assert(J.Commit());
    J.Pick(Kind::Gear);
    J.Translate({15.,60.,0.});
    J.Variant(1); J.Variant(1);
    J.Raw.Spin=Tau/80.;
    J.PlacePreview();
    assert(J.Commit());
    const int Output=J.Active;
    Axle(J);
    Add(J,Kind::Generator);
    Run(J);
    assert(J.Network.Ratios[Output]==.25 && J.Power.OutputW>0.);
    std::printf("Compound 20:40 x 20:40 ratio %.2f, %.3f W\n",J.Network.Ratios[Output],J.Power.OutputW);
    for(auto KindOf : {Kind::Sprocket,Kind::Pulley})
    {
        Composer C;
        Axle(C);
        Add(C,Kind::Crank);
        Add(C,KindOf);
        C.Pick(KindOf);
        C.Variant(1); C.Variant(1);
        C.Translate({0.,80.,0.});
        assert(C.Commit());
        Axle(C);
        Add(C,Kind::Generator);
        C.Select(3);C.RouteWheel();
        C.Cycle();C.RouteWheel();
        assert(C.Preview.Engaged && C.Commit());
        Run(C);
        assert(C.Power.OutputW>0. && C.Network.Ratios[4]==.5);
        std::printf("%s length %.4f cm, %.3f W\n",Name(KindOf),C.Network.Tracks[0].Length,C.Power.OutputW);
        C.Tension(1);
        assert(!C.Built.Routes);
        Run(C);
        assert(C.Power.OutputW==0.);
    }
}
