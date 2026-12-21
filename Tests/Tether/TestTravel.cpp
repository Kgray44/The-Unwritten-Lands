#include "../../Source/UnwrittenLands/Equipment/GrappleTransfer.h"
#include "../../Source/UnwrittenLands/Tether/FittedLine.h"
#include "GrappleIntent.h"
#include <cstdio>
#include <cstdlib>

namespace
{
namespace M=GrappleMovement;
namespace L=Ingenuity::LineV1;
namespace R=Ingenuity::Reel;
using L::Point;
#define CHECK_FOOT(...) do {if (!(__VA_ARGS__)) {std::fprintf(stderr,"foot line %d\n",__LINE__); std::exit(1);}} while(false)

struct BodyOwner
{
    Point Location{},Velocity{},Normal{};
    double Joules=M::Travel::ChargeJ,ReactionNs=0.;
    bool Clear=true;
    struct Trial
    {
        BodyOwner& Owner;
        L::Proposal P;
        Point To,Speed;
        bool Exact() const
        {
            const auto Up=Owner.Normal;
            if (!Owner.Clear || P.InputJ>Owner.Joules) return false;
            CHECK_FOOT((P.A.ImpulseNs+P.B.ImpulseNs).Size()<1.e-9 && P.B.GroundNs==Point{});
            if (P.A.GroundNs!=Point{})
            {
                CHECK_FOOT(P.A.GroundNs.Dot(Up)>=0. && std::abs(Speed.Dot(Up))<1.e-5);
                CHECK_FOOT(std::abs(P.A.TravelM.Dot(Up))<1.e-8);
            }
            return true;
        }
        void Accept()
        {
            Owner.Location=To;
            Owner.Velocity=Speed;
            Owner.Joules-=P.InputJ;
            Owner.ReactionNs+=P.A.GroundNs.Size();
        }
    };
    Trial Stage(const L::Proposal& P,Point TravelCm,Point SpeedCmS)
    {
        return {*this,P,Location+TravelCm,SpeedCmS};
    }
};

void Ride(Point Pin,double Hz,bool Pause,bool Uneven=false)
{
    const auto Kit=R::Inspect(R::Field(),R::Stock(22,11,{31,32,33,34},12000.));
    M::Clearance Seat{{52,8,1,{},Pin},3200.,450.,true};
    L::Line Cable;
    L::Sample Sample{{{1,2,3,4,5},1,1},Tether::FFittedLine::Mount(Kit,11,{}),Seat.Anchor,
                      std::min(Kit.ReachM,Pin.Size()*.01+.75)};
    CHECK_FOOT(Cable.Create(Sample,Kit.ReachM).Ok);
    ++Sample.Tag.Step;
    CHECK_FOOT(Cable.Latch(Sample).Ok);
    M::Transfer Rig;
    CHECK_FOOT(Rig.Begin(Cable,M::Travel::Boost(Kit.Motor),Seat,true));
    BodyOwner Owner;
    Owner.Normal={0.,0.,1.};
    auto Next=[&](double Slice)
    {
        L::Frame F;
        F.Tag=Cable.Read().Current.Tag;
        ++F.Tag.Step;
        F.A.Mount=Cable.Read().Current.A;
        F.A.Motion=L::Mobility::Free;
        F.A.InverseKg=.01;
        F.A.AccelerationMs2={0.,0.,-9.8};
        F.A.VelocityMs=Owner.Velocity*.01;
        F.A.OffsetM={.105,-.51,.86};
        F.B.Motion=L::Mobility::Fixed;
        F.B.Mount=Seat.Anchor;
        F.AvailableJ=Owner.Joules;
        F.Seconds=Slice;
        F.PathClear=true;
        M::Transfer::RestOnFloor(F,Cable.Read(),Owner.Location.Z==0.);
        if (F.A.Motion==L::Mobility::Free && Owner.Location.Z==0.) F.GroundNormal=Owner.Normal;
        const auto Status=Rig.Step(Cable,F,Seat,Owner);
        CHECK_FOOT(std::abs(Rig.Read().BalanceJ())<1.e-5);
        CHECK_FOOT(std::abs(M::Travel::ChargeJ-Owner.Joules-Rig.Read().InputJ)<1.e-5);
        CHECK_FOOT((Owner.Location-Cable.Read().Current.A.WorldCm).Size()<1.e-6);
        return Status;
    };
    Rig.Input(true,true,false);
    const auto Original=Cable.Read();
    Owner.Clear=false;
    CHECK_FOOT(Next(L::MaxStepS)==M::Outcome::Blocked);
    CHECK_FOOT(Cable.Read()==Original && Owner.Joules==M::Travel::ChargeJ);
    Owner.Clear=true;
    double Arrival=-1.,Clock=0.;
    const bool Low=Pin.Z<0.;
    for (int I=0;I<int(8.*Hz);++I)
    {
        const double Time=Clock;
        const bool Stop=Pause && Time>.58 && Time<1.3;
        Rig.Input(true,!Stop && Arrival<0.,false);
        const double Dt=Uneven ? .008+.00013*((I*43)%89) : 1./Hz;
        Clock+=Dt;
        const auto Result=Rig.Interval(M::Transfer::FrameSeconds(float(Dt)),Next);
        const double Gap=(Owner.Location-Pin).Size();
        if (Result!=M::Outcome::Accepted || I==int(8.*Hz)-1)
            std::printf("pin %.1f z %.1f hz %.3f pause %d t %.4f gap %.5f paid %.5f speed %.4f status %d result %d arrival %.3f J %.0f\n",
                Pin.Y,Pin.Z,Hz,int(Pause),Time,Gap,Cable.Read().Current.PaidM,Owner.Velocity.Size(),
                int(Rig.Read().Status),int(Result),Arrival,Owner.Joules);
        CHECK_FOOT(Result==M::Outcome::Accepted);
        if (Low && Pin.Y-Owner.Location.Y<76.) {Arrival=Time; break;}
        if (Gap<56. && Arrival<0.) Arrival=Time;
    }
    CHECK_FOOT(Arrival>0. && Arrival<5.5);
    if (!Low) CHECK_FOOT((Owner.Location-Pin).Size()<=57. && Owner.Velocity.Size()<1.);
}
}
int main()
{
    for (const Point Axis:{Point{1920.,-285.,55.},Point{935.,0.,-164.},Point{220.,0.,915.}})
    {
        const auto Launch=M::Travel::Lift(Axis,{},345.);
        CHECK_FOOT(Launch.Z>0. && std::abs(Launch.Dot(Axis))<1.e-7);
        CHECK_FOOT(std::abs(Launch.Size()-345.)<1.e-7);
        CHECK_FOOT(M::Travel::Lift(Axis,Launch,345.).Size()<1.e-7);
    }
    CHECK_FOOT(M::Travel::Lift({},{},420.)==Point{});
    CHECK_FOOT(M::Travel::Lift({0.,0.,700.},{},420.).Z==420.);
    CHECK_FOOT(M::Travel::Lift({0.,0.,-700.},{},420.)==Point{});
    for (double H:{-150.,-18.,0.,30.})
    {
        const auto Arc=M::Travel::Landing(H,315.,980.);
        CHECK_FOOT(Arc.Valid() && std::abs((Arc.Up-490.*Arc.Seconds)*Arc.Seconds-H)<1.e-5);
    }
    CHECK_FOOT(!M::Travel::Landing(-15.,470.,980.).Valid());
    M::FieldGesture Trip;
    Trip.Fire(false);
    CHECK_FOOT(!Trip.Winding());
    Trip.Fire(true);
    CHECK_FOOT(Trip.Winding());
    Trip.Toggle();
    CHECK_FOOT(!Trip.Winding());
    Trip.Toggle();
    CHECK_FOOT(Trip.Winding());
    Trip.Stop();
    CHECK_FOOT(!Trip.Winding());
    CHECK_FOOT(!M::Travel::Ledge(300.,980.).Valid());
    for (double Rise:{20.,125.,275.})
    {
        const auto A=M::Travel::Ledge(Rise,980.);
        CHECK_FOOT(A.Valid() && A.Seconds*980.>A.Up);
        CHECK_FOOT(std::abs((A.Up-490.*A.Seconds)*A.Seconds-Rise)<1.e-5);
    }
    for (int I=1;I<=40;++I)
    {
        const double Y=180.+I*45.;
        Ride({0.,Y,150.+I*13.},85.,false,true);
        Ride({0.,Y,-172.},85.,false,true);
    }
    for (const bool Pause:{false,true})
    {
        Ride({0.,755.,580.},85.,Pause,true);
        Ride({0.,885.,-172.},85.,Pause,true);
        Ride({0.,0.,2399.},85.,Pause,true);
    }
    for (const double Hz:{60.,24.,120.,97.3,50.7})
        for (const Point Pin:{Point{0.,467.,322.},Point{0.,755.,580.},Point{0.,0.,2350.},Point{0.,970.,0.}})
            for (const bool Pause:{false,true}) Ride(Pin,Hz,Pause);
}
