#pragma once
// Isolated future fixture seam, NOT included by any current runtime.
// Mode1 and cap CVars must be present before the first actual ISKM registers.
// No CVar writer, no world generator, no collision component and no air writer.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "StudioDynamicWindContactLaw.h"
#include "DynamicWindSubsystem.h"
#include "DynamicWindData.h"
#include "DynamicWindSkeletalData.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
namespace WildwoodStudio::DynamicWindContactStudy {
class FContactWitness {
 TWeakObjectPtr<UWorld> World;
 TWeakObjectPtr<UDynamicWindSubsystem> Air;
 TMap<const USkeletalMesh*,int32> Sources;
 TMap<const USkeletalMesh*,TWeakObjectPtr<UInstancedSkinnedMeshComponent>> ActualComponents;
 Budget Cost;
 FDynamicWindPushCapsuleHandle Handle;
 FDynamicWindPushCapsuleParameters Last;
 double Next=0.;
 bool Active=false,LastGrounded=false;
 static int CV(const TCHAR* N){const auto* C=IConsoleManager::Get().FindConsoleVariable(N);return C?C->GetInt():-999;}
 static V Pure(FVector P){return {P.X,P.Y,P.Z};}
 static FVector Native(V P){return {P.X,P.Y,P.Z};}
 void Release(){
  if(Handle.IsValid())if(auto* S=Air.Get())S->ReleasePushCapsule(Handle);
  Handle={};LastGrounded=false;
 }
public:
 ~FContactWitness(){End();}
 FContactWitness()=default;
 FContactWitness(const FContactWitness&)=delete;
 FContactWitness& operator=(const FContactWitness&)=delete;
 // Call before fixture registers any foliage. External driver independently
 // seals the actual exact original approved mesh packages and fixture scope.
 bool Begin(AActor& Owner){
  FString Dir;
  if(Active||!IsInGameThread()||!Owner.HasAuthority()||!FApp::IsUnattended()||
     !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||
     !FParse::Param(FCommandLine::Get(),TEXT("StudioDynamicWindContactStudy"))||
     !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||
     !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-DynamicWindContact-")))return false;
  auto* W=Owner.GetWorld();if(!W||!W->IsGameWorld()||W->GetNetMode()!=NM_Standalone||
     CV(TEXT("DynamicWind.Mode"))!=1||!UDynamicWindSubsystem::IsEnabled()||
     !UDynamicWindSubsystem::IsForceSimulationEnabled()||CV(TEXT("DynamicWind.MaxActiveInstances"))!=int(MaxTracksPerAsset)||
     CV(TEXT("DynamicWind.MinActiveInstances"))!=0)return false;
  auto* S=W->GetSubsystem<UDynamicWindSubsystem>();if(!S)return false;
  World=W;Air=S;Active=true;return true;
 }
 bool Admit(USkeletalMesh& Mesh,const UTransformProviderData& Provider){
  if(!Active||!IsInGameThread()||Sources.Contains(&Mesh)||!Provider.IsA<UDynamicWindData>()||
     !Provider.IsEnabled()||!Provider.IsGpuOnly()||!Provider.UsesSkeletonBatching()||!Mesh.GetSkeleton())return false;
  const auto* D=Mesh.GetAssetUserData<UDynamicWindSkeletalData>();
  if(!D||!D->bIsEnabled||D->IsCompiling()||D->MeshBoneData.IsEmpty())return false;
  unsigned Positive=0;for(const auto& B:D->MeshBoneData)Positive+=unsigned(FMath::IsFinite(B.Mass)&&FMath::IsFinite(B.DragArea)&&B.Mass>0.f&&B.DragArea>0.f);
  const int Max=D->bOverrideMaxActiveInstances?D->MaxActiveInstances:CV(TEXT("DynamicWind.MaxActiveInstances"));
  const int Min=D->bOverrideMinActiveInstances?D->MinActiveInstances:CV(TEXT("DynamicWind.MinActiveInstances"));
  const auto Bones=Mesh.GetRefSkeleton().GetRawBoneNum();
  if(Positive<2||Bones<=0||!Cost.Add(unsigned(Bones),Min,Max,Provider.GetUniqueAnimationCount(&Mesh)))return false;
  Sources.Add(&Mesh,Max);
  UE_LOG(LogTemp,Display,TEXT("STUDIO_DYNAMIC_WIND_CONTACT_SOURCE path=%s bones=%d positive_mass_drag=%u min_tracks=%d max_tracks=%d worst_transform_entries=%llu mode=1 root_optical=0"),*Mesh.GetPathName(),Bones,Positive,Min,Max,Cost.Transforms);
  return true;
 }
 bool Registered(UInstancedSkinnedMeshComponent& C,const USkeletalMesh& Mesh){
  const auto* Cap=Sources.Find(&Mesh);
  if(!Active||!Cap||ActualComponents.Contains(&Mesh)||!C.IsRegistered()||C.GetWorld()!=World.Get()||C.GetSkinnedAsset()!=&Mesh||
   C.GetInstanceCount()<=0||C.GetInstanceCount()>*Cap||!C.GetTransformProvider()||!C.GetTransformProvider()->IsA<UDynamicWindData>())return false;
  ActualComponents.Add(&Mesh,&C);return true;
 }
 // Actual collision capsule only, no synthetic player trail or new collider.
 // Engine-owned spring state handles the recovery after release.
 bool Tick(const ACharacter* Pawn,double Now){
  auto* S=Air.Get();if(!Active||!S||!IsInGameThread()||CV(TEXT("DynamicWind.Mode"))!=1||!UDynamicWindSubsystem::IsForceSimulationEnabled()||!FMath::IsFinite(Now))return false;
  if(!Pawn||Pawn->GetWorld()!=World.Get()||!Pawn->IsLocallyControlled()||!Pawn->GetCharacterMovement()||!Pawn->GetCapsuleComponent()||!Pawn->GetCharacterMovement()->IsMovingOnGround()){
   Release();return true;
  }
  const auto* C=Pawn->GetCapsuleComponent();const auto Shape=ActualCapsule(Pure(C->GetComponentLocation()),Pure(C->GetUpVector()),C->GetScaledCapsuleRadius(),C->GetScaledCapsuleHalfHeight(),true);
  if(!Shape.Valid||Sources.IsEmpty()||ActualComponents.Num()!=Sources.Num())return false;
  for(const auto& E:ActualComponents){
   const auto* C0=E.Value.Get();const auto* Cap=Sources.Find(E.Key);
   if(!C0||!Cap||!C0->IsRegistered()||C0->GetWorld()!=World.Get()||C0->GetSkinnedAsset()!=E.Key||
      C0->GetInstanceCount()<=0||C0->GetInstanceCount()>*Cap||!C0->GetTransformProvider()||!C0->GetTransformProvider()->IsA<UDynamicWindData>())return false;
  }
  FDynamicWindPushCapsuleParameters P;P.A=Native(Shape.A);P.B=Native(Shape.B);P.Radius=float(Shape.RadiusCm);P.Strength=1000.f;P.PenetrationFalloff=1.f;
  if(!Handle.IsValid()){
   Handle=S->RegisterPushCapsule(P);if(!Handle.IsValid()||!Handle.Generation)return false;
   Last=P;LastGrounded=true;Next=Now+.05;
   UE_LOG(LogTemp,Display,TEXT("STUDIO_DYNAMIC_WIND_CONTACT_BEGIN handle=%d generation=%u radius_cm=%.4f strength=%.3f actual_capsule=1 gameplay_collider=0 optic=0"),Handle.Index,Handle.Generation,P.Radius,P.Strength);
  }else if(Now>=Next&&(!P.A.Equals(Last.A,1.)||!P.B.Equals(Last.B,1.)||!FMath::IsNearlyEqual(P.Radius,Last.Radius))){
   S->UpdatePushCapsule(Handle,P);Last=P;Next=Now+.05;
  }
  return LastGrounded;
 }
 void End(){
  if(!Active)return;
  Release();ActualComponents.Reset();Sources.Reset();World.Reset();Air.Reset();Active=false;Cost={};
 }
};
}
#endif
