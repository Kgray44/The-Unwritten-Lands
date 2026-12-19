#pragma once
#include "Contracts.h"
#include "Terra/WindwardOutcrop.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Verdant
{
// Sample the fitted channel at one engine time, including its tidal end.
inline void AuditRiver(const AIsland& Island,const TArray<FVector>& Course)
{
    int Wet=0,Regression=0,Missing=0;
    int Previous=INDEX_NONE;
    double First=0.,Last=0.,Wetness=0.,MaxError=0.;
    const auto T=Island.GetActorTransform();
    const double Start=FPlatformTime::Seconds();
    for (const auto& P:Course)
    {
        const auto Site=Sample(Island,FVector2D(T.InverseTransformPosition(P))*.01);
        if (!Site.IsSet()) { ++Missing; continue; }
        const auto& Q=Site->Water;
        double Floor=0.;
        if (!Island.FloorAt(P,Floor) || FMath::Abs(Site->LocalM.Z-Floor*.01)>1.e-6 ||
            !Site->GroundNormal.IsNormalized() || Site->GroundNormal.Z<=0.) ++Regression;
        if (Q.Body!=Confluence::EBody::Channel)
        {
            if (Q.DischargeM3s.IsSet()) ++Regression;
            continue;
        }
        if (!Q.DischargeM3s.IsSet() || !Q.SurfaceM.IsSet() || !Q.DepthMeanEstimateMps.IsSet() ||
            !Q.Reach.IsSet() || !Q.AlongMps.IsSet() || !Q.AcrossMps.IsSet())
        {
            ++Missing;
            continue;
        }
        const double Rate=*Q.DischargeM3s;
        if (!Wet) { First=Rate; Wetness=Q.Wetness; }
        if (Rate<Last-1.e-8 || Q.Wetness!=Wetness || Q.DepthM<=0.) ++Regression;
        MaxError=FMath::Max(MaxError,FMath::Abs(*Q.SurfaceM-Q.BedM-Q.DepthM));
        if (*Q.Reach<Previous || *Q.Reach<0 || *Q.Reach>=Course.Num()-1 ||
            FMath::Abs(std::hypot(*Q.AlongMps,*Q.AcrossMps)-Q.DepthMeanEstimateMps->Size())>1.e-6) ++Regression;
        Previous=*Q.Reach;
        Last=Rate;
        ++Wet;
    }
    const auto Dry=Sample(Island,FVector2D::ZeroVector);
    const auto Sea=Sample(Island,FVector2D(212.,-75.));
    const bool Ok=Dry.IsSet() && Sea.IsSet() && Dry->Water.Body==Confluence::EBody::Dry &&
        Sea->Water.Body==Confluence::EBody::Coast && !Dry->Water.DischargeM3s.IsSet() &&
        !Sea->Water.DischargeM3s.IsSet() && !Sample(Island,FVector2D(2048.,0.)).IsSet() &&
        !Missing && !Regression && Wet>=100 && Last>1.15*First && MaxError<1.e-6;
    UE_LOG(LogTemp,Display,TEXT("VERDANT_RIVER %s wet=%d missing=%d regression=%d wetness=%.5f spring=%.6f mouth=%.6f error_m=%.9f server_s=%.6f ms=%.3f"),
        Ok ? TEXT("PASS"):TEXT("FAIL"),Wet,Missing,Regression,Wetness,First,Last,MaxError,
        Dry.IsSet() ? Dry->Water.ServerSeconds : -1.,1000.*(FPlatformTime::Seconds()-Start));
}
}
