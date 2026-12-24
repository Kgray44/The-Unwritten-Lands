#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioTerrain.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
namespace A=WildwoodStudio::ForestArt;
namespace E=WildwoodStudio::Ecology;
using A::Role;
static A::Site Terrain(double x,double y,bool rocky)
{
    const double gx=rocky?.38+.009*std::cos(x*.17):.035;
    const double gy=rocky?.12-.010*std::sin(y*.16):.015;
    const double h=rocky?12.+.38*x+.12*y+.053*std::sin(x*.17)+.0625*std::cos(y*.16):12.+.035*x+.015*y;
    const double slope=std::hypot(gx,gy),n=std::sqrt(1.+slope*slope),drain=std::abs(x-2.);
    const bool wet=drain<1.2;
    return {true,h,wet?.4:0.,-gx/n,-gy/n,1./n,slope,rocky?.74:.56,rocky?.77:.35,rocky?.22:.84,rocky?.35:.60,rocky?.94:.12,drain,wet,wet};
}
struct Stats{unsigned Root=0,Sat=0,Cliff=0,Moss=0,Stone=0,Chips=0,Peak=0,Requested=0,Rejected=0,Dense=0;std::set<unsigned> Variants;};
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    auto m=NativeGroundReadbackFixture();PopulateCC0ActualBounds(m);m.SpatialLayers=true;m.GeologicalLayers=true;
    m.Scans[unsigned(Role::AspenYoung)][0]={1.78753,1.78271,4.99879};
    m.Scans[unsigned(Role::SpruceYoung)][0]={3.21357,3.74560,7.70675};
    m.Scans[unsigned(Role::AlderYoung)][0]={.89097,.77872,.97941};
    m.Scans[unsigned(Role::AlderYoung)][1]={1.35825,1.59319,1.02252};
    m.Scans[unsigned(Role::AlderYoung)][2]={.37996,.38006,.41616};
    const auto rocky=[](double x,double y){return Terrain(x,y,true);};
    const auto flat=[](double x,double y){return Terrain(x,y,false);};
    const auto source=*m.Scan(Role::Cliff,0);
    const auto center=rocky(-20.,8.);
    const auto fit=E::FitEmbeddedRock(rocky,center,-20.,8.,1.5,source,.4);
    assert(fit.Valid&&fit.EmbedM>0.&&fit.ExposedM>0.&&fit.HalfLengthM>fit.HalfWidthM);
    const auto hollow=[&](double x,double y){auto h=rocky(x,y);if(std::hypot(x+20.,y-8.)>.6)h.HeightM-=2.;return h;};
    assert(!E::FitEmbeddedRock(hollow,center,-20.,8.,1.5,source,.4).Valid);
    const auto soaked=[&](double x,double y){auto h=rocky(x,y);if(std::hypot(x+20.,y-8.)>.6){h.Wet=true;h.WaterDepthM=.02;}return h;};
    assert(!E::FitEmbeddedRock(soaked,center,-20.,8.,1.5,source,.4).Valid);
    const auto steep=[](double x,double y){const double g=.86,f=.08,n=std::sqrt(1.+g*g+f*f);
        return A::Site{true,20.+g*x+f*y,0.,-g/n,-f/n,1./n,std::hypot(g,f),.45,.80,.15,.20,.88,20.,false,false};};
    const auto steepCenter=steep(-20.,8.);
    assert(!E::FitEmbeddedRock(steep,steepCenter,-20.,8.,1.5,source,.24).Valid);
    const auto steepFit=E::FitEmbeddedRock(steep,steepCenter,-20.,8.,1.5,source,.24,.22,.70,2.,.70,.68);
    assert(steepFit.Valid&&steepFit.EmbedM>0.);
    const auto steepHollow=[&](double x,double y){auto h=steep(x,y);if(std::hypot(x+20.,y-8.)>.6)h.HeightM-=2.;return h;};
    assert(!E::FitEmbeddedRock(steepHollow,steepCenter,-20.,8.,1.5,source,.24,.22,.70,2.,.70,.68).Valid);
    constexpr std::uint64_t seed=0x57494c44574f4f44ull;
    const auto check=[&](bool isRock)
    {
        const auto sample=[&](double x,double y){return Terrain(x,y,isRock);};
        Stats stats;std::map<std::uint64_t,A::Placement> structural;
        std::vector<A::Placement> chips;
        for(int y=-2;y<=1;++y)for(int x=-2;x<=1;++x)
        {
            const auto plan=A::PlanTile(seed,x,y,sample,A::NoExtraClearance{},&m);
            const auto far=A::PlanTile(seed,x,y,sample,A::NoExtraClearance{},&m,false,true,true);
            auto expected=plan.Items;std::erase_if(expected,[](const auto& p){return !A::FarLayer(p);});assert(far.Items==expected);
            assert(plan.Truncated==0&&plan.Items.size()<=A::TileBudget);
            stats.Peak=std::max(stats.Peak,unsigned(plan.Items.size()));stats.Requested+=plan.ScreeRequested;stats.Rejected+=plan.ScreeBudgetRejected;
            unsigned tileChip=0;
            for(const auto& p:plan.Items){
                const auto h=sample(p.X,p.Y);
                assert(A::Owns(p,x,y)&&h.Valid&&!h.Channel&&std::abs(p.Z+p.EmbedM-h.HeightM)<1.e-8);
                if(A::FarLayer(p))assert(structural.emplace(p.Id,p).second);
                if(p.Group==A::Assembly::GroundMass)++stats.Dense;
                if(p.Group!=A::Assembly::Bedrock&&p.Group!=A::Assembly::Scree)continue;
                assert(A::GeologicalRock(p.Kind)&&!h.Wet&&h.WaterDepthM<=.001);
                const auto* d=m.Scan(p.Kind,p.Variant);assert(d);
                const double scale=std::min(2.,p.TargetLengthM/std::max({d->WidthM,d->DepthM,d->HeightM}));
                const bool chip=p.Group==A::Assembly::Scree;
                const auto seat=E::FitEmbeddedRock(sample,h,p.X,p.Y,p.Yaw,*d,scale,chip?.47:p.ParentId?.28:p.Geology==A::GeologyBand::Shoulder?.32:.22,chip?.85:p.ParentId?.75:p.Geology==A::GeologyBand::Shoulder?.76:.70,chip?1.55:p.ParentId?1.8:2.,p.Geology==A::GeologyBand::SteepOutcrop?.70:.78,p.Geology==A::GeologyBand::SteepOutcrop?.68:.76);
                assert(seat.Valid&&std::abs(seat.EmbedM-p.EmbedM)<1.e-8);
                if(chip){assert(p.Interaction==A::Contact::None&&seat.ExposedM<=.12);++tileChip;++stats.Chips;chips.push_back(p);}
                else {assert(p.Interaction==A::Contact::Obstacle&&A::FittedLong(p));stats.Root+=unsigned(!p.ParentId);stats.Sat+=unsigned(p.ParentId!=0);stats.Cliff+=unsigned(p.Kind==Role::Cliff);stats.Moss+=unsigned(p.Kind==Role::Moss);stats.Stone+=unsigned(p.Kind==Role::Stone);if(p.Kind==Role::Moss)stats.Variants.insert(p.Variant);}
            }
            assert(tileChip<=24&&tileChip+plan.ScreeBudgetRejected==plan.ScreeRequested);
        }
        for(const auto& [i,a]:structural)for(const auto& [j,b]:structural)if(i<j)assert(!A::PhysicalConflict(a,b));
        unsigned checked=0;
        for(const auto& [i,a]:structural){(void)i;if(a.Group==A::Assembly::Bedrock&&a.ParentId&&std::abs(a.X)<20.&&std::abs(a.Y)<20.){const auto parent=structural.find(a.ParentId);assert(parent!=structural.end()&&parent->second.AssemblyId==a.AssemblyId);++checked;}}
        for(const auto& a:chips){if(std::abs(a.X)<20.&&std::abs(a.Y)<20.){const auto parent=structural.find(a.ParentId);assert(parent!=structural.end()&&parent->second.AssemblyId==a.AssemblyId);++checked;}for(const auto& [id,b]:structural){(void)id;assert(!A::PhysicalConflict(a,b));}}
        std::printf("rocky=%d parents=%u satellites=%u cliff=%u moss=%u stone=%u variants=%zu embedded_chips=%u asked=%u rejected=%u near_mass=%u peak=%u parent_links=%u\n",int(isRock),stats.Root,stats.Sat,stats.Cliff,stats.Moss,stats.Stone,stats.Variants.size(),stats.Chips,stats.Requested,stats.Rejected,stats.Dense,stats.Peak,checked);
        return stats;
    };
    const auto rich=check(true),clear=check(false);
    assert(rich.Root>8&&rich.Sat>0&&rich.Cliff>0&&rich.Moss>0&&rich.Variants.size()>=3&&rich.Chips>0);
    assert(clear.Root==0&&clear.Sat==0&&clear.Chips==0&&clear.Dense>0);
    WildwoodStudio::TerrainRecipe spec;spec.Seed=seed;spec.HalfExtentM=256.;spec.CellM=4.;spec.ReliefM=84.;spec.MicroReliefM=.42;spec.FineReliefM=.055;
    WildwoodStudio::TerrainField field;assert(field.Build(spec));
    const auto actual=[&](double x,double y){return A::FromTerrain(field.SampleMesh(x,y,1.));};
    unsigned actualRock=0,actualTiles=0,actualShoulder=0,actualOutcrop=0,actualSampled=0,actualHabitat=0,actualRoll=0,actualFit=0,actualClear=0;
    for(const auto tile:{std::pair{-3,-6},std::pair{-2,-6},std::pair{-4,-5},std::pair{-3,-5},std::pair{2,2},std::pair{5,1},std::pair{-7,4},std::pair{8,-4},std::pair{-9,-8},std::pair{10,7},std::pair{-10,6},std::pair{10,-9}})
    {
        const auto far=A::PlanTile(seed,tile.first,tile.second,actual,A::NoExtraClearance{},&m,false,true,true);
        actualSampled+=far.GeologySampled;actualHabitat+=far.GeologyHabitat;actualRoll+=far.GeologyRollRejected;actualFit+=far.GeologyFitRejected;actualClear+=far.GeologyClearanceRejected;
        double maxRock=0.,maxSlope=0.,maxExposure=0.;
        for(int y=0;y<16;y+=2)for(int x=0;x<16;x+=2){const auto q=actual(tile.first*16.+x+.5,tile.second*16.+y+.5);if(q.Valid&&!q.Wet){maxRock=std::max(maxRock,q.RockPotential);maxSlope=std::max(maxSlope,q.Slope);maxExposure=std::max(maxExposure,q.Exposure);}}
        unsigned count=0;
        for(const auto& p:far.Items)if(p.Group==A::Assembly::Bedrock){
            const auto h=actual(p.X,p.Y);assert(h.Valid&&!h.Wet&&h.WaterDepthM<=.001);
            ++count;actualShoulder+=unsigned(p.Geology==A::GeologyBand::Shoulder);actualOutcrop+=unsigned(p.Geology==A::GeologyBand::Outcrop||p.Geology==A::GeologyBand::SteepOutcrop);
        }
        actualRock+=count;actualTiles+=unsigned(count>0);
        std::printf("actual tile%d,%d max_rock=%.3f max_slope=%.3f max_exposure=%.3f nominated=%u habitat=%u roll_reject=%u fit_reject=%u clearance_reject=%u admitted=%u\n",tile.first,tile.second,maxRock,maxSlope,maxExposure,far.GeologySampled,far.GeologyHabitat,far.GeologyRollRejected,far.GeologyFitRejected,far.GeologyClearanceRejected,count);
    }
    std::printf("actual default terrain12 tiles structural bedrock=%u distinct tiles=%u shoulder=%u outcrop=%u samples=%u habitat=%u roll=%u fit=%u clearance=%u\n",actualRock,actualTiles,actualShoulder,actualOutcrop,actualSampled,actualHabitat,actualRoll,actualFit,actualClear);
    assert(actualRock>0&&actualTiles>0);
    std::puts("PASS measured geological scan clusters, fitted support, wet/hollow rejection, distinct clearings, stable disjoint residency and collision envelope");
}
