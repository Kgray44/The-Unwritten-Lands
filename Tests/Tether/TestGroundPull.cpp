// C++20. Synthetic static footing. Test the actual controller + drive at
// the Bower approach angle, not the availability of any generated tree.
#include "../../Source/UnwrittenLands/Equipment/GrappleTransfer.h"
#include "../../Source/UnwrittenLands/Tether/FittedLine.h"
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
    double Joules=12000.,ReactionNs=0.;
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

void Pull(double Slope,double Hz,bool Vertical,double Across=0.,double TargetZ=37.)
{
    const auto Kit=R::Inspect(R::Field(),R::Stock(22,11,{31,32,33,34},12000.));
    const Point Pin=Vertical ? Point{0.,0.,200.} : Point{0.,TargetZ<0. ? -650. : -124.,TargetZ};
    M::Clearance Seat{{52,8,1,{},Pin},3200.,450.,true};
    L::Line Cable;
    L::Sample Sample{{{1,2,3,4,5},1,1},Tether::FFittedLine::Mount(Kit,11,{}),Seat.Anchor,
                      Pin.Size()*.01+(Vertical ? 0. : .75)};
    CHECK_FOOT(Cable.Create(Sample,Kit.ReachM).Ok);
    ++Sample.Tag.Step;
    CHECK_FOOT(Cable.Latch(Sample).Ok);
    M::Transfer Rig;
    CHECK_FOOT(Rig.Begin(Cable,Kit.Motor,Seat));
    BodyOwner Owner;
    Owner.Normal=Point{Across,Slope,1.}*(1./std::hypot(Slope,1.,Across));
    constexpr double Mass=100.,Gravity=9.80665;
    auto Next=[&](double Slice)
    {
        L::Frame F;
        F.Tag=Cable.Read().Current.Tag;
        ++F.Tag.Step;
        F.A.Mount=Cable.Read().Current.A;
        F.A.Motion=L::Mobility::Free;
        F.A.InverseKg=1./Mass;
        F.A.AccelerationMs2={0.,0.,-Gravity};
        F.A.VelocityMs=Owner.Velocity*.01;
        F.A.OffsetM={.105,-.51,.86};
        F.B.Motion=L::Mobility::Fixed;
        F.B.Mount=Seat.Anchor;
        F.AvailableJ=Owner.Joules;
        F.Seconds=Slice;
        F.PathClear=true;
        M::Transfer::RestOnFloor(F,Cable.Read(),Owner.Velocity==Point{});
        if (F.A.Motion==L::Mobility::Free && std::abs(F.A.VelocityMs.Dot(Owner.Normal))<=1.e-7)
            F.GroundNormal=Owner.Normal;
        const auto Status=Rig.Step(Cable,F,Seat,Owner);
        if (Status==M::Outcome::Accepted)
        {
            const auto V=Owner.Velocity*.01;
            const double BodyJ=Mass*(.5*V.Dot(V)+Gravity*.01*Owner.Location.Z);
            CHECK_FOOT(std::abs(BodyJ-Rig.Read().BodyJ)<1.e-4);
            CHECK_FOOT(std::abs(Rig.Read().BalanceJ())<1.e-5);
            CHECK_FOOT(std::abs(12000.-Owner.Joules-Rig.Read().InputJ)<1.e-5);
            CHECK_FOOT((Owner.Location-Cable.Read().Current.A.WorldCm).Size()<1.e-6);
        }
        return Status;
    };
    Rig.Input(true,true,false);
    Owner.Clear=false;
    const auto Before=Cable.Read();
    CHECK_FOOT(Next(L::MaxStepS)==M::Outcome::Blocked);
    CHECK_FOOT(Cable.Read()==Before && Owner.Joules==12000. && Owner.Location==Point{});
    Owner.Clear=true;
    Rig.Input(true,false,false);
    Rig.Input(true,true,false);
    if (Vertical)
    {
        CHECK_FOOT(Next(L::MaxStepS)==M::Outcome::Accepted);
        CHECK_FOOT(Owner.Location.Z>0. && Owner.ReactionNs==0.);
    }
    else
    {
        auto Run=[&](double Duration)
        {
            for (int I=0;I<int(std::round(Hz*Duration));++I)
                CHECK_FOOT(Rig.Interval(1./Hz,Next)==M::Outcome::Accepted);
        };
        Run(7./6.);
        CHECK_FOOT(Owner.Location.Y< -5. && Owner.ReactionNs>0. && Owner.Joules<12000.);
        CHECK_FOOT(std::abs(Owner.Location.Dot(Owner.Normal))<1.e-5);
        const double Wind=Cable.Read().Current.PaidM;
        Rig.Input(true,false,false);
        Run(1./6.);
        CHECK_FOOT(std::abs(Cable.Read().Current.PaidM-Wind)<1.e-8);
        Rig.Input(true,false,true);
        Run(1./6.);
        CHECK_FOOT(Cable.Read().Current.PaidM>Wind);
    }
    const auto FinalVelocity=Owner.Velocity;
    CHECK_FOOT(Rig.Release(Cable) && Owner.Velocity==FinalVelocity);
    std::printf("plane %.6f %.6f hz %.0f vertical %d moved %.6f %.6f %.6f cm ground %.6f Ns work %.6f J\n",
        Across,Slope,Hz,int(Vertical),Owner.Location.X,Owner.Location.Y,Owner.Location.Z,Owner.ReactionNs,Rig.Read().InputJ);
}
}
int main()
{
    Pull(0.,120.,true);
    for (double Rate:{24.,30.,60.,120.})
    {
        for (double Grade:{-.05,0.,.05,.12}) Pull(Grade,Rate,false);
        // Archived Bower 204 starting face only. No seam or collision claim.
        Pull(-.025,Rate,false,.11);
        Pull(0.,Rate,false,0.,-160.);
        Pull(0.,Rate,false,0.,0.);
    }
}
