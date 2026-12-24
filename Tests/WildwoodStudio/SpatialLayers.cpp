#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioGroundLife.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <cstdio>
#include <set>
namespace A=WildwoodStudio::ForestArt;
using A::Role;
struct Stats {unsigned Trees=0,Middle=0,Shrub=0,Sapling=0,Fern=0,Grass=0,Mass=0,Peak=0,Litter=0;double Rooted=0.;std::set<unsigned> Variants;};
int main()
{
    auto old=NativeGroundReadbackFixture();PopulateCC0ActualBounds(old);
    // Actual 59c1547c production-coverage native source dimensions,
    // log SHA fead3555a59cc67f3a91bb4a022cde3a7c732cde2b8ff48044aa5bb4f2e92765.
    old.Scans[unsigned(Role::SpruceYoung)][0]={3.21357,3.74560,7.70675};
    old.Scans[unsigned(Role::AspenYoung)][0]={1.78753,1.78271,4.99879};
    old.Scans[unsigned(Role::AlderYoung)][0]={.89097,.77872,.97941};
    old.Scans[unsigned(Role::AlderYoung)][1]={1.35825,1.59319,1.02252};
    old.Scans[unsigned(Role::AlderYoung)][2]={.37996,.38006,.41616};
    auto current=old;current.SpatialLayers=true;
    constexpr std::uint64_t seed=0x57494c44574f4f44ull;
    const auto check=[&](unsigned profile,const A::CrownMetrics& metrics)
    {
        const auto sample=[&](double x,double y){
            const bool wet=std::abs(x)<1.2;
            const double gradient=profile==0?.90:profile==1?.44:.055;
            const double noise=.05*std::sin(y*.08+x*.06);
            return A::Site{true,10.,wet?.3:0.,0.,0.,1.,0.,profile==0?.88:profile==1?.61:.28,
                profile==0?.13:profile==1?.53:.91,std::clamp(gradient+noise,0.,1.),profile==0?.78:profile==1?.49:.15,
                profile==0?.12:profile==1?.27:.59,std::abs(x),wet,wet};
        };
        Stats stats;
        std::set<std::uint64_t> ids;std::vector<A::Placement> structural;
        for(int y=-2;y<=1;++y)for(int x=-2;x<=1;++x)
        {
            const auto plan=A::PlanTile(seed,x,y,sample,A::NoExtraClearance{},&metrics);
            assert(plan.Truncated==0&&plan.Items.size()<=A::TileBudget);
            const auto far=A::PlanTile(seed,x,y,sample,A::NoExtraClearance{},&metrics,false,true,true);
            if(metrics.SpatialLayers){
                auto expected=plan.Items;
                std::erase_if(expected,[](const auto&p){return !A::FarLayer(p);});
                assert(far.Items==expected);
                structural.insert(structural.end(),far.Items.begin(),far.Items.end());
            }
            stats.Peak=std::max(stats.Peak,unsigned(plan.Items.size()));
            for(const auto& p:plan.Items){
                assert(ids.insert(p.Id).second&&A::Owns(p,x,y)&&!sample(p.X,p.Y).Wet);
                assert(std::abs(p.Z+p.EmbedM-sample(p.X,p.Y).HeightM)<1.e-8);
                stats.Trees+=unsigned(A::Mature(p.Kind));stats.Fern+=unsigned(p.Kind==Role::Fern);stats.Grass+=unsigned(p.Kind==Role::Grass);stats.Mass+=unsigned(p.Group==A::Assembly::GroundMass);
                if(p.Group==A::Assembly::Midstory){++stats.Middle;
                    if(p.Kind==Role::ShrubMiddle){++stats.Shrub;stats.Variants.insert(p.Variant);assert(p.Scale>=.93&&p.Scale<=1.07&&p.Interaction==A::Contact::Rooted);}
                    else {++stats.Sapling;assert(A::Young(p.Kind)&&p.Interaction==A::Contact::Trunk);}
                    assert(metrics.Scan(p.Kind,p.Variant)&&A::Safe(sample(p.X,p.Y),.57,1.8));
                }
            }
            const auto c=A::MeasureGroundCoverage(x*A::TileM,y*A::TileM,A::TileM,plan.Items,metrics,sample,1.);
            stats.Rooted+=c.RootedFraction();
            const auto litter=WildwoodStudio::GroundLife::Plan(seed,x,y,sample,[](double,double,double){return true;});
            assert(litter.size()<=WildwoodStudio::GroundLife::TileCap);
            stats.Litter+=unsigned(litter.size());
            for(const auto& l:litter)assert(!sample(l.X,l.Y).Wet);
        }
        for(const auto& a:structural)for(const auto& b:structural)if(a.Id<b.Id)assert(!A::PhysicalConflict(a,b));
        stats.Rooted/=16.;
        std::printf("profile %u layered=%d mature=%u mid=%u shrub=%u sapling=%u fern=%u grass=%u mass=%u rooted envelope=%.3f litter=%u peak=%u variants=%zu\n",profile,int(metrics.SpatialLayers),stats.Trees,stats.Middle,stats.Shrub,stats.Sapling,stats.Fern,stats.Grass,stats.Mass,stats.Rooted,stats.Litter,stats.Peak,stats.Variants.size());
        return stats;
    };
    const auto baseline=check(0,old),dense=check(0,current),edge=check(1,current),open=check(2,current);
    assert(dense.Trees>baseline.Trees&&dense.Trees>edge.Trees&&edge.Trees>open.Trees);
    assert(dense.Middle>0&&dense.Shrub>0&&dense.Sapling>0&&dense.Variants.size()>=3&&dense.Middle>open.Middle);
    assert(dense.Mass>baseline.Mass&&dense.Grass>baseline.Grass&&dense.Fern>0&&dense.Rooted>=baseline.Rooted);
    assert(edge.Middle>open.Middle&&dense.Litter>open.Litter);
    WildwoodStudio::TerrainRecipe spec;spec.Seed=seed;spec.HalfExtentM=256.;spec.CellM=4.;spec.ReliefM=84.;spec.MicroReliefM=.42;spec.FineReliefM=.055;
    WildwoodStudio::TerrainField field;assert(field.Build(spec));
    const auto actual=[&](double x,double y){return A::FromTerrain(field.SampleMesh(x,y,1.));};
    unsigned realRegions=0,realMid=0,realTrees=0;
    for(const auto tile:{std::pair{-3,-6},std::pair{-2,-6},std::pair{-4,-5},std::pair{-3,-5},std::pair{2,2},std::pair{5,1},std::pair{-7,4},std::pair{8,-4}}){
        const auto all=A::PlanTile(seed,tile.first,tile.second,actual,A::NoExtraClearance{},&current);
        auto far=A::PlanTile(seed,tile.first,tile.second,actual,A::NoExtraClearance{},&current,false,true,true);
        auto structural=all.Items;std::erase_if(structural,[](const auto&p){return !A::FarLayer(p);});assert(far.Items==structural);
        assert(all.Truncated==0&&all.Items.size()<=A::TileBudget);
        unsigned mid=0;
        for(const auto& p:structural){const auto h=actual(p.X,p.Y);assert(h.Valid&&!h.Channel&&h.WaterDepthM<.05&&std::abs(p.Z+p.EmbedM-h.HeightM)<1.e-8);
            if(p.Group==A::Assembly::Midstory){++mid;assert(!h.Wet&&h.WaterDepthM<=.001);}
            realTrees+=unsigned(A::Mature(p.Kind));}
        realMid+=mid;realRegions+=unsigned(mid>0);
    }
    assert(realTrees>0&&realMid>0&&realRegions>=2);
    std::printf("actual terrain default recipe 8 regions: mature=%u midstory=%u regions with midstory=%u\n",realTrees,realMid,realRegions);
    std::puts("PASS stable spatial ownership, varied physical ecology, actual-source scale, meaningful glades, bounded rooted detail and dry litter");
}
