#define WII_REFIT_PORTABLE
#include "../../Source/UnwrittenLands/UI/WayfinderII/ReelRefit.h"

namespace
{
using namespace WayfinderII::Refit;
static_assert(MainAction(false,false,true)==Command::Suggest);
static_assert(MainAction(false,true,true)==Command::Review);
static_assert(MainAction(true,true,true)==Command::Install);
static_assert(MainAction(false,false,false)==Command::Trial);
constexpr Parts Stock{1,2,3,4};
static_assert(Stock.OneSwap(Stock.Replace(0,5,6)));
static_assert(Stock.OneSwap(Stock.Replace(1,7)));
static_assert(Stock.OneSwap(Stock.Replace(2,8)));
static_assert(!Stock.OneSwap(Stock));
static_assert(!Stock.OneSwap(Stock.Replace(0,5)));
static_assert(!Stock.OneSwap(Stock.Replace(0,5,2)));
static_assert(!Stock.OneSwap(Stock.Replace(0,1,6)));
static_assert(!Stock.OneSwap(Stock.Replace(0,5,5)));
static_assert(!Stock.OneSwap(Stock.Replace(1,4)));
static_assert(!Stock.OneSwap(Stock.Replace(1,7).Replace(2,8)));
static_assert(Remaining(.5,0.,.8)==.5);
static_assert(Remaining(.5,.5,.25)==.25);
static_assert(Remaining(.5,.5,.7)==0.);
static_assert(Remaining(.5,.5,.5)==0.);
static_assert(Remaining(.5,.6,.6)==.5);

constexpr bool ReleaseChecks()
{
    constexpr Intent Fit{Command::Install,1,2,3,4,5};
    Press P;
    auto Changed=Fit;
    if (P.Start({}) || P.Start({Command::Install,1,2,3,0,5})) return false;
    for (int I=0;I<6;++I)
    {
        Changed=Fit;
        if (I==0) Changed.Action=Command::Review;
        if (I==1) ++Changed.Binding;
        if (I==2) ++Changed.Session;
        if (I==3) ++Changed.Revision;
        if (I==4) ++Changed.Token;
        if (I==5) ++Changed.Generation;
        if (!P.Start(Fit) || P.Release(Changed)!=Command::None) return false;
    }
    if (!P.Start(Fit)) return false;
    P.Track(Changed);
    P.Track(Fit);
    if (P.Release(Fit)!=Command::None || !P.Start(Fit)) return false;
    P.Cancel();
    constexpr Intent Reset{Command::Revert,1,2,3,4,6};
    if (!P.Start(Reset) || P.Release(Reset)!=Command::Revert || P.Release(Fit)!=Command::None) return false;
    if (!P.Start(Fit)) return false;
    P.Cancel();
    if (!P.Start(Reset)) return false;
    // Only the current held key is passed to Release.
    if (P.Down.Action==Fit.Action || P.Release(Reset)!=Command::Revert) return false;
    return P.Release(Fit)==Command::None && P.Start(Fit) && !P.Start(Fit) &&
        P.Release(Fit)==Command::Install && P.Release(Fit)==Command::None;
}
static_assert(ReleaseChecks());
}
