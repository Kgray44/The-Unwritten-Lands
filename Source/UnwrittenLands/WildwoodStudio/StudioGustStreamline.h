#pragma once
// Test-only station mapping. Identical paired calm/breeze locations;
// actual prescribed breeze direction is checked against the live owner.
#include "CoreMinimal.h"
#include "StudioGustCorridor.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "StudioMappedWaveNative.h"
#endif
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
namespace WildwoodStudio::GustStreamline {
inline bool Requested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioGustStreamlineWitness"));}
// Ephemeral private-process diagnostic selection: written once by the
// authoritative HUD preflight, read by the existing native telemetry owner.
inline bool CorridorSelected=false;
inline unsigned CorridorIndex=GustCorridor::CandidateCount;
inline bool HasCorridor(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(MappedWaveNative::Requested())return MappedWaveNative::State.Ready;
#endif
    return !Requested()||CorridorSelected;}
inline bool SelectCorridor(unsigned Index){
    if(!Requested()||CorridorSelected||Index>=GustCorridor::CandidateCount)return false;
    CorridorIndex=Index;CorridorSelected=true;return true;
}
inline FVector2D Station(int32 Index)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(MappedWaveNative::Requested()){const auto P=MappedWaveNative::State.Stations[std::size_t(Index)]*.01;return FVector2D(P.X,P.Y);}
#endif
    if(!Requested()){constexpr double XY[3][2]={{16.,8.},{24.,8.},{32.,16.}};return FVector2D(XY[Index][0],XY[Index][1]);}
    const auto S=GustCorridor::Station(GustCorridor::Start(CorridorIndex),static_cast<unsigned>(Index));
    return FVector2D(S.X,S.Y);
}
inline bool MeanMatches(const FVector2D& Wind)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(MappedWaveNative::Requested())return Wind.Size()>=.1&&FVector2D::DotProduct(Wind.GetSafeNormal(),FVector2D(3.,1.).GetSafeNormal())>=.9998;
#endif
    if(!Requested())return true;
    FString Mode;
    if(!FParse::Value(FCommandLine::Get(),TEXT("StudioWaterWeather="),Mode))return false;
    return Mode==TEXT("calm")?Wind.Size()<=.001:
           Mode==TEXT("breeze")&&Wind.Size()>=.1&&FVector2D::DotProduct(Wind.GetSafeNormal(),FVector2D(3.,1.).GetSafeNormal())>=.9998;
}
struct QuietLeadIn
{
    double First=-1.,Previous=-1.,Deadline=-1.;
    int32 Count=0;
    bool Observe(double Now,bool AllQuiet)
    {
        if(Deadline<0.)Deadline=Now+45.;
        if(!AllQuiet){Count=0;First=Previous=-1.;return false;}
        if(Previous>=0.&&Now-Previous<.095)return false;
        if(Previous<0.||Now-Previous>.18){Count=0;First=Now;}
        Previous=Now;++Count;
        return Count>=10&&Now-First>=.9;
    }
    bool Expired(double Now)const{return Deadline>=0.&&Now>Deadline;}
};
}
