#pragma once
#include "WildShapes.h"
#include "LivingWilds.h"
#include "../Hydrology/WaterQuery.h"

namespace Wilds
{
inline constexpr double Tau=2.*UE_DOUBLE_PI;
inline constexpr double GullOrbitRate=.283;
inline Pose Motion(const AIsland& Land,const FWildSite& S,int Index,double T,
                   double Active,double Gust,const FVector& Breeze)
{
    const auto Type=Species(S.Kind);
    const auto& Info=Catalogue[Type];
    const FVector F=S.Forward,L(-F.Y,F.X,0.),Z(0.,0.,1.);
    const double U=Unit(Member(S.Key,Index)), Seed=Tau*U;
    const double Alert=S.Alarm(T);
    Pose A;
    A.Position=S.Origin;
    A.Beat=T*Tau*Info.BeatHz*(.96+.08*U)+Seed;
    A.Look=FMath::Sin(2.4*T+Seed)*.4+FMath::Sin(.71*T+Seed)*.6;
    A.Rest=1.-Active;
    switch(Type)
    {
    case Gull:
    {
        // Staggered lead/follow on an elliptical sea breeze circuit.
        // A wingbeat burst gives way to a banked gliding turn.
        const double Turn=GullOrbitRate*T+Tau*Unit(S.Key)-.132*Index;
        const double Lane=(Index%2?1.:-1.)*(1.+Index*.48);
        const double X=3250.+Lane*132.+92.*FMath::Sin(.53*T+Seed);
        const double Y=2000.+Lane*130.;
        const double Rise=214.*FMath::Sin(2.*Turn+Seed*.27)+71.*Lane;
        A.Position+=X*FMath::Cos(Turn)*F+Y*FMath::Sin(Turn)*L+
            (Rise+210.*Gust+150.*Alert-310.*A.Rest)*Z+Breeze*19.;
        double Bed;
        if (Land.FloorAt(A.Position,Bed))
            A.Position.Z=FMath::Max(A.Position.Z,Land.GetActorLocation().Z+Bed+370.);
        A.Facing=(-X*FMath::Sin(Turn)*F+Y*FMath::Cos(Turn)*L+
                  428.*FMath::Cos(2.*Turn+Seed*.27)*Z).Rotation();
        A.Facing.Roll=-14.-8.*FMath::Cos(2.*Turn);
        A.Effort=1.;
        A.Head=.035+.92*Ramp(.21,.77,FMath::Sin(T*1.55+Seed)+.36*A.Rest);
        break;
    }
    case Thrush:
    {
        // Flight leaves and returns to the same perch. An approaching
        // walker interrupts the rest interval without jumping wings or root.
        const double Phase=FMath::Fmod(T+17.*U,17.);
        const double Flight=Ramp(0.,.95,Phase)*(1.-Ramp(5.,6.1,Phase));
        const double Lift=FMath::Max(Flight*Active,Alert);
        const double Arc=T*2.84+Seed;
        A.Position+=(11.34*.452*(.94+.12*U))*Z+Lift*((330.+215.*FMath::Cos(Arc))*F+
            173.*FMath::Sin(Arc)*L+(212.+85.*FMath::Sin(Arc*.71))*Z+Breeze*4.);
        // Blend directions before converting to yaw. A wrapped angle lerp
        // can flip the beak as the flight crosses the negative X axis.
        const FVector Tangent=-FMath::Sin(Arc)*F+.82*FMath::Cos(Arc)*L;
        A.Facing=FMath::Lerp(F,Tangent,Ramp(0.,.36,Lift)).Rotation();
        A.Facing.Roll=-24.*Lift;
        A.Effort=Ramp(0.,.35,Lift);
        A.Head=Lift;
        break;
    }
    case Copper:
    case Lantern:
    {
        const bool Night=Type==Lantern;
        const double Slow=Night?.41:1.38;
        const double Theta=Slow*T+Seed;
        const double Height=Night?85.:59.;
        const double Arc=Tau*Index/Info.Group+Unit(S.Key);
        A.Effort=FMath::Max(Active,Alert*.55);
        A.Position+=(74.*FMath::Cos(Arc)*F+78.*FMath::Sin(Arc)*L)*(1.+.55*Alert);
        A.Position+=A.Effort*(F*(63.*FMath::Cos(Theta)+16.*FMath::Sin(2.6*Theta))+
            L*47.*FMath::Sin(Theta*1.43)+Breeze*(4.+Gust*2.));
        const auto Soil=Confluence::At(Land,A.Position);
        const double Base=Soil.SurfaceM.IsSet()?Soil.SurfaceM.GetValue():Soil.BedM;
        A.Valid=Soil.World.IsValid();
        A.Position.Z=100.*Base+14.+A.Effort*(Height+24.*FMath::Sin(1.81*Theta)+
            (Night?17.:6.)*FMath::Sin(4.4*Theta)+Alert*43.);
        A.Facing=(-FMath::Sin(Theta)*F+FMath::Cos(Theta*1.43)*L).Rotation();
        A.Facing.Roll=17.*FMath::Cos(Theta);
        A.Glow=Active*Ramp(.53,.97,FMath::Sin(T*(2.51+U*.72)+Seed));
        break;
    }
    case Trout:
    {
        // Hold station facing upstream. Dive and dart into the pocket on
        // disturbance. Never fall back to a sea plane or an estimated bed.
        A.Position+=F*((Index-1)*19.+8.*FMath::Sin(T*1.9+Seed)+Alert*S.Refuge)+
                    L*((Index-1)*17.+3.*FMath::Cos(T*1.57+Seed));
        const auto W=Confluence::At(Land,A.Position);
        A.Valid=W.Body==Confluence::EBody::Channel && W.SurfaceM.IsSet() && W.DepthM>.108;
        if (!A.Valid) break;
        A.Position.Z=100.*(W.BedM+FMath::Clamp(W.DepthM*(.65-.36*Alert+.04*A.Look),.046,W.DepthM-.061));
        FVector Current=F;
        if (W.DepthMeanEstimateMps && W.DepthMeanEstimateMps->SizeSquared()>.0025)
            Current=FVector(W.DepthMeanEstimateMps.GetValue(),0.).GetSafeNormal();
        A.Facing=(-Current).Rotation();
        A.Facing.Yaw+=8.*FMath::Sin(T*2.+Seed)+12.*Alert;
        const FVector Body=A.Facing.Vector();
        const auto Nose=Confluence::At(Land,A.Position+Body*12.);
        const auto Tail=Confluence::At(Land,A.Position-Body*16.);
        A.Valid=Nose.Body==Confluence::EBody::Channel && Tail.Body==Confluence::EBody::Channel &&
            Nose.DepthM>.098 && Tail.DepthM>.098;
        if (A.Valid) A.Facing.Pitch=FMath::RadiansToDegrees(
            FMath::Atan2((Nose.BedM-Tail.BedM+Nose.SurfaceM.GetValue()-Tail.SurfaceM.GetValue())*.5,.28));
        A.Effort=.41+.26*Active+.33*Alert;
        break;
    }
    case Rabbit:
    {
        // The authority's alarm is a continuous progression along a swept,
        // dry escape lane. A complete hop starts and ends with grounded paws.
        const double Step=Alert*3.;
        const double Arc=FMath::Square(FMath::Sin(Step*UE_DOUBLE_PI));
        A.Position+=F*(300.*Alert);
        const auto Floor=Confluence::At(Land,A.Position);
        const double Turn=ReturnTurn(T,S.AlarmEpoch,S.Turn,S.bAlarm);
        const FVector Head=F.RotateAngleAxis(180.*Turn,Z);
        const auto Nose=Confluence::At(Land,A.Position+Head*17.);
        const auto Side=Confluence::At(Land,A.Position+(Z^Head)*12.);
        A.Valid=Floor.Body==Confluence::EBody::Dry && Nose.Body==Floor.Body && Side.Body==Floor.Body;
        const double Grade=(Nose.BedM-Floor.BedM)/.17;
        const double Cross=(Side.BedM-Floor.BedM)/.12;
        const auto Legs=Footfall(Type,T,Grade,Cross,Alert,Active,0.,false,false);
        A.Position.Z=100.*Floor.BedM+11.82*(.94+.12*U)+.12+Arc*13.;
        A.Facing=Head.Rotation();
        A.Facing.Pitch=FMath::RadiansToDegrees(Legs.Pitch)+11.*FMath::Cos(UE_DOUBLE_PI*Turn)*FMath::Sin(Tau*Step);
        A.Facing.Roll=FMath::RadiansToDegrees(Legs.Roll);
        A.Beat=Step*Tau;
        A.Effort=Arc;
        A.Head=(1.-Alert)*Ramp(-.36,.46,FMath::Sin(T*2.2+Seed))*Active;
        break;
    }
    default: A.Valid=false; break;
    }
    return A;
}
}
