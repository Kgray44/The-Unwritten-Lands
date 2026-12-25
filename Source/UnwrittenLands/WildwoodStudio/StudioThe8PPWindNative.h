#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "StudioVendorPPWindNative.h"
#include "StudioThe8PPWind.h"
namespace WildwoodStudio::VendorPP {
struct The8Binding {
    UMaterialInstanceDynamic* Instance=nullptr;
    bool ExactSourceSeal=false,PrivateInstance=false;
    The8Slot Slot;
    Calibration Map;
    double FixedX=1,FixedY=0;
    // Original graph phase rates and inactive levels must be untouched.
    float WindPhase=.25f,HorizontalPhase=0.f;
};
inline bool ApplyThe8(const AIsland& Owner,const FVector& Location,const The8Binding& Binding){
    if(!Binding.ExactSourceSeal||!Binding.PrivateInstance||!IsValid(Binding.Instance))return false;
    const Frame Air=SampleAndResolve(Owner,Location,Binding.Map);
    const auto Trial=The8SlotFrame(Binding.Slot,Air,Binding.FixedX,Binding.FixedY);
    if(!Trial.Valid)return false;
    if(!Trial.Write)return true;
    auto* MID=Binding.Instance;
    const FName AxisNames[]={TEXT("Normalized Wind Direction X Axis"),TEXT("Normalized Wind Direction Y Axis")};
    const FName RotateNames[]={TEXT("Max Rotation 1"),TEXT("Max Rotation 2"),TEXT("Max Rotation 3"),TEXT("Max Rotation 4")};
    const auto Scalar=[&](FName Name,float& Out){return MID->GetScalarParameterValue(FHashedMaterialParameterInfo(Name),Out);};
    const auto Vector=[&](FName Name,FLinearColor& Out){return MID->GetVectorParameterValue(FHashedMaterialParameterInfo(Name),Out);};
    const auto Phase=[&](){float A=0,B=0;return Scalar(TEXT("Wind Speed"),A)&&Scalar(TEXT("Wind Horizontal Speed "),B)&&FMath::IsNearlyEqual(A,Binding.WindPhase,.00001f)&&FMath::IsNearlyEqual(B,Binding.HorizontalPhase,.00001f);};
    if(!Phase())return false;
    FLinearColor Old[2]={FLinearColor(ForceInit),FLinearColor(ForceInit)};
    if(!Vector(AxisNames[0],Old[0])||!Vector(AxisNames[1],Old[1]))return false;
    float Existing[4]={0,0,0,0};
    for(unsigned I=0;I<4;++I)if(!Scalar(RotateNames[I],Existing[I])||
       (!(Trial.ActiveMask&(1u<<I))&&!FMath::IsNearlyEqual(Existing[I],static_cast<float>(Binding.Slot.Authored[I]),.00001f)))return false;
    const FLinearColor Axes[2]={FLinearColor(static_cast<float>(Trial.X[0]),static_cast<float>(Trial.X[1]),Old[0].B,Old[0].A),
       FLinearColor(static_cast<float>(Trial.Y[0]),static_cast<float>(Trial.Y[1]),Old[1].B,Old[1].A)};
    // Fixed basis, only the actually active authored rotation amplitudes change.
    for(unsigned I=0;I<2;++I)MID->SetVectorParameterValue(AxisNames[I],Axes[I]);
    for(unsigned I=0;I<4;++I)if(Trial.ActiveMask&(1u<<I))MID->SetScalarParameterValue(RotateNames[I],static_cast<float>(Trial.Rotation[I]));
    for(unsigned I=0;I<2;++I){FLinearColor Actual(ForceInit);if(!Vector(AxisNames[I],Actual)||!Actual.Equals(Axes[I],.00001f))return false;}
    for(unsigned I=0;I<4;++I){float Actual=0;if(!Scalar(RotateNames[I],Actual)||!FMath::IsNearlyEqual(Actual,static_cast<float>(Trial.Rotation[I]),.00001f))return false;}
    return Phase();
}
}
#endif
