#include "../../Source/UnwrittenLands/Wildlife/RabbitFlight.h"
#include "../../Source/UnwrittenLands/Wildlife/WildEcology.h"
#include <cassert>
#include <cstdio>
#include <vector>

int main()
{
    using namespace Wilds::Hare;
    const auto dry=[](XY){return true;};
    int checked=0;
    for (int degree=0;degree<360;++degree)
    {
        const double a=degree*.017453292519943295;
        const XY v{std::cos(a),std::sin(a)};
        for (double metres:{.02,.6,2.,5.,8.})
        {
            std::vector<XY> one{v.Scale(metres)};
            auto run=Escape(one,v,dry);
            assert(run.Clear==2 && run.Metres==1.8 && run.Direction.Dot(v)<-.99);
            std::vector<XY> pair{one[0],v.Scale(-3.)};
            auto slip=Escape(pair,v,dry);
            assert(slip.Clear==2 && std::abs(slip.Direction.Dot(v))<1.e-7);
            std::reverse(pair.begin(),pair.end());
            assert(slip.Direction.Dot(Escape(pair,v,dry).Direction)>.999);
            std::vector<XY> flanking{v.Scale(metres),XY{-v.Y*2.,v.X*2.}};
            auto evade=Escape(flanking,v,dry);
            assert(evade.Clear>0 && Away(flanking,evade.Direction));
            const auto stride=Jink(Wilds::Unit(checked),Wilds::Unit(checked+1));
            const auto dogleg=Escape(one,v,dry,stride);
            assert(dogleg.Clear==2 && dogleg.Direction.Dot(v)<-.77 && dogleg.Metres>=1.51);
            const auto constrained=Escape(pair,v,dry,stride);
            assert(constrained.Clear==2 && Away(pair,constrained.Direction));
            const auto flank=Escape(flanking,v,dry,stride);
            assert(flank.Clear>0 && Away(flanking,flank.Direction));
            ++checked;
        }
    }
    std::vector<XY> front{{3.,0.}};
    const auto blocked=Escape(front,{1.,0.},[](XY p){return std::abs(p.Y)>.8;});
    assert(blocked.Clear==2 && std::abs(blocked.Direction.Y)>.4 && blocked.Direction.X<=0.);
    auto shortHop=Escape(front,{1.,0.},[](XY p){return p.Size2()<1.;});
    assert(shortHop.Clear==2 && shortHop.Metres==.9);
    auto enclosed=Escape(front,{1.,0.},[](XY){return false;});
    assert(!enclosed.Clear && enclosed.Attempts<=30);
    std::vector<XY> atop{{0.,0.}};
    assert(Escape(atop,{1.,0.},dry).Clear==2);
    // A pursuing walker keeps following past the first refuge. Then
    // comes around the other side, forcing a new direction.
    double position=0.;
    for (int hop=0;hop<36;++hop)
    {
        double chasing=hop<30?-1.:1.;
        auto leg=Escape(std::array<XY,1>{{{chasing,0.}}},{1.,0.},dry);
        assert(leg.Clear>0 && leg.Direction.X*chasing<-.99);
        position+=leg.Metres*leg.Direction.X;
        for (int sample=0;sample<=24;++sample)
        {
            auto current=Bound(sample*.01,.24,0.);
            auto restart=Bound(0.,.24,current.Lift);
            assert(restart.Travel==0. && restart.Lift==current.Lift);
            assert(current.Lift>=0. && current.Lift<=13.);
            assert(Bound(.24,.24,current.Lift).Travel==1. && Bound(.24,.24,current.Lift).Lift==0.);
        }
    }
    assert(position>42.);
    // ChaseA measured five exact reversals when the walker moved
    // 95 cm beyond the last exit. Replay its pressure on open ground.
    const XY previous[]={{33.1406,6.3425},{31.3726,6.0042},{29.6047,5.6658},
                         {27.8368,5.3275},{26.0689,4.9891}};
    XY body{34.9085,6.6809},heading{.9822,.188};
    const XY walker{35.8415,6.8595};
    double minimum=99.;
    for (unsigned int serial=16;serial<21;++serial)
    {
        const auto variant=1570355201u^Wilds::Scramble(serial);
        const XY toward{walker.X-body.X,walker.Y-body.Y};
        const auto next=Escape(std::array<XY,1>{{toward}},heading,dry,
            Jink(Wilds::Unit(variant),Wilds::Unit(variant+1)));
        assert(next.Clear==2 && next.Direction.Dot(toward)<0.);
        heading=next.Direction;
        body.X+=heading.X*next.Metres;
        body.Y+=heading.Y*next.Metres;
        for (const XY old:previous)
            minimum=std::min(minimum,std::hypot(body.X-old.X,body.Y-old.Y));
    }
    std::printf("ChaseA reversal nearest previous landing %.3f m\n",minimum);
    assert(minimum>.37);
    XY patch{12.,5.},original{0.,0.},here=patch,prior=original;
    for (int k=0;k<500;++k)
    {
        bool moved=false;
        for (int attempt=0;attempt<8;++attempt)
        {
            const auto move=Browse(std::fmod(.618*k,1.),.72+.65*std::fmod(.413*k,1.),attempt);
            const XY next{here.X+move.X,here.Y+move.Y};
            if (!FreshPatch(next,patch,original,prior)) continue;
            assert(move.Size2()>.49 && move.Size2()<2.);
            prior=here;
            here=next;
            moved=true;
            break;
        }
        assert(moved);
    }
    assert(!FreshPatch(original,{.1,.5},original,prior));
    assert(!FreshPatch(prior,patch,original,prior));
    std::puts("PASS 500 independent feeding shifts near adopted refuge, no forced return or backtrack");
    std::printf("PASS %d approach geometries per group, opposing and flanking players, blocked lanes, shortened hop, contact, 36 pursuit legs and 900 continuous interruptions\n",checked);
}
