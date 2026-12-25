#pragma once
#include "../Horizon.h"
#include "../Atmosphere/LivingField.h"
#include "../Radiance/Microclimate.h"
#include "StudioRoute.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/UObjectIterator.h"

namespace WildwoodStudio::MicroclimateNative
{
namespace Model=Radiance::Microclimate;
inline bool Requested(){FString Value;const auto* Args=FCommandLine::Get();return FParse::Param(Args,TEXT("StudioMicroclimateFogTrial"))||FParse::Value(Args,TEXT("StudioMicroclimateFogTrial="),Value);}
inline bool Scope(const AIsland& Isle)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FString Profile,Value;const auto* Args=FCommandLine::Get();
    if(!Requested()||FParse::Value(Args,TEXT("StudioMicroclimateFogTrial="),Value)||!Isle.HasAuthority()||!Isle.GetWorld()||!Visiting(Isle.GetWorld())||
       Isle.GetWorld()->GetNetMode()!=NM_Standalone||LocalPreviewRequested()||!FApp::IsUnattended()||IsRunningCommandlet()||
       !FParse::Param(Args,TEXT("WildwoodStudioCoverage"))||!FParse::Param(Args,TEXT("WaymarkTest"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||
       !FParse::Param(Args,TEXT("SaveToUserDir"))||!FParse::Value(Args,TEXT("UserDir="),Profile)||FPaths::IsRelative(Profile))return false;
    // The actual Studio authored global component starts disabled. Its existing
    // Lighting.Begin owner leases the unchanged reference-volume bit before us.
    // Require that same canonical lease in both private comparison arms; this
    // local owner never toggles, retunes or duplicates the global component.
    if(!FParse::Param(Args,TEXT("StudioReferenceVolume"))||FParse::Value(Args,TEXT("StudioReferenceVolume="),Value)||
       !FParse::Param(Args,TEXT("StudioLightingReadback")))return false;
    for(const TCHAR* Flag:{TEXT("StudioTransportSequence"),TEXT("StudioReferenceGrade"),TEXT("StudioReferenceKey"),TEXT("StudioDirectKeyTrial"),TEXT("StudioDirectKeyWitness"),TEXT("StudioGIScreenTraceSequence"),TEXT("StudioHighlightContrastTrial"),TEXT("StudioHighlightContrastWitness"),TEXT("RadianceForest"),TEXT("RadianceShafts"),TEXT("RadianceCloudShadow"),TEXT("NoRadianceForest"),TEXT("StudioMaterialMatched"),TEXT("StudioLumenGeometryDiagnostics"),TEXT("StudioSurfaceReadback"),TEXT("StudioHanamiThe8FloorWitness"),TEXT("StudioHanamiThe8MotionWitness"),TEXT("StudioControlledGustDetail")})if(FParse::Param(Args,Flag))return false;
    if(FParse::Value(Args,TEXT("StudioShaftPhaseStudy="),Value))return false;
    FPaths::NormalizeDirectoryName(Profile);
    const auto Name=FPaths::GetCleanFilename(Profile);
    return FPaths::IsSamePath(FPaths::GetPath(Profile),TEXT("D:/UnwrittenLands/Tests"))&&
       (Name.StartsWith(TEXT("WayfinderTest-Studio-Coverage-Microclimate-"))||Name.StartsWith(TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-Microclimate-")));
#else
    return false;
#endif
}
struct FSite
{
    Model::Site Site;
    Model::State State;
    TWeakObjectPtr<ULocalFogVolumeComponent> Component;
};
struct FOwner
{
    std::vector<Model::Site> Candidates;
    TArray<FSite> Mists;
    bool Enabled=false,Planned=false,Failed=false;
    int32 Cursor=0;
    double NextSurvey=0.,NextWeather=0.,NextLog=0.;
    static int32 CVar(const TCHAR* Name){const auto* C=IConsoleManager::Get().FindConsoleVariable(Name);return C?C->GetInt():-1;}
    static float FloatCVar(const TCHAR* Name){const auto* C=IConsoleManager::Get().FindConsoleVariable(Name);return C?C->GetFloat():-1.f;}
    bool Begin(AIsland& Isle,const UExponentialHeightFogComponent* Existing)
    {
        if(!Requested())return true;
        if(!Scope(Isle)){UE_LOG(LogTemp,Error,TEXT("STUDIO_MICROCLIMATE_FAIL disposable scope or canonical baseline lease missing"));return false;}
        if(!Existing||!Existing->bEnableVolumetricFog||CVar(TEXT("r.LocalFogVolume"))!=1||
          CVar(TEXT("r.SupportLocalFogVolumes"))!=1||CVar(TEXT("r.VolumetricFog"))!=1||
          CVar(TEXT("r.LocalFogVolume.RenderIntoVolumetricFog"))!=1){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_MICROCLIMATE_FAIL native_local=%d support_local=%d global_component=%d volumetric=%d voxel=%d"),CVar(TEXT("r.LocalFogVolume")),CVar(TEXT("r.SupportLocalFogVolumes")),int32(Existing&&Existing->bEnableVolumetricFog),CVar(TEXT("r.VolumetricFog")),CVar(TEXT("r.LocalFogVolume.RenderIntoVolumetricFog")));
            return false;
        }
        // Original LivingLandscape route already owns world local volumes.
        // Studio is a distinct world; never stack on an existing local owner.
        for(TObjectIterator<ULocalFogVolumeComponent> It;It;++It)if(It->GetWorld()==Isle.GetWorld()&&It->IsRegistered())return false;
        Enabled=true;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_MICROCLIMATE_SCOPE existing_global_fog=1 reference_volume_lease=1 local_native_api=1 existing_local_count=0 global_start_cm=%.3f volumetric_density_clamp=%.6f native_voxel_setting=1 actual_gpu_qualification=0"),FloatCVar(TEXT("r.LocalFogVolume.GlobalStartDistance")),FloatCVar(TEXT("r.LocalFogVolume.MaxDensityIntoVolumetricFog")));
        return true;
    }
    static Model::Weather SampleWeather(AIsland& Isle,const FVector& P,double Now)
    {
        const auto C=Isle.SampleEnvironment(P);
        if(!C.bValid||FMath::Abs(C.ServerSeconds-Now)>.12)return {};
        const auto Air=Isle.SampleAtmosphere(P,C);
        if(!Air.Valid||FMath::Abs(Air.Seconds-C.ServerSeconds)>.001)return {};
        Model::Weather W;
        W.Valid=true;W.Seconds=C.ServerSeconds;W.Wetness=FMath::Clamp(double(C.Wetness),0.,1.);W.Rain=FMath::Clamp(double(C.Rain),0.,1.);
        W.SunElevationDeg=C.Climate.Elevation;W.WindX=Air.Wind.x;W.WindY=Air.Wind.y;
        W.TemperatureKnown=Air.TemperatureAvailable;W.TemperatureC=Air.TemperatureC;
        W.HumidityKnown=Air.HumidityAvailable;W.RelativeHumidity=Air.RelativeHumidity;
        W.CanopyKnown=Air.CanopyAvailable;W.CanopyShelter=FMath::Clamp(1.-Air.CanopyExposure,0.,1.);
        // Existing signed cloud material proxy and existing solar heat formula.
        // No guessed RH/temperature or invented waterfall where no owner binds.
        const auto Cloud=FMath::Clamp((double(C.Climate.CloudCover)+1.)*.5,0.,1.);
        W.SolarHeating=Atmosphere::HeatFactor(C.Climate.Elevation,Cloud,W.Wetness,W.Rain,W.CanopyKnown?W.CanopyShelter:0.);
        return W;
    }
    bool Add(AIsland& Isle,const Model::Site& S)
    {
        auto* M=NewObject<ULocalFogVolumeComponent>(&Isle,NAME_None,RF_Transient|RF_DuplicateTransient);
        if(!M)return false;
        M->SetMobility(EComponentMobility::Movable);
        const auto World=Isle.GetActorTransform().TransformPosition(FVector(S.X*100.,S.Y*100.,(S.SurfaceM+S.RadiusM-.2)*100.));
        M->SetWorldLocation(World);
        M->SetWorldScale3D(FVector(S.RadiusM*100./ULocalFogVolumeComponent::GetBaseVolumeSize()));
        M->SetRadialFogExtinction(0.f);M->SetHeightFogExtinction(0.f);M->SetHeightFogFalloff(float(FMath::Clamp(S.RadiusM/1.7,3.8,6.4)));
        M->SetHeightFogOffset(-.95f);M->SetFogPhaseG(.58f);M->SetFogEmissive(FLinearColor::Black);M->SetFogAlbedo(FLinearColor::White);M->SetFogStartDistance(0.f);
        Isle.AddInstanceComponent(M);M->RegisterComponent();
        const FVector ExpectedScale(S.RadiusM*100./ULocalFogVolumeComponent::GetBaseVolumeSize());
        if(!M->IsRegistered()||!M->GetComponentLocation().Equals(World,.05)||!M->GetComponentScale().Equals(ExpectedScale,.00001)){
            Isle.RemoveInstanceComponent(M);M->DestroyComponent();return false;
        }
        FSite Entry;Entry.Site=S;Entry.Component=M;Mists.Add(MoveTemp(Entry));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_MICROCLIMATE_SITE id=%016llx anchor_m=%.3f,%.3f,%.3f radius_m=%.3f wet_anchor=%d water_observed=%d water_sample_distance_m=%.3f moisture=%.4f concavity_m=%.4f canopy_potential=%.4f source_site=1"),static_cast<unsigned long long>(S.Id),S.X,S.Y,S.SurfaceM,S.RadiusM,int32(S.WetAnchor),int32(S.WaterObserved),S.WaterDistanceM,S.Moisture,S.ConcavityM,S.CanopyProxy);
        return true;
    }
    template<class Query>
    bool Tick(AIsland& Isle,const Query& ActualGround)
    {
        if(!Enabled||Failed)return !Failed;
        const auto* Clock=Isle.GetWorld()->GetGameState();
        const double Now=Clock?Clock->GetServerWorldTimeSeconds():Isle.GetWorld()->GetTimeSeconds();
        if(!FMath::IsFinite(Now))return false;
        // Whole finite world, not player/camera neighbourhood. Fixed world
        // anchors are evaluated in bounded batches and created exactly once.
        constexpr int32 HalfGrid=10,Side=2*HalfGrid+1,Total=Side*Side,Batch=8;
        if(!Planned){
            if(Now<NextSurvey)return true;
            NextSurvey=Now+.05;
            for(int32 Work=0;Cursor<Total&&Work<Batch;++Cursor,++Work){
                const auto Site=Model::Candidate(Cursor%Side-HalfGrid,Cursor/Side-HalfGrid,ActualGround);
                if(Site.Id)Candidates.push_back(Site);
            }
            if(Cursor<Total)return true;
            const auto Chosen=Model::Select(Candidates);
            for(const auto& S:Chosen)if(!Add(Isle,S)){End(Isle);Failed=true;return false;}
            Planned=true;Candidates.clear();
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MICROCLIMATE_PLAN fixed_grid=%d sites=%d cap=%u camera_follow=0 default_changed=0"),Total,Mists.Num(),Model::MaxVolumes);
        }
        if(Now<NextWeather)return true;
        NextWeather=Now+.5;
        const bool Log=Now>=NextLog;if(Log)NextLog=Now+2.;
        for(auto& E:Mists){
            auto* M=E.Component.Get();if(!M||!M->IsRegistered())return false;
            const auto& S=E.Site;
            const auto World=Isle.GetActorTransform().TransformPosition(FVector(S.X*100.,S.Y*100.,(S.SurfaceM+.6)*100.));
            const auto W=SampleWeather(Isle,World,Now);
            const auto T=Model::Evaluate(S,W);
            // Wind orientation comes from the actual world atmosphere and is
            // converted back to the island plane once for metre offsets.
            auto LocalTarget=T;
            if(T.Valid){const auto Local=Isle.GetActorTransform().InverseTransformVectorNoScale(FVector(T.DriftX,T.DriftY,0.));LocalTarget.DriftX=Local.X;LocalTarget.DriftY=Local.Y;}
            if(!E.State.Advance(LocalTarget,Now))return false;
            double X=S.X+E.State.DriftX,Y=S.Y+E.State.DriftY,Z=S.SurfaceM;
            const auto Seat=ActualGround(X,Y);
            if(Model::Valid(Seat)&&FMath::Abs(Model::Surface(Seat)-Z)<=.60)Z=Model::Surface(Seat);
            else{X=S.X;Y=S.Y;}
            const auto Position=Isle.GetActorTransform().TransformPosition(FVector(X*100.,Y*100.,(Z+S.RadiusM-.2)*100.));
            const auto O=Model::Controls(S,E.State);
            if(!M->GetComponentLocation().Equals(Position,.05))M->SetWorldLocation(Position);
            if(!FMath::IsNearlyEqual(double(M->RadialFogExtinction),O.Radial,.0000001))M->SetRadialFogExtinction(float(O.Radial));
            if(!FMath::IsNearlyEqual(double(M->HeightFogExtinction),O.Height,.0000001))M->SetHeightFogExtinction(float(O.Height));
            if(!M->GetComponentLocation().Equals(Position,.05)||!FMath::IsNearlyEqual(double(M->RadialFogExtinction),O.Radial,.000001)||!FMath::IsNearlyEqual(double(M->HeightFogExtinction),O.Height,.000001))return false;
            if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_MICROCLIMATE_READ id=%016llx owner_time=%.5f owner_valid=%d owner_temperature=%d owner_rh=%d owner_canopy=%d owner_waterfall=%d heat=%.4f wetness=%.4f rain=%.4f wind_ms=%.4f,%.4f density=%.6f,%.6f center_m=%.3f,%.3f,%.3f center_world_cm=%.3f,%.3f,%.3f phase=.58 actual_native_component=1 optical_pending=1"),static_cast<unsigned long long>(S.Id),Now,int32(T.Valid),int32(T.ObservedTemperature),int32(T.ObservedHumidity),int32(T.ObservedCanopy),int32(T.ObservedWaterfall),W.SolarHeating,W.Wetness,W.Rain,W.WindX,W.WindY,O.Radial,O.Height,X,Y,Z+S.RadiusM-.2,M->GetComponentLocation().X,M->GetComponentLocation().Y,M->GetComponentLocation().Z);
        }
        return true;
    }
    void End(AIsland& Isle)
    {
        for(auto& E:Mists)if(auto* M=E.Component.Get()){Isle.RemoveInstanceComponent(M);M->DestroyComponent();}
        Mists.Reset();Candidates.clear();Enabled=false;
    }
};
}
