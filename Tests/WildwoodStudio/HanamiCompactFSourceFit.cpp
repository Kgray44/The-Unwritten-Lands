#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiCompactFSourceFit.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include <array>
#include <cassert>
#include <cstdio>
namespace F=WildwoodStudio::HanamiCompactF;namespace A=WildwoodStudio::ForestArt;
int main(){
    const std::array<F::Support,5> Source{{{0.,0.,0.},{1.,0.,-.05},{-1.,0.,-.05},{0.,1.,-.10},{0.,-1.,-.15}}};
    F::Profile P{true,1.1,3.5,0.,-.15,.16,.35,-.13,-.04,.11,Source};
    const auto Flat=[](double,double){A::Site H;H.Valid=true;H.HeightM=10.;H.NormalZ=1.;H.DrainageDistanceM=8.;H.Biome.Active=true;H.Biome.HanamiFloor=.9;H.Biome.YoshinoShare=.6;H.CanopyPotential=.4;H.Exposure=.8;H.RockPotential=.1;return H;};
    const auto Clear=[](double,double,double){return true;};
    const auto Block=[](double,double,double){return false;};
    const auto Good=F::Fit(P,0.,0.,1.,Flat,Clear,Clear);assert(Good.Fits()&&Good.Checked==Source.size()&&Good.MaxBurialM>.14);
    assert(F::Fit(P,0.,0.,1.,Flat,Block,Clear).Why==F::Failure::RootClearance);
    assert(F::Fit(P,0.,0.,1.,Flat,Clear,Block).Why==F::Failure::TraversalClearance);
    auto Wet=[&](double X,double Y){auto H=Flat(X,Y);H.Wet=X>.5;return H;};
    auto Drop=[&](double X,double Y){auto H=Flat(X,Y);if(X>.5)H.HeightM-=.12;return H;};
    auto Rise=[&](double X,double Y){auto H=Flat(X,Y);if(X>.5)H.HeightM+=.12;return H;};
    assert(F::Fit(P,0.,0.,0.,Wet,Clear,Clear).Why==F::Failure::Support);
    assert(F::Fit(P,0.,0.,0.,Drop,Clear,Clear).Why==F::Failure::Support);
    assert(F::Fit(P,0.,0.,0.,Rise,Clear,Clear).Why==F::Failure::Support);
    auto Unapproved=P;Unapproved.ActualSourceReviewed=false;assert(F::Fit(Unapproved,0.,0.,0.,Flat,Clear,Clear).Why==F::Failure::Source);
    std::printf("HANAMI_COMPACT_F_SYNTHETIC_SUPPORT_POLICY_PASS native=0 world=0 stock=0\n");
}
