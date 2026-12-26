#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Horizon.h"
#include "../Atmosphere/LivingField.h"
#include "StudioSurfaceWindField.h"
#include "StudioArtWaterGeometryCache.h"
#include "StudioControlledGustFrontNative.h"
#include "StudioHanamiPreview02Native.h"
#include "StudioRoute.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
namespace WildwoodStudio::SurfaceWind {
// A native read-only bridge, not a second weather model. Diagnostic scope
// intentionally has no material writes until real texture/MSAA qualification.
// Explicit Art-only lake patch: no diagnostic gust/front override and no
// second weather/phase owner. Central typed manifest must separately admit.
inline bool ArtLocalRequested(){return HanamiOwnerProductionFlag(TEXT("StudioHanamiPreview02ArtLocalWater"));}
inline bool ArtLocalScope(const UWorld* World,bool Authority){
    if(!World||!World->IsGameWorld()||World->GetNetMode()!=NM_Standalone||!Authority||IsRunningCommandlet())return false;
    if(HanamiPreview05Owner())return Visiting(World)&&ArtLocalRequested()&&HanamiPreview02ArtOverhaul()&&!MappedWaveNative::Requested();
    if(!FApp::IsUnattended())return false;
    const auto* Args=FCommandLine::Get();
    return ArtLocalRequested()&&HanamiPreview02ArtOverhaul()&&HanamiPreview02GroupedScope()&&
        FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Param(Args,TEXT("StudioHanamiPreview02DielectricWater"))&&
        FParse::Param(Args,TEXT("StudioHanamiPreview02FreshwaterScattering"))&&!MappedWaveNative::Requested()&&
        !FParse::Param(Args,TEXT("StudioWaveActionGpuTrial"))&&!FParse::Param(Args,TEXT("StudioControlledGustDetail"));
}
inline bool WitnessScope(const UWorld* World,bool Authority){
    if(!World||!World->IsGameWorld()||World->GetNetMode()!=NM_Standalone||!Authority||IsRunningCommandlet())return false;
    if(HanamiPreview05Owner())return ArtLocalScope(World,Authority);
    if(!FApp::IsUnattended())return false;
    if(ArtLocalRequested())return ArtLocalScope(World,Authority);
    if(MappedWaveNative::Scope(World,Authority))return true;
    FString Profile;const auto* Args=FCommandLine::Get();
    for(const TCHAR* Flag:{TEXT("game"),TEXT("RenderOffscreen"),TEXT("WaymarkTest"),TEXT("WayfinderReview"),TEXT("WildwoodStudioProject"),TEXT("WildwoodStudioCoverage"),TEXT("StudioWaterLocalAirWitness"),TEXT("SaveToUserDir")})if(!FParse::Param(Args,Flag))return false;
    if(!FParse::Value(Args,TEXT("UserDir="),Profile)||FPaths::IsRelative(Profile))return false;
    FPaths::NormalizeDirectoryName(Profile);
    return FPaths::IsSamePath(FPaths::GetPath(Profile),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Profile).StartsWith(TEXT("WayfinderTest-Studio-Coverage-WaterAB-"));
}
inline Node SampleOwnerNode(const AIsland& Isle,double X,double Y,double T,double CenterZ,const FVector2D& OwnerMean){
        Node N;N.X=X;N.Y=Y;N.Seconds=T;
        FVector P(X*100.,Y*100.,CenterZ);
        const auto Contact=Isle.SampleEnvironment(P);
        if(!Contact.bValid||!FMath::IsNearlyEqual(Contact.ServerSeconds,T,.001))return N;
        // True water stage plus half a metre (near-surface air), or actual
        // land surface plus half a metre for the interpolant's shore halo.
        P.Z=(Contact.Water.Valid?Contact.Water.SurfaceZ:Contact.FloorZ)+50.;
        auto Here=Isle.SampleEnvironment(P);
        if(!Here.bValid||!FMath::IsNearlyEqual(Here.ServerSeconds,T,.001))return N;
        Here.ServerSeconds=T;Here.Wind=OwnerMean;Here.Gust=Isle.GustAt(P,T);
        Here.Rain=Isle.RainAt(P,T);Here.Wetness=Isle.GroundWetness(T);Here.Climate=Isle.ClimateAt(T);
        const auto Air=Isle.SampleAtmosphere(P,Here);
        if(!Air.Valid)return N;
        N.Id={Air.Id.World,Air.Id.TerrainRevision,Air.Id.WeatherRevision,Air.Id.CanopyRevision};
        N.Seconds=Air.Seconds;N.WindX=Air.Wind.x;N.WindY=Air.Wind.y;N.Gust=Air.GustEnvelope;N.Wet=Contact.Water.Valid;
        N.FetchM=UpwindFetch(X,Y,N.WindX,N.WindY,{N.Wet,Contact.Water.SurfaceZ*.01},[&](double FX,double FY){
            const auto Read=[&]{const auto Actual=Isle.WaterAt(FVector(FX*100.,FY*100.,P.Z),T);
                return FetchContact{Actual.Valid,Actual.SurfaceZ*.01};};
            if(auto* Cache=ActiveArtGeometry;Cache&&Cache->Matches(&Isle,N.Id.World,N.Id.Terrain))
                return Cache->Fetch(FX,FY,P.Z,Read);
            return Read();
        });
        N.Valid=true;return N;
}
inline bool DetailRequested(){return MappedWaveNative::Requested()||FParse::Param(FCommandLine::Get(),TEXT("StudioControlledGustDetail"));}
inline bool DetailScope(const AIsland& Isle){
    if(!DetailRequested()||!GustFrontWitness::Scope(Isle.GetWorld(),Isle.HasAuthority()))return false;
    if(MappedWaveNative::Scope(Isle.GetWorld(),Isle.HasAuthority()))return MappedWaveNative::Prepared(Isle.GetWorld());
    FString Expected;
    // Exact previously proven physical corridor, no moving camera/ROI anchor.
    return FParse::Value(FCommandLine::Get(),TEXT("StudioGustCorridorCandidate="),Expected)&&Expected==TEXT("1");
}
inline bool BuildOwnerGrid(const AIsland& Isle,const FVector& WorldCenter,Field& Grid,FArtWaterGeometryCache* Geometry=nullptr){
    if(!WitnessScope(Isle.GetWorld(),Isle.HasAuthority()))return false;
    const auto* Clock=Isle.GetWorld()->GetGameState();
    const double Time=Clock?Clock->GetServerWorldTimeSeconds():Isle.GetWorld()->GetTimeSeconds();
    const auto OwnerMean=Isle.WindAt(Time);
    const auto Sample=[&](double X,double Y,double T){return SampleOwnerNode(Isle,X,Y,T,WorldCenter.Z,OwnerMean);};
    if(DetailRequested()){
        if(!DetailScope(Isle))return false;
        if(MappedWaveNative::Scope(Isle.GetWorld(),Isle.HasAuthority()))return Grid.Build(MappedWaveNative::State.Center.X*.01,MappedWaveNative::State.Center.Y*.01,Time,Sample,4.);
        // 32m diagnostic grid centered on fixed world geography. All three
        // previously proven 3m wet station patches lie strictly inside.
        return Grid.Build(20.,8.,Time,Sample,4.);
    }
    if(ArtLocalScope(Isle.GetWorld(),Isle.HasAuthority())){
        FArtWaterGeometryScope GeometryScope(Geometry,WorldCenter);
        FPreview02ClimateAdmissionScope ClimateScope(Isle.GetWorld(),Isle.HasAuthority());
        // Exact registered-canopy coverage may be unavailable at some shore
        // halo nodes. Never mix different canopy/world generations, and never
        // call unknown canopy open. Keep only the fixed wet center's actual
        // identity; incompatible nodes remain invalid in the texture.
        const auto CenterNode=Sample(WorldCenter.X*.01,WorldCenter.Y*.01,Time);
        if(!CenterNode.Valid||!CenterNode.Wet||!CenterNode.Id.Valid()){
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_LOCAL_WATER_CENTER_HOLD clock=%.6f center_xy_m=%.6f,%.6f valid=%d wet=%d identity=%d release=0"),Time,WorldCenter.X*.01,WorldCenter.Y*.01,int32(CenterNode.Valid),int32(CenterNode.Wet),int32(CenterNode.Id.Valid()));
            return false;
        }
        unsigned Missing=0;
        const auto SameOwner=[&](double X,double Y,double T){
            const auto N=Sample(X,Y,T);
            if(!N.Valid||!(N.Id==CenterNode.Id)){++Missing;return Node{};}
            return N;
        };
        const bool Valid=Grid.Build(WorldCenter.X*.01,WorldCenter.Y*.01,Time,SameOwner);
        if(!ClimateScope.Stable())return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_LOCAL_WATER_FIELD clock=%.6f center_canopy_revision=%llu canopy_known=%d excluded_nodes=%u valid_nodes=%u wet_nodes=%u fixed_owner=1 release=0 frame=%llu height_hits=%u height_misses=%u fetch_hits=%u fetch_misses=%u climate_admission_uses=%u climate_admission_ms=%.3f climate_frozen=%d"),Time,uint64(CenterNode.Id.Canopy),int32(CenterNode.Id.Canopy!=0),Missing,Grid.ValidCount,Grid.WetCount,GFrameCounter,Geometry?Geometry->HeightHits:0u,Geometry?Geometry->HeightMisses:0u,Geometry?Geometry->FetchHits:0u,Geometry?Geometry->FetchMisses:0u,ClimateScope.Uses,ClimateScope.AdmissionMs,int32(ClimateScope.Frozen));
        return Valid&&Grid.WetCount>=2;
    }
    return Grid.Build(WorldCenter.X*.01,WorldCenter.Y*.01,Time,Sample);
}
inline bool Read(const AIsland& Isle,const FVector& WorldCenter,const FString& Stage){
    Field Grid;if(!BuildOwnerGrid(Isle,WorldCenter,Grid))return false;
    const double Time=Grid.Seconds;
    double Min=50.,Max=0.,GMin=1.,GMax=0.,KnotError=0.;unsigned Wet=0;
    for(const auto& N:Grid.Nodes)if(N.Valid&&N.Wet){
        ++Wet;const double Speed=std::hypot(N.WindX,N.WindY);
        Min=std::min(Min,Speed);Max=std::max(Max,Speed);GMin=std::min(GMin,N.Gust);GMax=std::max(GMax,N.Gust);
        const auto Q=Grid.Query(N.X,N.Y,Time,Grid.Id);if(!Q.Valid)return false;
        KnotError=std::max(KnotError,std::hypot(Q.WindX-N.WindX,Q.WindY-N.WindY));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_WATER_LOCAL_AIR_NODE stage=%s xy_m=%.3f,%.3f wind_ms=%.6f,%.6f gust=%.6f measured_fetch_m=%.3f optical_response=%.6f near_surface_m=.5 actual_owner=1"),*Stage,N.X,N.Y,N.WindX,N.WindY,N.Gust,N.FetchM,OpticalResponse(N));
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_WATER_LOCAL_AIR stage=%s clock=%.6f wet_nodes=%u valid_nodes=%u wind_min_ms=%.6f wind_max_ms=%.6f gust_min=%.6f gust_max=%.6f knot_error_ms=%.9f actual_owner=1 material_bound=0 flow_solved=0"),*Stage,Time,Wet,Grid.ValidCount,Min,Max,GMin,GMax,KnotError);
    return Wet>=2&&KnotError<=.000001;
}
}
#endif
