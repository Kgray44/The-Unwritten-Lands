#pragma once

#include "FieldSupport.h"

namespace HomeField
{
// Cheap residence test, independent of the original pawn, current view and
// weather. A moved or replaced component must be surveyed again. A changed
// player or lost line of sight must never destroy the installation.
inline bool AnchorPresent(const AIsland& Island,const FResult& Site,const FPermit* Current=nullptr)
{
    if (!IsInGameThread() || !IsValid(&Island) || !Island.Ready || Island.IsShowcase() ||
        Site.Block!=EBlock::None || !Site.World.IsValid() || Site.World!=Island.WorldId ||
        Site.Digest!=Island.Digest || Site.Recipe!=Island.Recipe.Version ||
        Site.Forest!=Island.Recipe.ForestVersion || Site.Revision!=Island.AuthoredRevision) return false;
    const auto* Part=Site.Surface.Get();
    if (!Part || !Part->IsRegistered() || !Part->IsQueryCollisionEnabled() ||
        Part->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
        !Island.GetWorld() || Part->GetWorld()!=Island.GetWorld()) return false;
    auto Frame=Part->GetComponentTransform();
    if (Site.Bed==EBed::Structure)
    {
        // The live owner supplies this from the current ledger, not the preview.
        if (!Current || !Current->Entity.IsValid() || Current->Entity!=Site.Support.Entity ||
            Current->Revision<=0 || Current->Revision!=Site.Support.Revision) return false;
    }
    else
    {
        if (Part->GetOwner()!=&Island) return false;
        if (Site.Bed==EBed::Rock)
        {
            const auto* Stones=Cast<UInstancedStaticMeshComponent>(Part);
            if (!Stones || !Island.Boulder || Stones->GetStaticMesh()!=Island.Boulder.Get() ||
                Site.Instance<0 || !Stones->GetInstanceTransform(Site.Instance,Frame,true)) return false;
        }
        else if (Site.Bed!=EBed::Ground || !Part->IsA<UGenesisTerrain>()) return false;
    }
    return Frame.IsValid() && Site.Frame.Equals(Frame,.0001);
}

// An action-time check. The owner still rechecks rights, selected device,
// control identity and any parts or leads inside its own ignored actor.
// A refusal is local to this interaction. It never revokes the anchor.
inline EBlock ControlAccess(const AIsland& Island,const ACharacter& Player,const FResult& Site,
                            const AActor& Rig,double RangeCm=420.,const FPermit* Current=nullptr)
{
    if (!AnchorPresent(Island,Site,Current) || !IsValid(&Player) || !IsValid(&Rig) ||
        Player.GetWorld()!=Island.GetWorld() || Rig.GetWorld()!=Island.GetWorld() ||
        Rig.IsA<APawn>() || Rig.IsA<AIsland>() || Site.Surface->GetOwner()==&Rig)
        return EBlock::Unavailable;
    if (!(RangeCm>0. && RangeCm<=420.) || !Site.Pose.IsValid() ||
        !Site.Pose.GetLocation().Equals(Site.Sole,.001) || Site.Access.ContainsNaN()) return EBlock::Invalid;
    const auto* Move=Player.GetCharacterMovement();
    if (!IsValid(Move) || !Move->IsMovingOnGround()) return EBlock::Footing;
    const FVector Eye=Player.GetPawnViewLocation();
    const FVector Handle=Site.Pose.TransformPosition(Site.Access);
    if (Eye.ContainsNaN() || Handle.ContainsNaN() ||
        FVector::DistSquared(Eye,Handle)>RangeCm*RangeCm) return EBlock::Reach;

    FCollisionQueryParams Filter(SCENE_QUERY_STAT(FieldControl),false,&Player);
    Filter.AddIgnoredActor(&Rig);
    const auto* Scene=Island.GetWorld();
    if (Scene->LineTraceTestByChannel(Eye,Handle,ECC_Visibility,Filter) ||
        Scene->SweepTestByChannel(Eye,Handle,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeSphere(4.f),Filter)) return EBlock::Obstructed;
    return EBlock::None;
}
}
