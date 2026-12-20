#pragma once

#include "WildBark.h"
#include "WildExcursion.h"
#include "LivingWilds.h"
#include "WildShapes.h"
#include "Math/RotationMatrix.h"

namespace Wilds
{
struct Walker;
struct SenseWork;
FVector SquirrelPoint(const FWildSite& Site,double Time);
bool GuideSquirrel(UWorld& World,const AIsland& Land,FWildSite& Site,double Now,bool Threat,
                   FVector Away,double Active,bool Dense,bool Mixed,TConstArrayView<Walker> Players,bool Audit,SenseWork& Work);
void ExcursionPose(Pose& A,const FWildExcursion& Run,double T,double Alert,double Active);
FVector GripToe(const FWildClimb& Leg,Bark::Hold Contact,double Facing,int I);
inline Bark::Hold Grip(const FVector2D& P) { return {P.X,P.Y}; }
inline Bark::Course ClimbAt(const FWildClimb& Leg,double Time)
{
    return Bark::Sample(Grip(Leg.From),Grip(Leg.To),Leg.Facing,Time-Leg.Start,Leg.Duration,
                        {Leg.TravelCm,Leg.Heading});
}
inline FVector BarkAt(const FWildClimb& Leg,Bark::Hold At)
{
    const auto P=Bark::Surface(At.Angle,At.Height,Leg.bSharedTrunk);
    return Leg.Tree.TransformPosition(FVector(P.X,P.Y,P.Z));
}
inline void ClimbPose(Pose& A,const FWildSite& Site,double T,double Alert,double Active)
{
    if (Site.Climb.Num()!=1) {A.Valid=false;return;}
    if (Site.Excursion.Num() && Site.Excursion[0].Phase!=Excursion::Descend)
    {
        ExcursionPose(A,Site.Excursion[0],T,Alert,Active);
        return;
    }
    const auto& Leg=Site.Climb[0];
    const auto C=ClimbAt(Leg,T);
    const FVector Upright=Leg.Tree.GetUnitAxis(EAxis::Z);
    const auto Scale=Leg.Tree.GetScale3D();
    const double X=FMath::Cos(C.At.Angle),Y=FMath::Sin(C.At.Angle);
    const auto Out=Leg.Tree.TransformVectorNoScale(FVector(X/Scale.X,Y/Scale.Y,0.)).GetSafeNormal();
    const auto Across=Upright^Out;
    const auto Nose=Upright*FMath::Cos(C.Facing)+Across*FMath::Sin(C.Facing);
    A.Facing=FRotationMatrix::MakeFromZX(Out,Nose).Rotator();
    A.Beat=2.*UE_DOUBLE_PI*C.Step;
    A.Effort=C.Effort;
    A.Listen=Alert;
    A.Rest=(1.-Active)*(1.-Alert)*(1.-C.Effort);
    A.Head=(1.-Alert)*(1.-C.Effort)*Active*Ramp(.12,.72,FMath::Sin(T*2.7+Unit(Site.Key)*15.));
    A.Look*=1.-.69*C.Effort;
    A.Position=BarkAt(Leg,C.At)+Out*(6.4+.58*C.Effort*FMath::Sin(A.Beat)-.65*A.Rest);
}

inline bool GuideClimber(FWildSite& Site,double Now,bool Threat,FVector Away,double Active,bool Dense)
{
    if (Site.Climb.Num()!=1) return false;
    auto& Leg=Site.Climb[0];
    const bool NewThreat=Threat && !Site.bAlarm;
    if (!NewThreat && (Now<Leg.Start+Leg.Duration || Now<Site.NextForage)) return false;
    const auto Course=ClimbAt(Leg,Now);
    const auto Here=Course.At;
    const auto Local=Leg.Tree.InverseTransformVectorNoScale(Away);
    const double Escape=Away.IsNearlyZero()?Here.Angle+UE_DOUBLE_PI:FMath::Atan2(Local.Y,Local.X);
    const bool Shelter=Active<.18;
    const auto Attempt=++Site.ClimbAttempt;
    Site.NextForage=Now+(Threat?1.25:Shelter?17.:1.8)+PathUnit(Site.Key,Attempt,33u)*(Threat?1.:5.);
    if (!Threat && Shelter && Here.Height>108.) return false;
    const bool Careful=Site.bHold && Bark::Cautious(Site.Key,Site.AlarmEpoch,Now,Threat);
    const auto Next=Bark::Choose(Site.Key,Attempt,Here,Grip(Leg.From),Threat,Shelter,Escape,Dense,Careful);
    if (Next.Distance<.01 && (!NewThreat || Now>=Leg.Start+Leg.Duration)) return false;
    // No clear escape while foraging. Interrupt at the current grip
    // and try another route instead of finishing a move toward danger.
    Leg.From={Here.Angle,Here.Height};
    Leg.To={Next.To.Angle,Next.To.Height};
    Leg.Facing=float(Course.Facing);
    Leg.Start=Now;
    const auto Scale=Leg.Tree.GetScale3D();
    const auto Metric=Bark::Measure(Here,Next.To,Scale.X,Scale.Y,Scale.Z,Leg.bSharedTrunk);
    Leg.TravelCm=float(Metric.Travel);
    Leg.Heading=float(Next.Distance<.01 ? Course.Facing : Metric.Heading);
    Leg.Duration=float((Threat?.25:.42)+Metric.Travel/(Threat?230.:107.));
    Site.NextForage+=Leg.Duration;
    if (!Threat) Site.bHold=false;
    ++Site.Serial;
    return true;
}

// Derive the four paw placements from the same lower bark used by Motion.
void ClimberPaws(FVector (&Feet)[4],const Pose& A,const FWildSite& Site,double T);
void DrawClimber(Skin& Shape,const Pose& A,const FWildSite& Site,double T);
}
