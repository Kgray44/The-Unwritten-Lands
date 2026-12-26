#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "UObject/StrongObjectPtr.h"
#include "HanamiPNGrass12Wind.h"
namespace WildwoodStudio {
// Future explicitly scoped specimen/horizon owner. No existing callsite,
// no activation until isolated actual graph and GPU rooted-motion proof.
class FStudioPNGrass12Wind {
    TWeakObjectPtr<UWorld> World;
    TStrongObjectPtr<UMaterialParameterCollection> Vendor;
    HanamiPNGrass12Wind::Law Mapping;
    float OldDirection=0.f,OldStrength=0.f,LastDirection=0.f;
    bool Bound=false;
public:
    bool Begin(UWorld& ActualWorld,const HanamiPNGrass12Wind::Law& Law,bool ExplicitPrivateQualification){
        if(Bound||!ExplicitPrivateQualification||!HanamiPNGrass12Wind::Valid(Law))return false;
        auto* Collection=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/PN_FoliageCollection/Materials/PN_WindParameters.PN_WindParameters"));
        if(!Collection||Collection->GetPathName()!=TEXT("/Game/PN_FoliageCollection/Materials/PN_WindParameters.PN_WindParameters"))return false;
        auto* Instance=ActualWorld.GetParameterCollectionInstance(Collection);
        if(!Instance||!Instance->GetScalarParameterValue(FName(TEXT("WindDirection")),OldDirection)||!Instance->GetScalarParameterValue(FName(TEXT("WindStrength")),OldStrength))return false;
        World=&ActualWorld;Vendor.Reset(Collection);Mapping=Law;LastDirection=OldDirection;Bound=true;return true;
    }
    // Caller supplies the same real current owner vector already submitted to
    // LivingGround. Never creates a second gust, overrides the shared owner,
    // changes vendor bending parameters, or claims a spatial wind field.
    bool Advance(const FVector2D& OwnerMps,bool Witness=false){
        if(!Bound||!World.IsValid()||!Vendor.Get())return false;
        auto* W=World.Get();
        auto* Source=FindObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.MPC_LivingGroundWind"));
        auto* Live=Source?W->GetParameterCollectionInstance(Source):nullptr;
        auto* Instance=W->GetParameterCollectionInstance(Vendor.Get());FLinearColor Actual;
        if(!Live||!Instance||!Live->GetVectorParameterValue(FName(TEXT("WindVelocity")),Actual)||FVector2D::Distance(OwnerMps,FVector2D(Actual.R,Actual.G))>.03)return false;
        const auto Next=HanamiPNGrass12Wind::Map(Mapping,OwnerMps.X,OwnerMps.Y,LastDirection);
        if(!Next.Valid)return false;
        const float Direction=float(Next.Direction),Strength=float(Next.Strength);
        if(!Instance->SetScalarParameterValue(FName(TEXT("WindDirection")),Direction)||!Instance->SetScalarParameterValue(FName(TEXT("WindStrength")),Strength))return false;
        float D=0.f,S=0.f;
        if(!Instance->GetScalarParameterValue(FName(TEXT("WindDirection")),D)||!Instance->GetScalarParameterValue(FName(TEXT("WindStrength")),S)||D!=Direction||S!=Strength)return false;
        LastDirection=D;
        if(Witness)UE_LOG(LogTemp,Display,TEXT("STUDIO_PN_GRASS12_WIND actual_owner_mps=%.9f,%.9f live_ground_mpc=%.9f,%.9f actual_vendor_direction=%.9f actual_vendor_strength=%.9f owner_match=1 global_visual_cue=1 spatial_gust=0 optical=0"),OwnerMps.X,OwnerMps.Y,double(Actual.R),double(Actual.G),double(D),double(S));
        return true;
    }
    bool End(){
        if(!Bound)return true;
        bool OK=false;
        if(World.IsValid()&&Vendor.Get())if(auto* Instance=World->GetParameterCollectionInstance(Vendor.Get())){
            float D=0.f,S=0.f;
            OK=Instance->SetScalarParameterValue(FName(TEXT("WindDirection")),OldDirection)&&Instance->SetScalarParameterValue(FName(TEXT("WindStrength")),OldStrength)&&
               Instance->GetScalarParameterValue(FName(TEXT("WindDirection")),D)&&Instance->GetScalarParameterValue(FName(TEXT("WindStrength")),S)&&D==OldDirection&&S==OldStrength;
        }
        Bound=false;World.Reset();Vendor.Reset();return OK;
    }
    ~FStudioPNGrass12Wind(){End();}
};
}
