#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Horizon.h"
#include "../Landscape/LivingLandscape.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Radiance
{
// GT only. The island updates at 10 Hz. At a scheduled depth view read the
// actual retained material values, including frames between weather updates.
// The separate physical-light walk keeps its weather-update diagnostics.
inline void CrownClock(const AIsland& Island,const TArray<TWeakObjectPtr<UMaterialInstanceDynamic>>& Trees,
    double Server,double Game,FLinearColor Written,float Wet,float Offset,bool AtView=false)
{
    check(IsInGameThread());
    struct FSchedule
    {
        TArray<uint64> Frames;
        bool Walk=false;
    };
    static const FSchedule Schedule=[]()
    {
        FSchedule Out;
        const auto* Args=FCommandLine::Get();
        for (const TCHAR* Flag : {TEXT("CanopyWind"),TEXT("BookRoute"),
            TEXT("RadianceReview"),TEXT("RadianceClarity"),TEXT("RadianceField"),TEXT("unattended"),
            TEXT("RenderOffscreen"),TEXT("game")})
            if (!FParse::Param(Args,Flag)) return Out;
        if (!FParse::Param(Args,TEXT("CanopyDepth")))
        {
            int32 Rate=0;
            FString Arm;
            Out.Walk=FParse::Param(Args,TEXT("RadianceCrystal")) &&
                FParse::Param(Args,TEXT("WaymarkTest")) && FParse::Param(Args,TEXT("SaveToUserDir")) &&
                FParse::Value(Args,TEXT("-RadiancePhysical="),Arm) && !Arm.IsEmpty() &&
                FParse::Value(Args,TEXT("-fps="),Rate) && Rate==24;
            return Out;
        }
        FString List;
        TArray<FString> Parts;
        if (FParse::Value(Args,TEXT("-CanopyDepthFrames="),List) && List.Len()<=96 &&
            List.ParseIntoArray(Parts,TEXT("+"),false)<=16)
            for (const FString& N : Parts) Out.Frames.Add(uint64(FCString::Atoi(*N)));
        return Out;
    }();
    const uint64 F=GFrameCounter;
    static const bool Reel=FParse::Param(FCommandLine::Get(),TEXT("CanopyReel"));
    const bool Sample=Schedule.Walk ? (F>=792 && F<=1492) :
        Schedule.Frames.Contains(F) || (Reel && !Schedule.Frames.IsEmpty() && F>=1130 && F<=1235);
    if (Schedule.Walk==AtView || !Sample || Island.GetNetMode()!=NM_Standalone || Island.Digest!=0x845b1ddbu ||
        Island.Recipe.ForestVersion!=2) return;
    if (AtView)
    {
        auto* First=Trees.Num()==0 ? nullptr : Trees[0].Get();
        if (!IsValid(First) ||
            !First->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Wind")),Written) ||
            !First->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Wetness")),Wet) ||
            !First->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Epoch")),Offset)) return;
    }
    // The adult table precedes any optional young or bank registrations.
    // A missing or reordered parameter signature must fail the comparison.
    static const bool Groves=FParse::Param(FCommandLine::Get(),TEXT("LivingCanopyGroves"));
    if (Groves && AtView && Island.GetWorld())
    {
        UMaterialInstanceDynamic* Stems[3]={};
        if (auto* Landscape=Island.GetWorld()->GetSubsystem<ULivingLandscape>())
            Landscape->ContactSurfaces(Island,Stems);
        FLinearColor Wind;
        float Epoch=0.f,Moisture=0.f,Response=0.f;
        if (IsValid(Stems[0]) &&
            Stems[0]->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Wind")),Wind) &&
            Stems[0]->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Epoch")),Epoch) &&
            Stems[0]->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Wetness")),Moisture) &&
            Stems[0]->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Response")),Response))
        {
            UE_LOG(LogTemp,Display,TEXT("GROVE_WIND f=%llu wind=%.9g,%.9g,%.9g,%.9g epoch=%.9g wet=%.9g response=%.9g"),
                F,Wind.R,Wind.G,Wind.B,Wind.A,Epoch,Moisture,Response);
        }
    }
    int32 Driven=0,Moving=0;
    FString Signature;
    for (int32 I=0;I<13 && I<Trees.Num();++I)
    {
        auto* Mat=Trees[I].Get();
        if (!IsValid(Mat)) continue;
        float Sway=0.f,Epoch=0.f,Damp=0.f,Response=0.f;
        FLinearColor Wind=FLinearColor::Black;
        const bool HasSway=Mat->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("BoughSway")),Sway);
        Moving+=int32(HasSway && Sway>0.f);
        const bool Applied=Mat->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Wind")),Wind) &&
            Mat->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Epoch")),Epoch) &&
            Mat->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Wetness")),Damp) &&
            Mat->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Response")),Response) &&
            Wind==Written && Epoch==Offset && Damp==Wet && Response==1.f;
        Driven+=int32(Applied);
        Signature.Appendf(TEXT("%s%d,%.9g"),I ? TEXT("|") : TEXT(""),int32(Applied),HasSway ? Sway : -1.f);
    }
    const FTransform Pose=Island.GetActorTransform();
    const float Walk=Island.GustAt(Pose.TransformPosition(FVector(2480.28329,-1.37587,1164.11111)),Server);
    const float Gold=Island.GustAt(Pose.TransformPosition(FVector(4784.79162,-5.53458,874.67774)),Server);
    UE_LOG(LogTemp,Display,TEXT("RAD_CROWN_CLOCK f=%llu server=%.9f game=%.9f epoch=%.9g wind=%.9g,%.9g,%.9g,%.9g wet=%.9g fixed=%.9g,%.9g driven=%d moving=%d mids=%s"),
        F,Server,Game,Offset,Written.R,Written.G,Written.B,Written.A,Wet,Walk,Gold,Driven,Moving,*Signature);
}
}
#endif
