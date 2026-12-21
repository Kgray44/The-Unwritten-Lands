// Grip168A, f1220..1256. Rounded observed mounts, first surveyed plane,
// continuous wind through first contact, then the real brake and S inputs.
// No actor, seam, registration or permission supplied by this fixture.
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
#define BOWER_STEP(...) do {if (!(__VA_ARGS__)) {std::fprintf(stderr,"bower line %d\n",__LINE__); std::exit(1);}} while(false)

struct Foot
{
    Point Position,Speed{},Up;
    double Energy=11946.;
    struct Move
    {
        Foot& Owner;
        L::Proposal Offer;
        Point Travel,Velocity;
        bool Exact() const
        {
            return Offer.A.GroundNs.Dot(Owner.Up)>=0. && Offer.B.GroundNs==Point{} &&
                (Offer.A.ImpulseNs+Offer.B.ImpulseNs).Size()<1.e-9 &&
                std::abs(Travel.Dot(Owner.Up))<1.e-6 && std::abs(Velocity.Dot(Owner.Up))<=1.e-5 &&
                Offer.InputJ<=Owner.Energy;
        }
        void Accept()
        {
            Owner.Position=Owner.Position+Travel;
            Owner.Speed=Velocity;
            Owner.Energy-=Offer.InputJ;
        }
    };
    Move Stage(const L::Proposal& P,Point Delta,Point Velocity) {return {*this,P,Delta,Velocity};}
};
}

int main()
{
    const auto Kit=R::Inspect(R::Field(),R::Stock(22,11,{31,32,33,34},12000.));
    constexpr Point Origin{5626.5694,-341.6769,698.9074},Offset{10.500,-61.595,72.723};
    constexpr Point Pin{5626.803,-516.679,822.441};
    const Point Start=Origin+Offset;
    M::Clearance Seat{{876183355565ULL,4049,1,{},Pin},3200.,450.,true};
    L::Sample Shot{{{1,2,3,4,5},8,1},Tether::FFittedLine::Mount(Kit,11,Start),Seat.Anchor,
                   (Pin-Start).Size()*.01+.75};
    L::Line Cable;
    BOWER_STEP(Cable.Create(Shot,Kit.ReachM).Ok);
    ++Shot.Tag.Step;
    BOWER_STEP(Cable.Latch(Shot).Ok);
    M::Transfer Rig;
    BOWER_STEP(Rig.Begin(Cable,Kit.Motor,Seat));
    const Point Normal{.11,-.025,1.};
    Foot Body{Start,{},Normal*(1./Normal.Size())};
    unsigned Seen=0;
    auto Advance=[&](double Seconds)
    {
        const auto Prior=Cable.Read();
        L::Frame F;
        F.Tag=Prior.Current.Tag;
        const auto Step=++F.Tag.Step;
        F.A.Mount=Prior.Current.A;
        F.A.Motion=L::Mobility::Free;
        F.A.OffsetM=Offset*.01;
        F.A.InverseKg=.01;
        F.A.VelocityMs=Body.Speed*.01;
        F.A.AccelerationMs2={0.,0.,-9.80};
        F.B.Mount=Seat.Anchor;
        F.B.Motion=L::Mobility::Fixed;
        F.PathClear=true;
        F.Seconds=Seconds;
        F.AvailableJ=Body.Energy;
        M::Transfer::RestOnFloor(F,Prior,Body.Speed==Point{});
        if (F.A.Motion==L::Mobility::Free) F.GroundNormal=Body.Up;
        const auto Axis=Pin-Body.Position;
        const double Closing=F.A.VelocityMs.Dot(Axis)/Axis.Size();
        const double Rate=Rig.Read().RateRadS*Kit.Motor.RadiusM;
        const auto Result=Rig.Step(Cable,F,Seat,Body);
        if ((Step>=104 && Step<=107) || Result!=M::Outcome::Accepted)
            std::fprintf(stderr,"step %llu status %d slack %.12g start %.12g closing %.12g offered %.12g used %.12g\n",
                static_cast<unsigned long long>(Step),int(Result),Prior.SlackM,Rate,Closing,Seconds,Rig.ConsumedSeconds());
        BOWER_STEP(Result==M::Outcome::Accepted);
        if (Step==105)
        {
            BOWER_STEP(Cable.Read().SlackM>1.e-9 && Rig.Read().RateRadS==0.);
            ++Seen;
        }
        if (Step==106)
        {
            BOWER_STEP(Rig.ConsumedSeconds()>.00024 && Rig.ConsumedSeconds()<.00026 && Cable.Read().SlackM<=1.e-9);
            ++Seen;
        }
        if (Step==107)
        {
            BOWER_STEP(Rate>Closing && Closing>0. && Seconds>.008 && Rig.Read().TensionN>0.);
            ++Seen;
        }
        BOWER_STEP((Body.Position-Cable.Read().Current.A.WorldCm).Size()<1.e-6);
        BOWER_STEP(std::abs(11946.-Body.Energy-Rig.Read().InputJ)<1.e-6);
        BOWER_STEP(std::abs(Rig.Read().BalanceJ())<1.e-5);
        return Result;
    };
    double Held=0.;
    for (int Frame=1220;Frame<=1256;++Frame)
    {
        Rig.Input(true,Frame<1246,Frame>=1251 && Frame<1255);
        BOWER_STEP(Rig.Interval(1./24.,Advance)==M::Outcome::Accepted);
        if (Frame==1245) BOWER_STEP(Seen==3 && Start.Y-Body.Position.Y>5.);
        if (Frame==1246) Held=Cable.Read().Current.PaidM;
        if (Frame==1250) BOWER_STEP(Cable.Read().Current.PaidM==Held);
    }
    BOWER_STEP(Cable.Read().Current.PaidM>Held);
    const auto Before=Body.Speed;
    BOWER_STEP(Rig.Release(Cable) && Body.Speed==Before);
    std::printf("Bower first plane only, pull %.6f cm, drive %.6f J\n",Start.Y-Body.Position.Y,Rig.Read().InputJ);
}
