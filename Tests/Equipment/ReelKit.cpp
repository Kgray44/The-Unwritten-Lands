#include "../../Source/UnwrittenLands/Equipment/ReelKit.h"
#define WII_REFIT_PORTABLE
#include "../../Source/UnwrittenLands/UI/WayfinderII/ReelRefit.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#define CHECK(X) do {if (!(X)){std::printf("Failure %d: %s\n",__LINE__,#X);std::exit(1);}}while (false)

int main()
{
    using namespace ReelHost;
    Kit K=Kit::Issue(11,12,{101,102,103,104,105,106,107,108,109});
    CHECK(K.Valid());
    const auto Stock=K;
    using namespace WayfinderII::Refit;
    const auto Preview=[&](){return R::Inspect(R::Field(),K.Installed,R::TrialN,R::TrialM);};
    const auto Original=Preview();
    CHECK(MainAction(false,false,Original.State==R::Result::Stall)==Command::Suggest);
    const Access Host{11,800,900,true};
    const Order Pair{105,106,103,104};
    const auto Read=[&](){return R::Inspect(R::Field(),K.Installed);};
    CHECK(Read().Motor.InertiaKgM2>0. && Read().Motor.Owner==11 && Read().Motor.Revision==1);
    Offer A{Host,1,K,Pair};
    const auto Stall=A.Pull(Host,1,K);
    CHECK(Stall.State==R::Result::Stall && K==Stock && !A.Fit(Host,1,K));
    Offer B{Host,2,K,Pair},Rival{Host,3,K,Pair};
    for (auto Denied:{Access{10,800,900,true},Access{11,801,900,true},
                      Access{11,800,901,true},Access{11,800,900,false}})
    {
        auto Invalid=B;
        CHECK(!Invalid.Fit(Denied,2,K) && K==Stock);
    }
    CHECK(!B.Fit(Host,4,K));
    for (auto Bad:{Order{105,102,103,104},Order{105,105,103,104},Order{105,106,107,104},
                   Order{101,102,103,111},Order{101,102,109,104},Order{106,105,103,104}})
    {
        Offer O{Host,5,K,Bad};
        CHECK(!O.Fit(Host,5,K) && K==Stock);
    }
    CHECK(B.Fit(Host,2,K) && !B.Fit(Host,2,K) && !Rival.Fit(Host,3,K));
    CHECK(K.Installed.Device==12 && K.Installed.Revision==2 && Read().Reduction==4.);
    CHECK(K.Loose[0].Instance==101 && K.Loose[1].Instance==102);
    const auto Before=K;
    const auto Suggested=Preview();
    CHECK(Suggested.State==R::Result::Ready && Suggested.AllowedN>Original.AllowedN &&
        Suggested.FreeMps<Original.FreeMps && K.Installed.EnergyJ==Stock.Installed.EnergyJ);
    CHECK(MainAction(false,false,Suggested.State==R::Result::Stall)==Command::Trial);
    std::printf("Available pull %.1f to %.1f N against %.1f N\n",Original.AllowedN,Suggested.AllowedN,R::TrialN);
    Offer Pull{Host,6,K,Pair},Stale{Host,7,K,{105,106,107,104}};
    const auto Lift=Pull.Pull(Host,6,K);
    std::printf("stock %.2f N, fitted %.2f N, %.4f m in %.4f s, %.4f J (%s)\n",
        Stall.DriveN,Lift.DriveN,Lift.DistanceM,Lift.Seconds,Lift.InputJ,Lift.Why);
    CHECK(Lift.State==R::Result::Ready && Lift.InputJ>=1050. && Lift.DistanceM==R::TrialM);
    CHECK(Lift.TravelAt(Lift.Seconds*.5)>0. && Lift.TravelAt(Lift.Seconds*.5)<Lift.DistanceM);
    CHECK(K.Installed.EnergyJ==Before.Installed.EnergyJ-Lift.InputJ);
    const double Left=K.Installed.EnergyJ;
    CHECK(Remaining(Left,Before.Installed.EnergyJ)==Left);
    CHECK(Remaining(Before.Installed.EnergyJ,Left)==Left);
    CHECK(Pull.Pull(Host,6,K).State!=R::Result::Ready && !Stale.Fit(Host,7,K));
    const double FirstRadius=Read().RadiusM;
    Offer Spool{Host,8,K,{105,106,107,104}};
    CHECK(Spool.Fit(Host,8,K) && Read().RadiusM>FirstRadius);
    const auto Large=Read();
    Offer Cord{Host,9,K,{105,106,107,108}};
    CHECK(Cord.Fit(Host,9,K) && Read().DiameterM>Large.DiameterM && Read().ReachM<Large.ReachM);
    Offer Light{Host,10,K,{105,106,107,109}};
    CHECK(Light.Fit(Host,10,K) && Read().AllowedN<=35.);
    Offer Weak{Host,11,K,Pair};
    CHECK(Weak.Pull(Host,11,K).State==R::Result::LineLimit && K.Installed.EnergyJ==Left);
    for (Order Restore:{Order{105,106,107,104},Order{105,106,103,104},Order{101,102,103,104}})
    {
        Offer Back{Host,12,K,Restore};
        CHECK(Back.Fit(Host,12,K));
    }
    CHECK(K.Installed.EnergyJ==Left && K.Installed.Driver==Stock.Installed.Driver);
    Offer Again{Host,13,K,Pair};
    CHECK(Again.Pull(Host,13,K).State==R::Result::Stall && K.Installed.EnergyJ==Left);
    auto Bad=K; Bad.Loose[0]=Bad.Loose[1]; CHECK(!Bad.Valid());
    Bad=K; Bad.Installed.Line.Version=2; CHECK(!Bad.Valid());
    Bad=K; Bad.Installed.EnergyJ=std::numeric_limits<double>::quiet_NaN(); CHECK(!Bad.Valid());
    Bad=K; Bad.Loose[1]={}; CHECK(Bad.Valid());
    Offer Missing{Host,14,Bad,Pair}; CHECK(!Missing.Fit(Host,14,Bad));
    Bad=K; Bad.Installed.Revision=~Id(0);
    Offer Last{Host,15,Bad,Pair}; CHECK(!Last.Fit(Host,15,Bad));
    std::puts("PASS same kit stall, lift, exchanges, rejection, restoration and energy");
}
