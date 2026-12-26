#pragma once
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
namespace WildwoodStudio::RiverSuccession {
struct ShoreContactReadback {
 bool ComponentReported=false,ComponentBlocking=false,ComponentIdentity=false,WorldReported=false,WorldBlocking=false,WorldIdentity=false,SurfaceBlocks=false;
 double DeltaCm=0.;
};
// UE5.9 Chaos component ray is an overlap-all geometry query: its return and
// exact component identify a real geometric hit, but bBlockingHit is not a
// channel-block classification. Require a separate actual blocking sight ray,
// same terrain owner, and same impact. Never substitute an analytic hit or
// change collision response, contact tolerance, route, or any wet geometry.
inline bool ExactShoreTerrainContact(UPrimitiveComponent& Surface,const FVector& Start,const FVector& Stop,const FCollisionQueryParams& Params,FHitResult& Out,ShoreContactReadback& Proof){
 Proof={};if(!Surface.IsRegistered()||!Surface.IsPhysicsStateCreated()||Start.ContainsNaN()||Stop.ContainsNaN()||!Surface.GetWorld())return false;
 Proof.SurfaceBlocks=Surface.GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block;
 FHitResult Geometry,Blocking;Proof.ComponentReported=Surface.LineTraceComponent(Geometry,Start,Stop,Params);Proof.ComponentBlocking=Geometry.bBlockingHit;Proof.ComponentIdentity=Geometry.GetComponent()==&Surface;
 Proof.WorldReported=Surface.GetWorld()->LineTraceSingleByChannel(Blocking,Start,Stop,ECC_Visibility,Params);Proof.WorldBlocking=Blocking.bBlockingHit;Proof.WorldIdentity=Blocking.GetComponent()==&Surface;
 if(!Proof.SurfaceBlocks||!Proof.ComponentReported||!Proof.ComponentIdentity||!Proof.WorldReported||!Proof.WorldBlocking||!Proof.WorldIdentity||Geometry.bStartPenetrating||Blocking.bStartPenetrating||Geometry.ImpactPoint.ContainsNaN()||Blocking.ImpactPoint.ContainsNaN())return false;
 Proof.DeltaCm=FVector::Distance(Geometry.ImpactPoint,Blocking.ImpactPoint);
 if(!FMath::IsFinite(Proof.DeltaCm)||Proof.DeltaCm>1.5)return false;
 Out=Blocking;return true;
}
}
