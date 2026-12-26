#pragma once
#include "CoreMinimal.h"
#include "PNConnectedBladeWindLaw.h"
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
  const auto Hold=[&](const TCHAR* Gate){UE_LOG(LogTemp,Error,TEXT("STUDIO_PN_CONNECTED_WIND_HOLD gate=%s actual_owner_mps=%.6f,%.6f"),Gate,V.X,V.Y);return false;};
  if(!Bound||!World.IsValid()||!Vendor.Get()||!FMath::IsFinite(V.X)||!FMath::IsFinite(V.Y))return Hold(TEXT("owner_binding_or_finite"));
  const auto Next=PNConnectedBladeWindLaw::Map(V.X,V.Y,LastD);if(!Next.Valid)return Hold(TEXT("owner_speed_or_mapping"));
  auto* W=World.Get();auto* Live=FindObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.MPC_LivingGroundWind"));
  auto* L=Live?W->GetParameterCollectionInstance(Live):nullptr;auto* I=W->GetParameterCollectionInstance(Vendor.Get());FLinearColor A;
  if(!L||!I||!L->GetVectorParameterValue(FName(TEXT("WindVelocity")),A))return Hold(TEXT("shared_mpc_unavailable"));
  if(FVector2D::Distance(V,FVector2D(A.R,A.G))>.03){UE_LOG(LogTemp,Error,TEXT("STUDIO_PN_CONNECTED_WIND_MISMATCH shared_mpc_mps=%.6f,%.6f actual_owner_mps=%.6f,%.6f"),double(A.R),double(A.G),V.X,V.Y);return Hold(TEXT("shared_mpc_current_owner_mismatch"));}
  // Private visual gain saturates at the already reviewed fixture range.
  // Actual owner velocity and direction remain untouched. No above-range
  // physical, directional or optical qualification is claimed.
  const float D=float(Next.DirectionDegrees),S=float(Next.Strength);
  if(!I->SetScalarParameterValue(FName(TEXT("WindDirection")),D)||!I->SetScalarParameterValue(FName(TEXT("WindStrength")),S))return Hold(TEXT("vendor_write"));
  float RD=0.f,RS=0.f;if(!I->GetScalarParameterValue(FName(TEXT("WindDirection")),RD)||!I->GetScalarParameterValue(FName(TEXT("WindStrength")),RS)||RD!=D||RS!=S)return Hold(TEXT("vendor_readback"));
  LastD=RD;
  if(Witness)UE_LOG(LogTemp,Display,TEXT("STUDIO_PN_CONNECTED_WIND actual_owner_mps=%.6f,%.6f actual_shared_mpc_mps=%.6f,%.6f actual_vendor_direction=%.6f actual_vendor_strength=%.6f owner_match=1 owner_speed_mps=%.6f gain_range_mps=%.6f gain_saturated=%d directional_optical=0"),V.X,V.Y,double(A.R),double(A.G),double(RD),double(RS),Next.SpeedMps,PNConnectedBladeWindLaw::ReviewedGainRangeMps,int32(Next.Saturated));
  return true;
 }
 void End(){if(Bound&&World.IsValid()&&Vendor.Get())if(auto* I=World->GetParameterCollectionInstance(Vendor.Get())){I->SetScalarParameterValue(FName(TEXT("WindDirection")),OriginalD);I->SetScalarParameterValue(FName(TEXT("WindStrength")),OriginalS);}Bound=false;World.Reset();Vendor.Reset();}
 ~FStudioPNConnectedBladeWind(){End();}
};
}
