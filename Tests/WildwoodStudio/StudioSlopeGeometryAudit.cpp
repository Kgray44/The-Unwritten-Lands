#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioSlopeGeometryAudit.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio;
int main(){
    // Exact synthetic witness: 1m lattice, one 0.24m dry raised vertex at
    // steep-but-walkable plane. Detect newly unwalkable faces, even when the
    // resulting smoothed vertex normal might still seem safe.
    const auto plan=MakeAdaptivePlan(4,std::vector<AdaptiveIntent>(16),32);
    AdaptiveMesh base,raised;const auto height=[](double x,double,AdaptiveVertex& v){v.HeightM=float(20.+.80*x);v.WaterM=0.;v.DrainageM=20.;return true;};
    assert(base.Build(plan,height)&&raised.Build(plan,height));
    assert(raised.ApplyDryRockRelief([&](const AdaptiveVertex& v){return v.X8==16&&v.Y8==16?.24:0.;}));
    const auto q=AuditPhysicalSlope(base,raised,.75);
    assert(q.Valid&&q.ChangedFaces>0&&q.NewlyUnwalkable>0&&q.ProtectedChangedFaces==0&&q.MaximumRaiseM>.239&&q.MaximumFaceGradeChange>=.239);
    const auto identity=AuditPhysicalSlope(base,base,.75);assert(identity.Valid&&identity.NewlyUnwalkable==0&&identity.ChangedFaces==0);
    assert(!AuditPhysicalSlope(base,raised,0.).Valid);
    // Exact full 512x512 actual procedural physical revision. Report by two
    // stated diagnostic slope thresholds, NOT a claimed actual player owner
    // threshold. Native evidence must supply Movement.GetWalkableFloorZ().
    TerrainRecipe R;R.HalfExtentM=256.;R.CellM=4.;R.ReliefM=84.;R.FineReliefM=.055;
    TerrainField f0,f1;assert(f0.Build(R));R.Version=RockShelfTerrainVersion;assert(f1.Build(R));
    AdaptiveMesh a,b;AdaptivePlan pa,pb;assert(BuildStudioAdaptive(f0,a,pa)&&BuildStudioAdaptive(f1,b,pb));
    for(const double floorZ:{.71,.83}){
        const auto t=AuditPhysicalSlope(a,b,floorZ);
        assert(t.Valid&&t.ChangedFaces>0&&t.ProtectedChangedFaces==0&&t.MaximumRaiseM>.01&&t.MaximumRaiseM<=.24001&&t.MaximumDropM==0.);
        std::printf("PHYSICAL_SLOPE_AUDIT floorZ=%.3f faces=%zu changed=%zu protected_changed=%zu new_unwalkable=%zu new_walkable=%zu max_raise_m=%.6f max_face_gradient_delta=%.6f max_edge_gradient_delta=%.6f max_normal_delta_deg=%.6f worst_face=%zu first_new_unwalkable=%zu\n",floorZ,t.Faces,t.ChangedFaces,t.ProtectedChangedFaces,t.NewlyUnwalkable,t.NewlyWalkable,t.MaximumRaiseM,t.MaximumFaceGradeChange,t.MaximumEdgeGradeChange,t.MaximumNormalDeltaDegrees,t.WorstFace,t.FirstNewlyUnwalkable);
    }
    // A full-domain threshold crossing is an explicit review finding rather
    // than a silently ignored acceptance. This fixture does not qualify the
    // speculative revision for gameplay or change any physical terrain.
}
