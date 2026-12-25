#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioTerrain.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
namespace A=WildwoodStudio::ForestArt;
using A::Role;
// Explicit design-size fixture, never a claim about actual private assets.
// Native MeasureNativeCrowns replaces every value with real mesh dimensions.
static A::CrownMetrics Fixture()
{
    A::CrownMetrics m{{6.,5.,4.},{5.,4.,3.}};
    for(unsigned k=0;k<unsigned(Role::Count);++k)for(unsigned v=0;v<A::Variants(Role(k));++v)
        m.Scans[k][v]={.65,.48,.35};
    m.Scans[unsigned(Role::Fern)][0]={.62,.55,.36};m.Scans[unsigned(Role::Fern)][1]={1.1,.96,.60};
    m.Scans[unsigned(Role::Fern)][2]={.95,.84,.57};m.Scans[unsigned(Role::Fern)][3]={.57,.51,.32};
    for(unsigned v=0;v<A::Variants(Role::Grass);++v){const bool tall=v<3||(v>=8&&v<=10);const bool tiny=v>=11;
        m.Scans[unsigned(Role::Grass)][v]=tall?A::ScanDimensions{.65,.55,.67}:tiny?A::ScanDimensions{.26,.23,.22}:A::ScanDimensions{.44,.36,.35};}
    for(unsigned v=0;v<5;++v)m.Scans[unsigned(Role::Flower)][v]={.32,.29,.28};
    m.Scans[unsigned(Role::Deadwood)][0]={2.8,.54,.46};m.Scans[unsigned(Role::Root)][0]={1.2,.7,.25};
    m.Scans[unsigned(Role::Root)][1]={.8,.59,.22};return m;
}
static A::Site SiteAt(double x,double y)
{
    const bool river=std::abs(x)<2.;const double moisture=.35+.43*(.5+.5*std::sin(.09*x+.06*y));
    const double exposure=.18+.55*(.5+.5*std::cos(.05*x-.12*y));
    return {true,10.,river?.4:0.,0.,0.,1.,0.,moisture,exposure,.87-.42*exposure,.28+.7*moisture,.18+.14*exposure,std::abs(x),river,river};
}
int main()
{
    const auto metrics=Fixture();constexpr std::uint64_t seed=0x57494c44574f4f44ull;
    const auto clear=[](const A::Placement& p){return std::hypot(p.X+20.,p.Y-12.)>2.+p.HeelRadiusM;};
    std::vector<A::Placement> baseline,dense;std::set<std::uint64_t> ids;unsigned mass=0,nearPeak=0,basePeak=0,truncated=0;
    std::array<unsigned,unsigned(Role::Count)> counts{};
    for(int j=-3;j<=2;++j)for(int i=-3;i<=2;++i)
    {
        const auto a=A::PlanTile(seed,i,j,SiteAt,clear,&metrics,false),b=A::PlanTile(seed,i,j,SiteAt,clear,&metrics,true,false);
        baseline.insert(baseline.end(),a.Items.begin(),a.Items.end());dense.insert(dense.end(),b.Items.begin(),b.Items.end());
        nearPeak=std::max(nearPeak,unsigned(b.Items.size()));basePeak=std::max(basePeak,unsigned(a.Items.size()));truncated+=b.Truncated;
        for(const auto& old:a.Items){const auto it=std::find_if(b.Items.begin(),b.Items.end(),[&](const auto& p){return p.Id==old.Id;});assert(it!=b.Items.end()&&*it==old);}
        for(const auto& p:b.Items){assert(ids.insert(p.Id).second&&A::Owns(p,i,j)&&clear(p));assert(std::abs(p.Z+p.EmbedM-SiteAt(p.X,p.Y).HeightM)<1.e-9);
            if(p.Group==A::Assembly::GroundMass){++mass;++counts[unsigned(p.Kind)];assert(!SiteAt(p.X,p.Y).Wet&&SiteAt(p.X,p.Y).DrainageDistanceM>=1.4);
                assert(p.Scale>=.76&&p.Scale<=1.65&&p.TargetLengthM==0.&&p.Kind!=Role::Moss&&p.Interaction!=A::Contact::Obstacle&&p.Interaction!=A::Contact::Trunk);}}
        assert(b.Items.size()<=A::TileBudget);
        assert(A::PlanTile(seed,i,j,SiteAt,clear,&metrics,true,false).Items==b.Items);
    }
    assert(truncated==0&&mass>1000&&counts[unsigned(Role::Fern)]>300&&counts[unsigned(Role::Grass)]>300);
    double fracA=0.,fracB=0.,minB=1.,maxB=0.;unsigned regions=0;
    for(int j=-2;j<=1;++j)for(int i=-2;i<=1;++i)
    {
        const auto a=A::MeasureGroundCoverage(i*16.,j*16.,16.,baseline,metrics,SiteAt),b=A::MeasureGroundCoverage(i*16.,j*16.,16.,dense,metrics,SiteAt);
        assert(a.Dry==b.Dry&&b.Dry>=700&&a.Unknown==0&&b.Unknown==0);assert(b.Rooted>=a.Rooted&&b.Any>=a.Any);
        fracA+=a.RootedFraction();fracB+=b.RootedFraction();minB=std::min(minB,b.RootedFraction());maxB=std::max(maxB,b.RootedFraction());++regions;
        std::printf("region %d,%d dry=%u rooted %.3f -> %.3f any %.3f -> %.3f overlap %.3f\n",i,j,b.Dry,a.RootedFraction(),b.RootedFraction(),a.AnyFraction(),b.AnyFraction(),double(b.Overlap)/b.Dry);
    }
    fracA/=regions;fracB/=regions;
    assert(fracB>fracA*1.75&&fracB-fracA>.10&&maxB-minB>.10&&maxB<.85);
    std::printf("fixture regions=%u average rooted %.3f -> %.3f, regional range %.3f..%.3f, planned placements %zu -> %zu, peak %u -> %u, added=%u fern=%u grass=%u moss=%u flower=%u\n",regions,fracA,fracB,minB,maxB,baseline.size(),dense.size(),basePeak,nearPeak,mass,counts[unsigned(Role::Fern)],counts[unsigned(Role::Grass)],counts[unsigned(Role::Moss)],counts[unsigned(Role::Flower)]);
    WildwoodStudio::TerrainRecipe spec;spec.Seed=seed;spec.HalfExtentM=256.;spec.CellM=4.;spec.ReliefM=84.;spec.MicroReliefM=.42;spec.FineReliefM=.055;
    WildwoodStudio::TerrainField field;assert(field.Build(spec));
    const auto actual=[&](double x,double y){return A::FromTerrain(field.SampleMesh(x,y,1.));};
    unsigned oldTotal=0,newTotal=0,actualMass=0,actualRegions=0;double oldCover=0.,newCover=0.;
    for(const auto tile: {std::pair{-3,-6},std::pair{-2,-6},std::pair{-4,-5},std::pair{-3,-5},std::pair{2,2},std::pair{5,1},std::pair{-7,4},std::pair{8,-4}})
    {
        const auto a=A::PlanTile(seed,tile.first,tile.second,actual,A::NoExtraClearance{},&metrics,false),b=A::PlanTile(seed,tile.first,tile.second,actual,A::NoExtraClearance{},&metrics,true,false);
        oldTotal+=unsigned(a.Items.size());newTotal+=unsigned(b.Items.size());assert(b.Truncated==0);
        for(const auto&p:b.Items)if(p.Group==A::Assembly::GroundMass){++actualMass;assert(!actual(p.X,p.Y).Wet&&actual(p.X,p.Y).WaterDepthM<=.001);}
        const auto ca=A::MeasureGroundCoverage(tile.first*16.,tile.second*16.,16.,a.Items,metrics,actual,1.),cb=A::MeasureGroundCoverage(tile.first*16.,tile.second*16.,16.,b.Items,metrics,actual,1.);
        if(cb.Dry>16){++actualRegions;oldCover+=ca.RootedFraction();newCover+=cb.RootedFraction();assert(cb.Rooted>=ca.Rooted);}
    }
    assert(actualRegions>=5&&actualMass>150&&newTotal>oldTotal&&newCover>oldCover*1.5);
    std::printf("actual terrain recipe (fixture art bounds) regions=%u count %u -> %u, rooted envelope mean %.3f -> %.3f\n",actualRegions,oldTotal,newTotal,oldCover/actualRegions,newCover/actualRegions);
    std::puts("PASS deterministic richer ground mass, preserved macro IDs, dry protections, source-size caps and coverage envelopes");
}
