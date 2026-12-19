// Combined tree only. Exercise the actual shot, transfer and drive together.
// This short fixture supplies a fixed contact and a clear or blocked sweep.
// It cannot qualify a world anchor, a capsule move or a production power source.
#include "../../Source/UnwrittenLands/Tether/Shot.h"
#include "../../Source/UnwrittenLands/Equipment/GrappleTransfer.h"
#include <cstdio>
#include <cstdlib>

namespace
{
namespace L = Ingenuity::LineV1;
namespace M = GrappleMovement;
#define CHECK(X) do { if (!(X)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#X); std::exit(1); } } while(false)

struct FixedLip
{
    L::End Contact{9,1,1,{},{60.,0.,0.}};
    unsigned Checks = 0;
    bool Open = true;
    bool Covered(L::Point,double) const { return false; }
    L::Point Sight(L::Point,L::Point) const { return Contact.WorldCm; }
    bool Sweep(L::Point From,L::Point To,double Radius,Tether::FImpact& Hit) const
    {
        const double X = Contact.WorldCm.X-Radius;
        if (From.X>X || To.X<X) return false;
        Hit = {{X,0.,0.},Contact.WorldCm,{-1.,0.,0.},false};
        return true;
    }
    bool Resolve(L::End& Out) { ++Checks; Out=Contact; return true; }
    bool ClearPath(L::Point,L::Point,bool) const { return Open; }
};

struct Motion
{
    bool Clear = false;
    L::Point Applied{};
    struct Trial
    {
        Motion& Host;
        L::Point Delta;
        bool Exact() const { return Host.Clear; }
        void Accept() { Host.Applied = Delta; }
    };
    Trial Stage(const L::Proposal&,L::Point Travel,L::Point) { return {*this,Travel}; }
};

enum class Stop { Manual, Invalid, Emergency, Obstructed };

void Run(Stop How)
{
    FixedLip World;
    Tether::FShot Shot;
    Shot.SetFocus(true);
    Shot.Raise(true);
    CHECK(Shot.Trigger(true));
    Shot.Launch(World,{1,0,3,4,5},{7,7,5,{},{}},{},{1.,0.,0.},0.,24.);
    Shot.Advance(World,{},1./60.);
    const auto Catch = Shot.Read();
    CHECK(Shot.Mode==Tether::EStage::Seated && Catch.Current.B==World.Contact);
    const auto Tag = Catch.Current.Tag;
    M::Transfer Rig;
    constexpr double R = Tether::DrumRadiusCm*.01;
    constexpr L::Profile Motor{R,2200.*R,3./R,1500.,.8,3200.,450.,2.4,1.,.1};
    M::Clearance Seat{World.Contact,25.,0.,true};
    auto Begin = [&](L::Line& Cable) { return Rig.Begin(Cable,Motor,Seat); };
    CHECK(!Shot.ClaimLine(Tag,Begin) && !Shot.Claimed() && Shot.Read()==Catch);
    Seat.ContinuousN=3200.;
    Seat.CatchNs=450.;
    auto Stale = Tag;
    ++Stale.Identity.Generation;
    CHECK(!Shot.ClaimLine(Stale,Begin));
    CHECK(Shot.ClaimLine(Tag,Begin) && Shot.Claimed());
    unsigned Unexpected=0;
    auto Never = [&](L::Line&) { ++Unexpected; return false; };
    CHECK(!Shot.ClaimLine(Tag,Never) && !Shot.WithLine(Stale,Never));
    const auto Checks = World.Checks;
    Shot.Advance(World,{0.,150.,0.},1./60.);
    CHECK(World.Checks==Checks && Shot.Read()==Catch);

    Motion Body;
    L::Frame F;
    F.Tag=Tag;
    ++F.Tag.Step;
    F.A.Mount=Catch.Current.A;
    F.A.Motion=L::Mobility::Free;
    F.A.InverseKg=1./80.;
    F.A.VelocityMs={.6,0.,0.};
    F.B.Mount=Seat.Anchor;
    F.B.Motion=L::Mobility::Fixed;
    F.PathClear=true;
    F.AvailableJ=100.;
    F.Seconds=L::MaxStepS;
    Rig.Input(true,true,false);
    CHECK(Shot.WithLine(Tag,[&](L::Line& Cable) {
        CHECK(Shot.InUse() && !Shot.WithLine(Tag,Never));
        return Rig.Step(Cable,F,Seat,Body)==M::Outcome::Blocked;
    }));
    CHECK(Shot.Read()==Catch && !Shot.InUse() && Body.Applied==L::Point{});
    Body.Clear=true;
    CHECK(Shot.WithLine(Tag,[&](L::Line& Cable) {
        return Rig.Step(Cable,F,Seat,Body)==M::Outcome::Accepted;
    }));
    const auto Moved=Shot.Read().Current;
    CHECK(Moved.Tag==F.Tag && Moved.B==Catch.Current.B && Body.Applied.X>0.);
    CHECK(Moved.A.WorldCm==Body.Applied && !Shot.WithLine(Tag,Never));
    CHECK(!Shot.WithLine(Rig.Read().Tag,[&](L::Line& Cable) {
        if (How==Stop::Invalid) return false;
        if (How==Stop::Emergency) Shot.Release();
        else CHECK(Rig.Release(Cable));
        CHECK(!Shot.Claimed() && Cable.Read().Mode==L::Phase::Released);
        Shot.Advance(World,{},1./60.);
        CHECK(Cable.Read().Current==Moved);
        return true;
    }));
    CHECK(!Shot.Claimed() && !Shot.InUse() && Shot.Mode==Tether::EStage::Recall);
    CHECK(Shot.Read().Mode==L::Phase::Released && !Shot.WithLine(Moved.Tag,Never));
    const auto Serial=Shot.Serial;
    Shot.Release();
    CHECK(Shot.Serial==Serial);
    World.Open=How!=Stop::Obstructed;
    Shot.Advance(World,Moved.A.WorldCm,L::MaxStepS);
    if (World.Open)
    {
        CHECK(Shot.Read().Mode==L::Phase::Recalling);
        CHECK(Shot.Read().Current.Tag.Route==Moved.Tag.Route+1);
        CHECK(Shot.Read().Current.Tag.Identity==Tag.Identity && Shot.Read().Current.PaidM<Moved.PaidM);
        Shot.Advance(World,Moved.A.WorldCm,L::MaxStepS);
    }
    CHECK(Unexpected==0);
    CHECK(Shot.Mode==Tether::EStage::Ready && !Shot.Read().Live() && World.Checks==Checks);
}
}

int main()
{
    for (auto How : {Stop::Manual,Stop::Invalid,Stop::Emergency,Stop::Obstructed}) Run(How);
    std::puts("PASS seated shot, guarded transfer, blocked retry and same-line recall");
}
