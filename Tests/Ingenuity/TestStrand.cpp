#include "Strand.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity::Flex;

namespace
{
void Require(bool Good,int Line)
{
    if (Good) return;
    std::fprintf(stderr,"Strand failed at line %d\n",Line);
    std::exit(1);
}
#define CHECK(X) Require((X),__LINE__)
constexpr double FixtureDt=1./60.;
constexpr Point PinLeft{0.,-60.,80.},PinRight{0.,60.,80.};

template<int N>
void CheckEnds(const Span<N>& S,Point Start,Point End)
{
    CHECK(S.Nodes[0]==Start && S.Nodes[N]==End);
    for (const auto& P:S.Nodes) CHECK(std::isfinite(P.Size()) && P.Size()<1000.);
}

void RestAndWake()
{
    Span<12> S;
    CHECK(S.Advance(0.,PinLeft,PinRight,138.));
    CHECK(S.Nodes[6].Z<65. && std::abs(S.ArcCm()-138.)<1.e-6);
    for (int I=0;I<12;++I) CHECK(std::abs((S.Nodes[I+1]-S.Nodes[I]).Size()-11.5)<1.e-6);
    CHECK(!S.Advance(0.,PinLeft,PinRight,138.));
    for (int I=0;I<480;++I) S.Advance(FixtureDt,PinLeft,PinRight,138.);
    CHECK(S.Sleeping && !S.Advance(60.,PinLeft,PinRight,138.));
    const auto Rest=S.Nodes;
    S.Kick({120.,0.,0.});
    CHECK(!S.Sleeping && S.Advance(FixtureDt,PinLeft,PinRight,138.));
    CHECK(S.Nodes[6].X>1. && std::abs(S.ArcCm()-138.)<.002);
    const double Early=S.Nodes[6].X;
    S.Advance(FixtureDt,PinLeft,PinRight,138.);
    CHECK(S.Nodes[6].X>Early); // momentum persists without another kick
    for (int I=0;I<600;++I) S.Advance(FixtureDt,PinLeft,PinRight,138.);
    CHECK(S.Sleeping && (S.Nodes[6]-Rest[6]).Size()<.3);
    const Point C{0.,60.,85.};
    CHECK(S.Advance(0.,PinLeft,C,138.) && !S.Sleeping);
    CheckEnds(S,PinLeft,C);
    CHECK(S.Advance(FixtureDt,PinLeft,C,141.,{100.,0.,-980.665}));
    CheckEnds(S,PinLeft,C);
    CHECK(std::abs(S.ArcCm()-141.)<.01);
}

void VerticalFall()
{
    Span<16> S;
    constexpr Point Top{0.,10.,220.},Foot{0.,10.,60.};
    CHECK(S.Advance(0.,Top,Foot,160.) && S.Sleeping);
    CHECK(!S.Advance(FixtureDt,Top,Foot,160.));
    CHECK(S.Advance(0.,Top,Foot,180.) && S.Nodes[8].X<-20.);
    CHECK(std::abs(S.ArcCm()-180.)<1.e-6);
    for (int I=0;I<180;++I)
    {
        S.Advance(FixtureDt,Top,Foot,180.);
        CheckEnds(S,Top,Foot);
    }
    CHECK(std::abs(S.ArcCm()-180.)<.05);
    // The drum takes up 20 cm at 30 cm/s. PinLeft taut two-fall load then
    // advances at half speed with exactly straight support strands.
    for (int I=1;I<=40;++I) S.Advance(FixtureDt,Top,Foot,180.-.5*I);
    CHECK(S.Sleeping && S.Nodes[8].X==0. && std::abs(S.ArcCm()-160.)<1.e-7);
    for (int I=1;I<=90;++I)
    {
        const Point Moving=Foot+Point{0.,0.,.25*I};
        CHECK(S.Advance(FixtureDt,Top,Moving,160.-.25*I));
        CheckEnds(S,Top,Moving);
        CHECK(S.Sleeping && S.Nodes[8].X==0.);
    }
}

void Contacts()
{
    Span<12> S;
    S.PlaneNormal={0.,0.,2.};
    S.PlaneOffset=65.;
    CHECK(S.Advance(0.,PinLeft,PinRight,138.));
    for (int I=0;I<100;++I) S.Advance(FixtureDt,PinLeft,PinRight,138.);
    for (const auto& P:S.Nodes) CHECK(P.Z>=65.-1.e-7);
    S.SphereCenter=S.Nodes[6];
    S.SphereRadius=5.;
    S.Advance(FixtureDt,PinLeft,PinRight,138.);
    for (const auto& P:S.Nodes)
    {
        CHECK(P.Z>=65.-1.e-7);
        CHECK((P-S.SphereCenter).Size()>=5.-1.e-7);
    }
    S.Reset();
    CHECK(S.PlaneOffset==65. && S.SphereRadius==5. && !S.Sleeping);

    // The obstacle fits between two samples. Contact must protect the
    // whole segment even when both particles already clear the sphere.
    Span<9> Cable;
    Cable.SphereCenter={0.,0.,80.};
    Cable.SphereRadius=2.;
    CHECK(Cable.Advance(0.,PinLeft,PinRight,120.));
    CHECK(((Cable.Nodes[4]+Cable.Nodes[5])*.5-Cable.SphereCenter).Size()>=2.-1.e-7);
    CheckEnds(Cable,PinLeft,PinRight);
}

void Timing()
{
    Span<12> Slow,Fast;
    Slow.Advance(0.,PinLeft,PinRight,134.);
    Fast.Advance(0.,PinLeft,PinRight,134.);
    Slow.Kick({-130.,0.,15.});
    Fast.Kick({-130.,0.,15.});
    for (int I=0;I<19;++I)
    {
        Slow.Advance(1./30.,PinLeft,PinRight,134.);
        for (int K=0;K<4;++K) Fast.Advance(1./120.,PinLeft,PinRight,134.);
        for (int J=0;J<=12;++J) CHECK((Slow.Nodes[J]-Fast.Nodes[J]).Size()<1.e-6);
    }
    Slow.Advance(120.,PinLeft,PinRight,134.);
    Fast.Advance(.20,PinLeft,PinRight,134.);
    CHECK(Slow.Nodes==Fast.Nodes);
    CheckEnds(Slow,PinLeft,PinRight);
    const auto Saved=Slow.Nodes;
    const auto Bad=std::numeric_limits<double>::quiet_NaN();
    CHECK(!Slow.Advance(-FixtureDt,PinLeft,PinRight,134.) && !Slow.Advance(Bad,PinLeft,PinRight,134.));
    CHECK(!Slow.Advance(FixtureDt,PinLeft,PinRight,-1.) && !Slow.Advance(FixtureDt,{Bad,0.,0.},PinRight,134.));
    Slow.Kick({0.,Bad,0.});
    CHECK(Slow.Nodes==Saved);
    Span<8> Elastic;
    Elastic.Stiffness=.8;
    for (int I=0;I<60;++I) Elastic.Advance(FixtureDt,PinLeft,PinRight,120.);
    CHECK(Elastic.Nodes[4].Z<79. && Elastic.ArcCm()>120.);
    CheckEnds(Elastic,PinLeft,PinRight);
}
}

int main()
{
    RestAndWake();
    VerticalFall();
    Contacts();
    Timing();
    std::puts("PASS strand  transverse and vertical slack, kick, sleep, contacts, anchors, timing");
}
