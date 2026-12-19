#include "FieldCable.h"
#include <cstdio>
#include <limits>

using namespace Ingenuity;
using Cable=Forge::Jacket::FieldCable;
using Flex::Point;
using Flex::WalkerShape;
#define EXPECT(X) do { if (!(X)) { std::printf("Failed line %d\n",__LINE__); return 1; } } while(false)

struct Prop
{
    int Calls=0;
    bool Present=true;
    bool Project(Point,Point,Point,Point,double Gauge,double& Along,Point& Normal,double& Depth)
    {
        ++Calls;
        if (!Present || Calls!=6 || Gauge<=0.) return false;
        Along=.7; Normal={1.,0.,0.}; Depth=.8;
        return true;
    }
};

int main()
{
    constexpr Point A{0.,-60.,80.},B{0.,60.,80.};
    constexpr double Paid=123.,Gauge=Forge::WireDetail::Radius,Dt=1./60.;
    Cable Lead{};
    Cable::BodyType Body,Default;
    Cable::Configure(Body);
    EXPECT(Default.Bend==.25 && Default.Damping==3.5 && Default.Friction==.36);
    EXPECT(Body.Bend>Default.Bend && Body.Damping>Default.Damping && Body.PlaneNormal==Point{});
    EXPECT(Body.Advance(0.,A,B,Paid));
    const auto Sag=Body.Nodes;
    EXPECT(Sag.front()==A && Sag.back()==B && Sag[6].Z<80.);
    EXPECT(std::abs(Body.ArcCm()-Paid)<1.e-6);
    auto Walker=[](double X) {return WalkerShape{{X,0.,33.},{X,0.,143.},33.};};
    // Installation and teleports do not sweep a false crossing.
    EXPECT(!Lead.Brush(Body,Sag,Walker(-40.),Walker(40.),Paid,Gauge));
    Lead.Finish(Body,false,Dt);
    EXPECT(!Lead.Brush(Body,Sag,Walker(-100.),Walker(100.),Paid,Gauge));
    EXPECT(!Lead.Brush(Body,Sag,Walker(-100.),Walker(-80.),Paid,Gauge));
    EXPECT(Body.Nodes==Sag);

    Body.Park();
    EXPECT(Lead.Brush(Body,Sag,Walker(-38.),Walker(-31.),Paid,Gauge));
    Lead.Finish(Body,true,Dt);
    EXPECT(Lead.OnPlayer && !Body.Sleeping && Body.Nodes[6].X>.1);
    EXPECT(Body.Nodes.front()==A && Body.Nodes.back()==B && std::abs(Body.ArcCm()-Paid)<.1);
    Body.Park();
    const auto Pressed=Body.Nodes;
    EXPECT(!Lead.Brush(Body,Pressed,Walker(-31.),Walker(-31.),Paid,Gauge));
    EXPECT(Body.Sleeping && Body.Nodes==Pressed);
    EXPECT(!Lead.Brush(Body,Pressed,Walker(-31.),{},Paid,Gauge));
    EXPECT(!Body.Sleeping && !Lead.OnPlayer);
    for (int I=0;I<480 && !Body.Sleeping;++I) Body.Advance(Dt,A,B,Paid);
    EXPECT(std::abs(Body.Nodes[6].X)<.1 && Body.Nodes[6].Z<A.Z);
    EXPECT(std::abs(Body.ArcCm()-Paid)<.1);

    // A fast brush crosses the entire jacket between observations.
    Body.Reset();
    EXPECT(Body.Advance(0.,A,B,Paid));
    EXPECT(Lead.Brush(Body,Sag,Walker(-40.),Walker(40.),Paid,Gauge));
    EXPECT(Body.Nodes[6].X>0. && Body.Nodes.front()==A && Body.Nodes.back()==B);
    Body.Reset();
    EXPECT(Body.Advance(0.,A,B,120.));
    const auto Taut=Body.Nodes;
    EXPECT(!Lead.Brush(Body,Taut,Walker(-40.),Walker(40.),120.,Gauge));
    EXPECT(Taut==Body.Nodes && Body.ArcCm()==120.);

    Body.Reset();
    EXPECT(Body.Advance(0.,A,B,Paid));
    auto Floor=[&](Point P,double& Height)
    {
        if (P==Sag[6]) {Height=P.Z+.4;return true;}
        if (P==Sag[5]) {Height=P.Z+200.;return true;}
        if (P==Sag[7]) {Height=std::numeric_limits<double>::infinity();return true;}
        return false;
    };
    EXPECT(Cable::Ground(Body,Floor,Paid,Gauge));
    EXPECT(std::abs(Body.Nodes[6].Z-Sag[6].Z-.4-Gauge)<1.e-7);
    for (int I=0;I<=Cable::N;++I) if (I!=6) EXPECT(Body.Nodes[I]==Sag[I]);
    Lead.Finish(Body,true,Dt);
    EXPECT(Body.Nodes.front()==A && Body.Nodes.back()==B && std::abs(Body.ArcCm()-Paid)<.1);

    Prop Scene;
    const auto Rest=Body.Nodes;
    EXPECT(Lead.Objects(Body,Rest,Scene,Paid,Gauge));
    EXPECT(Lead.OnScene && Scene.Calls==Cable::N && Body.Nodes[6].X>Rest[6].X);
    Lead.Finish(Body,true,Dt);
    Body.Park();
    Scene.Present=false;
    const auto Supported=Body.Nodes;
    EXPECT(!Lead.Objects(Body,Supported,Scene,Paid,Gauge));
    EXPECT(!Body.Sleeping && !Lead.OnScene && Body.Nodes==Supported);
    EXPECT(Body.Nodes.front()==A && Body.Nodes.back()==B);
    Body.Reset();
    EXPECT(Body.Advance(0.,A,B,Paid));
    Body.GuideEnds({1.,0.,0.},{-1.,0.,0.},Dt);
    EXPECT(Body.Advance(Dt,A,B,Paid));
    EXPECT(Body.Nodes[1].X>0. && Body.Nodes[11].X<0.);
    EXPECT(Body.Nodes.front()==A && Body.Nodes.back()==B);
    Body.Park();
    Body.GuideEnds({1.,0.,0.},{-1.,0.,0.},Dt);
    EXPECT(!Body.Advance(Dt,A,B,Paid) && Body.Sleeping);
    std::puts("PASS field jacket, swept capsule, fixed ends, released support, terrain samples and limited casts");
}
