#include "WashNative.h"
#include "../../Horizon.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Verdant::Zephyr
{
static Wading::Point WashPoint(FVector P) {return {P.X,P.Y,P.Z};}
static FVector WashVector(Wading::Point P) {return FVector(P.X,P.Y,P.Z);}
static Wading::Water WashSample(const FCoastalWater& Sample)
{
    return {Sample.Valid,Sample.SurfaceZ,WashPoint(Sample.Normal),WashPoint(Sample.ParticleVelocity)};
}

unsigned FWash::Contact(double Time,int32 Side,FVector At,FVector Limb,FVector Body,double ImpactCmS,
                        double Depth,double Weight,double Wet,const FCoastalWater& Water)
{
    const unsigned Count=Trail.Contact(Time,unsigned(Side),WashPoint(At),WashPoint(Limb),WashPoint(Body),
                         ImpactCmS,Depth,Weight,Wet,WashSample(Water));
#if !UE_BUILD_SHIPPING
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("LegAudit"));
    if (Audit && (Count || ImpactCmS>0.))
        UE_LOG(LogTemp,Display,TEXT("ZEPHYR_WASH t=%.4f side=%d creek=%d impact_cm_s=%.2f depth_cm=%.2f wet=%.3f weight=%.3f emitted=%u live=%u"),
            Time,Side,int(Water.IsCreek),ImpactCmS,Depth,Wet,Weight,Count,Trail.Live);
#endif
    return Count;
}

Wading::Report FWash::Draw(const AIsland& Island,double Time,double Delta,FVector Eye,FVector Forward,
                           FVector Right,FVector Wind,float Light,const FTransform& Transform,
                           TArray<FVector>& Positions,TArray<FColor>& Colors,int32& Count)
{
    if (!Active()) return {};
    const auto Probe=[&](Wading::Point P)
    {
        return WashSample(Island.WaterAt(WashVector(P),Time));
    };
    const int32 End=FMath::Min(Positions.Num(),Colors.Num());
    const auto Submit=[&](const Wading::Particle& Drop,double Size,double Alpha)
    {
        if (Count<0 || Count>End-4 || Count%4) return false;
        const FVector P=WashVector(Drop.P);
        const double Depth=(P-Eye)|Forward;
        const double Fade=Wading::Ease(38.,110.,Depth)*(1.-Wading::Ease(1250.,1800.,Depth));
        if (Fade*Alpha<.004) return false;
        const FVector Velocity=WashVector(Drop.Velocity);
        const FVector Projected=Velocity-Forward*(Velocity|Forward);
        const double Speed=Projected.Size();
        const FVector Axis=Speed>1. ? Projected/Speed : Right;
        const bool Mist=Drop.State==Wading::Stage::Mist;
        const bool Surface=Drop.State==Wading::Stage::Adrift;
        const double Stretch=Mist ? .18 : Surface ? .26 : FMath::Min(1.2,Speed/385.);
        const FVector Centre=Transform.InverseTransformPosition(P);
        const FVector X=Transform.InverseTransformVector(Axis*(Size*(1.+Stretch)));
        const FVector Y=Transform.InverseTransformVector((Forward^Axis)*(Size*(.81-.32*Stretch)));
        const float Tint=FMath::Clamp(Light,0.f,1.f)*(Mist ? .46f : Surface ? .60f : .74f);
        const auto Colour=FLinearColor(.82f*Tint,.92f*Tint,Tint,float(Alpha*Fade)).ToFColor(false);
        for (int32 J=0;J<4;++J)
        {
            Positions[Count]=Centre+(J&1 ? X : -X)+(J&2 ? Y : -Y);
            Colors[Count++]=Colour;
        }
        return true;
    };
    const auto Report=Trail.Advance(Delta,WashPoint(Eye),WashPoint(Wind*100.),Probe,Submit);
#if !UE_BUILD_SHIPPING
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("LegAudit"));
    if (Audit)
        UE_LOG(LogTemp,Display,TEXT("ZEPHYR_WASH_DRAW t=%.4f probes=%u reentry=%u dry=%u live=%u quads=%u clipped=%u"),
            Time,Report.Probes,Report.Returned,Report.Dry,Report.Live,Report.Submitted,Report.Clipped);
#endif
    return Report;
}
}
