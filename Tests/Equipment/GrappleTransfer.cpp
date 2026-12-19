#include "GrappleTransfer.h"
#include <cassert>
#include <cstdio>
using namespace GrappleMovement;
struct Walker
{
    L::Point Location{},Velocity{};
    double Joules=5000.;
    int Applied=0;
    bool Clear=true;
    struct Trial
    {
        Walker& Owner;
        L::Point Target,Speed;
        double Debit;
        bool Exact() const {return Owner.Clear && Debit<=Owner.Joules;}
        void Accept()
        {
            Owner.Location=Target;
            Owner.Velocity=Speed;
            Owner.Joules-=Debit;
            ++Owner.Applied;
        }
    };
    Trial Stage(const L::Proposal& P,L::Point Delta,L::Point Speed)
    {
        return {*this,Location+Delta,Speed,P.InputJ};
    }
};

int main()
{
    L::Line Cable;
    constexpr double Radius=Tether::DrumRadiusCm*.01;
    L::Profile Rig{Radius,2200.*Radius,3./Radius,1500.,.8,3200.,450.,2.4,1.,.1};
    L::Sample Shot{{{1,0,3,4,5},1,1},{10,1,1,{},{}},{20,1,1,{},{0.,0.,400.}},4.};
    assert(Cable.Create(Shot,24.).Ok);
    ++Shot.Tag.Step;
    assert(Cable.Latch(Shot).Ok);
    Transfer Owner;
    Clearance Seat{Shot.B,25.,0.,true};
    assert(!Owner.Begin(Cable,Rig,Seat));
    Seat.ContinuousN=3200.;
    Seat.CatchNs=450.;
    assert(Owner.Begin(Cable,Rig,Seat));
    Walker Player;
    auto Next=[&]{
        L::Frame F;
        F.Tag=Cable.Read().Current.Tag;
        ++F.Tag.Step;
        F.A.Mount=Cable.Read().Current.A;
        F.B.Mount=Seat.Anchor;
        F.A.Motion=L::Mobility::Free;
        F.A.InverseKg=1./80.;
        F.A.VelocityMs=Player.Velocity*.01;
        F.A.AccelerationMs2={0.,0.,-9.80665};
        F.B.Motion=L::Mobility::Fixed;
        F.AvailableJ=Player.Joules;
        F.PathClear=true;
        F.Seconds=L::MaxStepS;
        return F;
    };
    Owner.Input(true,true,false);
    const auto First=Next();
    Player.Clear=false;
    assert(Owner.Step(Cable,First,Seat,Player)==Outcome::Blocked);
    assert(Owner.ConsumedSeconds()==0.);
    assert(!Player.Applied && Player.Joules==5000. && Cable.Read().Current==Shot);
    Player.Clear=true;
    Owner.Input(true,false,false);
    Owner.Input(true,true,false);
    assert(Owner.Step(Cable,First,Seat,Player)==Outcome::Accepted);
    assert(Owner.Step(Cable,First,Seat,Player)==Outcome::Invalid);
    assert(Player.Applied==1);
    auto Run=[&](int N){
        for(int I=0;I<N;++I)
        {
            assert(Owner.Step(Cable,Next(),Seat,Player)==Outcome::Accepted);
            assert(Owner.ConsumedSeconds()>0. && Owner.ConsumedSeconds()<=L::MaxStepS);
            assert((Player.Location-Cable.Read().Current.A.WorldCm).Size()<1.e-7);
            assert(std::abs(5000.-Player.Joules-Owner.Read().InputJ)<1.e-7);
        }
    };
    Run(119);
    const double Lift=Player.Location.Z;
    assert(Lift>100. && Lift<104.);
    Owner.Input(false,true,false);
    Run(120);
    const double Brake=Player.Location.Z;
    Run(120);
    assert(std::abs(Player.Location.Z-Brake)<1.e-5);
    Owner.Input(true,false,false);
    Owner.Input(true,false,true);
    Run(60);
    assert(Player.Location.Z<Brake-10.);
    const auto Debit=Player.Joules;
    Seat.Current=false;
    assert(Owner.Step(Cable,Next(),Seat,Player)==Outcome::Released);
    assert(!Owner.Release(Cable) && Player.Joules==Debit && Player.Applied==420);
    std::printf("PASS capsule contract lift_cm=%.6f brake_cm=%.6f descent_cm=%.6f input_J=%.6f\n",
        Lift,Brake,Brake-Player.Location.Z,5000.-Debit);
}
