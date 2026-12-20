#pragma once
#include "WildShapes.h"
#include "WildTravel.h"
#include "WildClimb.h"
#include "WildGlade.h"
#include "TroutDart.h"
#include "LivingWilds.h"
#include "../Hydrology/WaterQuery.h"

namespace Wilds
{
inline constexpr double Tau=2.*UE_DOUBLE_PI;

inline Drift TroutTrip(const FWildSite& S,int I,double T)
{
    const auto Normal=Swim(S.Key,I,T,S.UpstreamCm,S.DownstreamCm);
    return S.TroutLeg.IsValidIndex(I) ? Dart::Sample(S.TroutLeg[I],T,Normal) : Normal;
}

inline Pose Motion(const AIsland& Land,const FWildSite& S,int Index,double T,
                   double Active,double Gust,const FVector& Breeze,const Drift* SurveyedTrip=nullptr)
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
        const auto Path=Seabird(S.Key,Index,T);
        const auto Ahead=Seabird(S.Key,Index,T+.08);
        const auto Later=Seabird(S.Key,Index,T+.32);
        A.Position+=Path.Along*F+Path.Across*L+
            (Path.Height+210.*Gust+265.*Alert-310.*A.Rest)*Z+Breeze*19.;
        double Bed;
        if (Land.FloorAt(A.Position,Bed))
            A.Position.Z=FMath::Max(A.Position.Z,Land.GetActorLocation().Z+Bed+370.);
        const FVector Heading=(Ahead.Along-Path.Along)*F+(Ahead.Across-Path.Across)*L;
        const FVector Future=(Later.Along-Ahead.Along)*F+(Later.Across-Ahead.Across)*L;
        A.Facing=(Heading+(Ahead.Height-Path.Height)*Z).Rotation();
        const double Bank=((Heading^Future).Z)/(Heading.Size()*Future.Size()+1.e-6);
        A.Facing.Roll=FMath::Clamp(-164.*Bank,-38.,38.);
        A.Effort=1.;
        A.Head=FMath::Max(.78*Alert,.035+.92*Ramp(.21,.77,FMath::Sin(T*1.55+Seed)+.36*A.Rest));
        break;
    }
    case Thrush:
    {
        const double Phase=S.FlightTime>0.f ? FMath::Clamp((T-S.Takeoff)/S.FlightTime,0.,1.) : 0.;
        const FVector Leg=S.Landing-S.Origin;
        const double Travel=Ramp(0.,1.,Phase);
        const double Lift=4.*Travel*(1.-Travel);
        const double Height=ThrushHeight(Leg.Size2D());
        A.Position+=Leg*Travel+(11.34*.452*(.94+.12*U)+Lift*Height)*Z;
        A.Facing=F.Rotation();
        if (S.FlightTime>0.f)
        {
            const FRotator Aim=Leg.Rotation();
            A.Facing.Yaw+=FMath::FindDeltaAngleDegrees(A.Facing.Yaw,Aim.Yaw)*Ramp(0.,.16,Phase);
            A.Facing.Pitch=Lift*FMath::Clamp(Aim.Pitch+28.*(1.-2.*Travel),-35.,35.);
        }
        A.Effort=Ramp(0.,.10,Phase)*(1.-Ramp(.85,1.,Phase));
        A.Head=FMath::Max(A.Effort,Alert*.3);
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
        A.Position.Z=100.*Base+14.+A.Effort*(FMath::Max(5.,Height+24.*FMath::Sin(1.81*Theta)+
            (Night?17.:6.)*FMath::Sin(4.4*Theta)+Alert*(Night?-49.:43.)));
        A.Facing=(-FMath::Sin(Theta)*F+FMath::Cos(Theta*1.43)*L).Rotation();
        A.Facing.Roll=17.*FMath::Cos(Theta);
        A.Glow=Active*(1.-.64*Alert)*Ramp(.53,.97,FMath::Sin(T*(2.51+U*.72)+Seed));
        break;
    }
    case Trout:
    {
        const auto Leg=SurveyedTrip ? *SurveyedTrip : TroutTrip(S,Index,T);
        A.Position+=F*Leg.Along+L*Leg.Across;
        const auto W=Confluence::At(Land,A.Position);
        A.Valid=W.Body==Confluence::EBody::Channel && W.SurfaceM.IsSet() && W.DepthM>.108;
        if (!A.Valid) break;
        A.Position.Z=100.*(W.BedM+FMath::Clamp(W.DepthM*(.65-.36*Alert+.04*A.Look),.046,W.DepthM-.061));
        FVector Current=F;
        if (W.DepthMeanEstimateMps && W.DepthMeanEstimateMps->SizeSquared()>.0025)
            Current=FVector(W.DepthMeanEstimateMps.GetValue(),0.).GetSafeNormal();
        A.Facing=F.Rotation();
        A.Facing.Yaw+=FMath::RadiansToDegrees(SwimYaw(Current|F,Current|L,Leg.Travel,Index));
        if (S.TroutLeg.IsValidIndex(Index))
        {
            const auto& Move=S.TroutLeg[Index];
            if (Move.Mode && T<Move.Start+Move.Duration)
            {
                const double DartPhase=(T-Move.Start)/Move.Duration;
                if (Move.Mode!=3)
                {
                    const double Course=F.Rotation().Yaw+FMath::RadiansToDegrees(FMath::Atan2(Move.ToY-Move.Y,Move.ToX-Move.X));
                    A.Facing.Yaw+=FMath::FindDeltaAngleDegrees(double(A.Facing.Yaw),Course)*(1.-Ramp(.78,1.,DartPhase));
                }
                A.Facing.Yaw=Move.StartYaw+FMath::FindDeltaAngleDegrees(Move.StartYaw,double(A.Facing.Yaw))*
                    Ramp(0.,.18,DartPhase);
            }
        }
        A.Facing.Yaw+=8.*FMath::Sin(T*2.+Seed)+12.*Alert;
        const FVector Body=A.Facing.Vector();
        const auto Nose=Confluence::At(Land,A.Position+Body*12.);
        const auto Tail=Confluence::At(Land,A.Position-Body*16.);
        A.Valid=Nose.Body==Confluence::EBody::Channel && Tail.Body==Confluence::EBody::Channel &&
            Nose.DepthM>.098 && Tail.DepthM>.098;
        if (A.Valid) A.Facing.Pitch=FMath::RadiansToDegrees(
            FMath::Atan2((Nose.BedM-Tail.BedM+Nose.SurfaceM.GetValue()-Tail.SurfaceM.GetValue())*.5,.28));
        A.Effort=FMath::Min(1.,.41+.26*Active+.33*Alert+.21*FMath::Abs(Leg.Travel));
        break;
    }
    case Deer:
        DeerPose(A,Land,S,Index,T,Active);
        break;
    case Squirrel:
        ClimbPose(A,S,T,Alert,Active);
        break;
    case Rabbit:
    {
        double Lift=0.,Step=0.;
        A.Position=S.RabbitPoint(T,&Lift,&Step);
        const double Arc=Lift/13.;
        A.Listen=FMath::Max(double(S.bHold && S.bAlarm),Ramp(0.,.055,Alert))*(1.-Arc);
        const auto Floor=Confluence::At(Land,A.Position);
        const FVector Head=FRotator(0.,S.RabbitYaw(T),0.).Vector();
        const auto Nose=Confluence::At(Land,A.Position+Head*17.);
        const auto Side=Confluence::At(Land,A.Position+(Z^Head)*12.);
        A.Valid=Floor.Body==Confluence::EBody::Dry && Nose.Body==Floor.Body && Side.Body==Floor.Body;
        const double Grade=(Nose.BedM-Floor.BedM)/.17;
        const double Cross=(Side.BedM-Floor.BedM)/.12;
        if (A.Valid) A.Ground=FRotationMatrix::MakeFromXY(Head+Z*Grade,(Z^Head)+Z*Cross).ToQuat();
        const auto Legs=Footfall(Type,T,Grade,Cross,Alert,Active,0.,false,false);
        A.Position.Z=100.*Floor.BedM+11.82*(.94+.12*U)+.12+Arc*13.;
        A.Facing=Head.Rotation();
        A.Facing.Pitch=FMath::RadiansToDegrees(Legs.Pitch)+11.*FMath::Sin(Tau*Step);
        A.Facing.Roll=FMath::RadiansToDegrees(Legs.Roll);
        A.Beat=Step*Tau;
        A.Effort=Arc;
        A.Look*=1.-.9*A.Listen;
        const double Vigilance=FMath::Max3(Alert,A.Listen,Arc);
        A.Rest*=1.-Vigilance;
        A.Head=(1.-Vigilance)*Ramp(-.36,.46,FMath::Sin(T*2.2+Seed))*Active;
        if (S.RabbitLeg.Num() && (S.RabbitLeg[0].bLow || S.RabbitLeg[0].InitialDuck>0.f))
        {
            // Remain a full-size, observable animal inside a physical
            // arch. Fold the ears and duck instead of hiding the mesh.
            const auto& Leg=S.RabbitLeg[0];
            const double Duck=Leg.Crouch(T);
            A.Head=Coast::Mix(A.Head,.68,Duck);
            A.Rest=Coast::Mix(A.Rest,1.,Duck);
            A.Look*=1.-Duck;
            A.Listen*=1.-Duck;
            if (Leg.bLow) A.Facing.Pitch-=11.*FMath::Sin(Tau*Step);
        }
        break;
    }
    default: A.Valid=false; break;
    }
    return A;
}
}
