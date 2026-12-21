#include "CableRoll.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <type_traits>

using namespace Ingenuity::Forge::Cable;
using Point=Ingenuity::Flex::Point;
#define ROLL(X) do { if (!(X)) { std::fprintf(stderr,"Cable roll %d: %s\n",__LINE__,#X);std::exit(1); } } while(false)

// A metre of jacket around an obstruction between two supports 60 cm
// apart. Neither the straight chord nor a gravity bow through the floor fits.
struct Site
{
    Support A{11,1,{0.,0.,10.}},B{12,1,{60.,0.,10.}};
    double Floor=8.,Radius=0.;
    bool Block=false,Grant=false;
    Run Installed{};
    int Cuts=0;
    bool Current(const Support& S) const {return S==A || S==B;}
    bool Clear(Point P,Point Q,double R) const
    {
        if (R!=Radius || std::min(P.Z,Q.Z)-R<Floor) return false;
        const auto Edge=Q-P;
        const auto Gap=[&](Point C)
        {
            const double T=std::clamp((C-P).Dot(Edge)/Edge.Dot(Edge),0.,1.);
            return (C-P-Edge*T).Size()-R;
        };
        return Gap({30.,0.,10.})>8. && (!Block || Gap({15.,20.,10.})>1.);
    }
    bool Install(std::uint64_t Ticket,const Run& Cut)
    {
        if (!Grant || Ticket!=2 || Cuts) return false;
        Installed=Cut;
        ++Cuts;
        return true;
    }
};

int main()
{
    static_assert(!std::is_copy_constructible_v<Roll>);
    Recipe Stock;
    ROLL(Stock.Add({Colour::Green,Ingenuity::Forge::Copper::Grade::Heavy}));
    Site Host;
    Host.Radius=Stock.RadiusCm();
    Roll Cable(Stock,100.);
    const Point Corner{30.,40.,10.};
    ROLL(!Cable.Begin(1,{44,1,Corner},Host) && Cable.Begin(1,Host.A,Host));
    ROLL(!Cable.Walk(1,{40.,0.,10.},Host) && !Cable.Walk(1,Host.B.At,Host));
    ROLL(!Cable.Walk(1,{std::numeric_limits<double>::quiet_NaN(),0.,10.},Host));
    ROLL(Cable.Walk(1,Corner,Host) && Cable.PaidCm()==50. && Cable.RemainingCm()==50.);
    ROLL(!Cable.Cancel(2) && Cable.Cancel(1) && Cable.RemainingCm()==100.);
    ROLL(!Cable.Begin(1,Host.A,Host) && Cable.Begin(2,Host.A,Host));
    Host.Grant=true;
    ROLL(Cable.Walk(2,Corner,Host) && !Cable.Finish(2,Host.A,Host));
    Host.Block=true; // new obstacle on an already walked segment
    ROLL(!Cable.Finish(2,Host.B,Host) && !Host.Cuts && Cable.PaidCm()==50.);
    Host.Block=false;
    const auto Old=Host.B;
    ++Host.B.Revision;
    ROLL(!Cable.Finish(2,Old,Host));
    Host.Grant=false;
    ROLL(!Cable.Finish(2,Host.B,Host) && !Host.Cuts && Cable.RemainingCm()==50.);
    Host.Grant=true;
    ROLL(Cable.Walk(2,Host.B.At,Host) && !Cable.Walk(2,{61.,0.,10.},Host));
    ROLL(Cable.Finish(2,Host.B,Host) && !Cable.Finish(2,Host.B,Host) && !Cable.Cancel(2));
    ROLL(Host.Cuts==1 && !Cable.RemainingCm() && !Cable.PaidCm() && !Cable.Begin(3,Host.A,Host));
    auto& Cut=Host.Installed;
    auto& Body=Cut.Jacket;
    ROLL(Cut.A==Host.A && Cut.B==Host.B && Cut.Stock==Stock && Cut.LengthCm==100.);
    ROLL(std::abs(Body.ArcCm()-100.)<1.e-6 && (Body.Nodes[12]-Corner).Size()<1.e-6);
    // The walked corner is a free node on one physical jacket.
    Body.PlaneNormal={0.,0.,1.};
    Body.PlaneOffset=Host.Floor+Host.Radius;
    ROLL(Body.Advance(1./60.,Cut.A.At,Cut.B.At,Cut.LengthCm));
    ROLL(Body.Nodes.front()==Cut.A.At && Body.Nodes.back()==Cut.B.At && Body.Nodes[12]!=Corner);
    std::printf("Cable roll %u cores, one jacket %.2f cm, %d cut\n",unsigned(Cut.Stock.Count),Cut.LengthCm,Host.Cuts);
}
