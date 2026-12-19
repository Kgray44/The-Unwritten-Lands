// Compile in the combined tree. Same issued kit on the actual bench,
// then launch at the same 21 m contact after each exchange.
#include "../../Source/UnwrittenLands/Equipment/ReelKit.h"
#include "../../Source/UnwrittenLands/Tether/FittedLine.h"
#include "../../Source/UnwrittenLands/Tether/Shot.h"
#include <cstdio>
#include <cstdlib>

namespace
{
namespace L = Ingenuity::LineV1;
namespace R = Ingenuity::Reel;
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
