#include "../../../Source/UnwrittenLands/Verdant/LanternFloorRelief.h"
#include <array>
#include <cassert>
#include <cstdio>
namespace F=Verdant::Lantern::FloorRelief;
namespace R=Verdant::Lantern::Rules;
static_assert(F::Limit(F::Kind::Fern)==16 && F::ResidentLimit==8100);
int main(){
    const F::Site dense{.82,.12,.32,.17,13.,18.,.82,.88,.55,.46,.63,.52,.28,.12};
    const F::Site clearing{.31,.86,.13,.14,13.,18.,.12,.44,.10,.04,.12,.08,.03,.30};
    auto hazard=dense;hazard.Water=2.6;assert(F::Chance(hazard)==0.);
    hazard=dense;hazard.Slope=.35;assert(F::Chance(hazard)==0.);
    hazard=dense;hazard.Disturbance=.75;assert(F::Chance(hazard)==0.);
    std::array<unsigned,F::Roles> roles{};unsigned rich=0,open=0;
    for(int y=-60;y<60;++y)for(int x=-60;x<60;++x){
        const auto k=R::CoverKey(x,y,204u);const double u=R::Unit(k^0x871eull);
        if(u<F::Chance(dense)){++rich;++roles[unsigned(F::Species(dense,R::Unit(k^0xf646ull)))];}
        if(u<F::Chance(clearing))++open;
    }
    assert(rich>3*open&&open>0);for(auto n:roles)assert(n>0);
    for(unsigned k=0;k<F::Roles;++k){const auto role=F::Kind(k);const double s=F::Scale(role,310.,34.,55.,876u);assert(s>0.&&F::Radius(role,310.,34.,55.,s)>.005*std::hypot(310.,34.)*s);if(!F::Living(role))assert(s*55.<=12.&&s*310.<=70.);}
    assert(F::Scale(F::Kind::Root,0.,12.,10.,321u)==0.);
    std::printf("PASS relief offers dense=%u open=%u roles fern=%u moss=%u stone=%u roots=%u wood=%u\n",rich,open,roles[0],roles[1],roles[2],roles[3],roles[4]);
}
