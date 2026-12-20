// Compile in the combined tree. Same issued kit on the actual bench,
// then launch at the same 21 m contact after each exchange.
#include "../../Source/UnwrittenLands/Equipment/ReelKit.h"
#include "../../Source/UnwrittenLands/Equipment/GrappleTransfer.h"
#include "../../Source/UnwrittenLands/Tether/FittedLine.h"
#include "../../Source/UnwrittenLands/Tether/Shot.h"
#include <cstdio>
#include <cstdlib>

namespace
{
namespace L = Ingenuity::LineV1;
namespace R = Ingenuity::Reel;
namespace M = GrappleMovement;
#define CHECK(X) do { if (!(X)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#X); std::exit(1); } } while(false)

struct Screen
{
    L::Point Target{2100.,0.,0.};
    bool Covered(L::Point,double) const { return false; }
    L::Point Sight(L::Point,L::Point Far) const { return Target.X<Far.X ? Target : Far; }
    bool Sweep(L::Point From,L::Point To,double Radius,Tether::FImpact& Hit) const
    {
        const auto Centre=Target-L::Point{Radius,0.,0.};
        if (From.X>Centre.X || To.X<Centre.X) return false;
        Hit={Centre,Target,{-1.,0.,0.},false};
        return true;
    }
    bool ClearPath(L::Point,L::Point,bool) const { return true; }
    bool Resolve(L::End& Out) const { Out={301,401,501,{},Target}; return true; }
};

// A fixed test beam, not a world support grant. Keep the same physical
// shot and the same spent store from the accepted gear exchange onward.
struct Beam : Screen
{
    Beam() { Target={0.,0.,400.}; }
    bool Sweep(L::Point From,L::Point To,double Radius,Tether::FImpact& Hit) const
    {
        const auto Centre=Target-L::Point{0.,0.,Radius};
        if (From.Z>Centre.Z || To.Z<Centre.Z) return false;
        Hit={Centre,Target,{0.,0.,-1.},false};
        return true;
    }
};

struct Suspended
{
    double& Energy;
    L::Point Position{},Velocity{};
    struct Receipt
    {
        Suspended& Body;
        L::Point Delta,Speed;
        double Debit;
        bool Exact() const {return Debit>=0. && Debit<=Body.Energy;}
        void Accept()
        {
            Body.Position=Body.Position+Delta;
            Body.Velocity=Speed;
            Body.Energy-=Debit;
        }
    };
    Receipt Stage(const L::Proposal& P,L::Point Travel,L::Point Speed)
    {
        return {*this,Travel,Speed,P.InputJ};
    }
};

double WindAfterRefit(ReelHost::Kit& Kit)
{
    auto& B=Kit.Installed;
    const auto Parts=R::Inspect(R::Field(),B);
    const double Initial=B.EnergyJ;
    CHECK(Kit.Valid() && Parts.Reduction==4. && Initial<R::Field().Chassis.EnergyCapacityJ);
    Beam Site;
    Tether::FShot Shot;
    Shot.SetFocus(true);
    Shot.Raise(true);
    CHECK(Shot.Trigger(true));
    Shot.Launch(Site,{71,11,3,919,920},Tether::FFittedLine::Mount(Parts,B.Owner,{}),
        {},{0.,0.,1.},-980.665,Parts.ReachM);
    Shot.Trigger(false);
    for (int I=0; I<8 && Shot.Mode==Tether::EStage::Flight; ++I) Shot.Advance(Site,{},1./24.);
    CHECK(Shot.Mode==Tether::EStage::Seated && Shot.Read().SlackM>.74);
    // A steep pitch reversal moves either free muzzle by more than the
    // tail. Keep the actual catch point through look, brake and re-aim.
    const auto Caught=Shot.Read().Current;
    const L::Point Body{-26.,7.,-111.};
    const auto Grip=Tether::FFittedLine::CatchOffset(Parts,3200.,Caught.A.WorldCm,Body);
    CHECK(Grip && !Tether::FFittedLine::CatchOffset(Parts,25.,Caught.A.WorldCm,Body));
    CHECK(!Tether::FFittedLine::CatchOffset(Parts,3200.,Caught.A.WorldCm,{0.,0.,-151.}));
    Shot.Raise(false);
    for (double Drop : {96.,98.})
    {
        CHECK((Caught.B.WorldCm-(Caught.A.WorldCm-L::Point{0.,0.,Drop})).Size()>Caught.PaidM*100.);
        Shot.Advance(Site,Body+*Grip,1./24.);
        CHECK(Shot.Mode==Tether::EStage::Seated && !Shot.Claimed());
        CHECK(Shot.Read().Current.A==Caught.A && Shot.Read().Current.B==Caught.B &&
            Shot.Read().Current.PaidM==Caught.PaidM);
    }
    Shot.Advance(Site,Body+*Grip+L::Point{0.,0.,-10.},1./24.);
    CHECK(std::abs(Shot.Read().SlackM-.65)<1.e-6);
    Shot.Advance(Site,Body+*Grip,1./24.);
    Shot.Raise(true);
    M::Transfer Rig;
    const M::Clearance Seat{Shot.Read().Current.B,3200.,450.,true};
    CHECK(Shot.ClaimLine(Shot.Read().Current.Tag,[&](L::Line& Cable){
        return Rig.Begin(Cable,Parts.Motor,Seat);
    }));
    Suspended Load{B.EnergyJ};
    auto Run=[&](int Frames,bool Wind,bool Lower)
    {
        Rig.Input(true,Wind,Lower);
        for (int I=0; I<Frames; ++I)
        {
            CHECK(Shot.WithLine(Rig.Read().Tag,[&](L::Line& Cable){
                return Rig.Interval(1./24.,[&](double Seconds){
                    const auto& State=Cable.Read();
                    L::Frame F;
                    F.Tag=State.Current.Tag;
                    ++F.Tag.Step;
                    F.A.Mount=State.Current.A;
                    F.A.Motion=L::Mobility::Free;
                    F.A.OffsetM={.15,.08,1.15};
                    F.A.InverseKg=1./80.;
                    F.A.VelocityMs=Load.Velocity*.01;
                    F.A.AccelerationMs2.Z=-9.80665;
                    F.B.Mount=Seat.Anchor;
                    F.B.Motion=L::Mobility::Fixed;
                    F.AvailableJ=B.EnergyJ;
                    F.Seconds=Seconds;
                    F.PathClear=true;
                    M::Transfer::RestOnFloor(F,State,Load.Position.Z==0.);
                    return Rig.Step(Cable,F,Seat,Load);
                })==M::Outcome::Accepted;
            }));
            const auto& Current=Shot.Read().Current;
            CHECK(Current.A.Component==B.Device && Current.A.Generation==B.Revision);
            CHECK((Load.Position-Current.A.WorldCm).Size()<1.e-6);
            CHECK(std::abs(Initial-B.EnergyJ-Rig.Read().InputJ)<1.e-6);
            CHECK(std::abs(Rig.Read().BalanceJ())<1.e-5);
            if (Current.PaidM>4.01) CHECK(Load.Position==L::Point{});
        }
    };
    Run(48,true,false);
    Run(24,false,false);
    const double Lift=Load.Position.Z;
    const double Held=Shot.Read().Current.PaidM;
    Run(12,false,false);
    CHECK(Lift>50. && std::abs(Load.Position.Z-Lift)<.01 && Shot.Read().Current.PaidM==Held);
    CHECK(Initial-B.EnergyJ>=80.*9.80665*Lift*.01-1.e-5);
    Run(12,false,true);
    Run(24,false,false);
    CHECK(Load.Position.Z>0. && Load.Position.Z<Lift-10. && Shot.Read().Current.PaidM>Held+.1);
    const auto Released=Load.Position;
    const double Left=B.EnergyJ;
    CHECK(!Shot.WithLine(Rig.Read().Tag,[&](L::Line& Cable){return Rig.Release(Cable);}));
    CHECK(Shot.Mode==Tether::EStage::Recall && !Shot.Claimed());
    for (int I=0; I<8 && Shot.Mode==Tether::EStage::Recall; ++I) Shot.Advance(Site,Released,1./24.);
    CHECK(Shot.Mode==Tether::EStage::Ready && Shot.Cue==Tether::ECue::Returned && Shot.Head==Released);
    CHECK(Kit.Valid() && B.EnergyJ==Left);
    std::printf("refitted hold %.4f cm, lowered %.4f cm, energy %.5f to %.5f J\n",
        Lift,Lift-Released.Z,Initial,Left);
    return Initial-Left;
}

void Field(const R::Build& Kit, const R::Report& Prior, bool Reach)
{
    using Fit=Tether::FFittedLine;
    const auto Active=R::Inspect(R::Field(),Kit);
    CHECK(Fit::Ready(&Active,Kit.Owner) && !Fit::Ready(&Active,Kit.Owner+1));
    CHECK(Active.Device==Prior.Device && Active.Device==Kit.Device && Active.Revision==Kit.Revision);
    CHECK(!Fit::Mount(Active,Kit.Owner+1,{}).Body);
    Tether::FShot Shot;
    Screen Bank;
    const L::Key Key{71,11,3,500+Kit.Revision,99+Kit.Revision};
    Shot.SetFocus(true);
    Shot.Raise(true);
    CHECK(Shot.Trigger(true));
    Shot.Launch(Bank,Key,Fit::Mount(Active,Kit.Owner,{}),{},{1.,0.,0.},0.,Active.ReachM);
    CHECK(Shot.Read().CapacityM==Active.ReachM && Shot.Read().Current.A.Generation==Kit.Revision);
    for (int I=0; I<90 && Shot.Mode==Tether::EStage::Flight; ++I) Shot.Advance(Bank,{},1./60.);
    CHECK(Shot.Mode==(Reach ? Tether::EStage::Seated : Tether::EStage::Recall));
    if (Reach)
    {
        const auto Tag=Shot.Read().Current.Tag;
        CHECK(Shot.Head==Bank.Target && Shot.Read().Current.A.Component==Kit.Device);
        L::Drive Rig;
        if (Prior.Revision!=Kit.Revision)
            CHECK(!Shot.ClaimLine(Tag,[&](L::Line& C){return Rig.Attach(C,Prior.Motor).Ok;}));
        CHECK(Shot.ClaimLine(Tag,[&](L::Line& C){return Rig.Attach(C,Active.Motor).Ok;}));
        CHECK(!Shot.WithLine(Tag,[&](L::Line& C){return Rig.Release(C,Tag).Ok;}));
    }
    for (int I=0; I<40 && Shot.Mode==Tether::EStage::Recall; ++I) Shot.Advance(Bank,{},1./60.);
    CHECK(Shot.Mode==Tether::EStage::Ready && Shot.Cue==Tether::ECue::Returned);
}
}

