#pragma once
#include "LivingWilds.h"
#include "WildHerd.h"
#include "WildShapes.h"

class AIsland;
namespace Wilds
{
struct Walker;
struct SenseWork;
inline double DeerScale(int I) {return I==2?.76:I==1?.93:1.;}
inline double DeerAge(const FWildSite& S,int I,double T)
{
    return T-S.HerdStart-Herd::Lag(I,S.bRunning);
}
inline FVector DeerAt(const FWildSite& S,int I,double T)
{
    const auto& D=S.Herd[I];
    const double U=Herd::Fraction(DeerAge(S,I,T),S.HerdDuration);
    return FMath::Lerp(D.From,D.To,U);
}
inline FVector HerdCenter(const FWildSite& S,double T)
{
    if (S.Herd.Num()!=Herd::Size) return S.Origin;
    return (DeerAt(S,0,T)+DeerAt(S,1,T)+DeerAt(S,2,T))/3.;
}
inline double DeerYaw(const FWildSite& S,int I,double T)
{
    const auto& D=S.Herd[I];
    const double Heading=(D.To-D.From).Rotation().Yaw;
    const double Turn=Ramp(-.18,.26,DeerAge(S,I,T));
    return FVector::DistSquared2D(D.To,D.From)>.1 ? D.Yaw+FMath::FindDeltaAngleDegrees(double(D.Yaw),Heading)*Turn:D.Yaw;
}
bool GladeFit(UWorld& World,const AIsland& Land,FVector Source,FVector& To,double Now,FVector Facing=FVector::ForwardVector,SenseWork* Work=nullptr);
bool GuideDeer(UWorld& World,const AIsland& Land,FWildSite& S,double Now,
               TConstArrayView<Walker> People,SenseWork& Work,bool Audit,bool Dense);
void DeerPose(Pose& A,const AIsland& Land,const FWildSite& S,int I,double Now,double Active);
void DrawDeer(Skin& Shape,const Pose& A,const AIsland& Land,int Index,const FWildSite& Site,double Time);
}
