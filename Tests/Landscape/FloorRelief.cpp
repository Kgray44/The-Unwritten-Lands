// C++20, standalone. Evaluate the display envelope on real Vale contracts
// and controlled V5 mixtures. No placement replay or visibility inference.
#include "Landscape/FloorRelief.h"
#include "Landscape/RootedPatch.h"
#include "Verdant/WoodlandSound.h"
#include <cassert>
#include <cstdio>

namespace E=Verdant::Ecoregions;
namespace B=Verdant::Biosphere::Vale;
namespace R=Living::FloorRelief;
using F=E::Family;

static R::Reading Site(F Family,double Clearing=0.)
{
    E::Community C{};
    C.Weights[unsigned(Family)]=float(1.-Clearing);
    C.Weights[unsigned(F::Clearing)]=float(Clearing);
    C.Shelter=.78f;
    C.Moisture=.76f;
    C.Exposure=.85f;
    return R::Read(C,.71,.53,.43);
}

int main()
{
    const auto Grove=Site(F::OldGrowth),Edge=Site(F::OldGrowth,.25);
    const auto Bank=Site(F::Riparian),Open=Site(F::Meadow),Ridge=Site(F::Mountain);
    auto Accept=[](double){return true;};
    auto Refuse=[](double){return false;};
    auto Lift=[&](R::Reading Which,unsigned Code)
    {
        return R::Height(Which,Code,1.,1.,.64,Accept);
    };
    assert(Lift(Grove,501)>Lift(Edge,501) && Lift(Edge,501)>Lift(Open,501));
    assert(Lift(Grove,511)<Lift(Edge,511) && Lift(Edge,511)<Lift(Open,511));
    assert(Lift(Grove,515)==1. && Lift(Bank,515)>1. && Lift(Ridge,511)<1.);
    assert(Lift(Ridge,501)==1. && Lift(Bank,513)==1. && Lift(Grove,803)==1.);
    assert(R::Height(Grove,511,1.,1.,.2,Refuse)==1.);
    assert(R::Height(Grove,511,.49,.49,.5,Accept)==.49);
    assert(R::Height(Grove,511,1.,1.2,.5,Accept)==1.2);
    assert(R::Height(Grove,511,1.,1.,NAN,Accept)==1.);
    assert(R::Read({},NAN,.2,.3).Fronds==0.);
    int Checked=0,Lower=0,Lifted=0,Kept=0;
    for (const auto& Art:B::Forms)
    for (const auto& Place:{Grove,Edge,Bank,Open,Ridge,Site(F::OldGrowth,.56),Site(F::Dune),R::Reading{}})
    for (double Size:{.54,.908,1.,1.4384})
    for (double Ratio:{.84,.88,1.,1.07,1.19})
    for (double Seam:{0.,.009,.024,.033,.041})
    {
        const double Tall=Size*Ratio,Radius=.30*Size;
        auto Ground=[&](double X,double Y){return 2.+.38*X+.16*Y-Seam*std::abs(X)/Radius;};
        auto Seat=[&](double Depth){return Mosaic::Seat(0.,0.,2.,Radius,.61,Depth,false,Ground);};
        const auto Original=Seat(.056*Tall);
        if (!Original) continue;
        bool Refused=false;
        const double Show=R::Height(Place,Art.Code,Size,Tall,.64,[&](double Depth)
        {
            const auto Next=Seat(Depth);
            Refused=!Next || Next.Down>Original.Down;
            return !Refused;
        });
        if (Refused) { assert(Show==Tall); ++Kept; }
        if (Show!=Tall)
        {
            assert(R::Eligible(Art.Code) && Show>=Size*.84 && Show<=Size*1.19);
            const auto Next=Seat(.056*Show);
            assert(Next && Next.East==Original.East && Next.North==Original.North &&
                   Next.Down<=Original.Down && Art.BuriedM>=.056);
            if (Show>Tall) ++Lifted;
            else ++Lower;
        }
        assert(R::Height(Open,Art.Code,Size,Tall,.64,Accept)==Tall);
        ++Checked;
    }
    assert(Kept && Lifted && Lower);
    std::printf("Controlled accepted=%d lower=%d lifted=%d seat_kept=%d\n",Checked,Lower,Lifted,Kept);
    // Local authored top heights in cm at unit size (Vale.json, revision 1).
    for (auto Place:{Open,Edge,Grove})
        std::printf("SpringVase=%.2f SilverAir=%.2f VioletSpire=%.2f cm\n",
            Lift(Place,501)*49.,Lift(Place,511)*56.,Lift(Place,509)*58.);

    // Only the litter channels come from the earlier logged dry soles.
    // Hold all unrecorded inputs fixed. These are relative gain controls,
    // not recorded wet footsteps or the game's final mixed playback level.
    auto CheckSole=[](double Leaves,double Needles,int Clip)
    {
        auto Detail=[&](double Wet,double Depth=0.)
        {
            return Verdant::Sound::Sole(Leaves,Needles,0.,0.,Wet,1.,Depth,.55,.28);
        };
        const auto Dry=Detail(0.),Damp=Detail(.5);
        assert(Dry.Clip==Clip && Damp.Clip==Clip && Dry.Gain==2.f*Damp.Gain);
        assert(Detail(1.).Clip<0 && Detail(0.,.01).Clip<0);
        std::printf("Isolated clip=%d dry=%.5f half-wet=%.5f soaked=off submerged=off\n",
            Clip,Dry.Gain,Damp.Gain);
    };
    CheckSole(.161,0.,0); // WildwoodWalkGrove139A, foot 4
    CheckSole(0.,.149,2); // RidgeWalkSideD, foot 4
}
