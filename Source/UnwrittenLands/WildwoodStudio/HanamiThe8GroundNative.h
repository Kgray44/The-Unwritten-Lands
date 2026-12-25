#pragma once
#include "HanamiThe8PopulationAdmission.h"
#include "ForestArtNative.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace WildwoodStudio::HanamiThe8Ground
{
// Actual native owner adapter; no second tile population or weather owner.
// Only called by a private Hanami-qualified caller after canonical grass
// placement. The future renderer consumes these exact same IDs atomically;
// this function does not alter component, mesh, transform or save state.
template<class Sample,class Patch,class ChildSeat>
std::vector<PlantChoice> PlanActuallySeated(const ForestArt::TilePlan& Plan,
    const ForestArt::FNativeTile& Native,UPrimitiveComponent& Surface,
    const VerifiedEvidence& Evidence,const Sample& Query,const Patch& CoherentPatch,const ChildSeat& SeatChild)
{
    const auto Admission=BindVerified(Evidence);
    if(!Admission.NamedHanamiSpring||!Admission.ReceiptIdentity||!Admission.ActualMaterialAndMotion)return {};
    std::vector<ExistingVisual> Current;
    TMap<uint64,Habitat> Local;
    for(const auto& Actual:Native.SeatedItems)
    {
        if(Actual.Kind!=ForestArt::Role::Grass||!Actual.Id)continue;
        const auto Item=std::find_if(Plan.Items.begin(),Plan.Items.end(),[&](const auto& P){return P.Id==Actual.Id;});
        if(Item==Plan.Items.end()||Item->Kind!=ForestArt::Role::Grass||
           Item->Interaction!=ForestArt::Contact::Rooted||Item->OriginalVisualRole!=ForestArt::Role::Count)continue;
        auto* Batch=Cast<UInstancedStaticMeshComponent>(Actual.Component.Get());
        if(!Batch||!Batch->IsRegistered()||Batch->IsQueryCollisionEnabled()||
           !Batch->ComponentHasTag(TEXT("GroundContactRooted"))||!Batch->bEvaluateWorldPositionOffset||
           !Batch->GetStaticMesh()||Actual.StaticIndex==INDEX_NONE)continue;
        FTransform Pose;
        if(!Batch->GetInstanceTransform(Actual.StaticIndex,Pose,true)||
           !Pose.GetScale3D().Equals(FVector(Item->Scale),.0001))continue;
        ForestArt::FSeatProof Read;
        if(!ForestArt::ReadNearestSeat(Native,Surface,Actual.InitialHeelWorld,ForestArt::Role::Grass,Read,2.)||
           Read.Id!=Actual.Id||!Read.NativeInstance||!Read.SurfaceReadback||!Read.Seated||Read.MeshQueryCollision||
           !Read.RootedContact||!Read.WPOEnabled||Read.SeatErrorCm>2.)continue;
        const auto H=Query(Item->X,Item->Y);
        if(!H.Biome.Active||H.Biome.HanamiFloor<=0.)continue;
        const auto Box=Batch->GetStaticMesh()->GetBoundingBox();const auto B=Box.GetSize()*.01;
        if(!FMath::IsFinite(B.X+B.Y+B.Z)||FMath::Min3(B.X,B.Y,B.Z)<=0.)continue;
        const FVector Heel=Actual.SourceHeel;
        const double HalfX=FMath::Max(0.,FMath::Min(Heel.X-Box.Min.X,Box.Max.X-Heel.X)*Item->Scale*.01);
        const double HalfY=FMath::Max(0.,FMath::Min(Heel.Y-Box.Min.Y,Box.Max.Y-Heel.Y)*Item->Scale*.01);
        Current.push_back({Item->Id,Item->X,Item->Y,Item->Z,Item->Yaw,Item->Scale,{B.X,B.Y,B.Z},true,true,HalfX,HalfY});
        Local.Add(Item->Id,{H.Valid,H.Wet,H.Channel,true,H.WaterDepthM,H.Slope,Item->GroundCanopyLight,
            H.Moisture,H.RockPotential,H.Biome.HanamiFloor,CoherentPatch(Item->X,Item->Y)});
    }
    // Caller supplies exact native canonical terrain/halo/root proof for
    // each new child and checks its true transformed bounds inside the old
    // parent envelope. No native approval callback, no low-cover assembly.
    return HanamiThe8Ground::Plan(MoveTemp(Current),Admission,[&](const ExistingVisual& P){const auto* H=Local.Find(P.Id);return H?*H:Habitat{};},
        [&](const ExistingVisual& Parent,const MicroChild& Child)->std::optional<double>{return SeatChild(Parent,Child);});
}
}
