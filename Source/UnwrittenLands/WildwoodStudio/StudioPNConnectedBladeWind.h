#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "UObject/StrongObjectPtr.h"
namespace WildwoodStudio{
// Explicit private qualification mapping from actual vendor graph and
// prior isolated PN native controls. No production or directional acceptance.
class FStudioPNConnectedBladeWind{
 TWeakObjectPtr<UWorld> World;TStrongObjectPtr<UMaterialParameterCollection> Vendor;
 float OriginalD=0.f,OriginalS=0.f,LastD=0.f;bool Bound=false;
public:
 bool Begin(UWorld& W){
  auto* C=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/PN_FoliageCollection/Materials/PN_WindParameters.PN_WindParameters"));
  if(Bound||!C)return false;auto* I=W.GetParameterCollectionInstance(C);
  if(!I||!I->GetScalarParameterValue(FName(TEXT("WindDirection")),OriginalD)||!I->GetScalarParameterValue(FName(TEXT("WindStrength")),OriginalS))return false;
  Vendor.Reset(C);World=&W;LastD=OriginalD;Bound=true;return true;
 }
 bool Advance(FVector2D V,bool Witness){
  if(!Bound||!World.IsValid()||!Vendor.Get()||!FMath::IsFinite(V.X)||!FMath::IsFinite(V.Y)||V.Size()>6.)return false;
  auto* W=World.Get();auto* Live=FindObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.MPC_LivingGroundWind"));
  auto* L=Live?W->GetParameterCollectionInstance(Live):nullptr;auto* I=W->GetParameterCollectionInstance(Vendor.Get());FLinearColor A;
  if(!L||!I||!L->GetVectorParameterValue(FName(TEXT("WindVelocity")),A)||FVector2D::Distance(V,FVector2D(A.R,A.G))>.03)return false;
  const float D=V.IsNearlyZero()?LastD:float(FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(V.Y,V.X))+360.,360.)), S=float(V.Size()/6.);
  if(!I->SetScalarParameterValue(FName(TEXT("WindDirection")),D)||!I->SetScalarParameterValue(FName(TEXT("WindStrength")),S))return false;
  float RD=0.f,RS=0.f;if(!I->GetScalarParameterValue(FName(TEXT("WindDirection")),RD)||!I->GetScalarParameterValue(FName(TEXT("WindStrength")),RS)||RD!=D||RS!=S)return false;LastD=RD;
  if(Witness)UE_LOG(LogTemp,Display,TEXT("STUDIO_PN_CONNECTED_WIND actual_owner_mps=%.6f,%.6f actual_vendor_direction=%.6f actual_vendor_strength=%.6f owner_match=1 directional_optical=0"),V.X,V.Y,double(RD),double(RS));return true;
 }
 void End(){if(Bound&&World.IsValid()&&Vendor.Get())if(auto* I=World->GetParameterCollectionInstance(Vendor.Get())){I->SetScalarParameterValue(FName(TEXT("WindDirection")),OriginalD);I->SetScalarParameterValue(FName(TEXT("WindStrength")),OriginalS);}Bound=false;World.Reset();Vendor.Reset();}
 ~FStudioPNConnectedBladeWind(){End();}
};
}
