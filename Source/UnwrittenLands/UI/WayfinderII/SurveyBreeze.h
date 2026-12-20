#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "SurveyForest.h"
#include "../../Landscape/SurveyFloorUE.h"

namespace WayfinderII::SurveyHost
{
// Keep the island's actual air velocity distinct from the flexible crown
// response. Only the latter is amplified. These are transient survey MIDs.
struct FSurveyBreeze
{
    bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("ProvinceBreeze"));
    bool Sampled=false;
    FVector2D Air=FVector2D::ZeroVector;
    FLinearColor Crown=FLinearColor::Black;
    float Wet=0.f;
    int32 Changes=0;

    const FVector2D* Refresh(AActor& Host,const AIsland& Island,FSurveyGrove::FInstall& Start,
        FSurveyGrove::FInstall& Bank,Living::SurveyFloor::FDisplay (&Under)[2])
    {
        if (!Enabled) return nullptr;
        const double Now=Host.GetWorld()->GetTimeSeconds();
        const auto Flow=Island.WindAt(Now);
        const auto Bend=Flow*Verdant::Wildwood::CrownGain(Flow.Size(),Island.CrownFlex);
        const FLinearColor Next(Bend.X,Bend.Y,1.f,1.f);
        const float Rain=Island.GroundWetness(Now);
        if (Sampled && Flow==Air && Crown==Next && Rain==Wet) return &Air;
        Sampled=true;
        Air=Flow;
        Crown=Next;
        Wet=Rain;
        int32 Trees=0,Meadows=0,Low=0;
        bool Valid=true;
        const FLinearColor Raw(Flow.X,Flow.Y,1.f,1.f);
        const auto Apply=[&](UMaterialInstanceDynamic& M,FLinearColor V,bool Grass)
        {
            const FName Name(Grass ? TEXT("WindVelocity") : TEXT("Wind"));
            M.SetVectorParameterValue(Name,V);
            FLinearColor Read;
            if (!M.GetVectorParameterValue(FHashedMaterialParameterInfo(Name),Read) || !Read.Equals(V,.0001f))
                Valid=false;
            if (!Grass)
            {
                M.SetScalarParameterValue(TEXT("Wetness"),Wet);
                float Value=0.f;
                if (!M.GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Wetness")),Value) ||
                    !FMath::IsNearlyEqual(Value,Wet,.0001f)) Valid=false;
            }
        };
        for (auto* Run:{&Start,&Bank})
        {
            if (!Run->Started || !Run->Done) continue;
            for (auto& Ref:Run->Wind)
            {
                auto* M=Ref.Get();
                if (!M || M->GetOuter()!=&Host) {Valid=false; continue;}
                Apply(*M,Crown,false);
                ++Trees;
            }
            if (auto* G=Run->GrassHost.Get())
            {
                auto* M=Cast<UMaterialInstanceDynamic>(G->GetMaterial(0));
                if (G->GetOwner()==&Host && G->IsRegistered() && M && M->GetOuter()==G &&
                    M->Parent==Island.GrassOverride.Get())
                {
                    Apply(*M,FLinearColor(Flow.X,Flow.Y,0.f),true);
                    ++Meadows;
                }
                else Valid=false;
            }
        }
        for (auto& Layer:Under)
            if (!Layer.ForEachWind(Host,[&](UMaterialInstanceDynamic& M){Apply(M,Raw,false); ++Low;}))
                Valid=false;
        ++Changes;
        if (Changes<=2 || Changes%24==0 || !Valid)
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_BREEZE change=%d time=%.4f air=%.4f,%.4f crown=%.4f,%.4f wet=%.4f tree=%d meadow=%d low=%d valid=%d"),
                Changes,Now,Air.X,Air.Y,Crown.R,Crown.G,Wet,Trees,Meadows,Low,int(Valid));
        if (!Valid) Sampled=false;
        return &Air;
    }
};
}
#endif
