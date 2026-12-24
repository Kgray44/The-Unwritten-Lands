#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioTerrain.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
#include "ScannedBounds20261224.h"
namespace A=WildwoodStudio::ForestArt;
namespace E=WildwoodStudio::Ecology;
using A::Role;
static A::Site Terrain(double x,double y)
{
    const double h=12.+.20*x+.05*y+.21*std::sin(x*.11)*std::cos(y*.09);
    const double dx=.20+.0231*std::cos(x*.11)*std::cos(y*.09),dy=.05-.0189*std::sin(x*.11)*std::sin(y*.09);
    const double slope=std::hypot(dx,dy),n=std::sqrt(1.+slope*slope);
    const double channel=std::abs(x-1.6*std::sin(y*.05));const bool wet=channel<1.4;
    const double moisture=.47+.33*(.5+.5*std::sin(x*.051+y*.069));
    const double exposure=.20+.55*(.5+.5*std::cos(x*.09-y*.05));
    const double canopy=.66+.30*(.5+.5*std::sin(x*.036-y*.049));
    const double rock=.30+.53*(.5+.5*std::cos(x*.071+y*.055));
    return {true,h,wet?.40:0.,-dx/n,-dy/n,1./n,slope,moisture,exposure,canopy,.45+.45*moisture,rock,channel,wet,wet};
}
int main()
{
    E::CanopyContext open,shelter;open.Add(4.,5.,false);shelter.Add(.5,6.,true);shelter.Add(1.5,5.,false);
    const auto habitat=Terrain(-20.,12.);assert(open.Light()>shelter.Light());assert(shelter.BroadleafShare()>0.);
    assert(E::SuccessionWeight(habitat,open)>E::SuccessionWeight(habitat,shelter));assert(E::DeadfallWeight(habitat,shelter)>E::DeadfallWeight(habitat,open));
    assert(E::FitsAxis(Terrain,habitat,-20.,12.,.12,2.6,.5,.22));
    const auto broken=[](double x,double y){auto h=Terrain(x,y);if(x>-18.5)h.HeightM+=1.;return h;};
    assert(!E::FitsAxis(broken,habitat,-20.,12.,.12,2.6,.5,.22));
    const auto bank=Terrain(-2.,0.);assert(!E::FitsAxis(Terrain,bank,-2.,0.,0.,2.6,.5,.22));
    // Artificially oversubscribed signed tile with unequal local demand:
    // exact quota distribution follows 4m patch shares and top habitat, not ID.
    std::vector<A::Placement> demand;
    for(unsigned b=0;b<16;++b)for(unsigned j=0;j<=b;++j){A::Placement p;p.Id=1000+b*100+j;p.X=-32.+4.*(b%4)+.2;p.Y=16.+4.*(b/4)+.2;p.HabitatPriority=double(j);demand.push_back(p);}
    const auto admitted=A::AdmitGroundMass(5,-2,1,demand,68);assert(admitted.size()==68);
    std::array<unsigned,16> taken{};
    for(const auto& p:admitted)++taken[unsigned((p.Id-1000)/100)];
    for(unsigned b=0;b<16;++b){assert(taken[b]>=(b+1)/2&&taken[b]<=(b+2)/2);for(const auto& p:admitted)if(unsigned((p.Id-1000)/100)==b)assert(p.HabitatPriority>=double(b+1-taken[b]));}
    std::reverse(demand.begin(),demand.end());assert(A::AdmitGroundMass(5,-2,1,demand,68)==admitted);
    assert(A::AdmitGroundMass(5,-2,1,demand,0).empty());
    A::Placement ledge;ledge.Kind=Role::Cliff;ledge.Interaction=A::Contact::Obstacle;ledge.HeelRadiusM=3.;ledge.HalfLengthM=3.;ledge.HalfWidthM=.6;
    A::Placement tree;tree.Kind=Role::Spruce;tree.Interaction=A::Contact::Trunk;tree.HeelRadiusM=.6;
    tree.X=0.;tree.Y=1.5;assert(!A::PhysicalConflict(ledge,tree));tree.Y=.8;assert(A::PhysicalConflict(ledge,tree));
    tree.X=3.3;tree.Y=0.;assert(A::PhysicalConflict(ledge,tree));
    ledge.FootprintYaw=A::Pi*.5;tree.X=1.6;tree.Y=0.;assert(!A::PhysicalConflict(ledge,tree));
    const auto metrics=NativeGroundReadbackFixture();constexpr std::uint64_t seed=0x57494c44574f4f44ull;
    const auto clear=[](const A::Placement&p){if(std::hypot(p.X+20.,p.Y-12.)<=2.+p.HeelRadiusM)return false;
        return !(A::Ecological(p.Group)&&(p.Interaction==A::Contact::Obstacle||p.Interaction==A::Contact::Trunk)&&p.X>-20.-p.HeelRadiusM&&p.X<-8.+p.HeelRadiusM&&std::abs(p.Y-12.)<.80+p.HeelRadiusM);};
    std::map<std::uint64_t,A::Placement> all;unsigned dense=0,advanced=0,macro=0,young=0,oldYoung=0,logs=0,ledges=0,bankRoots=0,rootGrove=0,children=0,peak=0,massRequested=0,budgetRejected=0,saturated=0;
    for(int j=-4;j<=3;++j)for(int i=-4;i<=3;++i){
        const auto base=A::PlanTile(seed,i,j,Terrain,clear,&metrics,true,false),p=A::PlanTile(seed,i,j,Terrain,clear,&metrics,true,true);
        dense+=unsigned(base.Items.size());advanced+=unsigned(p.Items.size());peak=std::max(peak,unsigned(p.Items.size()));
        if(p.Truncated)std::fprintf(stderr,"mandatory overflow tile %d,%d: %u items=%zu mass=%u rejected=%u\n",i,j,p.Truncated,p.Items.size(),p.GroundMassRequested,p.GroundMassBudgetRejected);
        assert(p.Items.size()<=A::TileBudget&&p.Truncated==0);massRequested+=p.GroundMassRequested;budgetRejected+=p.GroundMassBudgetRejected;saturated+=unsigned(p.GroundMassBudgetRejected>0);
        const auto committedMass=std::count_if(p.Items.begin(),p.Items.end(),[](const auto& n){return n.Group==A::Assembly::GroundMass;});
        assert(std::size_t(committedMass)+p.GroundMassBudgetRejected==p.GroundMassRequested);
        for(const auto& old:base.Items){oldYoung+=unsigned(A::Young(old.Kind));if(old.Group==A::Assembly::GroundMass)continue;
            const auto it=std::find_if(p.Items.begin(),p.Items.end(),[&](const auto& n){return n.Id==old.Id;});assert(it!=p.Items.end()&&*it==old);++macro;}
        for(const auto& n:p.Items){assert(all.emplace(n.Id,n).second&&A::Owns(n,i,j)&&clear(n));young+=unsigned(A::Young(n.Kind));
            if(n.Group==A::Assembly::GroundMass)assert(n.Kind!=Role::Moss);
            if(!A::Ecological(n.Group))continue;const auto h=Terrain(n.X,n.Y);assert(!h.Wet&&h.WaterDepthM<=.001&&h.DrainageDistanceM>=1.55);
            assert(std::abs(n.Z+n.EmbedM-h.HeightM)<1.e-8);children+=unsigned(n.ParentId!=0);bankRoots+=unsigned(n.Group==A::Assembly::RiverShelf);rootGrove+=unsigned(n.Group==A::Assembly::TrunkGrove);
            if(!n.ParentId&&n.Kind==Role::Deadwood){++logs;assert(n.TargetLengthM>=4.&&n.TargetLengthM<=5.45);const auto d=metrics.Scan(n.Kind,n.Variant);const double scale=std::min(2.,n.TargetLengthM/std::max({d->WidthM,d->DepthM,d->HeightM}));const double axis=n.Yaw+(d->DepthM>d->WidthM?A::Pi*.5:0.);assert(E::FitsAxis(Terrain,h,n.X,n.Y,axis,.5*std::max(d->WidthM,d->DepthM)*scale,.5*std::min(d->WidthM,d->DepthM)*scale,.22));}
            if(!n.ParentId&&n.Kind==Role::Cliff){++ledges;assert(n.TargetLengthM>=4.8&&n.TargetLengthM<=7.1&&A::FittedLong(n)&&E::FitsAxis(Terrain,h,n.X,n.Y,n.FootprintYaw,n.HalfLengthM,n.HalfWidthM,.30));}
        }
        assert(A::PlanTile(seed,i,j,Terrain,clear,&metrics,true,true).Items==p.Items);
    }
    unsigned interiorChildren=0,orphans=0;
    for(const auto& [id,p]:all){if(p.ParentId&&std::abs(p.X)<40.&&std::abs(p.Y)<40.){++interiorChildren;const auto it=all.find(p.ParentId);if(it==all.end()){++orphans;std::fprintf(stderr,"orphan child %llu parent %llu group %u role %u at %.2f,%.2f\n",static_cast<unsigned long long>(p.Id),static_cast<unsigned long long>(p.ParentId),unsigned(p.Group),unsigned(p.Kind),p.X,p.Y);continue;}
        assert(it->second.AssemblyId==p.AssemblyId&&std::hypot(p.X-it->second.X,p.Y-it->second.Y)<4.6);}
    }
    assert(saturated>0&&budgetRejected>0&&massRequested>budgetRejected);
    std::printf("planned nonblocking mass admission requested=%u budget rejected=%u saturated tiles=%u, no mandatory overflow\n",massRequested,budgetRejected,saturated);
    std::fprintf(stderr,"ecology observed: macro=%u young=%u->%u logs=%u ledges=%u trunk-grove=%u bank=%u children=%u checked interior=%u orphans=%u mass_requested=%u budget_rejected=%u saturated=%u\n",macro,oldYoung,young,logs,ledges,rootGrove,bankRoots,children,interiorChildren,orphans,massRequested,budgetRejected,saturated);
    assert(orphans==0&&interiorChildren>40&&macro>1000&&children>100&&rootGrove>100&&bankRoots>0&&young>oldYoung&&logs>0&&ledges>0);
    std::printf("ecology 64 tiles total %u -> %u, preserved macro=%u peak=%u young=%u -> %u large logs=%u ledges=%u trunk-grove companions=%u bank=%u children=%u interior parent links=%u orphans=%u\n",dense,advanced,macro,peak,oldYoung,young,logs,ledges,rootGrove,bankRoots,children,interiorChildren,orphans);
    WildwoodStudio::TerrainRecipe spec;spec.Seed=seed;spec.HalfExtentM=256.;spec.CellM=4.;spec.ReliefM=84.;spec.MicroReliefM=.42;spec.FineReliefM=.055;
    WildwoodStudio::TerrainField field;assert(field.Build(spec));
    const auto actual=[&](double x,double y){return A::FromTerrain(field.SampleMesh(x,y,1.));};
    unsigned realRegions=0,realEcology=0,realCompanions=0,realMedium=0;
    for(const auto tile:{std::pair{-3,-6},std::pair{-2,-6},std::pair{-4,-5},std::pair{-3,-5},std::pair{2,2},std::pair{5,1},std::pair{-7,4},std::pair{8,-4}}){
        const auto plan=A::PlanTile(seed,tile.first,tile.second,actual,A::NoExtraClearance{},&metrics,true,true);unsigned found=0;
        for(const auto& p:plan.Items)if(A::Ecological(p.Group)){const auto site=actual(p.X,p.Y);++found;
            assert(site.Valid&&!site.Wet&&!site.Channel&&site.WaterDepthM<=.001);assert(std::abs(site.HeightM-p.Z-p.EmbedM)<1.e-8);
            realCompanions+=unsigned(p.ParentId!=0);realMedium+=unsigned(A::Young(p.Kind));}
        assert(plan.Truncated==0);realEcology+=found;realRegions+=unsigned(found>0);
    }
    assert(realRegions>=5&&realEcology>35&&realCompanions>25&&realMedium>0);
    std::printf("actual default terrain recipe (actual c5bb static/mature dimensions, young design fixture): %u/8 regions with ecology, %u items, %u linked child items, %u medium young trees\n",realRegions,realEcology,realCompanions,realMedium);
    std::puts("PASS hierarchical ecology, true parent ownership, fitted deadfall and dry traversal protections");
}
