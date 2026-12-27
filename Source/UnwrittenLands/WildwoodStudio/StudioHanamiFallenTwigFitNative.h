#pragma once
#include "HanamiFallenTwigFit.h"
#include "ForestArtNative.h"
#include "Engine/StaticMesh.h"
namespace WildwoodStudio::HanamiFallenTwig {
// Future existing GroundLife owner calls this only after exact source approval.
// It never creates a component, invents a harvest event, or changes collision.
// The caller supplies actual habitat/route policy and existing structural stock.
template<class HabitatSample,class Clear>
bool FitRegistered(const Source& Exact,UStaticMesh& Mesh,const ForestArt::FNativeTile& Tile,const ForestArt::FSeatedItem& Item,UPrimitiveComponent& Terrain,double CrownRadiusM,double RootRadiusM,Point LocalXY,double Yaw,const HabitatSample& HabitatAt,const Clear& Free,FTransform& Out){
 if(!IsInGameThread()||!Exact.ExactSource||!Exact.OpaqueWoodUVVerified||Exact.Form>2||Item.Kind!=ForestArt::Role::Yoshino||Item.HorizonRoot||!Item.Component.IsValid()||!Item.Component->IsRegistered()||!Terrain.IsRegistered())return false;
 const TCHAR* Names[]={TEXT("/Game/CherryBlossomTrees/Meshes/Props/SM_Cherry_FallenBlossomTwig_E.SM_Cherry_FallenBlossomTwig_E"),TEXT("/Game/CherryBlossomTrees/Meshes/Props/SM_Cherry_FallenBlossomTwig_A.SM_Cherry_FallenBlossomTwig_A"),TEXT("/Game/CherryBlossomTrees/Meshes/Props/SM_Cherry_FallenTwig_C.SM_Cherry_FallenTwig_C")};
 const TCHAR* Material=Exact.Form==2?TEXT("/Game/CherryBlossomTrees/Materials/Foliage/MI_Cherry_Foliage.MI_Cherry_Foliage"):TEXT("/Game/CherryBlossomTrees/Materials/Foliage/MI_CherryBlossom_Foliage.MI_CherryBlossom_Foliage");
 if(Mesh.GetPathName()!=Names[Exact.Form]||!Mesh.GetMaterial(0)||Mesh.GetMaterial(0)->GetPathName()!=Material)return false;
 ForestArt::FSeatProof Seat;if(!ForestArt::ReadNearestSeat(Tile,Terrain,Item.InitialHeelWorld,Item.Kind,Seat,2.)||Seat.Id!=Item.Id||!Seat.NativeInstance||!Seat.SurfaceReadback||!Seat.Seated||(!Seat.ProxyQueryCollision&&!Seat.MeshQueryCollision))return false;
 const auto Frame=Terrain.GetComponentTransform();const auto Heel=Frame.InverseTransformPosition(Seat.ActualHeelWorld)*.01;
 const Parent P{Item.Id,{Heel.X,Heel.Y,Heel.Z},CrownRadiusM,RootRadiusM,true,true};
 const auto Actual=[&](double X,double Y){auto H=HabitatAt(X,Y);if(!Habitat(H))return TerrainPoint{};const auto Centre=Frame.TransformPosition(FVector(X*100.,Y*100.,H.Z*100.));FHitResult Hit;FCollisionQueryParams Query(SCENE_QUERY_STAT(StudioIndyTwigFit),true);if(!Terrain.LineTraceComponent(Hit,Centre+FVector(0,0,12),Centre-FVector(0,0,12),Query)||FMath::Abs(Hit.ImpactPoint.Z-Centre.Z)>1.5)return TerrainPoint{};const auto N=Frame.InverseTransformVectorNoScale(Hit.ImpactNormal);H.Z=Frame.InverseTransformPosition(Hit.ImpactPoint).Z*.01;H.NX=N.X;H.NY=N.Y;H.NZ=N.Z;return H;};
 const auto R=Fit(Exact,P,LocalXY,Yaw,Actual,Free,true);if(!R.Accepted)return false;
 const auto Q=FRotationMatrix::MakeFromZX(FVector(R.Normal.X,R.Normal.Y,R.Normal.Z),FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),0)).ToQuat();Out=FTransform(Q,FVector(R.Pivot.X*100.,R.Pivot.Y*100.,R.Pivot.Z*100.),FVector(1.));
 UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_INDY_TWIG_FIT parent=%016llx source=%s form=%u actual_complex=1 contacts=%u card_bury_cm=%.6f tube_bury_cm=%.6f local_cm=%.6f,%.6f,%.6f registered=0 stock=0 optical=0"),static_cast<unsigned long long>(P.Id),*Mesh.GetPathName(),Exact.Form,R.Contacts,R.MaxCardBury*100.,R.MaxTubeBury*100.,R.Pivot.X*100.,R.Pivot.Y*100.,R.Pivot.Z*100.);return true;
}
}
