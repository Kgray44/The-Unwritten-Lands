#pragma once
#include "WildSenses.h"

namespace Wilds
{
// A thrush flies to a real dry landing and folds its wings. A nearby
// walker can flush it again after it arrives. Only the authority chooses
// the endpoint, so a late observer reconstructs the same flight.
inline bool LandThrush(FWildSite& Site,double Now)
{
    if (Site.FlightTime<=0.f || Now<Site.Takeoff+Site.FlightTime) return false;
    Site.Forward=(Site.Landing-Site.Origin).GetSafeNormal2D();
    Site.Origin=Site.Landing;
    Site.FlightTime=0.f;
    Site.NextForage=Now+14.+29.*PathUnit(Site.Key,Site.Serial,193u);
    ++Site.Serial;
    return true;
}

inline bool FlushThrush(UWorld& World,const AIsland& Land,FWildSite& Site,double Now,
                         TConstArrayView<Walker> Players,bool Threat)
{
    if (Site.FlightTime>0.f) return false;
    // Retry a blocked takeoff at low frequency, with a new set of rays.
    if (Threat)
    {
        if (Now<Site.RetryFlight) return false;
    }
    else
    {
        if (Now<Site.NextForage) return false;
        Site.NextForage=Now+12.+24.*PathUnit(Site.Key,Site.Serial,71u);
        if (Land.ClimateAt(Now).Elevation<1. || Land.RainAt(Site.Origin,Now)>.6) return false;
    }

    const FVector Start=Site.Origin;
    const FVector Up=FVector::UpVector;
    const FCollisionObjectQueryParams StaticObjects(ECC_WorldStatic);
    FVector Heading=Site.Forward;
    double Nearest=1.e12;
    for (const auto& Observer:Players)
    {
        const double Range=FVector::DistSquared2D(Observer.Feet,Start);
        if (Range>=Nearest || Range<1.) continue;
        Nearest=Range;
        if (Threat) Heading=(Start-Observer.Feet).GetSafeNormal2D();
    }
    const int64_t Epoch=int64_t(Now*2.);
    const double Offset=PathUnit(Site.Key,Epoch,713u)-.5;
    for (int I=0;I<7;++I)
    {
        const double Spread=Threat ? 23. : 52.;
        const double Yaw=Spread*(Offset+(I%2 ? 1. : -1.)*((I+1)/2));
        const FVector Axis=Heading.RotateAngleAxis(Yaw,Up);
        const double Length=(Threat ? 900. : 480.)+510.*PathUnit(Site.Key,Epoch,137u+uint32(I));
        const FVector Goal=Start+Length*Axis;
        bool Clear=true;
        for (const auto& Visitor:Players)
        {
            const double Before=FVector::DistSquared2D(Visitor.Feet,Start);
            const double After=FVector::DistSquared2D(Visitor.Feet,Goal);
            if (After<490000. || (Threat && Before<1000000. && After<Before+90000.))
            { Clear=false; break; }
        }
        if (!Clear) continue;
        const auto Soil=Confluence::At(Land,Goal);
        if (Soil.Body!=Confluence::EBody::Dry || Soil.BedM<2.) continue;
        const FVector Base(Goal.X,Goal.Y,100.*Soil.BedM);
        FHitResult Ground;
        if (!World.LineTraceSingleByObjectType(Ground,Base+Up*280.,Base-Up*20.,StaticObjects) ||
            Ground.bStartPenetrating || Ground.ImpactNormal.Z<.76 ||
            FMath::Abs(Ground.ImpactPoint.Z-Start.Z)>.49*Length) continue;
        const FVector End=Ground.ImpactPoint;
        // Check consecutive chords of the same arch used by Motion.
        // Eight chords deviate from this parabola by at most 4.3 cm.
        FVector Prior=Start+Up*16.;
        for (int K=1;K<=8;++K)
        {
            const double U=K*.125;
            const FVector Next=Start+(End-Start)*U+Up*(16.+4.*U*(1.-U)*ThrushHeight(Length));
            if (World.SweepTestByObjectType(Prior,Next,FQuat::Identity,StaticObjects,
                FCollisionShape::MakeSphere(13.f))) {Clear=false;break;}
            Prior=Next;
        }
        if (!Clear) continue;
        Site.Landing=End;
        Site.Takeoff=Now;
        Site.FlightTime=float(Length/(Threat?620.:455.));
        ++Site.Serial;
        return true;
    }
    if (Threat) Site.RetryFlight=Now+.55;
    else Site.NextForage=Now+11.;
    return false;
}
}
