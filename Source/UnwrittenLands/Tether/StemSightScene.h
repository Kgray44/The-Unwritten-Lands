#pragma once
#include "StemSight.h"
#include "WildHoldScene.h"
#include "../Verdant/Biosphere/YokeMount.h"

// Only from the equipment owner's local raised and ready hint path. Never
// use the result on fire. No shot mutation, second ray or search behind a hit.
namespace Tether::StemSight
{
inline Reading Read(APawn& Walker,AIsland& Land,const FGrapple& Device,
                    const FVector& Eye,const FVector& Forward)
{
    namespace Forest=Verdant::Biosphere::Woodland::Yoke;
    if (!IsInGameThread() || !IsValid(&Walker) || !IsValid(&Land) ||
        !Walker.HasAuthority() || !Walker.IsLocallyControlled() || !Walker.IsPlayerControlled() ||
        Walker.GetNetMode()!=NM_Standalone || !Land.HasAuthority() || !Land.Ready ||
        !Land.WorldId.IsValid() || !Land.Digest || !Land.IsWildwood() || Land.IsShowcase() ||
        Land.Recipe.ForestVersion!=2 || Land.AuthoredRevision!=1 || !Device.Raised() ||
        Device.Stage()!=EStage::Ready || Eye.ContainsNaN() || Forward.ContainsNaN() ||
        !Forward.IsNormalized()) return {};
    const auto* Parts=Device.Assembly();
    auto* World=Walker.GetWorld();
    auto* Group=Land.WildwoodCarrier();
    if (!Parts || !IsValid(World) || Land.GetWorld()!=World || !IsValid(Group) ||
        !Group->IsRegistered() || Group->GetOwner()!=&Land || !Group->IsQueryCollisionEnabled() ||
        Group->GetStaticMesh()!=Land.Spruce.Get() || Group->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
        Group->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block) return {};
    const FVector Tip=Device.HeadLocation();
    if (Tip.ContainsNaN() || !(Parts->ReachM>0. && Parts->ReachM<=10000.)) return {};
    const FVector Far=Eye+Forward*(100.*Parts->ReachM+(Eye-Tip).Size());
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(TetherSight),true,&Walker);
    Query.bFindInitialOverlaps=true;
    if (!World->LineTraceSingleByChannel(Hit,Eye,Far,ECC_Visibility,Query) ||
        !Hit.IsValidBlockingHit() || Hit.GetActor()!=&Land || Hit.GetComponent()!=Group ||
        Hit.Item<0 || Hit.Item>=Group->GetInstanceCount() || Hit.ImpactPoint.ContainsNaN() ||
        Hit.ImpactNormal.ContainsNaN() || FMath::Abs(Hit.ImpactNormal.Z)>.0001) return {};
    const auto* Terrain=Land.ReadyValley();
    const auto* Trees=Land.ReadyCanopy();
    const auto Stand=Land.MidstoryStand;
    const auto* Body=Group->GetBodyInstance(NAME_None,false,Hit.Item);
    FTransform Pose;
    if (!Terrain || !Trees || !Stand || !Trees->Snapshot() || !Body || !Body->IsValidBodyInstance() ||
        Body->IsInstanceSimulatingPhysics() || Group->GetInstanceCount()!=Land.WildwoodBodies() ||
        !Group->GetInstanceTransform(Hit.Item,Pose,true) || !Pose.IsValid() ||
        !Land.GetActorScale3D().Equals(FVector::OneVector,.00001) ||
        !Pose.GetUnitAxis(EAxis::Z).Equals(FVector::UpVector,.00001)) return {};
    const FTransform Actual=Body->GetUnrealWorldTransform();
    if (!Actual.GetLocation().Equals(Pose.GetLocation(),.1) ||
        !Actual.GetRotation().Equals(Pose.GetRotation(),.00001) ||
        !Body->Scale3D.Equals(Pose.GetScale3D(),.00001)) return {};
    const auto Local=Pose.GetRelativeTransform(Land.GetActorTransform());
    const auto Stem=WildHold::StemAt(*Trees,Terrain->Field.Seed,Verdant::Wildwood::Limit,
                                     WildHold::ToPoint(Local.GetLocation()));
    if (!Stem || !Local.GetScale3D().Equals(FVector(Stem->Scale),.00001) ||
        !Local.GetRotation().Equals(FRotator(0.,Stem->Yaw,0.).Quaternion(),.00001)) return {};
    // Sorted sealed rows, no canopy replay, root survey or group enumeration.
    const auto Rows=Stand->Rows();
    if (Rows.size()!=Trees->Count() || Stand->Stats().Physical!=unsigned(Land.WildwoodBodies())) return {};
    const auto Row=std::lower_bound(Rows.begin(),Rows.end(),Stem->Id,
        [](const auto& Entry,auto IdValue){return Entry.Tree.Id<IdValue;});
    if (Row==Rows.end() || !Forest::Identical(Row->Tree,*Stem)) return {};
    const auto* Crown=Verdant::Arbor::Stand::CrownFor(Stem->Form,Stem->Id);
    if (!Device.MuzzleClear()) return {Cue::Covered};
    const FVector Origin=Pose.TransformPosition({4.,-2.,0.});
    if (((FVector(Hit.ImpactPoint)-Tip).GetSafeNormal()|Forward)<.35) return {Cue::FaceTrunk};
    return Range(Stem->Form,Crown ? Crown->Slot : 0u,Row->Slope,Stem->Scale,
                 WildHold::ToPoint(Tip-Origin),WildHold::ToPoint(FVector(Hit.ImpactPoint)-Origin),
                 World->GetGravityZ(),Parts->ReachM);
}
}
