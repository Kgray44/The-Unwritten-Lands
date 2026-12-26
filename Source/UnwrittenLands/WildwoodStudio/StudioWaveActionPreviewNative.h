#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "StudioWaveActionPreview.h"
#include "StudioWaveActionRender.h"
#include "StudioWaveActionGpuNative.h"
#include "StudioGustStreamline.h"
#include "StudioSurfaceWindNative.h"
#include "Misc/Crc.h"
namespace WildwoodStudio::WaveActionPreviewNative {
inline bool Requested(){static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("StudioWaveActionPreview"));return MappedWaveNative::Requested()||Enabled;}
inline bool LinearSeedRequested(){static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("StudioWaveActionLinearSeed"));return MappedWaveNative::Requested()||Enabled;}
inline bool Scope(const AIsland& Isle){
    if(!Requested()||!Isle.StudioWorld||!Isle.HasAuthority()||!SurfaceWind::DetailScope(Isle))return false;
    if(MappedWaveNative::Scope(Isle.GetWorld(),Isle.HasAuthority()))return MappedWaveNative::Prepared(Isle.GetWorld());
    const TCHAR* Args=FCommandLine::Get();FString Profile;
    if(!FParse::Param(Args,TEXT("WildwoodStudioWaterPixelFootprintTrial"))||
       !FParse::Value(Args,TEXT("UserDir="),Profile))return false;
    for(const TCHAR* Flag:{TEXT("StudioDuffBedsMaterial"),TEXT("StudioDuffBedsGeometry"),TEXT("StudioPhotographicReliefTrial"),TEXT("StudioPhotographicReliefWitness"),TEXT("StudioPhotographicReliefUVRebase"),TEXT("StudioBermudaMediumSward"),TEXT("StudioBermudaConformingSward"),TEXT("StudioVendorGrassTrial"),TEXT("StudioDuffTileableRockTrial"),TEXT("StudioDuffHabitatOpticsWitness"),TEXT("StudioDuffHabitatOpticsTrial"),TEXT("StudioPveGapSurvey")})if(FParse::Param(Args,Flag))return false;
    FPaths::NormalizeDirectoryName(Profile);
    const FString Name=FPaths::GetCleanFilename(Profile);
    if(WaveActionGpuNative::Requested()&&(!LinearSeedRequested()||!GustFrontWitness::GPUStudyScope(Isle.GetWorld(),Isle.HasAuthority())))return false;
    return Name.Contains(TEXT("-WaveAction-"),ESearchCase::CaseSensitive)&&(!LinearSeedRequested()||Name.Contains(TEXT("-LinearSeed-"),ESearchCase::CaseSensitive));
}
// CPU-only explicit private research witness. Uses the already accepted
// actual owner grid; no second clock, no user save, renderer writes or
// substitute hydraulic/air state. Lifetime belongs to the existing texture owner.
class FPreviewOwner {
    WaveActionPreview::Session Study;
    WaveActionGpuNative::FAtlasOwner GPU;
    std::optional<WaveActionRender::Atlas> PreviousAtlas;
    bool bStarted=false,bHeld=false,bStationsStarted=false;
    uint32 Samples=0;
    void Hold(double Time,const TCHAR* Reason){
        if(!bHeld)UE_LOG(LogTemp,Warning,TEXT("STUDIO_WAVE_ACTION_PREVIEW_HOLD seconds=%.6f reason=%s measured_inland=0 renderer_bound=0"),Time,Reason);
        bHeld=true;GPU.Hold(Time,Reason);
    }
public:
    bool BeginGpu(UMaterialInstanceDynamic& MID){return GPU.Begin(MID);}
    void TickGpu(UMaterialInstanceDynamic& MID,double Time){GPU.Tick(MID,Time);}
    void StopGpu(UMaterialInstanceDynamic& MID){GPU.Stop(MID);}
    bool ReadbackGpu(const UMaterialInstanceDynamic& MID,double Now,const FString& Stage)const{return GPU.Readback(MID,Now,Stage);}
    void Observe(const AIsland& Isle,const SurfaceWind::Field& Air){
        if(!Requested()||bHeld)return;
        if(MappedWaveNative::Scope(Isle.GetWorld(),Isle.HasAuthority())&&!MappedWaveNative::State.Enabled)return;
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
            const bool Mapped=MappedWaveNative::Scope(Isle.GetWorld(),Isle.HasAuthority());
            const double DomainX=Mapped?MappedWaveNative::State.Origin.X*.01:12.,DomainY=Mapped?MappedWaveNative::State.Origin.Y*.01:0.;
            const auto D=WaveAction::BuildDomain(Air.Id.World,Air.Id.Terrain,11,DomainX,DomainY,2.,Hydro);
            if(!D){Hold(Air.Seconds,TEXT("hydraulic_domain"));return;}
            const auto Snap=WaveAction::FromOwner(*D,Air,C,Hydro,Seed);
            if(!Snap||!Study.Begin(*D,*Snap,Mode,FParse::Param(FCommandLine::Get(),TEXT("StudioWaveActionCPUStudy"))||WaveActionGpuNative::Requested())){Hold(Air.Seconds,TEXT("prior_or_shared_owner"));return;}
            bStarted=true;
            if(Mapped)MappedWaveNative::State.FirstAtlas=Air.Seconds;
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
        // CPU atlas ABI/wet topology proof. These station values use exact
        // latest state and a declared hypothetical footprint, never screen
        // pixels, shader data or an independent physical forcing.
        const auto Atlas=WaveActionRender::Pack(Study.Geometry(),*P);
        if(!Atlas){Hold(Air.Seconds,TEXT("render_atlas_contract"));return;}
        const auto& Domain=Study.Geometry();
        uint32 AtlasCRC=FCrc::MemCrc32(Atlas->RGBA.data(),int32(Atlas->RGBA.size()*sizeof(float)));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_WAVE_ACTION_ATLAS serial=%u seconds=%.6f world=%llu terrain=%llu geometry=%llu origin_m=%.3f,%.3f spacing_m=%.3f width=%d height=%d atlas_cpu_crc=%08x wet_cells=%u render_bound=0"),Samples,P->Seconds,uint64(Domain.World),uint64(Domain.Terrain),uint64(Atlas->Geometry),Domain.OriginX,Domain.OriginY,Domain.Dx,Atlas->Width,Atlas->Height,AtlasCRC,WetCount);
        if(PreviousAtlas&&GustStreamline::HasCorridor()){
            if(!bStationsStarted){UE_LOG(LogTemp,Display,TEXT("STUDIO_WAVE_ACTION_STATIONS_BEGIN serial=%u seconds=%.6f actual_corridor=1"),Samples,P->Seconds);bStationsStarted=true;}
            for(int32 StationIndex=0;StationIndex<3;++StationIndex){
                const FVector2D StationXY=GustStreamline::Station(StationIndex);
                const auto Peaks=WaveActionRender::Sample(Domain,*PreviousAtlas,*Atlas,StationXY.X,StationXY.Y,P->Seconds);
                double TotalVariance=0.,ResolvedVariance=0.,UnresolvedVariance=0.;
                if(Peaks){for(double Peak:*Peaks)TotalVariance+=.5*Peak*Peak;
                    const auto Partition=WaveAction::Partition(*Peaks,.02,0.,0.,.02);
                    if(!Partition){Hold(Air.Seconds,TEXT("station_partition"));return;}
                    ResolvedVariance=Partition->ResolvedVariance;UnresolvedVariance=Partition->UnresolvedVariance;
                    if(const auto* Local=Study.LocalInterval()){
                        const auto* Forcing=Study.LocalForcing();if(!Forcing||Forcing->Winds.size()!=Domain.Cells.size()){Hold(Air.Seconds,TEXT("local_forcing_identity"));return;}
                        // Same exact connected interpolation support as the CPU atlas.
                        const double U=(StationXY.X-Domain.OriginX)/Domain.Dx,V=(StationXY.Y-Domain.OriginY)/Domain.Dx;
                        const int CX=int(std::floor(U)),CY=int(std::floor(V)),DX=U-double(CX)>=.5?1:-1,DY=V-double(CY)>=.5?1:-1;
                        const double FX=std::abs(U-double(CX)-.5),FY=std::abs(V-double(CY)-.5);
                        const bool EX=Domain.Face(CX,CY,CX+DX,CY),EY=Domain.Face(CX,CY,CX,CY+DY);
                        const bool EDiag=EX&&EY&&Domain.Face(CX+DX,CY,CX+DX,CY+DY)&&Domain.Face(CX,CY+DY,CX+DX,CY+DY);
                        const std::array<double,4> Weights{(1.-FX)*(1.-FY),EX?FX*(1.-FY):0.,EY?FY*(1.-FX):0.,EDiag?FX*FY:0.};
                        const std::array<int,4> Xs{CX,CX+DX,CX,CX+DX},Ys{CY,CY,CY+DY,CY+DY};
                        for(int CellRole=0;CellRole<4;++CellRole){
                            const auto Slot=std::size_t(CellRole);if(Weights[Slot]<=0.)continue;
                            const auto CellIndex=Domain.Index(Xs[Slot],Ys[Slot]);const auto& Wind=Forcing->Winds[CellIndex];const auto& Cell=Domain.Cells[CellIndex];
                            FString BandRows;
                            for(int B=0;B<WaveAction::Bands;++B){const auto& R=(*Local)[CellIndex][std::size_t(B)];
                                BandRows+=FString::Printf(TEXT("%s%d:%.12f,%.12f,%.12f,%.12f,%.12f,%.12f,%.12f,%.12f,%.12f,%.12f"),B?TEXT(";"):TEXT(""),B,R.InitialJ,R.FinalJ,R.IncomingJ,R.OutgoingJ,R.BoundaryJ,R.ShoreJ,R.ViscousJ,R.LinearJ,R.ExponentialJ,R.SaturationJ);}
                            UE_LOG(LogTemp,Display,TEXT("STUDIO_WAVE_ACTION_CELL serial=%u station=%d cell=%d,%d weight=%.9f seconds=%.6f forcing_seconds=%.6f wet=%d depth_m=%.6f wind_mps=%.6f,%.6f fetch_m=%.6f band_j=%s"),Samples,StationIndex,Xs[Slot],Ys[Slot],Weights[Slot],P->Seconds,Forcing->Seconds,int32(Cell.Wet),Cell.DepthM,Wind.WX,Wind.WY,Wind.FetchM,*BandRows);
                        }
                        FString SlopeRows;
                        for(int B=0;B<WaveAction::Bands;++B){double BV=0.,RV=0.;for(int I=B*WaveAction::Directions;I<(B+1)*WaveAction::Directions;++I){const auto J=std::size_t(I);BV+=.5*(*Peaks)[J]*(*Peaks)[J];RV+=.5*Partition->ResolvedPeakSlope[J]*Partition->ResolvedPeakSlope[J];}
                            SlopeRows+=FString::Printf(TEXT("%s%d:%.6f,%.12f,%.12f,%.12f"),B?TEXT(";"):TEXT(""),B,WaveAction::Wavelength[std::size_t(B)],BV,RV,FMath::Max(0.,BV-RV));}
                        UE_LOG(LogTemp,Display,TEXT("STUDIO_WAVE_ACTION_STATION_BAND serial=%u station=%d bands=%s hypothetical_footprint_m=.02 actual_gpu_pixels=0"),Samples,StationIndex,*SlopeRows);
                    }
                }
                UE_LOG(LogTemp,Display,TEXT("STUDIO_WAVE_ACTION_STATION serial=%u station=%d seconds=%.6f xy_m=%.6f,%.6f valid=%d slope_variance=%.12f resolved_variance=%.12f unresolved_variance=%.12f hypothetical_footprint_m=.02 actual_gpu_pixels=0"),Samples,StationIndex,P->Seconds,StationXY.X,StationXY.Y,int32(bool(Peaks)),TotalVariance,ResolvedVariance,UnresolvedVariance);
            }
        }
        PreviousAtlas=Atlas;
        if(WaveActionGpuNative::Requested()&&!GPU.Push(Domain,*Atlas)){Hold(Air.Seconds,TEXT("gpu_atlas_upload_or_pair"));return;}
        // Only the separate exact GPU derivative can bind; CPU CRC is not GPU pixel evidence.
    }
};
}
#endif
