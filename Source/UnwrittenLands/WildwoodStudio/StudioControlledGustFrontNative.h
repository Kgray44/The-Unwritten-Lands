#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "StudioControlledGustFront.h"
#include "StudioWaterWeatherWitness.h"
#include "Engine/World.h"
namespace WildwoodStudio::GustFrontWitness {
inline bool Requested(){return MappedWaveNative::Requested()||FParse::Param(FCommandLine::Get(),TEXT("StudioControlledGustFront"));}
inline bool StrongRequested(){static const bool Strong=FParse::Param(FCommandLine::Get(),TEXT("StudioControlledGustStrong"));return MappedWaveNative::Requested()||Strong;}
inline bool Scope(UWorld* World,bool Authority){
    if(!Requested()||!World||!Authority||World->GetNetMode()!=NM_Standalone||!FApp::IsUnattended())return false;
    if(!WaterWeatherWitness::FixedWind(World,Authority).IsSet())return false;
    if(MappedWaveNative::Scope(World,Authority))return true;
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
    if(MappedWaveNative::Scope(World,Authority))return true;
    const TCHAR* Args=FCommandLine::Get();FString Profile,Corridor;
    if(!FParse::Param(Args,TEXT("StudioControlledGustDetail"))||
       !FParse::Value(Args,TEXT("StudioGustCorridorCandidate="),Corridor)||Corridor!=TEXT("1")||
       !FParse::Value(Args,TEXT("UserDir="),Profile))return false;
    FPaths::NormalizeDirectoryName(Profile);
    return FPaths::GetCleanFilename(Profile).Contains(TEXT("-Strong-"),ESearchCase::CaseSensitive);
}
// Independent no-screenshot CPU comparison; only an actual breezy owner
// runs the steady no-gust control. No normal weather or optical route changes.
inline bool CPUStudyRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioWaveActionCPUStudy"));}
inline bool SteadyControlRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioWaveActionSteadyControl"));}
inline bool CPUStudyScope(UWorld* World,bool Authority){
    if(!CPUStudyRequested()||!StrongScope(World,Authority))return false;
    const TCHAR* Args=FCommandLine::Get();FString Dir,Mode,Buffer;
    if(!FParse::Param(Args,TEXT("StudioWaveActionPreview"))||!FParse::Param(Args,TEXT("StudioWaveActionLinearSeed"))||
        !FParse::Param(Args,TEXT("WildwoodStudioWaterPixelFootprintTrial"))||
        !FParse::Value(Args,TEXT("StudioWaterWeather="),Mode)||Mode!=TEXT("breeze")||
        !FParse::Value(Args,TEXT("StudioGustSurfaceBuffer="),Buffer)||Buffer!=TEXT("Lit")||
        !FParse::Value(Args,TEXT("UserDir="),Dir))return false;
    FPaths::NormalizeDirectoryName(Dir);const FString Name=FPaths::GetCleanFilename(Dir);
    for(const TCHAR* Flag:{TEXT("StudioDuffBedsMaterial"),TEXT("StudioDuffBedsGeometry"),TEXT("StudioDuffTileableRockTrial"),TEXT("StudioPhotographicReliefTrial"),TEXT("StudioPhotographicReliefWitness"),TEXT("StudioPhotographicReliefUVRebase"),TEXT("StudioBermudaMediumSward"),TEXT("StudioBermudaConformingSward"),TEXT("StudioVendorGrassTrial"),TEXT("StudioDuffHabitatOpticsWitness"),TEXT("StudioDuffHabitatOpticsTrial"),TEXT("StudioPveGapSurvey")})
        if(FParse::Param(Args,Flag))return false;
    return Name.Contains(TEXT("-WaveAction-"),ESearchCase::CaseSensitive)&&Name.Contains(TEXT("-LinearSeed-"),ESearchCase::CaseSensitive)&&
        Name.Contains(TEXT("-CPUStudy-"),ESearchCase::CaseSensitive)&&
        ((!SteadyControlRequested()&&Name.Contains(TEXT("-GustStudy-"),ESearchCase::CaseSensitive)&&!Name.Contains(TEXT("-SteadyControl-"),ESearchCase::CaseSensitive))||
         (SteadyControlRequested()&&Name.Contains(TEXT("-SteadyControl-"),ESearchCase::CaseSensitive)&&!Name.Contains(TEXT("-GustStudy-"),ESearchCase::CaseSensitive)));
}
// Actual raster GPU study has the same fixed physical front and independent
// 60-second spinup, but never selects CPUStudy's no-series-capture path.
inline bool GPUStudyRequested(){return MappedWaveNative::Requested()||FParse::Param(FCommandLine::Get(),TEXT("StudioWaveActionGpuTrial"));}
inline bool GPUSteadyRequested(){return MappedWaveNative::Steady()||FParse::Param(FCommandLine::Get(),TEXT("StudioWaveActionGpuSteady"));}
inline bool GPUStudyScope(UWorld* World,bool Authority){
    if(!GPUStudyRequested()||CPUStudyRequested()||SteadyControlRequested()||!StrongScope(World,Authority))return false;
    if(MappedWaveNative::Scope(World,Authority))return MappedWaveNative::Prepared(World);
    const TCHAR* Args=FCommandLine::Get();FString Dir,Mode,Buffer;
    if(!FParse::Param(Args,TEXT("StudioWaveActionPreview"))||!FParse::Param(Args,TEXT("StudioWaveActionLinearSeed"))||
       !FParse::Param(Args,TEXT("WildwoodStudioWaterPixelFootprintTrial"))||
       !FParse::Value(Args,TEXT("StudioWaterWeather="),Mode)||(Mode!=TEXT("calm")&&Mode!=TEXT("breeze"))||
       !FParse::Value(Args,TEXT("StudioGustSurfaceBuffer="),Buffer)||(Buffer!=TEXT("Lit")&&Buffer!=TEXT("WorldNormal")&&Buffer!=TEXT("Roughness"))||
       !FParse::Value(Args,TEXT("UserDir="),Dir))return false;
    FPaths::NormalizeDirectoryName(Dir);const FString Name=FPaths::GetCleanFilename(Dir);
    return Name.Contains(TEXT("-WaveAction-"),ESearchCase::CaseSensitive)&&Name.Contains(TEXT("-LinearSeed-"),ESearchCase::CaseSensitive)&&Name.Contains(TEXT("-ActionGPU-"),ESearchCase::CaseSensitive)&&
        (GPUSteadyRequested()?(Mode==TEXT("breeze")&&Name.Contains(TEXT("-Steady-"),ESearchCase::CaseSensitive)):!Name.Contains(TEXT("-Steady-"),ESearchCase::CaseSensitive));
}
struct State {TWeakObjectPtr<UWorld> World;double Epoch=-1.;};
inline State& Scenario(){static State S;return S;}
// Arm once, only after the real native quiet gate. No position is passed:
// pulse starts at absolute world origin and follows prescribed wind axis.
inline bool Arm(UWorld* World,bool Authority,double Clock){
    if(!Scope(World,Authority)||!std::isfinite(Clock)||Clock<0.||(StrongRequested()&&!StrongScope(World,Authority)))return false;
    if((CPUStudyRequested()||SteadyControlRequested())&&(!CPUStudyScope(World,Authority)||Clock<60.||Clock>63.))return false;
    const double Spin=MappedWaveNative::Scope(World,Authority)?MappedWaveNative::Spinup(Clock):Clock;
    if(GPUStudyRequested()&&(!GPUStudyScope(World,Authority)||Spin<60.||Spin>63.))return false;
    auto& S=Scenario();if(S.Epoch>=0.)return false;
    S.World=World;S.Epoch=Clock;
    const bool Active=WaterWeatherWitness::FixedWind(World,Authority).GetValue().Size()>.001&&!SteadyControlRequested()&&!GPUSteadyRequested();
    if(MappedWaveNative::Scope(World,Authority))UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_ARM clock=%.6f actual_spinup=%.6f origin_m=%.6f,%.6f steady=%d owner_input=1 release=0"),Clock,Spin,MappedWaveNative::State.GustOrigin.X*.01,MappedWaveNative::State.GustOrigin.Y*.01,int32(GPUSteadyRequested()));
    if(GPUStudyRequested())UE_LOG(LogTemp,Display,TEXT("STUDIO_WAVE_ACTION_GPU_STUDY_ARM clock=%.6f steady_control=%d fixed_spinup_min_s=60 real_series_capture=1 actual_owner=1 actual_gpu_pixels=0"),Clock,int32(GPUSteadyRequested()));
    if(CPUStudyRequested())UE_LOG(LogTemp,Display,TEXT("STUDIO_WAVE_ACTION_CPU_STUDY_ARM clock=%.6f steady_control=%d no_series_capture=1 fixed_spinup_min_s=60 owner_input=1"),Clock,int32(SteadyControlRequested()));
    if(MappedWaveNative::Scope(World,Authority)){UE_LOG(LogTemp,Display,TEXT("STUDIO_CONTROLLED_GUST_FRONT_ARM seed=%u clock=%.6f origin_m=%.6f,%.6f direction=3,1 advection_ms=%.6f length_m=12 width_m=48 active=%d owner_input=1 flow_solved=0"),ControlledGustFront::Seed,Clock,MappedWaveNative::State.GustOrigin.X*.01,MappedWaveNative::State.GustOrigin.Y*.01,ControlledGustFront::Advection,int32(Active));}
    else{UE_LOG(LogTemp,Display,TEXT("STUDIO_CONTROLLED_GUST_FRONT_ARM seed=%u clock=%.6f origin_m=0,0 direction=3,1 advection_ms=%.6f length_m=12 width_m=48 active=%d owner_input=1 flow_solved=0"),ControlledGustFront::Seed,Clock,ControlledGustFront::Advection,int32(Active));}
    if(StrongRequested())UE_LOG(LogTemp,Display,TEXT("STUDIO_CONTROLLED_GUST_STRENGTH seed=%u fraction=%.6f model=shared_living_air active=%d owner_input=1"),ControlledGustFront::Seed,ControlledGustFront::StrongFraction,int32(Active));
    return true;
}
inline TOptional<float> OwnerEnvelope(UWorld* World,bool Authority,const FVector& Position,double Clock,float Lag){
    if(!Scope(World,Authority))return {};
    const auto& S=Scenario();
    if(SteadyControlRequested()&&CPUStudyScope(World,Authority))return 0.f;
    if(GPUSteadyRequested()&&GPUStudyScope(World,Authority))return 0.f;
    if(!WaterWeatherWitness::FixedWind(World,Authority).GetValue().Size()||!S.World.IsValid()||S.World.Get()!=World||S.Epoch<0.)return 0.f;
    const FVector Origin=MappedWaveNative::Scope(World,Authority)?MappedWaveNative::State.GustOrigin:FVector::ZeroVector;
    return float(ControlledGustFront::Envelope((Position.X-Origin.X)*.01,(Position.Y-Origin.Y)*.01,Clock-double(Lag)-S.Epoch));
}
}
#endif
