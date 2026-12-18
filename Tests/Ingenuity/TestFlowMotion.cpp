#include "FlowMotion.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <numbers>

namespace
{
using namespace Ingenuity::Fittings;
constexpr double Dt=1./60.;
constexpr double Area=.04*.04*std::numbers::pi;
void Need(bool OK,int Line)
{
    if (OK) return;
    std::fprintf(stderr,"Water motion failed at line %d\n",Line);
    std::exit(1);
}
#define CHECK(X) Need((X),__LINE__)
bool Near(double A,double B) {return std::abs(A-B)<1.e-9;}

void Gate()
{
    GateMotion Coarse,Fine;
    CHECK(!Coarse.Advance(Dt,0));
    for (int I=0;I<8;++I)
    {
        const double Before=Coarse.Position;
        CHECK(Coarse.Advance(Dt,4));
        CHECK(Coarse.Position>Before && Coarse.Position<4.);
        CHECK(Fine.Advance(.5*Dt,4) && Fine.Advance(.5*Dt,4));
        CHECK(Near(Fine.Position,Coarse.Position));
    }
    CHECK(Coarse.Position>2.);
    const double Old=Coarse.Position;
    CHECK(!Coarse.Advance(-1.,0) && !Coarse.Advance(Dt,-1));
    CHECK(!Coarse.Advance(std::numeric_limits<double>::quiet_NaN(),0));
    CHECK(Coarse.Position==Old);
    CHECK(Coarse.Advance(Dt,1) && Coarse.Position<Old && Coarse.Position>1.);
    for (int I=0;I<40;++I)
    {
        const double Before=Coarse.Position;
        Coarse.Advance(Dt,1);
        CHECK(Coarse.Position<=Before && Coarse.Position>=1.);
    }
    CHECK(Coarse.Position==1. && Coarse.Velocity==0. && !Coarse.Advance(Dt,1));
    CHECK(Coarse.Advance(2.,4) && Coarse.Position==4.);
    CHECK(Coarse.Advance(2.,0) && Coarse.Position==0.);
}

void Receipts()
{
    FlowMotion View;
    std::int64_t V=216000000;
    constexpr std::int64_t Moved=300000;
    constexpr double Cm=1.e-7/Area;
    constexpr double Rate=double(Moved)*1.e-9/(2.*Dt);
    View.Advance(Dt,V,0,0.,Area);
    CHECK(!View.Visible());
    V-=Moved;
    View.Advance(Dt,V,Moved,Rate,Area);
    CHECK(View.Visible() && Near(View.Distance,-(double(V)+.5*Moved)*Cm));
    View.Advance(Dt,V,Moved,Rate,Area);
    CHECK(Near(View.Distance,-double(V)*Cm));
    // Re-reading the same meter cannot invent another increment.
    View.Advance(1.,V,Moved,Rate,Area);
    CHECK(Near(View.Distance,-double(V)*Cm));
    V-=Moved;
    View.Advance(Dt,V,Moved,Rate,Area);
    const double BeforeCut=View.Distance;
    View.Advance(Dt,V,0,0.,Area);
    CHECK(!View.Visible() && View.Distance==BeforeCut);
    // Restart after moving tanks, with a reverse receipt at half rate.
    V+=Moved/2;
    View.Advance(Dt,V,-Moved/2,-Rate*.5,Area);
    CHECK(View.Visible() && Near(View.Distance,-(double(V)-.25*Moved)*Cm));
    View.Advance(2.*Dt,V,-Moved/2,-Rate*.5,Area);
    CHECK(Near(View.Distance,-double(V)*Cm));
    View.Advance(Dt,V,Moved,-Rate,Area);
    CHECK(!View.Visible());
    View.Advance(Dt,V,Moved,Rate,0.);
    CHECK(!View.Visible());
}

void Bends()
{
    for (int I=0;I<4;++I)
    {
        const Piece Elbow{1,Kind::Elbow,{10.,160.},I};
        for (int Pin=0;Pin<=1;++Pin)
        {
            CHECK(FlowPoint(Elbow,Pin,0.)==Elbow.Port(Pin));
            CHECK(FlowPoint(Elbow,Pin,.5)==Elbow.Pos);
            CHECK(FlowPoint(Elbow,Pin,1.)==Elbow.Port(1-Pin));
            CHECK(FlowPoint(Elbow,Pin,.25)==FlowPoint(Elbow,1-Pin,.75));
        }
    }
}
}

int main()
{
    Gate();
    Receipts();
    Bends();
    std::puts("Handwheel damping, receipt interpolation, cutoff, reversal and bends passed");
}
