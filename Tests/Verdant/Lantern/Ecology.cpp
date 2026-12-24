#include "../../../Source/UnwrittenLands/Verdant/LanternEcology.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace Verdant::Lantern::Ecology;
namespace R=Verdant::Lantern::Rules;
static_assert(Chance({.8,.1,.12,.2,10.,10.,.8,.85})>Chance({.3,.9,.12,.2,10.,10.,.1,.45}));
static_assert(Chance({.8,.1,.12,.2,10.,10.,.8,.85})>3.*Chance({.8,.1,.12,.2,10.,10.,.8,.12}));
static_assert(Chance({.8,.1,.12,.49,10.,10.,.8,.85})==0.);
static_assert(Chance({.8,.1,.12,.2,2.7,10.,.8,.85})==0.);
static_assert(Chance({.8,.1,.12,.2,10.,2.7,.8,.85})==0.);
static_assert(Chance({.8,.1,.72,.2,10.,10.,.8,.85})==0.);
static_assert(Batch(Role::Moss,0)==5 && Batch(Role::Bloom,0)==4 && Batch(Role::Fern,1)==3);
int main()
{
    unsigned oneRoot=0,threeStrata=0,rich=0,open=0,mossCount=0,fernCount=0,richGrass=0,openGrass=0;
    std::array<unsigned,6> used{};
    const Site dense{.82,.12,.32,.17,13.,18.,.82,.88,.55,.46,.63,.52,.28,.12};
    const Site clearing{.31,.86,.13,.14,13.,18.,.12,.44,.10,.04,.12,.08,.03,.30};
    for(int v=-90;v<90;++v)for(int u=-90;u<90;++u)
    {
        const auto key=CoverKey(u,v,204u);
        const double roll=R::Unit(key^0xa1fULL);
        const auto role=Species(dense,R::Unit(key^0xd351ULL));
        const auto c=Species(clearing,R::Unit(key^0xd351ULL));
        ++used[Batch(role,Variant(role,72,true,R::Unit(key^0x1357ull)>.35))];
        assert(Variant(role,31,true,false)==0 && Variant(role,72,true,true)==0);
        if(role==Role::Moss)++mossCount;
        if(role==Role::Fern)++fernCount;
        if(role==Role::Grass)++richGrass;
        if(c==Role::Grass)++openGrass;
        if(roll<Chance(clearing))++open;
        if(roll<Chance(dense))++rich;
        std::array<Offset,SamplesPerCell> roots{};
        for(unsigned i=0;i<SamplesPerCell;++i)
        {
            roots[i]=RootSample(key,i);
            assert(roots[i].X>=.18 && roots[i].X<.82 && roots[i].Y>=.18 && roots[i].Y<.82);
            assert(std::floor(u+roots[i].X)==u && std::floor(v+roots[i].Y)==v);
            for(unsigned j=0;j<i;++j)assert(std::hypot(roots[i].X-roots[j].X,roots[i].Y-roots[j].Y)>.20);
            auto again=RootSample(key,i);assert(again.X==roots[i].X && again.Y==roots[i].Y);
        }
        // Synthetic shared obstacle, identical clearance for old single sample
        // and new retries. This isolates search coverage, not forest acceptance.
        if(roll>=Chance(dense))continue;
        const double cx=.20+.60*R::Unit(key^0xb241ULL),cy=.20+.60*R::Unit(key^0xbd23ULL);
        const auto clear=[&](Offset p){return std::hypot(p.X-cx,p.Y-cy)>.34;};
        if(clear(roots[0]))++oneRoot;
        for(const auto& p:roots)if(clear(p)){++threeStrata;break;}
    }
    assert(threeStrata>oneRoot*1.3 && rich>open*2 && open>100);
    assert(fernCount>richGrass && openGrass>richGrass && mossCount>500);
    assert(Core(dense)&&!Core(clearing));
    assert(!PreferCore(19,48)&&PreferCore(20,48)&&!PreferCore(0,0));
    for(auto v:used)assert(v>0);
    for(unsigned count:{17u,4u,5u,6u})
    {
        std::array<unsigned,17> seen{};
        for(unsigned k=0;k<1000;++k)
        {
            auto a=VariantIndex(count,k,0),b=VariantIndex(count,k,1);
            assert(a<count && b<count && a!=b);++seen[a];++seen[b];
        }
        for(unsigned i=0;i<count;++i)assert(seen[i]>0);
    }
    assert(VariantIndex(0,1,0)==0 && VariantIndex(1,1,1)==1 && VariantIndex(4,1,2)==4);
    for(auto role:{Role::Grass,Role::Fern})
    {
        const unsigned count=role==Role::Grass?17u:4u;
        std::array<unsigned,17> core{},fringe{};
        for(unsigned k=0;k<4000;++k)
        {
            const auto a=PaletteVariantIndex(role,count,k,0,true), b=PaletteVariantIndex(role,count,k,1,true);
            assert(a<count&&b<count&&a!=b);
            assert(PaletteVariantIndex(role,count,k,1,false)==a&&PaletteVariantIndex(role,count,k,0,false)==b);
            ++core[a];++fringe[b];
        }
        for(unsigned i=0;i<count;++i)
        {
            const bool coreExpected=role==Role::Grass?(i<3||(i>=8&&i<=10)):(i==1||i==2);
            assert((core[i]>0)==coreExpected&&(fringe[i]>0)==!coreExpected);
        }
        assert(PaletteVariantIndex(role,count-1,1,0,true)==count-1);
    }
    assert(Variant(Role::Fern,48,true,false)==1&&Variant(Role::Fern,48,false,true)==1&&Variant(Role::Moss,48,true,false)==0);
    for(auto role:{Role::Grass,Role::Fern,Role::Bloom,Role::Moss})
    {
        auto s=Scale(role,95.,75.,45.,1277u,.85);
        const double r=ClearanceM(role,95.,75.,45.,s);
        assert(s>0.&&r>=.005*std::hypot(95.,75.)*s);
        if(role==Role::Moss)assert(95.*s<=35.0001&&45.*s<=10.0001&&!Living(role));
        else assert(Living(role)&&r>.005*std::hypot(95.,75.)*s);
    }
    assert(Scale(Role::Grass,70.,60.,40.,123,.8,true)>Scale(Role::Grass,70.,60.,40.,123,.8,false));
    assert(ResidentTileLimit==225 && ResidentPlantLimit==16200 && CellLimit==144 && BatchLimit==6);
    std::printf("PASS synthetic same-clearance root search: %u single sample -> %u three strata; habitat offers dense=%u open=%u; rich fern=%u grass=%u moss=%u\n",oneRoot,threeStrata,rich,open,fernCount,richGrass,mossCount);
}
