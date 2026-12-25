#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <cstdio>
namespace A=WildwoodStudio::ForestArt;namespace E=WildwoodStudio::Ecology;
int main(){
    assert(E::GrassSwardTarget(1,256.,.15)==64&&E::GrassSwardTarget(2,256.,.15)==256&&E::GrassSwardTarget(2,10.,.15)==28);
    using namespace WildwoodStudio;
    auto Base=NativeGroundReadbackFixture();PopulateCC0ActualBounds(Base);Base.SpatialLayers=true;Base.GeologicalLayers=true;Base.CanopyGroundResponse=true;
    Base.Scans[unsigned(A::Role::AspenYoung)][0]={1.78753,1.78271,4.99879};Base.Scans[unsigned(A::Role::SpruceYoung)][0]={3.21357,3.74560,7.70675};
    Base.Scans[unsigned(A::Role::AlderYoung)][0]={.89097,.77872,.97941};Base.Scans[unsigned(A::Role::AlderYoung)][1]={1.35825,1.59319,1.02252};Base.Scans[unsigned(A::Role::AlderYoung)][2]={.37996,.38006,.41616};
    auto Pilot=Base,Lush=Base;Pilot.GrassSwardTier=1;Lush.GrassSwardTier=2;
    TerrainRecipe Recipe;Recipe.HalfExtentM=256.;Recipe.CellM=4.;Recipe.ReliefM=84.;Recipe.FineReliefM=.055;TerrainField Field;assert(Field.Build(Recipe,true,true));AdaptiveMesh Mesh;AdaptivePlan Adaptive;assert(BuildStudioAdaptive(Field,Mesh,Adaptive));
    const auto Sample=[&](double X,double Y){const auto Q=Mesh.Query(X,Y);if(!Q.Valid||std::abs(X)>=256.||std::abs(Y)>=256.)return A::Site{};return A::Site{true,Q.HeightM,Q.DepthM,Q.NX,Q.NY,Q.NZ,std::hypot(Q.NX,Q.NY)/Q.NZ,Q.Moisture,Q.Exposure,Q.Canopy,Q.Fern,Q.Rock,Q.DrainageM,Q.Channel,Q.Wet};};
    constexpr auto Seed=UINT64_C(0x57494c44574f4f44);unsigned PilotTotal=0,LushTotal=0;double EligibleArea=0.,Envelope=0.;
    for(const auto& K:{std::pair{-4,-7},std::pair{-3,-7},std::pair{-4,-6},std::pair{-5,-7},std::pair{-4,-8},std::pair{-9,-12},std::pair{0,11},std::pair{-1,11},std::pair{1,11},std::pair{0,10},std::pair{0,12},std::pair{-12,10}}){
        const auto A0=A::PlanTile(Seed,K.first,K.second,Sample,A::NoExtraClearance{},&Base),A1=A::PlanTile(Seed,K.first,K.second,Sample,A::NoExtraClearance{},&Pilot),A2=A::PlanTile(Seed,K.first,K.second,Sample,A::NoExtraClearance{},&Lush);
        const auto Ordinary=[](const auto& P){auto V=P.Items;std::erase_if(V,[](const auto& Item){return Item.Group==A::Assembly::GrassSward;});return V;};
        assert(Ordinary(A2)==A0.Items&&Ordinary(A1)==A0.Items&&A1.GrassSwardAccepted<=64&&A2.GrassSwardAccepted<=256&&A1.GrassSwardAccepted<=A2.GrassSwardAccepted&&A2.Items.size()<=576);
        for(const auto& P:A1.Items)assert(std::find(A2.Items.begin(),A2.Items.end(),P)!=A2.Items.end());
        for(const auto& P:A2.Items)if(P.Group==A::Assembly::GrassSward){assert(P.Kind==A::Role::Grass&&P.Variant<3&&P.Scale<=1.65&&P.Interaction==A::Contact::Rooted&&P.GroundCanopyLight<0.&&P.GrassSwardLight>=.62&&A::Owns(P,K.first,K.second));assert(std::any_of(A0.Items.begin(),A0.Items.end(),[&](const auto& Q){return Q.Id==P.ParentId&&Q.Kind==A::Role::Grass;}));}
        const auto Far0=A::PlanTile(Seed,K.first,K.second,Sample,A::NoExtraClearance{},&Base,true,true,true),Far2=A::PlanTile(Seed,K.first,K.second,Sample,A::NoExtraClearance{},&Lush,true,true,true);assert(Far0.Items==Far2.Items);
        PilotTotal+=A1.GrassSwardAccepted;LushTotal+=A2.GrassSwardAccepted;EligibleArea+=A2.GrassSwardAreaM2;Envelope+=A2.GrassSwardEnvelopeM2;
        std::printf("tile=%d,%d eligible_m2=%.2f pilot=%u lush=%u area_sum=%.3f\n",K.first,K.second,A2.GrassSwardAreaM2,A1.GrassSwardAccepted,A2.GrassSwardAccepted,A2.GrassSwardEnvelopeM2);
    }
    assert(PilotTotal>0&&LushTotal>PilotTotal&&Envelope>0.&&EligibleArea>0.);std::printf("eligible_m2=%.2f pilot=%u lush=%u ellipse_sum_m2=%.2f optical_claim=0\n",EligibleArea,PilotTotal,LushTotal,Envelope);
}