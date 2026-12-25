#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterClearFilmSightline.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include <cassert>
#include <iostream>
#include <string_view>
using namespace WildwoodStudio;
int main(int argc,char** argv)
{
    using namespace ClearFilmSightline;
    // Synthetic sloping bank identifies geometry without a shader or native claim.
    auto Q=[](double x,double){return Sample{true,x<0.?-.2*x:-.15,0.,1.};};
    const auto A=Check(P{-1.,0.,0.},P{.7,0.,0.},Q);
    assert(A.Found&&A.IncidentCos>.66&&A.BedDepth>.14&&A.BedDepth<.16&&A.ApproxWaterPath>=A.BedDepth);
    assert(!Check(P{.1,0.,0.},P{.7,0.,0.},Q).Found);
    assert(!Check(P{-1.,0.,0.},P{-2.,0.,0.},Q).Found);
    auto Ridge=[&](double x,double y){auto S=Q(x,y);if(x>-.6&&x<-.3)S.Ground=3.;return S;};
    assert(!Check(P{-1.,0.,0.},P{.7,0.,0.},Ridge).Found);
    if(argc==2&&std::string_view(argv[1])=="--rosewater-source"){
        TerrainRecipe Spec;Spec.Version=RosewaterTerrainVersion;Spec.Seed=0x48414e414d493031ull;Spec.HalfExtentM=256.;Spec.CellM=4.;Spec.ReliefM=84.;Spec.MicroReliefM=.42;Spec.FineReliefM=.055;
        TerrainField Field;AdaptiveMesh Mesh;AdaptivePlan Plan;
        assert(Field.Build(Spec)&&BuildStudioAdaptive(Field,Mesh,Plan));
        auto At=[&](double X,double Y){auto R=Mesh.Query(X,Y);return Sample{R.Valid,R.HeightM,R.WaterM,R.NZ};};
        const auto& L=Field.GetRosewaterLayout();const auto C=Find({L.Bank.X,L.Bank.Y,L.Bank.Z},{L.LakeCenter.X,L.LakeCenter.Y,L.LakeCenter.Z},At);
        const auto Print=[](const char* Name,const View& V){std::cout<<Name<<" found="<<V.Found<<" seat="<<V.Seat.X<<','<<V.Seat.Y<<','<<V.Seat.Z<<" surface="<<V.Surface.X<<','<<V.Surface.Y<<','<<V.Surface.Z<<" bed="<<V.Bed.X<<','<<V.Bed.Y<<','<<V.Bed.Z<<" incident_cos="<<V.IncidentCos<<" depth="<<V.BedDepth<<" path="<<V.ApproxWaterPath<<'\n';};
        Print("shallow_normal",C.ShallowNormal);Print("shallow_grazing",C.ShallowGrazing);Print("deep_grazing",C.DeepGrazing);
        if(!C.Complete())return 2; // Honest geometry hold, not fabricate.
    }
    return 0;
}
