#include "SharedLine.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity::LineV1;
#define CHECK(X) do {if (!(X)) {std::fprintf(stderr,"line %d failed: %s\n",__LINE__,#X);std::exit(1);}}while(false)
int main()
{
    // Host resolves these world cm from local points. Keep both halves
    // of world identity and a generation per shot and endpoint.
    const Key Shot{1,2,3,4,5};
    const Point Origin{3400000.,-1900000.,810.};
    Sample S{{Shot,1,1},{1,1,3,{0.,0.,10.},Origin},{2,3,1,{},Origin},0.};
    Line L;
    CHECK(!L.Create(S,0.).Ok && L.Create(S,24.).Ok);
    CHECK(!L.Create(S,24.).Ok);
    S.Tag.Step=2;
    S.B.WorldCm=Origin+Point{100.,0.,0.};
    CHECK(!L.Feed(S).Ok);
    S.PaidM=1.;
    CHECK(L.Feed(S).Ok && L.Read().RoutedM==1. && L.Read().SlackM==0.);
    Ingenuity::Flex::Span<12> Rope;
    bool Dirty=false;
    CHECK(Shape(Rope,L.Read(),Origin,0.,Dirty).Ok && Dirty && Rope.Sleeping);
    CHECK(Rope.Nodes[12].X==100. && Rope.Nodes[6].X==50.);
    S.Tag.Step=3;
    S.PaidM=1.2;
    S.B={52,18,6,{1.,4.,2.},S.B.WorldCm};
    CHECK(!L.Latch(S).Ok);
    ++S.Tag.Route;
    CHECK(L.Latch(S).Ok && !L.Latch(S).Ok);
    const State Latched=L.Read();
    CHECK(std::abs(Latched.SlackM-.2)<1.e-12);
    CHECK(Shape(Rope,Latched,Origin,0.,Dirty).Ok && Dirty && !Rope.Sleeping);
    CHECK(Rope.Nodes[6].Z< -15. && std::abs(Rope.ArcCm()-120.)<.001);
    for (int I=0;I<1200 && !Rope.Sleeping;++I)
        CHECK(Shape(Rope,Latched,Origin,1./60.,Dirty).Ok);
    CHECK(Shape(Rope,Latched,Origin,1./30.,Dirty).Ok && !Dirty && Rope.Sleeping);
    const double Sag=-Rope.Nodes[6].Z;
    ++S.Tag.Step;
    for (int I=0;I<8;++I)
    {
        auto Bad=S;
        if (I==0) ++Bad.B.Generation;
        if (I==1) ++Bad.Tag.Identity.WorldRevision;
        if (I==2) Bad.PaidM=25.;
        if (I==3) Bad.A.WorldCm.X=std::numeric_limits<double>::quiet_NaN();
        if (I==4) ++Bad.A.Component;
        if (I==5) ++Bad.Tag.Route;
        if (I==6) ++Bad.B.LocalCm.Y;
        if (I==7) --Bad.Tag.Step;
        CHECK(!L.Idle(Bad).Ok && L.Read()==Latched);
    }
    S.A.WorldCm.Z+=4.; S.B.WorldCm.Y+=6.;
    CHECK(L.Idle(S).Ok);
    CHECK(Shape(Rope,L.Read(),Origin,1./60.,Dirty).Ok && Dirty && !Rope.Sleeping);
    CHECK(Rope.Nodes[0].Z==4. && Rope.Nodes[12].Y==6.);
    const auto Held=L.Read();
    Ingenuity::Flex::Span<32> DetailRope;
    CHECK(Shape(DetailRope,Held,Origin,.6,Dirty).Ok && L.Read()==Held);
    CHECK(L.Release(S.Tag).Ok && !L.Release(S.Tag).Ok);
    CHECK(!Shape(Rope,L.Read(),Origin,0.,Dirty).Ok && !L.Latch(S).Ok);
    ++S.Tag.Route;
    S.B={2,3,1,{},S.B.WorldCm};
    const auto Delta=S.B.WorldCm-S.A.WorldCm;
    for (int I=29;I>=0;--I)
    {
        ++S.Tag.Step;
        S.B.WorldCm=S.A.WorldCm+Delta*(double(I)/30.);
        S.PaidM=1.2*I/30.;
        CHECK(L.Recall(S).Ok && !L.Recall(S).Ok);
        CHECK(Shape(Rope,L.Read(),Origin,1./60.,Dirty).Ok && Rope.Nodes.back()==S.B.WorldCm-Origin);
    }
    CHECK(!L.Destroy({}).Ok && L.Destroy(Shot).Ok && !L.Destroy(Shot).Ok);
    CHECK(!L.Read().Live() && !L.Create(S,24.).Ok && !L.Recall(S).Ok);
    CHECK(!Shape(Rope,L.Read(),Origin,0.,Dirty).Ok);
    // Release may race the transition to a new support route.
    Line First,Second;
    auto Flight=S;
    Flight.Tag.Step=1;
    Flight.Tag.Route=1;
    auto Catch=Flight;
    ++Catch.Tag.Step;
    ++Catch.Tag.Route;
    ++Catch.B.Component;
    auto Release=Flight.Tag;
    ++Release.Step;
    CHECK(First.Create(Flight,24.).Ok && First.Release(Release).Ok && !First.Latch(Catch).Ok);
    CHECK(Second.Create(Flight,24.).Ok && Second.Latch(Catch).Ok && Second.Release(Release).Ok);
    CHECK(!First.Read().Live() && !Second.Read().Live());
    Line Miss;
    ++S.Tag.Identity.Generation;
    CHECK(Miss.Create(S,24.).Ok);
    ++S.Tag.Step;
    CHECK(Miss.Recall(S).Ok && Miss.Destroy(S.Tag.Identity).Ok);
    std::printf("PASS metre, paid 1.20 m, sag %.4f cm, sleep, moving pins, 8 refusals, recall and teardown\n",Sag);
}
