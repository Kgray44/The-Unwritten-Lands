#include "../../Source/UnwrittenLands/WildwoodStudio/StudioArrivalPlan.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioTerrain.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include <cassert>
#include <iostream>
int main(){
    using namespace WildwoodStudio;
    TerrainField field;TerrainRecipe r;r.HalfExtentM=256.;r.CellM=4.;r.ReliefM=84.;r.MicroReliefM=.42;r.FineReliefM=.055;
    assert(field.Build(r));AdaptiveMesh mesh;AdaptivePlan plan;assert(BuildStudioAdaptive(field,mesh,plan));
    const auto sample=[&](double x,double y){
        const auto q=mesh.Query(x,y);ForestArt::Site s;if(!q.Valid)return s;
        s.Valid=true;s.HeightM=q.HeightM;s.WaterDepthM=q.DepthM;s.NormalX=q.NX;s.NormalY=q.NY;s.NormalZ=q.NZ;s.Slope=std::hypot(q.NX,q.NY)/q.NZ;
        s.Moisture=q.Moisture;s.Exposure=q.Exposure;s.CanopyPotential=q.Canopy;s.FernPotential=q.Fern;s.RockPotential=q.Rock;s.DrainageDistanceM=q.DrainageM;s.Channel=q.Channel;s.Wet=q.Wet;return s;
    };
    ForestArt::CrownMetrics crowns{{10.050,10.137,7.001},{5.304,3.927,2.764}}; // actual prior native measured source extents
    const auto a=RankStudioArrival(r.Seed,sample,crowns);assert(a.Valid&&a.Scenic);
    assert(a.MatureNear>=5&&a.MatureAhead>=5&&a.RootedAhead>=6&&a.SpeciesAhead==2);
    const auto q=sample(a.X,a.Y);assert(q.Valid&&!q.Wet&&q.NormalZ>=.92&&q.DrainageDistanceM>=5.);
    const auto b=RankStudioArrival(r.Seed,sample,crowns);assert(a.X==b.X&&a.Y==b.Y&&a.YawDegrees==b.YawDegrees&&a.Score==b.Score);
    std::cout<<"STUDIO_ARRIVAL_PORTABLE planned_only x="<<a.X<<" y="<<a.Y<<" yaw="<<a.YawDegrees<<" near="<<a.MatureNear<<" ahead="<<a.MatureAhead<<" rooted="<<a.RootedAhead<<" species="<<a.SpeciesAhead<<'\n';
}
