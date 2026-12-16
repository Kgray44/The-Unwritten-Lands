#include "Horizon.h"
#include "Engine/World.h"

// Replicate the two ramp positions only when the host changes direction.
// Long swells respond more slowly than wind chop and vegetation. The carrier
// phase of all three waves continues across a reversal.
float AIsland::FrontProgress(double Time, bool SeaResponse) const
{
    const double Span=FMath::Max(1.,double(SeaResponse ? SwellRiseSeconds : WindRiseSeconds));
    const double Origin=SeaResponse ? WindFront.Z : WindFront.Y;
    const double Elapsed=FMath::Max(0.,Time-WindFront.X);
    return float(FMath::Clamp(Origin+(WindFront.W>0. ? Elapsed : -Elapsed)/Span,0.,1.));
}

FVector2D AIsland::WindAt(double ServerSeconds) const
{
    const float Blend=FMath::SmoothStep(0.f,1.f,FrontProgress(ServerSeconds,false));
    return WindVelocity*FMath::Lerp(1.f,WindMultiplier,Blend);
}

float AIsland::SwellAt(double ServerSeconds) const
{
    const float Blend=FMath::SmoothStep(0.f,1.f,FrontProgress(ServerSeconds,true));
    return FMath::Clamp(SwellGain*FMath::Lerp(1.f,SwellMultiplier,Blend),0.f,2.f);
}

bool AIsland::TurnWind()
{
    if (!HasAuthority()) return false;
    const double Time=GetWorld()->GetTimeSeconds();
    WindFront=FVector4(Time,FrontProgress(Time,false),FrontProgress(Time,true),WindFront.W>0. ? 0. : 1.);
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("GENESIS_WIND rising=%d air=%.3f sea=%.3f"),
        WindFront.W>0.,WindFront.Y,WindFront.Z);
    return WindFront.W>0.;
}
