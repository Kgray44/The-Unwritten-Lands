#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "StudioWaveActionPreview.h"
#include "StudioSurfaceWindNative.h"
#include "Misc/Crc.h"
namespace WildwoodStudio::WaveActionPreviewNative {
inline bool Requested(){static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("StudioWaveActionPreview"));return Enabled;}
inline bool LinearSeedRequested(){static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("StudioWaveActionLinearSeed"));return Enabled;}
inline bool Scope(const AIsland& Isle){
    if(!Requested()||!Isle.StudioWorld||!Isle.HasAuthority()||!SurfaceWind::DetailScope(Isle))return false;
    const TCHAR* Args=FCommandLine::Get();FString Profile;
    if(!FParse::Param(Args,TEXT("WildwoodStudioWaterPixelFootprintTrial"))||
       !FParse::Value(Args,TEXT("UserDir="),Profile))return false;
    for(const TCHAR* Flag:{TEXT("StudioDuffBedsMaterial"),TEXT("StudioDuffBedsGeometry"),TEXT("StudioPhotographicReliefTrial"),TEXT("StudioPhotographicReliefWitness")})if(FParse::Param(Args,Flag))return false;
    FPaths::NormalizeDirectoryName(Profile);
    const FString Name=FPaths::GetCleanFilename(Profile);
    return Name.Contains(TEXT("-WaveAction-"),ESearchCase::CaseSensitive)&&(!LinearSeedRequested()||Name.Contains(TEXT("-LinearSeed-"),ESearchCase::CaseSensitive));
}
// CPU-only explicit private research witness. Uses the already accepted
// actual owner grid; no second clock, no user save, renderer writes or
// substitute hydraulic/air state. Lifetime belongs to the existing texture owner.
class FPreviewOwner {
    WaveActionPreview::Session Study;
    bool bStarted=false,bHeld=false;
    uint32 Samples=0;
    void Hold(double Time,const TCHAR* Reason){
        if(!bHeld)UE_LOG(LogTemp,Warning,TEXT("STUDIO_WAVE_ACTION_PREVIEW_HOLD seconds=%.6f reason=%s measured_inland=0 renderer_bound=0"),Time,Reason);
        bHeld=true;
    }
public:
    void Observe(const AIsland& Isle,const SurfaceWind::Field& Air){
        if(!Requested()||bHeld)return;
        if(!Scope(Isle)||!Air.Valid){Hold(Air.Seconds,TEXT("scope_or_owner"));return;}
        const double Began=FPlatformTime::Seconds();
        const auto Hydro=[&](double X,double Y)->WaveAction::Hydro{
            const FVector World(X*100.,Y*100.,0.);FCoastalWater Wet;double Floor=0.;
            // StudioGround returns true for valid dry samples as well; use
            // actual same physical planar water and bed, not missing= dry.
            if(!Isle.StudioGround(World,Floor,&Wet,nullptr))return {};
            if(Wet.Valid){
                if(!Wet.IsCreek||Wet.HasSwell||!FMath::IsFinite(Wet.SurfaceZ)||!FMath::IsFinite(Wet.MeanDepth))return {};
                return {true,true,Wet.MeanDepth*.01,Wet.SurfaceZ*.01};
            }
            const auto Local=Isle.GetActorTransform().InverseTransformPosition(World);
            const double Stage=Isle.GetActorTransform().TransformPosition(FVector(Local.X,Local.Y,Floor)).Z*.01;
            return {true,false,0.,Stage};
        };
        // Fixed small region covers all three actual corridor1 stations.
        // Origin never tracks player/camera; actual owner grid verifies fit.
        const auto Mode=LinearSeedRequested()?WaveActionPreview::SeedMode::PublishedLinearPressurePrior:WaveActionPreview::SeedMode::None;
        const auto C=WaveActionPreview::PriorCalibration(Mode);
        const auto Seed=[Mode](double,double,const WaveAction::Wind& W)->std::optional<WaveAction::Spectrum>{
            if(Mode==WaveActionPreview::SeedMode::PublishedLinearPressurePrior)return WaveActionLinearSeed::FromWind(W);
            return {};
        };
        if(!bStarted){
            const auto D=WaveAction::BuildDomain(Air.Id.World,Air.Id.Terrain,11,12.,0.,2.,Hydro);
            if(!D){Hold(Air.Seconds,TEXT("hydraulic_domain"));return;}
            const auto Snap=WaveAction::FromOwner(*D,Air,C,Hydro,Seed);
            if(!Snap||!Study.Begin(*D,*Snap,Mode)){Hold(Air.Seconds,TEXT("prior_or_shared_owner"));return;}
            bStarted=true;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_WAVE_ACTION_PREVIEW_BEGIN seconds=%.6f side=11 spacing_m=2 prior=phillips_hwang_equilibrium_fetch initial_theoretical=1 measured_inland=0 seed_source=%d current_solved=0 renderer_bound=0"),Air.Seconds,int32(LinearSeedRequested()));
        }else{
            const auto Snap=WaveAction::FromOwner(Study.Geometry(),Air,C,Hydro,Seed);
            if(!Snap||!Study.Observe(*Snap)){Hold(Air.Seconds,TEXT("causal_snapshot_or_ledger"));return;}
        }
        const auto P=Study.Read();if(!P){Hold(Air.Seconds,TEXT("spectral_readback"));return;}
        const uint32 CRC=FCrc::MemCrc32(P->SpectralRGBA.data(),int32(P->SpectralRGBA.size()*sizeof(float)));
        uint32 WetCount=0;for(float Mask:P->WetMask)WetCount+=uint32(Mask>0.f);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_WAVE_ACTION_PREVIEW_SAMPLE serial=%u seconds=%.6f held_forcing_seconds=%.6f width=%d height=%d bins=40 wet_cells=%u spectral_cpu_crc=%08x initial_j=%.9f current_j=%.9f wind_j=%.9f linear_seed_j=%.9f exponential_wind_j=%.9f viscous_j=%.9f saturation_j=%.9f shore_j=%.9f boundary_j=%.9f actual_owner=1 initial_theoretical=1 measured_inland=0 renderer_bound=0 seed_source=%d sample_ms=%.3f"),
            ++Samples,P->Seconds,Study.ForceTime(),P->Width,P->Height,WetCount,CRC,P->InitialJ,P->CurrentJ,P->WindJ,P->LinearSeedJ,P->ExponentialWindJ,P->ViscousJ,P->SaturationJ,P->ShoreJ,P->BoundaryJ,int32(P->LinearPressurePrior),1000.*(FPlatformTime::Seconds()-Began));
        // No native material binding. Actual per-pixel derivative partition
        // must be separately authored and measured, never inferred from CRC.
    }
};
}
#endif
