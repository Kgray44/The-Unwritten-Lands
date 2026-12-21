#pragma once
#include "Ordinary.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

namespace Odyssey
{
// Use from Verify on the game thread, one shortlisted edge at a time.
// Core provides the actual retained bed, rights and camera owner probes.
// Never translate the pawn to make a sweep succeed.
template<class Support,class Rights,class Cameras>
bool Stance(ACharacter& pawn,const Ground& g,FVector origin,Land::Upper::Key k,
               Point a,Point b,const Support& bed,const Rights& rights,const Cameras& cameras)
{
    if(!IsInGameThread() || !(Path::Range(a,b)<=.250000001) || !k.Matches(g) || !IsValid(&pawn) || !pawn.GetWorld() ||
       !pawn.GetCapsuleComponent() || !pawn.GetCharacterMovement() ||
       rights(k,a,b)!=true) return false;
    const auto& capsule=*pawn.GetCapsuleComponent();
    const double radius=capsule.GetScaledCapsuleRadius(),half=capsule.GetScaledCapsuleHalfHeight();
    if(!(radius>0. && radius<=44. && half>=radius)) return false;
    const auto body=FCollisionShape::MakeCapsule(float(radius),float(half));
    FCollisionQueryParams params;
    params.AddIgnoredActor(&pawn);
    const auto stance=[&](Point p,FVector& centre){
        const auto face=g.Face(p.X,p.Y);
        if(!face) return false;
        const FVector foot=origin+FVector(p.X,p.Y,face->Height(p.X,p.Y))*100.;
        const auto* movement=pawn.GetCharacterMovement();
        FHitResult hit;
        if(!pawn.GetWorld()->LineTraceSingleByChannel(hit,foot+FVector::UpVector*120.,
            foot-FVector::UpVector*90.,ECC_Pawn,params) || !bed.Contains(hit.GetComponent()) ||
            FMath::Abs(foot.Z-hit.ImpactPoint.Z)>.08 || !movement->IsWalkable(hit)) return false;
        // Obtain the resting centre from the actual swept capsule on sloped ground.
        const FVector start=foot+FVector::UpVector*(half+movement->MaxStepHeight+2.);
        const FVector end=foot+FVector::UpVector*(half-2.);
        if(!pawn.GetWorld()->SweepSingleByChannel(hit,start,end,FQuat::Identity,ECC_Pawn,body,params) ||
            hit.bStartPenetrating || !bed.Contains(hit.GetComponent()) || !movement->IsWalkable(hit)) return false;
        centre=hit.Location+FVector::UpVector*2.;
        return !pawn.GetWorld()->OverlapBlockingTestByChannel(centre,FQuat::Identity,ECC_Pawn,body,params);
    };
    FVector from,to;
    if(!stance(a,from) || !stance(b,to) || to.Z-from.Z>pawn.GetCharacterMovement()->MaxStepHeight ||
       (a!=b && pawn.GetWorld()->SweepTestByChannel(from,to,FQuat::Identity,ECC_Pawn,body,params))) return false;
    return cameras(k,from,to,true)==true && cameras(k,from,to,false)==true && rights(k,a,b)==true;
}

template<class Support,class Rights,class Cameras>
bool Clearance(ACharacter& pawn,const Ground& g,FVector origin,Land::Upper::Key k,
               Point a,Point b,const Support& bed,const Rights& rights,const Cameras& cameras)
{
    return WalkStances(a,b,[&](Point x,Point y){
        return Stance(pawn,g,origin,k,x,y,bed,rights,cameras);});
}

// Supply the listener position to the existing ordinary effects host
// before Foam.Draw. SourceReady describes the signed impact data, not
// whether the sheet was drawn or audible on the previous frame.
inline Effects Listener(const APlayerController& pc,const Snapshot& loaded,const Snapshot& now,
                        bool ordinary,bool sourceReady,FVector lipCm,FVector impactCm)
{
    if(!IsInGameThread() || !pc.IsLocalController() || !pc.PlayerCameraManager ||
       !pc.GetPawn() || pc.GetNetMode()!=NM_Standalone) return {};
    const FVector eye=pc.PlayerCameraManager->GetCameraLocation();
    return AtListener(loaded,now,ordinary,true,sourceReady,
                      FVector::Distance(eye,lipCm)*.01,FVector::Distance(eye,impactCm)*.01);
}
}