int main()
{
    auto K=ReelHost::Kit::Issue(11,12,{101,102,103,104,105,106,107,108,109});
    const ReelHost::Access Host{11,800,900,true};
    const auto Original=R::Inspect(R::Field(),K.Installed);
    R::Id Serial=0;
    double Spent=0.;
    auto Retry=[&](R::Result Expected,bool Reach)
    {
        ReelHost::Offer Try{Host,++Serial,K,{}};
        const auto Trial=Try.Pull(Host,Serial,K);
        CHECK(Trial.State==Expected && Trial.Device==Original.Device);
        CHECK(!Tether::FFittedLine::Ready(&Trial,K.Installed.Owner));
        if (Expected==R::Result::Ready)
        {
            CHECK(Trial.DistanceM==R::TrialM && Trial.InputJ>=R::TrialM*R::TrialN && Trial.Seconds>0.);
            Spent+=Trial.InputJ;
        }
        else CHECK(Trial.DistanceM==0. && Trial.InputJ==0.);
        CHECK(std::abs(R::Field().Chassis.EnergyCapacityJ-K.Installed.EnergyJ-Spent)<1.e-6);
        Field(K.Installed,Original,Reach);
        std::printf("revision %llu, reach %.4f m, %.5f s, %.5f J, contact %d\n",
            static_cast<unsigned long long>(K.Installed.Revision),Trial.ReachM,Trial.Seconds,
            Trial.InputJ,int(Reach));
        return Trial;
    };
    auto Swap=[&](ReelHost::Order Parts)
    {
        ReelHost::Offer Edit{Host,++Serial,K,Parts};
        CHECK(Edit.Fit(Host,Serial,K) && K.Installed.Device==Original.Device);
    };
    Retry(R::Result::Stall,true);
    Swap({105,106,103,104});
    const auto Low=Retry(R::Result::Ready,true);
    Spent+=WindAfterRefit(K);
    Swap({105,106,107,104});
    const auto Wide=Retry(R::Result::Ready,true);
    CHECK(Wide.RadiusM>Low.RadiusM && Wide.DriveN<Low.DriveN && Wide.FreeMps>Low.FreeMps);
    Swap({105,106,107,108});
    const auto Thick=Retry(R::Result::Ready,false);
    CHECK(Thick.DiameterM>Wide.DiameterM && Thick.ReachM<Wide.ReachM);
    Swap({105,106,107,109});
    Retry(R::Result::LineLimit,false);
    Swap({105,106,107,104});
    Swap({105,106,103,104});
    Swap({101,102,103,104});
    const auto Back=Retry(R::Result::Stall,true);
    CHECK(Back.DriveN==Original.DriveN && Back.ReachM==Original.ReachM);
    std::puts("PASS same owned reel from bench to field and back");
}
