#include "../Horizon.h"
#include "LivingField.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../WildwoodStudio/StudioControlledGustFrontNative.h"
#include "../WildwoodStudio/StudioSharedCanopyAirScope.h"
#include "../WildwoodStudio/StudioArtWaterGeometryCache.h"
#endif
#include "../Verdant/Biosphere/Woodland.h"
#include "Engine/World.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include <bit>

namespace {
std::uint64_t Tag(const FGuid& g){return Atmosphere::Mix((std::uint64_t(g.A)<<32)|g.B)^Atmosphere::Mix((std::uint64_t(g.C)<<32)|g.D);}
std::uint64_t Stamp(double a){return Atmosphere::Mix(std::bit_cast<std::uint64_t>(a));}
Kestrel::Vec Metres(const FVector& v){return {v.X*.01,v.Y*.01,v.Z*.01};}
Kestrel::Vec Velocity(const FVector& v){return {v.X,v.Y,v.Z};}
}
Atmosphere::Result AIsland::SampleAtmosphere(FVector WorldPosition) const
{
    return SampleAtmosphere(WorldPosition,SampleEnvironment(WorldPosition));
}
Atmosphere::Result AIsland::SampleAtmosphere(FVector WorldPosition,const FIslandSample& Coherent) const
{
    TRACE_CPUPROFILER_EVENT_SCOPE(LivingAir_Sample);
    if(!Ready||!WorldId.IsValid()||!Coherent.bValid||WorldPosition.ContainsNaN()||!GetWorld())return {};
    const auto Pose=GetActorTransform();
    const auto Local=Metres(Pose.InverseTransformPosition(WorldPosition));
    const auto Mean=Pose.InverseTransformVectorNoScale(FVector(Coherent.Wind,0.));
    const auto Prevailing=Pose.InverseTransformVectorNoScale(FVector(WindVelocity,0.));
    // Weather transitions and the accepted world identity are observed, never
    // rewritten here. Snapshot revision stays stable during a ramp.
    Atmosphere::Query q;
    std::uint64_t Weather=1;
    for(double V:{Climate.Epoch,Climate.WindEpoch,Climate.RainEpoch,WindFront.X,WindFront.Y,WindFront.Z,WindFront.W,WindVelocity.X,WindVelocity.Y})Weather=Atmosphere::Mix(Weather^Stamp(V));
    q.Id={Tag(WorldId)|1ull,Atmosphere::Mix(std::uint64_t(Digest)^(std::uint64_t(AuthoredRevision)<<32))|1ull,Weather|1ull};
    q.Seed=Atmosphere::Mix(std::uint32_t(Recipe.Seed));q.Seconds=Coherent.ServerSeconds;q.Position=Local;
    q.Horizontal={Mean.X,Mean.Y,0.};q.Prevailing={Prevailing.X,Prevailing.Y,0.};
    q.Gust=FMath::Clamp(double(Coherent.Gust),0.,1.);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(StudioRun&&WildwoodStudio::GustFrontWitness::StrongScope(GetWorld(),HasAuthority())){
        q.GustFractionMax=WildwoodStudio::ControlledGustFront::StrongFraction;
        q.Id.WeatherRevision=Atmosphere::Mix(q.Id.WeatherRevision^Stamp(q.GustFractionMax))|1ull;
    }
#endif
    const auto* Valley=ReadyValley();const auto* Canopy=ReadyCanopy();
    if(Canopy)q.Id.CanopyRevision=Canopy->Snapshot();
    if(Valley){
        if(const auto Site=Valley->At(Local.x,Local.y)){
            // Existing modeled ecological temperature (not a weather sensor).
            q.TemperatureKnown=true;q.TemperatureC=Site->TemperatureC-.0065*FMath::Max(0.,Local.z-Site->ElevationM);
        }
        if(Canopy)if(const auto Floor=Canopy->At(*Valley,Local.x,Local.y)){
            q.CanopyKnown=true;q.CanopyShade=FMath::Clamp(Floor->Shade,0.,1.);
            q.CanopyHeightM=18.; // documented coarse vertical shelter, not rendered tree count
        }
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const bool StudioCanopyTrial=StudioRun&&WildwoodStudio::SharedCanopyAirRequested();
    WildwoodStudio::SharedCanopyAir::Sample StudioCanopy;
    if(StudioCanopyTrial){q.CanopyKnown=false;q.CanopyShade=0.;q.CanopyHeightM=0.;q.Id.CanopyRevision=0;StudioCanopy=WildwoodStudio::ReadStudioCanopyAir(*this,Local.x,Local.y);
        if(StudioCanopy.Known){q.CanopyKnown=true;q.CanopyShade=StudioCanopy.Shade;q.CanopyHeightM=StudioCanopy.HeightM;q.Id.CanopyRevision=StudioCanopy.Revision;}}
#endif
    // CloudCover is an authored signed material parameter, not a measured
    // fraction. Use a bounded heating proxy and retain absent P/RH flags.
    const double Cloud=FMath::Clamp((double(Coherent.Climate.CloudCover)+1.)*.5,0.,1.);
    q.Heat=Atmosphere::HeatFactor(Coherent.Climate.Elevation,Cloud,
        FMath::Clamp(double(Coherent.Wetness),0.,1.),0.,0.);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // This scope is granted only by the fixed ArtLocal fixture; the live
    // atmospheric owner still supplies current weather and identity below.
    auto* Geometry=StudioRun?WildwoodStudio::SurfaceWind::ActiveArtGeometry:nullptr;
    if(Geometry)Geometry->Bind(this,Pose,q.Id.World,q.Id.TerrainRevision);
#endif
    const auto ActualHeight=[&](double X,double Y)->std::optional<double>{
        double H=0.;const FVector At=Pose.TransformPosition(FVector(X*100.,Y*100.,0.));
        if(!SampleGround(At,H,Coherent.ServerSeconds,nullptr)||!FMath::IsFinite(H))return {};
        return H*.01;
    };
    const auto Height=[&](double X,double Y)->std::optional<double>{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if(Geometry&&Geometry->Matches(this,q.Id.World,q.Id.TerrainRevision))
            return Geometry->Height(X,Y,[&]{return ActualHeight(X,Y);});
#endif
        return ActualHeight(X,Y);
    };
    // A drifting core retains the properties of its origin. Observer shade
    // still controls local shelter but cannot suddenly extinguish the core.
    const auto Sunward=Pose.InverseTransformVectorNoScale(-FRotator(-Coherent.Climate.Elevation,Coherent.Climate.Yaw,0.).Vector());
    const auto SourceHeat=[&](double X,double Y){
        double shade=0.;if(Valley&&Canopy)if(const auto Floor=Canopy->At(*Valley,X,Y))shade=FMath::Clamp(Floor->Shade,0.,1.);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        // Heat belongs to the fixed thermal source, not the observer; an
        // unavailable streamed halo retains the legacy unknown assumption.
        if(StudioCanopyTrial){const auto Origin=WildwoodStudio::ReadStudioCanopyAir(*this,X,Y);shade=Origin.Known?Origin.Shade:0.;}
#endif
        const auto G=Atmosphere::GroundGradient({X,Y,0.},Height);
        const double aspect=G.Valid?Atmosphere::SourceInsolation({Sunward.X,Sunward.Y,Sunward.Z},G.X,G.Y):1.;
        // Rain is spatially varying; sample it at the source rather than
        // suppressing an entire moving core when its observer enters a shower.
        const auto SourceWorld=Pose.TransformPosition(FVector(X*100.,Y*100.,0.));
        const double WetAir=FMath::Clamp(double(RainAt(SourceWorld,Coherent.ServerSeconds)),0.,1.);
        return (1.-.8*shade)*aspect*(1.-WetAir);
    };
    auto Out=Atmosphere::Sample(q,Height,SourceHeat);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(StudioCanopyTrial&&IsInGameThread()&&GFrameCounter%120==1){static uint64 LastFrame=0;if(LastFrame!=GFrameCounter){LastFrame=GFrameCounter;
      UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_CANOPY_AIR frame=%llu known=%d known_open=%d actual_crowns=%u shade_proxy=%.6f crown_height_m=%.6f actual_measured_height_m=%.6f roster=%016llx revision=%016llx canopy_available=%d exposure=%.6f reference_mps=%.6f,%.6f shared_wind_mps=%.6f,%.6f,%.6f same_heat_source=1 physical_envelope_proxy=1 camera=0 release=0"),GFrameCounter,int32(StudioCanopy.Known),int32(StudioCanopy.Known&&StudioCanopy.Shade==0.),StudioCanopy.Crowns,StudioCanopy.Shade,StudioCanopy.HeightM,StudioCanopy.MeasuredHeightM,static_cast<uint64>(StudioCanopy.Roster),static_cast<uint64>(StudioCanopy.Revision),int32(Out.CanopyAvailable),Out.CanopyExposure,Out.ReferenceWind.x,Out.ReferenceWind.y,Out.Wind.x,Out.Wind.y,Out.Wind.z);}}
#endif
    if(Out.Valid){Out.Wind=Velocity(Pose.TransformVectorNoScale(FVector(Out.Wind.x,Out.Wind.y,Out.Wind.z)));Out.ReferenceWind=Velocity(Pose.TransformVectorNoScale(FVector(Out.ReferenceWind.x,Out.ReferenceWind.y,Out.ReferenceWind.z)));Out.Position=Metres(WorldPosition);if(Out.PrimaryThermalId)Out.PrimaryThermalCenterM=Metres(Pose.TransformPosition(FVector(100.*Out.PrimaryThermalCenterM.x,100.*Out.PrimaryThermalCenterM.y,100.*Out.PrimaryThermalCenterM.z)));}
    return Out;
}
