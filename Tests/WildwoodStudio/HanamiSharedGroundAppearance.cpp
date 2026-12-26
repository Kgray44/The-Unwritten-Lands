#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiSharedGroundAppearance.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include <cassert>
#include <cstdio>
namespace W=WildwoodStudio;namespace H=Unwritten::Hanami;namespace S=W::HanamiSharedGroundAppearance;
int main()
{
    const S::Site open{true,true,.7,.1,.96,.15,5.,.1,.75,.1},shade{true,true,.7,.1,.96,.15,5.,.9,.1,.85};
    S::Grid grid;assert(grid.Build([&](double x,double){return x>=0.?open:shade;}));
    assert(!grid.Build([&](double,double){return open;}));
    const auto a=grid.Read(4.,0.,open),b=grid.Read(-4.,0.,shade);
    assert(a&&b&&a->Meadow>.7&&b->Woodland>.8&&b->Meadow==0.);
    const auto ot=S::ActualTransfer(*a,.8,1.),st=S::ActualTransfer(*b,.8,1.);
    assert(ot&&st&&S::SupplementalGrassOpportunity(.8,*ot,true)>S::SupplementalGrassOpportunity(.8,*st,true));
    assert(S::SupplementalGrassOpportunity(.8,*ot,false)==0.);
    auto wet=open;wet.Dry=false;const auto w=grid.Read(4.,0.,wet);assert(w&&w->Meadow==0.&&w->Woodland==0.);
    auto rock=open;rock.Rock=.95;const auto r=grid.Read(4.,0.,rock);assert(r&&r->Meadow==0.&&r->Woodland==0.);
    assert(!grid.Read(257.,0.,open));const auto uv=S::SourceGrassUV(-1.4,2.8);assert(uv.X==-1.&&uv.Y==2.);
    const S::RGB leaf{.2,.4,.1},base{.5,.3,.2};
    assert(S::RootAlbedo(leaf,base,*ot,1.,false)==leaf&&S::RootAlbedo(leaf,base,*ot,0.,true)==leaf&&S::RootAlbedo(leaf,std::nullopt,*ot,1.,true)==leaf);
    const auto color=S::RootAlbedo(leaf,base,*ot,1.,true);
    assert(color.R>leaf.R&&color.R<base.R&&color.G<leaf.G&&color.G>base.G&&color.B>leaf.B&&color.B<base.B);
    for(const auto seed:{UINT64_C(0x48414e414d493031),UINT64_C(0x48414e414d493032)}){
        W::TerrainRecipe t;t.Seed=seed;t.Version=W::RosewaterTerrainVersion;t.HalfExtentM=256.;t.ReliefM=84.;t.MicroReliefM=.42;t.FineReliefM=.055;
        W::TerrainField original;assert(original.Build(t));const auto& layout=original.GetRosewaterLayout();
        const auto source=[&](double x,double y){return original.SampleMesh(x,y,1.);};const auto walk=W::Rosewater::FindWalk(layout,source);assert(walk.Found&&walk.MeadowFound);
        const auto pt=[](const W::Rosewater::Point& p){return H::Point{p.X,p.Y,p.Z};};H::RegionAnchors anchors;
        anchors.First={pt(walk.Approach),pt(walk.Grove),pt(walk.Bank),pt(walk.WetReach),pt(walk.Meadow),true,true,false,false,false};anchors.IslandCrown=pt(layout.IslandCrown);anchors.Ridge=pt(layout.Ridge);
        anchors.ActualIslandDry=H::Dry(source(anchors.IslandCrown.X,anchors.IslandCrown.Y));anchors.ActualRidgeDry=H::Dry(source(anchors.Ridge.X,anchors.Ridge.Y));
        const auto outlet=layout.Local(layout.OutletSill.X,layout.OutletSill.Y);
        for(double d:{6.,-6.,9.,-9.,12.,-12.}){const auto p=layout.World(outlet.X+d,outlet.Y);const auto q=source(p.X,p.Y);if(H::Dry(q)){anchors.OutletBank={p.X,p.Y,q.HeightM};anchors.ActualOutletDry=true;break;}}
        const auto recipe=H::AuthorRosewaterInteriorCohorts(t,anchors,layout,source);assert(recipe&&recipe->Name=="rosewater-hollow-v7");W::BiomePopulation::Frozen mapped;assert(mapped.Begin(*recipe,t,H::YoshinoLineage,true));
        auto valleyT=t;valleyT.ContinuousDryValley=true;W::TerrainField valley;assert(valley.Build(valleyT));
        W::AdaptiveMesh mesh;W::AdaptivePlan plan;W::PhysicalGroundRelief::Stats macro;W::ForestHummocks::Stats hummocks;
        assert(W::BuildStudioAdaptive(valley,mesh,plan,W::StudioAdaptiveTriangleBudget,&macro,nullptr,nullptr,&hummocks,&original));
        const auto physical=[&](double x,double y){W::TerrainSample p;const auto q=mesh.Query(x,y);if(!q.Valid)return p;
            p.Valid=true;p.HeightM=q.HeightM;p.WaterSurfaceM=q.WaterM;p.WaterDepthM=q.DepthM;p.Wet=q.Wet;p.Channel=q.Channel;p.NormalX=q.NX;p.NormalY=q.NY;p.NormalZ=q.NZ;p.Slope=std::hypot(q.NX,q.NY)/q.NZ;p.Moisture=q.Moisture;p.Exposure=q.Exposure;p.CanopyPotential=q.Canopy;p.FernPotential=q.Fern;p.RockPotential=q.Rock;p.DrainageDistanceM=q.DrainageM;return p;};
        const auto classify=[&](double x,double y){const auto p=physical(x,y);const auto n=mapped.Sample(valley,x,y,p,true);
            const bool dry=p.Valid&&!p.Wet&&!p.Channel&&p.WaterDepthM<=.001;const bool aware=n.Valid&&n.Biome.Active;
            return S::Site{dry,aware,p.Moisture,p.RockPotential,p.NormalZ,p.Slope,p.DrainageDistanceM,aware?n.CanopyPotential:p.CanopyPotential,aware?n.Biome.Grass:0.,aware?n.Biome.Litter:0.};};
        S::Grid actual;assert(actual.Build(classify));unsigned dry=0,water=0,meadow=0,woodland=0;
        for(int y=-248;y<=248;y+=8)for(int x=-248;x<=248;x+=8){
            const auto site=classify(x,y);const auto roles=actual.Read(x,y,site);assert(roles);
            const auto direct=W::HanamiTerrainSubstrate::Evaluate(site);assert(direct.Valid);
            if(S::PhysicalSurfaceVeto(site)){++water;assert(roles->Meadow==0.&&roles->Woodland==0.);}
            else {++dry;assert(roles->Meadow==direct.Meadow&&roles->Woodland==direct.Woodland);meadow+=unsigned(roles->Meadow>.2);woodland+=unsigned(roles->Woodland>.2);}
            const auto ground=S::ActualTransfer(*roles,.5,1.);assert(ground&&ground->Meadow+ground->Woodland<=1.);
            // Terrain and grass receive the same role from one exact object.
            const auto grass=S::SupplementalGrassOpportunity(.7,*ground,site.Dry&&site.Mapped&&site.Slope<=.44);
            assert(grass>=0.&&grass<=ground->Meadow&&(!site.Dry?grass==0.:true));
        }
        std::fprintf(stderr,"HANAMI_SHARED_GROUND_SOURCE seed=%llu dry=%u veto=%u meadow=%u woodland=%u geometry=0 optical=0\n",static_cast<unsigned long long>(seed),dry,water,meadow,woodland);
        assert(dry>100&&water>0&&meadow>0&&woodland>0);
    }
}
