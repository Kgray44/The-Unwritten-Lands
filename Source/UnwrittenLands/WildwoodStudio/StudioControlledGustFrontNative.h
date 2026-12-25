#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "StudioControlledGustFront.h"
#include "StudioWaterWeatherWitness.h"
#include "Engine/World.h"
namespace WildwoodStudio::GustFrontWitness {
inline bool Requested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioControlledGustFront"));}
inline bool StrongRequested(){static const bool Strong=FParse::Param(FCommandLine::Get(),TEXT("StudioControlledGustStrong"));return Strong;}
inline bool Scope(UWorld* World,bool Authority){
    if(!Requested()||!World||!Authority||World->GetNetMode()!=NM_Standalone||!FApp::IsUnattended())return false;
    if(!WaterWeatherWitness::FixedWind(World,Authority).IsSet())return false;
    const TCHAR* Args=FCommandLine::Get();
    for(const TCHAR* Flag:{TEXT("StudioWaterGustSeries"),TEXT("StudioGustStreamlineWitness"),TEXT("StudioWaterLocalAirWitness")})
        if(!FParse::Param(Args,Flag))return false;
    if(FParse::Param(Args,TEXT("WildwoodStudioWaterLocalAirSpectrumTrial"))==FParse::Param(Args,TEXT("WildwoodStudioWaterPixelFootprintTrial")))return false;
    FString Dir;if(!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
    FPaths::NormalizeDirectoryName(Dir);
    return FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-WaterAB-GustSeries-"));
}
inline bool StrongScope(UWorld* World,bool Authority){
    if(!(StrongRequested()&&Scope(World,Authority)))return false;
    const TCHAR* Args=FCommandLine::Get();FString Profile,Corridor;
    if(!FParse::Param(Args,TEXT("StudioControlledGustDetail"))||
       !FParse::Value(Args,TEXT("StudioGustCorridorCandidate="),Corridor)||Corridor!=TEXT("1")||
       !FParse::Value(Args,TEXT("UserDir="),Profile))return false;
    FPaths::NormalizeDirectoryName(Profile);
    return FPaths::GetCleanFilename(Profile).Contains(TEXT("-Strong-"),ESearchCase::CaseSensitive);
}
struct State {TWeakObjectPtr<UWorld> World;double Epoch=-1.;};
inline State& Scenario(){static State S;return S;}
// Arm once, only after the real native quiet gate. No position is passed:
// pulse starts at absolute world origin and follows prescribed wind axis.
inline bool Arm(UWorld* World,bool Authority,double Clock){
    if(!Scope(World,Authority)||!std::isfinite(Clock)||Clock<0.||(StrongRequested()&&!StrongScope(World,Authority)))return false;
    auto& S=Scenario();if(S.Epoch>=0.)return false;
    S.World=World;S.Epoch=Clock;
    const bool Active=WaterWeatherWitness::FixedWind(World,Authority).GetValue().Size()>.001;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_CONTROLLED_GUST_FRONT_ARM seed=%u clock=%.6f origin_m=0,0 direction=3,1 advection_ms=%.6f length_m=12 width_m=48 active=%d owner_input=1 flow_solved=0"),ControlledGustFront::Seed,Clock,ControlledGustFront::Advection,int32(Active));
    if(StrongRequested())UE_LOG(LogTemp,Display,TEXT("STUDIO_CONTROLLED_GUST_STRENGTH seed=%u fraction=%.6f model=shared_living_air active=%d owner_input=1"),ControlledGustFront::Seed,ControlledGustFront::StrongFraction,int32(Active));
    return true;
}
inline TOptional<float> OwnerEnvelope(UWorld* World,bool Authority,const FVector& Position,double Clock,float Lag){
    if(!Scope(World,Authority))return {};
    const auto& S=Scenario();
    if(!WaterWeatherWitness::FixedWind(World,Authority).GetValue().Size()||!S.World.IsValid()||S.World.Get()!=World||S.Epoch<0.)return 0.f;
    return float(ControlledGustFront::Envelope(Position.X*.01,Position.Y*.01,Clock-double(Lag)-S.Epoch));
}
}
#endif
