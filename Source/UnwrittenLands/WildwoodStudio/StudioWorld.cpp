#include "../Horizon.h"
#include "StudioSSSTrial.h"
#include "PrimitiveSceneProxy.h"
#include "HAL/IConsoleManager.h"
#include "../CoastRunoff.h"
#include "StudioTerrain.h"
#include "StudioMixedForestWalk.h"
#include "StudioMixedRoutePhysicalPlan.h"
#include "StudioMixedWalkDiagnostics.h"
#include "StudioRouteSampleMemo.h"
#include <atomic>
#include "StudioYoungGrowthNative.h"
#include "StudioHanamiDetachedPetalsNative.h"
#include "StudioWildGrassNative.h"
#include "HanamiWildGrassPlan.h"
#include "StudioBrackenNearNative.h"
#include "StudioHanamiCloverPocketNative.h"
#include "StudioOakRuntimeMaterialEvidence.h"
#include "StudioBiomePopulation.h"
#include "HanamiFirstWalk.h"
#include "HanamiNaturalPassage.h"
#include "HanamiKnownWoodCamera.h"
#include "HanamiStockCanopyCameraPolicy.h"
#include "StudioHanamiKnownWoodCamera.h"
#include "EngineUtils.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioHanamiPassagePrivate.h")
#include "StudioHanamiPassagePrivate.h"
#define STUDIO_HANAMI_PASSAGE_PIN 1
#else
#define STUDIO_HANAMI_PASSAGE_PIN 0
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioHanamiIndyPassagePrivate.h")
#include "StudioHanamiIndyPassagePrivate.h"
#define STUDIO_HANAMI_INDY_PASSAGE_PIN 1
#else
#define STUDIO_HANAMI_INDY_PASSAGE_PIN 0
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioHanamiYoshinoBCPassagePrivate.h")
#include "StudioHanamiYoshinoBCPassagePrivate.h"
#define STUDIO_HANAMI_BC_PASSAGE_PIN 1
#else
#define STUDIO_HANAMI_BC_PASSAGE_PIN 0
#endif

#include "HanamiMappedBiome.h"
#include "HanamiMappedWoodland.h"
#include "YoshinoCGapSurvey.h"
#include "StudioHanamiSpringFloorScope.h"
#include "HanamiTerrainSubstrate.h"
#include "HanamiArtOpenSubstrate.h"
#include "StudioHanamiArtOpenSubstrateScope.h"
#include "StudioHanamiOuterCanopyNative.h"
#include "StudioHanamiBankOpticalNative.h"
#include "StudioRiverShoreContactQuery.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "StudioAdaptiveField.h"
#include "HanamiShoreBankMorphology.h"
#include "HanamiForestHummockRoutes.h"
#include "StudioHanamiWholeFloorNative.h"
#include "StudioSlopeFaceWitness.h"
#include "StudioSurfaceWindNative.h"
#include "StudioSurfaceWindTextureNative.h"
#include "StudioWaterMesh.h"
#include "StudioWaterNative.h"
#include "StudioWaterWeatherWitness.h"
#include "StudioWaterClearFilmWitness.h"
#include "StudioHanamiArtWater.h"
#include "StudioWaterClearFilmNativeSightline.h"
#include "StudioAstraScreenEnvelope.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "StudioHydraulicWitness.h"
#include "HanamiMappedHydraulicAnchors.h"
#include "StudioArrivalPlan.h"
#include "StudioRoute.h"
#include "StudioStableStreamPacing.h"
#include "StudioAttendedAsyncStream.h"
#include "StudioTravelGrassWorldState.h"
#include "StudioTravelGrassNative.h"
#include <array>
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "StudioGroundNative.h"
#include "StudioDuffBedsScope.h"
#include "ForestArtNative.h"
#include "HanamiHorizonEcology.h"
#include "HanamiGroundMicroGeometry.h"
#include "HanamiTerrainGeomorphology.h"
#include "StudioHanamiHumanLandformsNative.h"
#include "StudioHanamiForestSoilNative.h"
#include "HanamiHumanLandforms.h"
#include "StudioHanamiBankCutbanksNative.h"
#include "HanamiFloorClastAssemblies.h"
#include "ForestArt.h"
#include "StudioGroundLifeNative.h"
#include "StudioPhotographicHeightReliefNative.h"
#include "StudioLightingStudy.h"
#include "StudioMicroclimateNative.h"
#include "StudioSharedCanopyAirScope.h"
#include "StudioCC0TrialNative.h"
#include "StudioCC0ProductionTextures.h"
#include "StudioBermudaTrialNative.h"
#include "StudioSharedSwardNative.h"
#include "StudioRiverDryNative.h"
#include "StudioShrubOpticalNative.h"
#include "StudioHanamiThe8FloorNative.h"
#include "Math/RotationMatrix.h"
#include "StudioShrubPopulationNative.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "GameFramework/GameStateBase.h"
#include "Misc/SecureHash.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "Async/Async.h"
#include "Misc/ScopeExit.h"

namespace {
constexpr int32 StudioN=512;
constexpr double StudioExtent=256.,StudioCell=1.;
constexpr uint64 StudioSeed=0x57494c44574f4f44ull;
// Dedicated world recipe. No legacy WorldId, forest recipe or save key aliases.
static_assert(StudioN*StudioCell==2.*StudioExtent);
}
struct FWildwoodStudioRun
{
    WildwoodStudio::TerrainField Field;
    WildwoodStudio::BiomePopulation::Frozen Biome;
    Unwritten::Hanami::Walk HanamiWalk;
    TArray<FVector2D> ForestHummockRoute;double ForestHummockRouteLength=0.;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    bool PreplanningOpenMeadow=false;
    TArray<FVector2D> OpenMeadowRoute;
    double OpenMeadowLength=0.;
#endif
    bool HanamiPassage=false; // private source-known obstruction avoidance; no full visual clearance claim
    int32 HanamiPassageArm=0; // typed reference observes, candidate rejects known intersections
    uint64 PopulationSeed=StudioSeed;
    WildwoodStudio::AdaptiveMesh Mesh;
    WildwoodStudio::ForestArt::CrownMetrics Crowns;
    WildwoodStudio::YoshinoCGap::FrozenStock CGapStock;bool CGapActive=false;
    WildwoodStudio::ForestArt::FStudioWindModeLease WindMode;
    WildwoodStudio::FStudioGroundLife GroundLife;
    WildwoodStudio::FStudioDetachedPetals DetachedPetals;
    WildwoodStudio::FStudioWildGrass WildGrass;
    WildwoodStudio::PhotographicRelief::FOwner PhotoRelief;
    WildwoodStudio::WholeFloorGeometry::FOwner WholeFloor;
    uint64 WholeFloorAnchorId=0;
    FIntPoint WholeFloorAnchorTile=FIntPoint::ZeroValue;
    WildwoodStudio::ForestArt::Role WholeFloorAnchorRole=WildwoodStudio::ForestArt::Role::Count;
    FVector WholeFloorAnchorProbe=FVector::ZeroVector;
    bool WholeFloorAnchorCanopy=false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    WildwoodStudio::SurfaceWind::FTextureOwner LocalAirTexture;
    bool LocalAirTrial=false;
#endif
    WildwoodStudio::FStudioReferenceKey Lighting;
    WildwoodStudio::MicroclimateNative::FOwner Microclimate;
    WildwoodStudio::FStudioCC0Trial CC0Trial;
    WildwoodStudio::FStudioCC0ProductionTextures CC0Textures;
    WildwoodStudio::FStudioBermudaTrial BermudaTrial;
    WildwoodStudio::FStudioSharedSward SharedSward;
    WildwoodStudio::RiverSuccession::FStudioRiverDryOwner RiverDry;
    WildwoodStudio::ShrubPopulation::FOwner ShrubPopulation;
    TMap<FIntPoint,WildwoodStudio::Ecology::Shrub03::PlanDiagnostics> ShrubOpportunities;
    using FTileMap=TMap<FIntPoint,TUniquePtr<WildwoodStudio::ForestArt::FNativeTile>>;
    FTileMap NearTiles,CanopyTiles,ShadeAreaTiles;
    // Extra outer keys remain in CanopyTiles, not a second render owner.
    TMap<FIntPoint,WildwoodStudio::HanamiOuterCanopyStock::Candidate> OuterCanopyCosts;
    TSet<FIntPoint> OuterCanopyCommitted;
    TArray<FIntPoint> OuterCanopySearch;int32 OuterCanopyCursor=0;
    FIntPoint OuterCanopyFocus=FIntPoint(999,999);bool OuterCanopyPending=false,OuterCanopyHold=false;
    double OuterCanopyLastLog=0.;
    struct FCanopyAirTile{bool Complete=false;uint64 IdDigest=0;TArray<WildwoodStudio::SharedCanopyAir::Crown> Crowns;};
    TMap<FIntPoint,FCanopyAirTile> CanopyAirTiles;
    bool KnownWoodChallengeComplete=false; double NextKnownWoodChallenge=0.;

    // Frozen only before any native art or worker launch. Same existing canopy owner.
    TMap<FIntPoint,WildwoodStudio::HanamiHorizonEcology::Budget> HorizonBudgets;
    WildwoodStudio::FStudioTravelGrassState TravelGrass;
    TMap<FIntPoint,uint64> ShadeAreaFrozenIds,CloverPocketFrozenIds;
    mutable TOptional<FIntPoint> CloverLastResidentFocus;mutable unsigned CloverLastResidentCount=0;
    TSet<FIntPoint> FailedNear,FailedCanopy;
    FVector2D SpawnM=FVector2D::ZeroVector;
    double SpawnYaw=0.;
    double NextTile=0.;
    // Exactly one private background *portable plan*, never a scene component.
    struct FPreparedCanopy
    {
        FIntPoint Key;
        WildwoodStudio::ForestArt::TilePlan Plan;
        double PlanMs=0.;
        bool Canopy=true;
        TOptional<WildwoodStudio::FStudioGroundLife::FPreparedLitter> GroundLitter;
        TOptional<WildwoodStudio::ForestArt::GroundCoverage> GroundFootprint;
    };
    // Attended-only bounded asynchronous planning. The immutable recipe fields
    // above outlive every task; only game thread owns native tiles/components.
    struct FAttendedPlanSlot { FIntPoint Key=FIntPoint::ZeroValue; TFuture<FPreparedCanopy> Result; };
    std::array<FAttendedPlanSlot,WildwoodStudio::AttendedAsyncStream::NearJobs> AttendedNearJobs;
    std::array<FAttendedPlanSlot,WildwoodStudio::AttendedAsyncStream::ColdCanopyJobs> AttendedCanopyJobs;
    TMap<FIntPoint,FPreparedCanopy> AttendedNearCache,AttendedCanopyCache;
    bool AttendedAsyncStarted=false,AttendedAsyncDiagnostic=false,ColdPlanning=false,ColdPlanningLogged=false;
    double LastAttendedAsyncLog=0.,LastLongStreamLog=0.;
    uint32 AttendedIssued=0,AttendedConsumed=0,AttendedDiscarded=0;
    bool StreamWitness=false,StreamPrefetch=false,StableStreamPacing=false;
    WildwoodStudio::StableStreaming::MotionLease StableMotion;
    double LastStableStreamLog=0.;
    TFuture<FPreparedCanopy> PendingCanopy;
    FIntPoint PendingCanopyKey=FIntPoint::ZeroValue;
    double PendingCanopyIssued=0.;
    uint32 StreamIssued=0,StreamConsumed=0,StreamDiscarded=0,StreamFallback=0;
    // One fixture-owned immutable source plan. No UObjects, component access,
    // game-thread fallback or more than one outstanding route job.
    struct FPreparedLongRoute { WildwoodStudio::MixedRoutePhysical::Result Plan;double PlanMs=0.,TileMs=0.; };
    std::atomic<bool> LongRouteCancel{false};
    TFuture<FPreparedLongRoute> PendingLongRoute;
    bool LongRouteStarted=false,LongRouteFinished=false;
    TArray<AIsland::FStudioMixedWalkRoute> LongRouteCache;
    void FinishCanopyPlanning(){
        LongRouteCancel.store(true,std::memory_order_relaxed);
        TravelGrass.Wait();
        if(PendingLongRoute.IsValid()){PendingLongRoute.Wait();PendingLongRoute.Reset();}
        if(PendingCanopy.IsValid()){PendingCanopy.Wait();PendingCanopy.Reset();}
        const auto Finish=[](auto& Jobs){for(auto& Job:Jobs)if(Job.Result.IsValid()){Job.Result.Wait();Job.Result.Reset();}};
        Finish(AttendedNearJobs);Finish(AttendedCanopyJobs);
        AttendedNearCache.Empty();AttendedCanopyCache.Empty();
    }
    // Defensive on every lifetime path, including an unsuccessful world entry.
    ~FWildwoodStudioRun(){FinishCanopyPlanning();}
};
namespace {
struct FStudioPlane{double H=0.,W=0.;FVector Normal=FVector::UpVector;WildwoodStudio::AdaptiveQuery Site;};
bool Query(const FWildwoodStudioRun& Run,double X,double Y,FStudioPlane& Out)
{
    if(!FMath::IsFinite(X)||!FMath::IsFinite(Y)||FMath::Abs(X)>=StudioExtent||FMath::Abs(Y)>=StudioExtent)return false;
    const auto Q=Run.Mesh.Query(X,Y);
    if(!Q.Valid)return false;
    Out.H=Q.HeightM;Out.W=Q.WaterM;Out.Normal=FVector(Q.NX,Q.NY,Q.NZ);Out.Site=Q;
    return true;
}
WildwoodStudio::TerrainSample PhysicalSite(const FWildwoodStudioRun& Run,double X,double Y)
{
    FStudioPlane P;
    if(!Query(Run,X,Y,P))return {};
    // Material habitat fields are interpolated from the exact same vertices
    // supplied to the mesh; physical normals are the real triangle planes.
    const auto& S=P.Site;
    WildwoodStudio::TerrainSample Q;Q.Valid=true;Q.HeightM=S.HeightM;Q.WaterSurfaceM=S.WaterM;
    Q.WaterDepthM=S.DepthM;Q.Wet=S.Wet;Q.Channel=S.Channel;Q.NormalX=S.NX;Q.NormalY=S.NY;Q.NormalZ=S.NZ;
    Q.Slope=FMath::Sqrt(S.NX*S.NX+S.NY*S.NY)/S.NZ;
    Q.Moisture=S.Moisture;Q.Exposure=S.Exposure;Q.CanopyPotential=S.Canopy;Q.FernPotential=S.Fern;
    Q.RockPotential=S.Rock;Q.DrainageDistanceM=S.DrainageM;
    return Q;
}
WildwoodStudio::ForestArt::Site ArtSite(const FWildwoodStudioRun& Run,double X,double Y)
{
    return WildwoodStudio::ForestArt::FromTerrain(PhysicalSite(Run,X,Y));
}
// Same strict actual terrain eligibility for dormant rooted shrub anchor and
// independently validated final physical root. Never rank a generic wet bank.
bool ShrubDry(const WildwoodStudio::ForestArt::Site& A)
{
    return A.Valid&&!A.Wet&&!A.Channel&&A.WaterDepthM>=0.&&A.WaterDepthM<=.001&&A.Slope<=.42&&A.Slope>=0.&&A.DrainageDistanceM>=1.8;
}
bool ShrubHabitat(const WildwoodStudio::ForestArt::Site& A)
{
    return ShrubDry(A)&&A.Moisture>=.30&&A.Moisture<=.95&&A.CanopyPotential>=.18&&A.CanopyPotential<=.80&&A.Exposure>=.22&&A.Exposure<=.89&&A.RockPotential<=.42;
}
WildwoodStudio::ForestArt::Site PopulationSite(const FWildwoodStudioRun& Run,double X,double Y)
{
    const auto Physical=PhysicalSite(Run,X,Y);
    return Run.Biome.Sample(Run.Field,X,Y,Physical);
}
bool BeginBiomePopulation(FWildwoodStudioRun& Run,const UWorld* World,const WildwoodStudio::TerrainRecipe& Spec)
{
    const TCHAR* Args=FCommandLine::Get();FString HanamiValue;
    const bool HanamiStudy=FParse::Param(Args,TEXT("StudioHanamiSourceStudy"));
    const bool HanamiNative=WildwoodStudio::HanamiYoshinoCommandScope();
    if(FParse::Value(Args,TEXT("StudioHanamiSourceStudy="),HanamiValue))return false;
    if(!FParse::Param(Args,TEXT("StudioBiomePopulationTrial")))return !HanamiStudy&&!HanamiNative;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FString Dir;
    const bool Attended=WildwoodStudio::HanamiAttendedPreviewEnabled(World);
    if(!Attended&&(!WildwoodStudio::Visiting(World)||WildwoodStudio::LocalPreviewRequested()||!FApp::IsUnattended()||
       !FParse::Param(Args,TEXT("WildwoodStudioCoverage"))||FParse::Param(Args,TEXT("WildwoodStudioReview"))||!FParse::Param(Args,TEXT("WaymarkTest"))||
       !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Value(Args,TEXT("UserDir="),Dir)))return false;
    FPaths::NormalizeDirectoryName(Dir);
    const bool ShortRichCoverage=HanamiNative&&!HanamiStudy&&WildwoodStudio::HanamiPreview02Scope()&&
        WildwoodStudio::HanamiPreview02RichVisual()&&WildwoodStudio::HanamiPreview02GroupedScope()&&
        ((WildwoodStudio::HanamiPreview02MappedWoodlandScope()&&(FParse::Param(Args,TEXT("StudioHanamiPreview02TerrainRaw"))||(WildwoodStudio::HanamiPreview02WoodlandMapArm()!=0&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-WoodlandMap-"),ESearchCase::CaseSensitive))))||
         (WildwoodStudio::HanamiPreview02PhotometricArm()!=0&&FParse::Param(Args,TEXT("StudioHanamiPreview02OpticalTriage"))&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-RichPhoto-"),ESearchCase::CaseSensitive)))&&
        FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Review-Preview02-"),ESearchCase::CaseSensitive);
    if(!Attended&&(!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||
       (!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Biome-"))&&!ShortRichCoverage)))return false;
    // No competing experimental physical/placement recipe or altered material.
    // Native CC0 admitted ordinary art and existing normal ground are required
    // by their existing independent gates; this flag grants neither.
    for(const TCHAR* Flag:{TEXT("StudioRockShelfReliefTrial"),TEXT("StudioRockShelfSiteWitness"),TEXT("StudioCanopyGroundResponse"),TEXT("StudioCanopyTransect"),TEXT("StudioGroundArtTrial"),TEXT("StudioGroundArtVariations"),TEXT("StudioGrassSwardPilot"),TEXT("StudioGrassSwardLush"),TEXT("StudioFernNaturalScale"),TEXT("StudioFernScaleReadback"),TEXT("StudioBermudaNearTrial"),TEXT("StudioBermudaMicroPacking"),TEXT("StudioBermudaOrganicBeds"),TEXT("StudioBermudaFeatheredBeds"),TEXT("StudioOpenBladeGap"),TEXT("StudioBermudaMediumSward"),TEXT("StudioBermudaConformingSward"),TEXT("StudioVendorGrassTrial"),TEXT("StudioVendorGrassMeadowTrial"),TEXT("StudioSlopePockets"),TEXT("StudioSlopeShelves"),TEXT("StudioMossColonies"),TEXT("StudioLitterDrifts"),TEXT("StudioGroundWetFilmTrial"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3"),TEXT("StudioSteepSlopeMaterial"),TEXT("StudioSteepSlopeMaterialV2"),TEXT("StudioSteepSlopeMaterialV3"),TEXT("StudioCC0AssetsReview"),TEXT("StudioLeafTintWitness"),TEXT("StudioSurfaceReadback"),TEXT("StudioTemporal1600"),TEXT("StudioMaterialMatched")})
        if(FParse::Param(Args,Flag))return false;
    FString LeafEndpoint;if(FParse::Value(Args,TEXT("StudioLeafTintEndpoint="),LeafEndpoint))return false;
    if(HanamiStudy||HanamiNative){
        // Source-terrain study only. Existing population owner has no admitted
        // native Yoshino forms yet; do not call this a visible cherry biome.
        if((!Attended&&!ShortRichCoverage&&!FPaths::GetCleanFilename(Dir).StartsWith(HanamiNative?TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-"):TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiSource-")))||
           FParse::Param(Args,TEXT("StudioPveGapSurvey"))||FParse::Param(Args,TEXT("StudioDuffHabitatOpticsWitness"))||
           FParse::Param(Args,TEXT("StudioWaveActionPreview"))||FParse::Param(Args,TEXT("StudioShrubPopulationTrial")))return false;
        const auto Sample=[&](double X,double Y){return Run.Field.SampleMesh(X,Y,1.);};
        Unwritten::Hanami::Walk Walk;std::optional<WildwoodStudio::BiomeRecipe::Recipe> Data;
        if(HanamiNative){
            // Geography owner is shared Studio TerrainField, versioned; map
            // defines ecology only. No biome-specific terrain or scatter here.
            const auto& Layout=Run.Field.GetRosewaterLayout();
            const auto PhysicalWalk=WildwoodStudio::Rosewater::FindWalk(Layout,Sample);
            const auto Point=[](const WildwoodStudio::Rosewater::Point& P){return Unwritten::Hanami::Point{P.X,P.Y,P.Z};};
            Walk.Approach=Point(PhysicalWalk.Approach);Walk.Grove=Point(PhysicalWalk.Grove);Walk.Bank=Point(PhysicalWalk.Bank);Walk.WetReach=Point(PhysicalWalk.WetReach);
            Walk.Meadow=Point(PhysicalWalk.Meadow);Walk.Found=PhysicalWalk.Found;Walk.MeadowFound=PhysicalWalk.MeadowFound;
            Unwritten::Hanami::RegionAnchors Anchors;Anchors.First=Walk;
            Anchors.IslandCrown=Point(Layout.IslandCrown);Anchors.Ridge=Point(Layout.Ridge);
            const auto Island=Sample(Anchors.IslandCrown.X,Anchors.IslandCrown.Y),Ridge=Sample(Anchors.Ridge.X,Anchors.Ridge.Y),Lake=Sample(Layout.LakeCenter.X,Layout.LakeCenter.Y);
            Anchors.ActualIslandDry=Unwritten::Hanami::Dry(Island);
            Anchors.ActualRidgeDry=Unwritten::Hanami::Dry(Ridge);
            const auto OutletLocal=Layout.Local(Layout.OutletSill.X,Layout.OutletSill.Y);
            for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto Q=Layout.World(OutletLocal.X+Offset,OutletLocal.Y);const auto Surface=Sample(Q.X,Q.Y);if(Unwritten::Hanami::Dry(Surface)){Anchors.OutletBank={Q.X,Q.Y,Surface.HeightM};Anchors.ActualOutletDry=true;break;}}
            if(!Layout.Valid||!Walk.Found||!Lake.Valid||!Lake.Pond||!Lake.Wet||Lake.WaterDepthM<=.08||!Anchors.ActualIslandDry)return false;
            const bool InteriorCohorts=WildwoodStudio::HanamiMappedV7Requested(),ConnectedGroves=WildwoodStudio::HanamiMappedV6Requested(),RootedMicrocells=WildwoodStudio::HanamiMappedV5Requested(),RootedSignature=WildwoodStudio::HanamiMappedV4Requested(),Bloom=WildwoodStudio::HanamiMappedV3Requested(),Whole=WildwoodStudio::HanamiMappedV2Requested();
            Data=InteriorCohorts?Unwritten::Hanami::AuthorRosewaterInteriorCohorts(Spec,Anchors,Layout,Sample):ConnectedGroves?Unwritten::Hanami::AuthorRosewaterConnectedGroves(Spec,Anchors,Layout,Sample):RootedMicrocells?Unwritten::Hanami::AuthorRosewaterRootedMicrocells(Spec,Anchors,Layout,Sample):RootedSignature?Unwritten::Hanami::AuthorRosewaterRootedSignature(Spec,Anchors,Layout,Sample):Bloom?Unwritten::Hanami::AuthorRosewaterBloomCatchment(Spec,Anchors,Layout,Sample):Whole?Unwritten::Hanami::AuthorRosewaterWholeMap(Spec,Anchors,Layout,Sample):Unwritten::Hanami::AuthorRosewaterMap(Spec,Anchors,Sample);
            if(Data)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_MAPPED_RECIPE version=%d name=%s region_count=%llu actual_physical_recipe=%u release=0"),Spec.NaturalDryLandforms?9:RootedMicrocells?5:RootedSignature?4:Bloom?3:Whole?2:1,UTF8_TO_TCHAR(Data->Name.c_str()),static_cast<unsigned long long>(Data->Size),Spec.Version);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_GEOGRAPHY_PLAN revision=%u layout_seed=%016llx lake_center=%.6f,%.6f lake_depth_m=%.6f lake_stage_m=%.6f island=%.6f,%.6f island_dry_sample=1 ridge_dry_sample=%d outlet_dry_sample=%d falls_top=%.6f,%.6f falls_foot=%.6f,%.6f native_collision_pending=1 lake_qualified=0 island_qualified=0"),Spec.Version,Spec.Seed,Layout.LakeCenter.X,Layout.LakeCenter.Y,Lake.WaterDepthM,Lake.WaterSurfaceM,Anchors.IslandCrown.X,Anchors.IslandCrown.Y,int32(Anchors.ActualRidgeDry),int32(Anchors.ActualOutletDry),Layout.FallsTop.X,Layout.FallsTop.Y,Layout.FallsFoot.X,Layout.FallsFoot.Y);
        }else{
            Walk=Unwritten::Hanami::Discover(Spec,Sample);Data=Unwritten::Hanami::AuthorRecipe(Spec,Walk);
        }
        if(!Data||!Run.Biome.Begin(*Data,Spec,HanamiNative?Unwritten::Hanami::YoshinoLineage:0u,HanamiNative&&(WildwoodStudio::HanamiMappedV4Requested()||WildwoodStudio::HanamiMappedV5Requested()||WildwoodStudio::HanamiMappedV6Requested()||WildwoodStudio::HanamiMappedV7Requested()),WildwoodStudio::HanamiPreview02WoodlandMapArm()==2)){UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_SOURCE_HOLD no compatible source-terrain stream approach and grove"));return false;}
        Run.PopulationSeed=Run.Biome.Seed(Spec.Seed);
        if(WildwoodStudio::HanamiPreview02WoodlandMapArm())UE_LOG(LogTemp,Display,TEXT("STUDIO_WOODLAND_MAP source_arm=%d expanded=%d map_fingerprint=%016llx population_seed=%016llx independent_population_identity=1 physical_terrain_unmodified=%d protected_field_cherry_ecology=1 release=0"),WildwoodStudio::HanamiPreview02WoodlandMapArm(),int32(Run.Biome.ExpandedWoodland()),static_cast<unsigned long long>(Run.Biome.Fingerprint()),static_cast<unsigned long long>(Run.PopulationSeed),int32(!Spec.NaturalDryLandforms));
        if(HanamiNative){
            Run.HanamiPassageArm=WildwoodStudio::HanamiPreview02CanopyPassage()?2:WildwoodStudio::HanamiPreview02PassageArm();
            const bool PassageRequested=Run.HanamiPassageArm!=0||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiNaturalPassageTrial"));
            if(PassageRequested){
#if STUDIO_HANAMI_PASSAGE_PIN
                if(!WildwoodStudio::HanamiPassage::Private::AProfile.Valid())return false;
                if(WildwoodStudio::HanamiBCRequested()){
#if STUDIO_HANAMI_BC_PASSAGE_PIN
                    if(!WildwoodStudio::HanamiBCScope()||!WildwoodStudio::HanamiPassage::Private::BProfile.Valid()||!WildwoodStudio::HanamiPassage::Private::CProfile.Valid())return false;
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BC_PASSAGE source_low_wood_profiles=2 slab_m=1.8 cell_m=.25 band_m=.20 native_body_clearance=0 release=0"));
#else
                    return false;
#endif
                }
                if(WildwoodStudio::HanamiIndyAdultRequested()){
#if STUDIO_HANAMI_INDY_PASSAGE_PIN
                    if(!WildwoodStudio::HanamiPassage::Private::IndyAProfile.Valid())return false;
#else
                    return false;
#endif
                }

                Run.HanamiPassage=true;
                if(Run.HanamiPassageArm)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TYPED_PASSAGE arm=%d source_form=A known_wood_only=1 route_plan_only=1 native_full_clearance=0 release=0"),Run.HanamiPassageArm);
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_NATURAL_PASSAGE admitted=1 source_form=A native_scale=1 lower_wood_slab_m=1.8 cells=%d known_wood_only=1 leaf_clearance=0 full_body_clearance=0"),int32(WildwoodStudio::HanamiPassage::Private::AProfile.Cells.size()));
#else
                return false;
#endif
            }
            const TCHAR* StreamArgs=FCommandLine::Get();
            if(WildwoodStudio::HanamiPreview02Scope()||FParse::Param(StreamArgs,TEXT("StudioHanamiStableStreamPacing"))){
                FString StreamDir;
                // The original diagnostic remains exact. Attended pacing is
                // possible only through the independently pinned private option.
                if(!WildwoodStudio::HanamiAttendedPreviewEnabled(World)&&(!FApp::IsUnattended()||!FParse::Param(StreamArgs,TEXT("WildwoodStudioCoverage"))||!FParse::Param(StreamArgs,TEXT("SaveToUserDir"))||
                    !FParse::Param(StreamArgs,TEXT("RenderOffscreen"))||!FParse::Value(StreamArgs,TEXT("UserDir="),StreamDir)||
                    !FPaths::IsSamePath(FPaths::GetPath(StreamDir),TEXT("D:/UnwrittenLands/Tests"))||(!FPaths::GetCleanFilename(StreamDir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-"))&&!(ShortRichCoverage&&FPaths::IsSamePath(StreamDir,Dir)))))return false;
                Run.StableStreamPacing=true;
                // The original exact offscreen scope above is mandatory for
                // this explicit non-attended replay of the new scheduler.
                // The typed grouped fixture is independently manifest-admitted. Reuse
                // the existing immutable-plan scheduler after the actual arrival
                // halo; no raw command grants this new path. The initial curtain
                // and physical/texture readiness remain untouched.
                const bool TypedGroupedAsync=WildwoodStudio::HanamiPreview02GroupedScope();
                const bool ApprovedOwnerAsync=WildwoodStudio::HanamiPreview04Owner()&&WildwoodStudio::HanamiAttendedPreviewEnabled(World);
                Run.AttendedAsyncDiagnostic=ApprovedOwnerAsync||TypedGroupedAsync||(FParse::Param(StreamArgs,TEXT("StudioHanamiAsyncStreamPacing"))&&!WildwoodStudio::HanamiAttendedPreviewEnabled(World));
                if(TypedGroupedAsync)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_GROUPED_ASYNC_ADMISSION mask=%u existing_scheduler=1 initial_full_halo_required=1 density_unchanged=1 release=0"),WildwoodStudio::HanamiPreview02Mask());
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_STABLE_STREAM admitted=1 full_near=4 full_canopy=14 moving_near=3 moving_canopy=8 existing_density_unchanged=1 ordinary_defaults_unchanged=1"));
            }
            Run.HanamiWalk=Walk;UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_NATIVE_PLAN approach=%.6f,%.6f grove=%.6f,%.6f bank=%.6f,%.6f wet=%.6f,%.6f meadow=%d geography=rosewater_lake_candidate lake_qualified=0 island_qualified=0 petals_qualified=0"),Walk.Approach.X,Walk.Approach.Y,Walk.Grove.X,Walk.Grove.Y,Walk.Bank.X,Walk.Bank.Y,Walk.WetReach.X,Walk.WetReach.Y,int32(Walk.MeadowFound));return true;}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SOURCE_STUDY recipe=%s fingerprint=%016llx population_seed=%016llx terrain_seed=%016llx approach_m=%.3f,%.3f grove_m=%.3f,%.3f bank_m=%.3f,%.3f water_m=%.3f,%.3f meadow=%d lineage=%u native_cherry_assets=0 native_walk_qualified=0 lake_qualified=0 island_qualified=0 petals=0 release=0"),UTF8_TO_TCHAR(Data->Name.c_str()),static_cast<uint64>(Run.Biome.Fingerprint()),Run.PopulationSeed,Spec.Seed,Walk.Approach.X,Walk.Approach.Y,Walk.Grove.X,Walk.Grove.Y,Walk.Bank.X,Walk.Bank.Y,Walk.WetReach.X,Walk.WetReach.Y,int32(Walk.MeadowFound),Unwritten::Hanami::YoshinoLineage);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_BIOME_POPULATION recipe=%s fingerprint=%016llx population_seed=%016llx terrain_seed=%016llx regions=%llu mature_palette=spruce_conifer,aspen_pioneer hardwood_unbound=1 wetwood_mature_unbound=1 signature_assets_unbound=1 disposable=1"),UTF8_TO_TCHAR(Data->Name.c_str()),static_cast<uint64>(Run.Biome.Fingerprint()),Run.PopulationSeed,Spec.Seed,static_cast<uint64>(Data->Size));
        return true;
    }
    const FString File=Dir/TEXT("BiomeRecipe.txt");
    const int64 Size=IFileManager::Get().FileSize(*File);
    if(Size<=0||Size>32768)return false;
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.Num()!=Size)return false;
    std::string Text;Text.reserve(std::size_t(Bytes.Num()));
    for(uint8 B:Bytes){if(B!=9&&B!=10&&B!=13&&(B<32||B>126))return false;Text.push_back(static_cast<char>(B));}
    std::istringstream In(Text);const auto Data=WildwoodStudio::BiomeRecipe::Read(In);
    if(!Data||!Run.Biome.Begin(*Data,Spec))return false;
    Run.PopulationSeed=Run.Biome.Seed(Spec.Seed);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_BIOME_POPULATION recipe=%s fingerprint=%016llx population_seed=%016llx terrain_seed=%016llx regions=%llu mature_palette=spruce_conifer,aspen_pioneer hardwood_unbound=1 wetwood_mature_unbound=1 signature_assets_unbound=1 disposable=1"),
        UTF8_TO_TCHAR(Run.Biome.Name().c_str()),static_cast<uint64>(Run.Biome.Fingerprint()),Run.PopulationSeed,Spec.Seed,static_cast<uint64>(Data->Size));
    return true;
#else
    (void)Run;(void)World;(void)Spec;
    return false;
#endif
}

bool ValidateAdaptiveCollision(const FWildwoodStudioRun& Run,const WildwoodStudio::AdaptivePlan& Plan,UGenesisTerrain& Surface)
{
    if(!Surface.IsRegistered()||!Surface.IsPhysicsStateCreated()){
        UE_LOG(LogTemp,Error,TEXT("STUDIO_ADAPTIVE_COLLISION rejected actual_surface_not_ready"));return false;
    }
    int32 Samples=0,Seams=0;double MaxDelta=0.,MinDot=1.;
    std::array<std::size_t,3> Seen{},Tested{};
    std::size_t SeamSeen=0;
    const FTransform Frame=Surface.GetComponentTransform();
    const auto Trace=[&](double X,double Y,bool bSeam){
        FStudioPlane P;if(!Query(Run,X,Y,P))return false;
        FHitResult Hit;
        const FVector A=Frame.TransformPosition(FVector(X*100.,Y*100.,P.H*100.+200.));
        const FVector B=Frame.TransformPosition(FVector(X*100.,Y*100.,P.H*100.-200.));
        if(!Surface.LineTraceComponent(Hit,A,B,FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=&Surface){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_ADAPTIVE_COLLISION rejected missing actual_surface_hit x=%.3f y=%.3f"),X,Y);return false;
        }
        const FVector Local=Frame.InverseTransformPosition(Hit.ImpactPoint);
        const double Delta=FMath::Abs(Local.Z-P.H*100.);
        const double Dot=FVector::DotProduct(Frame.InverseTransformVectorNoScale(Hit.ImpactNormal).GetSafeNormal(),P.Normal);
        MaxDelta=FMath::Max(MaxDelta,Delta);
        if(!bSeam)MinDot=FMath::Min(MinDot,Dot);
        ++Samples;if(bSeam)++Seams;
        if(Delta>1.5||(!bSeam&&Dot<.95)){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_ADAPTIVE_COLLISION rejected x=%.3f y=%.3f seam=%d delta_cm=%.6f normal_dot=%.6f"),
                X,Y,int32(bSeam),Delta,Dot);return false;
        }
        return true;
    };
    for(int32 Y=0;Y<Plan.Width;++Y)for(int32 X=0;X<Plan.Width;++X)
    {
        const auto K=std::size_t(Y)*std::size_t(Plan.Width)+std::size_t(X);
        const auto Level=Plan.Cell[K];const auto Count=++Seen[Level];
        const auto Interval=FMath::Max(std::size_t(1),Plan.Levels[Level]/12);
        if(Tested[Level]<12&&Count%Interval==1%Interval){
            if(!Trace(double(X)-StudioExtent+.371,double(Y)-StudioExtent+.613,false))return false;
            ++Tested[Level];
        }
        const bool Right=X+1<Plan.Width&&Plan.Cell[K+1]!=Level;
        const bool Top=Y+1<Plan.Width&&Plan.Cell[K+std::size_t(Plan.Width)]!=Level;
        if((Right||Top)&&++SeamSeen%97==1&&Seams<16){
            const double SX=double(X)-StudioExtent,SY=double(Y)-StudioExtent;
            if(!Trace(SX+(Right?1.:.371),SY+(Right?.613:1.),true))return false;
        }
    }
    for(int32 L=0;L<3;++L)if(Plan.Levels[std::size_t(L)]>0&&Tested[std::size_t(L)]==0)return false;
    if(SeamSeen&&Seams==0)return false;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_ADAPTIVE_COLLISION samples=%d seams=%d max_delta_cm=%.6f min_normal_dot=%.6f"),
        Samples,Seams,MaxDelta,MinDot);
    return true;
}
bool ClearStudioArt(const FWildwoodStudioRun& Run,const WildwoodStudio::ForestArt::Placement& P)
{
    using namespace WildwoodStudio::ForestArt;
    const FVector2D Delta=FVector2D(P.X,P.Y)-Run.SpawnM;
    if(Delta.SizeSquared()<=FMath::Square(2.+P.HeelRadiusM))return false;
    if(Run.Crowns.HanamiDryBranches&&P.Kind==Role::GroundBranch){
        if(!Run.HanamiWalk.Found||P.Scale!=1.||P.Interaction!=Contact::None)return false;
        const double Heading=FMath::DegreesToRadians(Run.SpawnYaw);const auto& Walk=Run.HanamiWalk;
        if(!WildwoodStudio::HanamiSpringHabitat::MediumShrubRouteClear({P.X,P.Y},P.HeelRadiusM,{Run.SpawnM.X,Run.SpawnM.Y},
            {Run.SpawnM.X+12.*FMath::Cos(Heading),Run.SpawnM.Y+12.*FMath::Sin(Heading)},
            {Walk.Approach.X,Walk.Approach.Y},{Walk.Grove.X,Walk.Grove.Y},{Walk.Bank.X,Walk.Bank.Y}))return false;
    }
    if(P.Kind==Role::BeachRose){
        if(!Run.Crowns.BeachRoseTrial||P.Variant>=Run.Crowns.BeachRoseForms.size()||!Run.HanamiWalk.Found)return false;
        const auto& Form=Run.Crowns.BeachRoseForms[P.Variant];if(!Form.Valid()||P.Scale!=1.)return false;
        const double Heading=FMath::DegreesToRadians(Run.SpawnYaw);const auto& Walk=Run.HanamiWalk;
        if(!WildwoodStudio::HanamiSpringHabitat::MediumShrubRouteClear({P.X,P.Y},Form.Radius(),{Run.SpawnM.X,Run.SpawnM.Y},
            {Run.SpawnM.X+12.*FMath::Cos(Heading),Run.SpawnM.Y+12.*FMath::Sin(Heading)},
            {Walk.Approach.X,Walk.Approach.Y},{Walk.Grove.X,Walk.Grove.Y},{Walk.Bank.X,Walk.Bank.Y}))return false;
    }
    // Medium live shrubs remain nonblocking rooted plants, but the opt-in
    // trial may not project their actual full native envelope into the known
    // arrival and named walking corridors. No authored source is pruned/scaled.
    if(P.Kind==Role::ShrubMiddle&&((Run.Crowns.HanamiUnderstoryGuilds&&P.Group==Assembly::ShadeUnderstory)||P.HabitatRecoveryTriangles)){
        const auto* Size=Run.Crowns.Scan(P.Kind,P.Variant);
        if(!Run.HanamiWalk.Found||!Size||P.TargetLengthM!=0.)return false;
        const double Radius=WildwoodStudio::HanamiSpringHabitat::MediumShrubRadius(Size->WidthM,Size->DepthM,Size->HeightM,P.Scale,P.NX,P.NY,P.NZ);
        const double Heading=FMath::DegreesToRadians(Run.SpawnYaw);
        const auto& Walk=Run.HanamiWalk;
        if(!WildwoodStudio::HanamiSpringHabitat::MediumShrubRouteClear({P.X,P.Y},Radius,{Run.SpawnM.X,Run.SpawnM.Y},
            {Run.SpawnM.X+12.*FMath::Cos(Heading),Run.SpawnM.Y+12.*FMath::Sin(Heading)},
            {Walk.Approach.X,Walk.Approach.Y},{Walk.Grove.X,Walk.Grove.Y},{Walk.Bank.X,Walk.Bank.Y}))return false;
    }
    // New physical ecology parents may not obstruct the already-qualified
    // scenic arrival heading. Low rooted foliage remains freely walkable.
    if(Run.HanamiPassage&&P.Kind==Role::Yoshino){
#if STUDIO_HANAMI_PASSAGE_PIN
        if(P.Scale!=1.)return false;
        namespace Passage=WildwoodStudio::HanamiPassage;
        const Passage::Profile* SourceProfile=&Passage::Private::AProfile;
        if(WildwoodStudio::YoshinoBC::Variant(P.Variant)){
#if STUDIO_HANAMI_BC_PASSAGE_PIN
            if(!Run.Crowns.YoshinoBC||!WildwoodStudio::HanamiBCScope())return false;
            SourceProfile=P.Variant==WildwoodStudio::YoshinoBC::B?&Passage::Private::BProfile:&Passage::Private::CProfile;
#else
            return false;
#endif
        }else if(P.Variant!=0){
#if STUDIO_HANAMI_INDY_PASSAGE_PIN
            if(P.Variant!=IndyAdultYoshinoVariant)return false;
            SourceProfile=&Passage::Private::IndyAProfile;
#else
            return false;
#endif
        }
        const Passage::Tree Tree{P.X,P.Y,P.Z,P.Yaw,P.Scale};
        const auto Check=[&](const Unwritten::Hanami::Point& A,const Unwritten::Hanami::Point& B){
            return Passage::KnownWoodPassage(*SourceProfile,Tree,{A.X,A.Y,A.Z},{B.X,B.Y,B.Z},
                [&](double X,double Y){return PopulationSite(Run,X,Y);});};
        const auto First=Check(Run.HanamiWalk.Approach,Run.HanamiWalk.Grove),Second=Check(Run.HanamiWalk.Grove,Run.HanamiWalk.Bank);
        const bool KnownIntersection=First.KnownWoodIntersects||Second.KnownWoodIntersects;
        const bool Valid=First.Valid&&Second.Valid;
        if(Run.HanamiPassageArm&&(!Valid||KnownIntersection))
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TYPED_PASSAGE_PLAN arm=%d id=%016llx variant=%u x_m=%.6f y_m=%.6f valid=%d known_intersection=%d rejected=%d plan_only=1 native_full_clearance=0 release=0"),Run.HanamiPassageArm,static_cast<unsigned long long>(P.Id),unsigned(P.Variant),P.X,P.Y,int32(Valid),int32(KnownIntersection),int32(Run.HanamiPassageArm==2&&(!Valid||KnownIntersection)));
        // Preserve ordinary reference selection exactly. Invalid source or
        // unknown geometry is not a clearance claim; parser must HOLD on invalid.
        if(Run.HanamiPassageArm!=1&&(!Valid||KnownIntersection))return false;
#else
        return false;
#endif
    }
    if(Run.HanamiWalk.Found&&(P.Interaction==Contact::Trunk||P.Interaction==Contact::Obstacle)){
        const auto NearSegment=[&](const Unwritten::Hanami::Point& A,const Unwritten::Hanami::Point& B){
            const FVector2D Start(A.X,A.Y),Direction(B.X-A.X,B.Y-A.Y),V=FVector2D(P.X,P.Y)-Start;
            const double Q=FMath::Clamp(FVector2D::DotProduct(V,Direction)/Direction.SizeSquared(),0.,1.);
            return (V-Q*Direction).SizeSquared()<FMath::Square(.90+P.HeelRadiusM);
        };
        if(NearSegment(Run.HanamiWalk.Approach,Run.HanamiWalk.Grove)||NearSegment(Run.HanamiWalk.Grove,Run.HanamiWalk.Bank))return false;
    }
    if((Ecological(P.Group)||P.Kind==Role::OakCohort)&&(P.Interaction==Contact::Trunk||P.Interaction==Contact::Obstacle)){
        const double Yaw=FMath::DegreesToRadians(Run.SpawnYaw);const FVector2D Forward(FMath::Cos(Yaw),FMath::Sin(Yaw));
        const double Along=FVector2D::DotProduct(Delta,Forward),Across=FMath::Abs(Forward.X*Delta.Y-Forward.Y*Delta.X);
        if(Along>-P.HeelRadiusM&&Along<12.+P.HeelRadiusM&&Across<.80+P.HeelRadiusM)return false;
    }
    return true;
}
template<class Sampler> WildwoodStudio::ForestArt::TilePlan MakeStudioArtPlanWithSample(const FWildwoodStudioRun& Run,FIntPoint Key,bool Canopy,bool ShadeArea,bool PhysicalRouteOnly,const Sampler& Sample)
{
    // Read-only immutable adaptive mesh and admitted crown dimensions; no
    // UObject, component registration, physics trace, RNG or residency access.
    const auto Clear=[&](const WildwoodStudio::ForestArt::Placement& P){return ClearStudioArt(Run,P);};
    if(Run.Crowns.ShadeCoverage){auto Local=Run.Crowns;Local.ShadeCoverage=ShadeArea&&!Canopy;
        return WildwoodStudio::ForestArt::PlanTile(Run.PopulationSeed,Key.X,Key.Y,Sample,Clear,&Local,!Canopy,true,Canopy,Run.Biome.Active(),PhysicalRouteOnly);}
    using namespace WildwoodStudio;using namespace WildwoodStudio::ForestArt;
    if(Run.TravelGrass.Enabled){auto Local=Run.Crowns;Local.HanamiBroadField=false;return PlanTile(Run.PopulationSeed,Key.X,Key.Y,Sample,Clear,&Local,!Canopy,true,Canopy,Run.Biome.Active(),PhysicalRouteOnly);}
    const bool CaptureHorizon=Canopy&&!PhysicalRouteOnly&&!ShadeArea&&Run.HorizonBudgets.Contains(Key);
    auto Plan=[&](){if(CaptureHorizon){auto LocalCrowns=Run.Crowns;LocalCrowns.HorizonCaptureHalo=true;return PlanTile(Run.PopulationSeed,Key.X,Key.Y,Sample,Clear,&LocalCrowns,!Canopy,true,Canopy,Run.Biome.Active(),PhysicalRouteOnly);}
        return PlanTile(Run.PopulationSeed,Key.X,Key.Y,Sample,Clear,&Run.Crowns,!Canopy,true,Canopy,Run.Biome.Active(),PhysicalRouteOnly);}();
    if(Run.WildGrass.Active()&&!PhysicalRouteOnly&&!ShadeArea){
        HanamiWildGrass::ReplaceLegacy(Plan);
        if(!Canopy&&Run.Crowns.HanamiPhysicalMicroClasts&&Plan.Items.size()<TileBudget){
            namespace Clasts=HanamiFloorClastAssemblies;
            std::vector<Clasts::Source> Exact;
            for(unsigned i=0;i<3;++i){const Role Kind=i==0?Role::Root:i==1?Role::Moss:Role::Stone;
                for(unsigned j=0;j<Variants(Kind);++j)if(const auto* D=Run.Crowns.Scan(Kind,j))Exact.push_back({Kind,j,*D,Run.Crowns.FloorClastLod0[i][j]});}
            const auto RouteClear=[&](const Placement& P){
                if(!Clear(P)||!Run.HanamiWalk.Found)return false;
                const auto& W=Run.HanamiWalk;const double Heading=FMath::DegreesToRadians(Run.SpawnYaw);
                return HanamiSpringHabitat::MediumShrubRouteClear({P.X,P.Y},P.HeelRadiusM,{Run.SpawnM.X,Run.SpawnM.Y},{Run.SpawnM.X+12.*FMath::Cos(Heading),Run.SpawnM.Y+12.*FMath::Sin(Heading)},{W.Approach.X,W.Approach.Y},{W.Grove.X,W.Grove.Y},{W.Bank.X,W.Bank.Y});
            };
            const auto Detail=Clasts::Build(Key.X,Key.Y,Run.PopulationSeed,Sample,RouteClear,Exact,Plan.Items,Plan.FloorClastCrowns,unsigned(TileBudget-Plan.Items.size()));
            Plan.FloorClastGroups=Detail.Groups;Plan.FloorClastTriangles=Detail.Triangles;Plan.FloorClastEligible=Detail.Eligible;
            for(const auto& Child:Detail.Children){Plan.Items.push_back(Child.Pose);Plan.FloorClastIds.push_back(Child.Pose.Id);}
            std::sort(Plan.Items.begin(),Plan.Items.end(),[](const auto& A,const auto& B){return A.Id<B.Id;});
        }
        Plan.FloorClastCrowns.clear();return Plan;
    }
    if(!PhysicalRouteOnly&&!ShadeArea)if(const auto* Budget=Run.HorizonBudgets.Find(Key)){
        namespace H=HanamiHorizonEcology;
        if(!Canopy){Plan.HorizonCanonicalNear=Plan.Items;Plan.HorizonCanonicalCaptured=true;}
        else{
            auto CrownRows=MoveTemp(Plan.HorizonCrownHalo),MidRows=MoveTemp(Plan.HorizonMidstoryHalo);
            if(!CaptureHorizon){++Plan.Truncated;return Plan;}
            const auto Rank=H::Rank(Run.PopulationSeed,Key.X,Key.Y,Sample,Run.Crowns,CrownRows,MidRows);
            const auto Near=PlanTile(Run.PopulationSeed,Key.X,Key.Y,Sample,Clear,&Run.Crowns,true,true,false,Run.Biome.Active(),false);
            Plan.HorizonCanonicalNear=Near.Items;Plan.HorizonCanonicalCaptured=true;
            if(Near.Truncated){++Plan.Truncated;return Plan;}
            // Only truly supplemental roots. Original near roots remain exact
            // native stock; far extras remain the single Structural contact owner.
            const auto Candidate=H::Build(Rank,Run.PopulationSeed,*Budget,Sample,Clear,Run.Crowns,Near,CrownRows,MidRows,false,true);
            for(const auto& R:Candidate.Roots){if(!R.Supplemental){++Plan.Truncated;return Plan;}auto Extra=R.Place;Extra.HorizonRoot=true;Plan.Items.push_back(Extra);}
            Plan.HorizonRoots=Candidate.RootCost;Plan.HorizonTriangles=Candidate.TriangleCost;
            if(Plan.HorizonRoots>Budget->Roots||Plan.HorizonTriangles>Budget->Triangles||Plan.Items.size()>TileBudget){++Plan.Truncated;return Plan;}
            std::sort(Plan.Items.begin(),Plan.Items.end(),[](const Placement& L,const Placement& R){return L.Id<R.Id;});
        }
    }
    return Plan;
}
WildwoodStudio::ForestArt::TilePlan MakeStudioArtPlan(const FWildwoodStudioRun& Run,FIntPoint Key,bool Canopy,bool ShadeArea=false,bool PhysicalRouteOnly=false)
{
    const auto Sample=[&](double X,double Y){return PopulationSite(Run,X,Y);};
    if(!Run.CGapActive||PhysicalRouteOnly)return MakeStudioArtPlanWithSample(Run,Key,Canopy,ShadeArea,PhysicalRouteOnly,Sample);
    auto Plan=MakeStudioArtPlanWithSample(Run,Key,Canopy,ShadeArea,PhysicalRouteOnly,Sample);
    if(!WildwoodStudio::YoshinoCGap::AppendStock(Plan,Run.CGapStock,Canopy))++Plan.Truncated;
    return Plan;
}
FIntPoint TileAt(const FVector2D& P);
bool FindHummockNativeRoute(FWildwoodStudioRun& Run,const WildwoodStudio::AdaptiveMesh& Base,const WildwoodStudio::AdaptiveMesh& Candidate)
{
    using namespace WildwoodStudio;using namespace WildwoodStudio::ForestArt;
    TMap<FIntPoint,std::vector<Placement>> Cached[2][2];bool PlanFailure=false;
    const auto Sample=[&](unsigned Arm,double X,double Y){
        const auto q=(Arm?Candidate:Base).Query(X,Y);TerrainSample h;if(!q.Valid)return Run.Biome.Sample(Run.Field,X,Y,h);
        h.Valid=true;h.HeightM=q.HeightM;h.WaterSurfaceM=q.WaterM;h.WaterDepthM=q.DepthM;h.Wet=q.Wet;h.Channel=q.Channel;
        h.NormalX=q.NX;h.NormalY=q.NY;h.NormalZ=q.NZ;h.Slope=std::hypot(q.NX,q.NY)/q.NZ;
        h.Moisture=q.Moisture;h.Exposure=q.Exposure;h.CanopyPotential=q.Canopy;h.FernPotential=q.Fern;h.RockPotential=q.Rock;h.DrainageDistanceM=q.DrainageM;
        return Run.Biome.Sample(Run.Field,X,Y,h);
    };
    const auto Scope=[&](HummockRoutes::Point P){return Sample(0,P.X,P.Y).Biome.YoshinoShare>=.08&&Sample(1,P.X,P.Y).Biome.YoshinoShare>=.08;};
    const auto surveyed=HummockRoutes::Find(Base,Candidate,Scope);
    const auto At=[&](unsigned Arm,FIntPoint Key,bool Canopy)->const std::vector<Placement>&{
        auto& layer=Cached[Arm][unsigned(Canopy)];if(const auto* existing=layer.Find(Key))return *existing;
        const auto Source=[&](double X,double Y){return Sample(Arm,X,Y);};const auto Clear=[&](const Placement& P){return ClearStudioArt(Run,P);};
        auto plan=PlanTile(Run.PopulationSeed,Key.X,Key.Y,Source,Clear,&Run.Crowns,!Canopy,true,Canopy,Run.Biome.Active());
        if(plan.Truncated)PlanFailure=true;
        std::erase_if(plan.Items,[](const Placement& P){return P.Interaction!=Contact::Trunk&&P.Interaction!=Contact::Obstacle&&!Mature(P.Kind);});
        return layer.Add(Key,MoveTemp(plan.Items));
    };
    const auto HasCherry=[&](unsigned Arm,HummockRoutes::Point Point){
        const auto cell=TileAt(FVector2D(Point.X,Point.Y));bool cherry=false,mixed=false;
        for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x)for(const auto& p:At(Arm,cell+FIntPoint(x,y),true)){
            if(std::hypot(p.X-Point.X,p.Y-Point.Y)>15.)continue;
            if(p.Kind==Role::Yoshino)cherry=true;else if(Mature(p.Kind))mixed=true;
        }
        return cherry&&mixed&&!PlanFailure;
    };
    const auto ClearEdge=[&](unsigned Arm,HummockRoutes::Point A,HummockRoutes::Point B){
        const double len=HummockRoutes::Distance(A,B);const int samples=int(std::ceil(len));
        for(int i=0;i<=samples;++i){const HummockRoutes::Point q{A.X+(B.X-A.X)*i/samples,A.Y+(B.Y-A.Y)*i/samples};
            Placement probe;probe.X=q.X;probe.Y=q.Y;probe.HeelRadiusM=.75;probe.Kind=Role::Grass;probe.Interaction=Contact::Obstacle;
            const auto cell=TileAt(FVector2D(q.X,q.Y));
            for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x)for(bool canopy:{true,false})for(const auto& p:At(Arm,cell+FIntPoint(x,y),canopy))
                if((p.Interaction==Contact::Trunk||p.Interaction==Contact::Obstacle)&&PhysicalConflict(probe,p))return false;
            if(PlanFailure)return false;
        }
        return true;
    };
    unsigned tested=0,habitatRejected=0,obstacleRejected=0;
    for(const auto& route:surveyed.Routes){++tested;bool habitat=true,clear=true;
        for(unsigned arm=0;arm<2;++arm){habitat=habitat&&HasCherry(arm,route.Points[1])&&HasCherry(arm,route.Points[2]);if(PlanFailure)return false;}
        if(!habitat){++habitatRejected;continue;}
        for(unsigned arm=0;arm<2;++arm){clear=clear&&ClearEdge(arm,route.Points[0],route.Points[1])&&ClearEdge(arm,route.Points[1],route.Points[2]);if(PlanFailure)return false;}
        if(!clear){++obstacleRejected;continue;}
        Run.ForestHummockRoute.Reset();for(unsigned j:{0u,1u,2u,1u,0u})Run.ForestHummockRoute.Add(FVector2D(route.Points[j].X,route.Points[j].Y));
        Run.ForestHummockRouteLength=route.Length;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_HUMMOCK_ROUTE source_grid=%llu safe_sites=%llu meaningful_sites=%llu raw_routes=%llu safe_routes=%llu tested=%u habitat_reject=%u obstacle_reject=%u start_m=%.6f,%.6f middle_m=%.6f,%.6f end_m=%.6f,%.6f local_spans_m=%.6f,%.6f,%.6f planned_m=%.6f both_source_collision_plans=1 original_route_unchanged=1 native_walk_pending=1 release=0"),
            uint64(surveyed.GridSites),uint64(surveyed.SafeSites),uint64(surveyed.MeaningfulSites),uint64(surveyed.RawRoutes),uint64(surveyed.SafeRoutes),tested,habitatRejected,obstacleRejected,route.Points[0].X,route.Points[0].Y,route.Points[1].X,route.Points[1].Y,route.Points[2].X,route.Points[2].Y,route.Spans[0],route.Spans[1],route.Spans[2],route.Length);
        return true;
    }
    UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_HUMMOCK_ROUTE_HOLD source_grid=%llu safe_sites=%llu meaningful_sites=%llu raw_routes=%llu safe_routes=%llu tested=%u habitat_reject=%u obstacle_reject=%u"),uint64(surveyed.GridSites),uint64(surveyed.SafeSites),uint64(surveyed.MeaningfulSites),uint64(surveyed.RawRoutes),uint64(surveyed.SafeRoutes),tested,habitatRejected,obstacleRejected);
    return false;
}
bool PrepareHorizonBudget(FWildwoodStudioRun& Run)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    using namespace WildwoodStudio;using namespace WildwoodStudio::ForestArt;
    namespace H=HanamiHorizonEcology;
    if(Run.TravelGrass.Enabled||Run.WildGrass.Active()||!HanamiPreview02HorizonCandidate())return true;
    if(!Run.Crowns.HanamiBroadField||Run.OpenMeadowRoute.Num()!=5||!Run.HorizonBudgets.IsEmpty())return false;
    const double Started=FPlatformTime::Seconds();const auto Anchor=Run.OpenMeadowRoute[2];const auto Base=TileAt(Anchor);
    unsigned BroadRoots=0,BroadTall=0;
    // Exact same full source plans as later native registration. This bounded
    // fixture-only initialization is included in load timing, never a move hitch.
    for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){
        const auto Plan=MakeStudioArtPlan(Run,Base+FIntPoint(X,Y),false);
        if(Plan.Truncated||Plan.HanamiFieldRoots>HanamiBroadField::RootCap||Plan.HanamiFieldTallTriangles>HanamiBroadField::TallTriangleCap)return false;
        BroadRoots+=Plan.HanamiFieldRoots;BroadTall+=Plan.HanamiFieldTallTriangles;
    }
    const auto Residual=H::Residual(BroadRoots,BroadTall);
    if(!Residual.Roots||!Residual.Triangles)return false;
    const auto Sample=[&](double X,double Y){return PopulationSite(Run,X,Y);};
    // Provisional broad terrain-only rank. Actual crown and full source stock
    // are evaluated inside the existing canopy POD worker before registration.
    const std::vector<Placement> Empty;std::vector<H::Chunk> Cells;
    for(int Y=-7;Y<=7;++Y)for(int X=-7;X<=7;++X){const auto K=Base+FIntPoint(X,Y);
        if(FMath::Abs(K.X)>=int32(StudioExtent/16.)||FMath::Abs(K.Y)>=int32(StudioExtent/16.)||FMath::Max(FMath::Abs(X),FMath::Abs(Y))<3)continue;
        const double D=(FVector2D((K.X+.5)*16.,(K.Y+.5)*16.)-Anchor).Size();
        if(D<44.||D>H::CullEndM+12.)continue;
        const auto R=H::Rank(Run.PopulationSeed,K.X,K.Y,Sample,Run.Crowns,Empty,Empty);if(R.Score>0.)Cells.push_back(R);
    }
    const auto Ranked=H::Select(MoveTemp(Cells),Anchor.X,Anchor.Y,Residual);
    if(Ranked.empty())return false;
    const unsigned Count=unsigned(Ranked.size()),Roots=std::min({H::MaxRootsPerChunk,Residual.Roots/Count,Residual.Triangles/(Count*H::SourceTriangleCeiling)});
    if(!Roots)return false;
    for(const auto& R:Ranked)Run.HorizonBudgets.Add(FIntPoint(R.X,R.Y),H::Budget{Roots,Roots*H::SourceTriangleCeiling});
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_HORIZON_BUDGET chunks=%u broad_roots=%u broad_tall_source=%u residual_roots=%u residual_tall=%u each_roots=%u each_source_triangles=%u source_plan_ms=%.3f rank_provisional=1 actual_crown_and_native_seat_pending=1 release=0"),Count,BroadRoots,BroadTall,Residual.Roots,Residual.Triangles,Roots,Roots*H::SourceTriangleCeiling,1000.*(FPlatformTime::Seconds()-Started));
    return true;
#else
    (void)Run;return true;
#endif
}
// Read-only immutable terrain/roster planning; no assets, components or collision calls.
// Every source support trace and ground contact registration remains on game thread.
WildwoodStudio::FStudioGroundLife::FPreparedLitter PrepareStudioNearLitter(const FWildwoodStudioRun& Run,FIntPoint Key,const WildwoodStudio::ForestArt::TilePlan& WholePlan)
{
    const auto Sample=[&](double X,double Y){return PopulationSite(Run,X,Y);};
    std::vector<WildwoodStudio::GroundLife::DriftShelter> DriftShelters;
    if(Run.GroundLife.Drifts||Run.GroundLife.Aprons.Enabled){
        using namespace WildwoodStudio::ForestArt;
        for(const auto& P:WholePlan.Items){
            const unsigned Kind=Mature(P.Kind)||Young(P.Kind)||P.Kind==Role::Root||P.Kind==Role::ScanRoot||P.Kind==Role::Stump?1u:
                P.Kind==Role::Deadwood||P.Kind==Role::ScanDeadfall?2u:
                P.Kind==Role::Moss||P.Kind==Role::Stone||P.Kind==Role::Cliff?3u:0u;
            if(!Kind||(Run.GroundLife.Aprons.Enabled&&P.Kind==Role::Moss))continue;
            const double Radius=FMath::Clamp(P.HeelRadiusM,.10,2.0),Length=FittedLong(P)?P.HalfLengthM:Radius,Width=FittedLong(P)?P.HalfWidthM:Radius;
            DriftShelters.push_back({P.Id,Kind,P.X,P.Y,FittedLong(P)?P.FootprintYaw:P.Yaw,Length,Width});
        }
    }
    std::vector<WildwoodStudio::ForestArt::Placement> StructuralRock;
    for(const auto& P:WholePlan.Items)if(P.Group==WildwoodStudio::ForestArt::Assembly::Bedrock)StructuralRock.push_back(P);
    std::vector<WildwoodStudio::ForestArt::Placement> DuffPhysical;
    if(Run.GroundLife.Duff||Run.GroundLife.Aprons.Enabled)for(const auto& P:WholePlan.Items)if(P.Interaction==WildwoodStudio::ForestArt::Contact::Trunk||P.Interaction==WildwoodStudio::ForestArt::Contact::Obstacle)DuffPhysical.push_back(P);
    auto NearItems=WholePlan.Items;std::erase_if(NearItems,[](const auto& P){return WildwoodStudio::ForestArt::FarLayer(P);});
        const auto ClearLitter=[&](double X,double Y,double Radius){
            for(const auto& Art:NearItems)if(Art.Interaction==WildwoodStudio::ForestArt::Contact::Obstacle&&FVector2D::DistSquared(FVector2D(X,Y),FVector2D(Art.X,Art.Y))<FMath::Square(Radius+Art.HeelRadiusM))return false;
            WildwoodStudio::ForestArt::Placement Loose;Loose.X=X;Loose.Y=Y;Loose.HeelRadiusM=Radius;
            for(const auto& Rock:StructuralRock)if(WildwoodStudio::ForestArt::PhysicalConflict(Loose,Rock))return false;
            return true;
        };
        const auto ClearDuff=[&](double X,double Y,double Radius){
            if(Run.GroundLife.HanamiDuff){
                const auto H=Sample(X,Y);if(!H.Biome.Active||H.Biome.HanamiFloor<.28||H.Biome.Grass>.65||H.Wet||H.Channel||H.WaterDepthM>.001)return false;
                const auto ClearLeg=[&](const Unwritten::Hanami::Point& A,const Unwritten::Hanami::Point& B){
                    const FVector2D Start(A.X,A.Y),D(B.X-A.X,B.Y-A.Y),V=FVector2D(X,Y)-Start;
                    const double T=FMath::Clamp(FVector2D::DotProduct(V,D)/FMath::Max(D.SizeSquared(),1.e-6),0.,1.);
                    return (V-T*D).SizeSquared()>FMath::Square(.90+Radius);};
                if(!Run.HanamiWalk.Found||!ClearLeg(Run.HanamiWalk.Approach,Run.HanamiWalk.Grove)||!ClearLeg(Run.HanamiWalk.Grove,Run.HanamiWalk.Bank))return false;
            }
            if(!ClearLitter(X,Y,Radius))return false;
            const FVector2D D=FVector2D(X,Y)-Run.SpawnM;
            const double Yaw=FMath::DegreesToRadians(Run.SpawnYaw);
            const FVector2D Fwd(FMath::Cos(Yaw),FMath::Sin(Yaw));
            if(D.SizeSquared()<FMath::Square(2.+Radius))return false;
            if(FVector2D::DotProduct(D,Fwd)>-Radius&&FVector2D::DotProduct(D,Fwd)<12.+Radius&&FMath::Abs(Fwd.X*D.Y-Fwd.Y*D.X)<.80+Radius)return false;
            using namespace WildwoodStudio::ForestArt;
            Placement Loose;Loose.X=X;Loose.Y=Y;Loose.HeelRadiusM=Radius;
            for(const auto& Art:DuffPhysical)if(PhysicalConflict(Loose,Art))return false;
            return true;
        };
    return WildwoodStudio::FStudioGroundLife::PrepareLitter(Key,Run.PopulationSeed,Run.GroundLife.Drifts,Run.GroundLife.Duff,Run.GroundLife.HanamiDuff,Sample,ClearLitter,DriftShelters,ClearDuff,Run.GroundLife.Aprons.Enabled,Run.GroundLife.Aprons.DirectionalShelter);
}

FWildwoodStudioRun::FCanopyAirTile CaptureCanopyAir(AIsland& Owner,const WildwoodStudio::ForestArt::TilePlan& Plan,const WildwoodStudio::ForestArt::FNativeTile& Tile,FIntPoint Key)
{
    using namespace WildwoodStudio;using namespace ForestArt;
    FWildwoodStudioRun::FCanopyAirTile Result;Result.IdDigest=Tile.IdDigest;
    TSet<uint64> Expected,Seen;for(const auto& P:Plan.Items)if(Mature(P.Kind)||Young(P.Kind))Expected.Add(P.Id);
    if(Expected.Num()>128){UE_LOG(LogTemp,Warning,TEXT("STUDIO_SHARED_CANOPY_AIR_CAPTURE_HOLD tile=%d,%d reason=expected_cap expected=%d"),Key.X,Key.Y,Expected.Num());return Result;}Result.Crowns.Reserve(Expected.Num());
    for(const auto& I:Tile.SeatedItems){
        if(!Mature(I.Kind)&&!Young(I.Kind))continue;
        const auto Hold=[&](const TCHAR* Reason){UE_LOG(LogTemp,Warning,TEXT("STUDIO_SHARED_CANOPY_AIR_CAPTURE_HOLD tile=%d,%d id=%016llx role=%u variant=%u reason=%s expected=%d seen=%d native_ids=%016llx release=0"),Key.X,Key.Y,I.Id,unsigned(I.Kind),I.Variant,Reason,Expected.Num(),Seen.Num(),Tile.IdDigest);return FWildwoodStudioRun::FCanopyAirTile{};};
        if(!I.Id||!Expected.Contains(I.Id)||Seen.Contains(I.Id)||!I.Component.IsValid()||!I.Component->IsRegistered())return Hold(TEXT("native_identity_or_registration"));
        FTransform Pose;FBox Bounds(ForceInit);const UObject* Asset=nullptr;
        if(const auto* Skin=Cast<UInstancedSkinnedMeshComponent>(I.Component.Get())){
            const auto* Mesh=Cast<USkeletalMesh>(Skin->GetSkinnedAsset());if(!Mesh||!I.SkinId.IsValid()||!Skin->GetInstanceTransform(I.SkinId,Pose,true))return Hold(TEXT("skin_pose"));
            Bounds=Mesh->GetBounds().GetBox();Asset=Mesh;
        }else if(const auto* Static=Cast<UHierarchicalInstancedStaticMeshComponent>(I.Component.Get())){
            const auto* Mesh=Static->GetStaticMesh().Get();if(!Mesh||I.StaticIndex<0||I.StaticIndex>=Static->GetInstanceCount()||!Static->GetInstanceTransform(I.StaticIndex,Pose,true))return Hold(TEXT("static_pose"));
            Bounds=Mesh->GetBoundingBox();Asset=Mesh;
        }else return Hold(TEXT("component_type"));
        const TCHAR* Source=SourcePackage(I.Kind,I.Variant);
        if(!Bounds.IsValid||Pose.ContainsNaN()||!Asset||!Source||Asset->GetOutermost()->GetName()!=Source)return Hold(TEXT("source_package_or_bounds"));
        const auto Relative=Pose.GetRelativeTransform(Owner.GetActorTransform());const auto Root=Relative.TransformPosition(I.SourceHeel)*.01;
        if(FMath::FloorToInt(Root.X/16.)!=Key.X||FMath::FloorToInt(Root.Y/16.)!=Key.Y){UE_LOG(LogTemp,Warning,TEXT("STUDIO_SHARED_CANOPY_AIR_CAPTURE_ROOT tile=%d,%d root_m=%.6f,%.6f"),Key.X,Key.Y,Root.X,Root.Y);return Hold(TEXT("root_tile"));}
        const double Yaw=FMath::DegreesToRadians(Relative.Rotator().Yaw),Co=FMath::Cos(Yaw),Si=FMath::Sin(Yaw);
        FVector Min(MAX_dbl),Max(-MAX_dbl);
        for(int Z=0;Z<2;++Z)for(int Y=0;Y<2;++Y)for(int X=0;X<2;++X){const auto P=Relative.TransformPosition(FVector(X?Bounds.Max.X:Bounds.Min.X,Y?Bounds.Max.Y:Bounds.Min.Y,Z?Bounds.Max.Z:Bounds.Min.Z))*.01;
            const FVector Q(P.X*Co+P.Y*Si,-P.X*Si+P.Y*Co,P.Z);Min=Min.ComponentMin(Q);Max=Max.ComponentMax(Q);}
        const FVector Mid=(Min+Max)*.5,Size=Max-Min;
        const double Opacity=I.Kind==Role::Spruce?.87:Mature(I.Kind)?.70:.48;
        SharedCanopyAir::Crown C{I.Id,Mid.X*Co-Mid.Y*Si,Mid.X*Si+Mid.Y*Co,Size.X,Size.Y,Size.Z,Co,Si,Opacity,StaticYoung(I.Kind)};
        // Width/height from actual original asset and native instance pose,
        // opacity is the existing authored ecological crown approximation.
        if(!SharedCanopyAir::RootReach(C,Root.X,Root.Y)){UE_LOG(LogTemp,Warning,TEXT("STUDIO_SHARED_CANOPY_AIR_CAPTURE_ENVELOPE tile=%d,%d size_m=%.6f,%.6f,%.6f center_m=%.6f,%.6f root_m=%.6f,%.6f"),Key.X,Key.Y,C.Width,C.Depth,C.Height,C.X,C.Y,Root.X,Root.Y);return Hold(TEXT("envelope"));}
        if(C.ExactShortYoung&&C.Height<1.)UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_CANOPY_AIR_SHORT_YOUNG tile=%d,%d id=%016llx role=%u variant=%u actual_height_m=%.6f actual_width_m=%.6f actual_depth_m=%.6f model_minimum_m=1.0 exact_source_pose=1 release=0"),Key.X,Key.Y,I.Id,unsigned(I.Kind),I.Variant,C.Height,C.Width,C.Depth);
        Result.Crowns.Add(C);Seen.Add(I.Id);
    }
    Result.Complete=Seen.Num()==Expected.Num();if(!Result.Complete)UE_LOG(LogTemp,Warning,TEXT("STUDIO_SHARED_CANOPY_AIR_CAPTURE_HOLD tile=%d,%d reason=roster_count expected=%d seen=%d native_ids=%016llx release=0"),Key.X,Key.Y,Expected.Num(),Seen.Num(),Tile.IdDigest);return Result;
}
bool BuildArt(AIsland& Owner,USceneComponent& Parent,FWildwoodStudioRun& Run,FIntPoint Key,bool Canopy,FWildwoodStudioRun::FPreparedCanopy* Prepared=nullptr)
{
    auto& Tiles=Canopy?Run.CanopyTiles:Run.NearTiles;
    auto& Failed=Canopy?Run.FailedCanopy:Run.FailedNear;
    if(Tiles.Contains(Key))return true;
    if(Failed.Contains(Key))return false;
    const auto Sample=[&](double X,double Y){return PopulationSite(Run,X,Y);};
    const double TileStarted=FPlatformTime::Seconds();
    const bool Precomputed=Prepared&&Prepared->Canopy==Canopy&&Prepared->Key==Key&&Prepared->Plan.X==Key.X&&Prepared->Plan.Y==Key.Y;
    // Never let a live attended request fall back to a blocking pure planner.
    if((Run.AttendedAsyncStarted||Run.ColdPlanning)&&!Precomputed){UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_ASYNC invalid_prepared tile=%d,%d canopy=%d"),Key.X,Key.Y,int32(Canopy));return false;}
    auto Plan=Precomputed?MoveTemp(Prepared->Plan):MakeStudioArtPlan(Run,Key,Canopy);
    if(Plan.HorizonCanonicalCaptured){
        const auto& OtherMap=Canopy?Run.NearTiles:Run.CanopyTiles;
        if(const auto* Other=OtherMap.Find(Key);Other&&Other->IsValid()){
            if(!(*Other)->HorizonCanonicalCaptured||(*Other)->HorizonCanonicalNear!=Plan.HorizonCanonicalNear){
                Failed.Add(Key);UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_HORIZON_HOLD tile=%d,%d canonical_near_changed=1"),Key.X,Key.Y);return false;}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_HORIZON_TRANSITION tile=%d,%d canopy_arrival=%d exact_canonical_near=1 single_native_geometry_owner=1 no_near_duplicate=1"),Key.X,Key.Y,int32(Canopy));
        }
    }
    if(Precomputed&&!Canopy&&WildwoodStudio::HanamiPreview02RichVisual()&&!Plan.Truncated){
        if(!Prepared->GroundLitter.IsSet()||(FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioGroundFootprintWitness"))&&!Prepared->GroundFootprint.IsSet())){Failed.Add(Key);return false;}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREPARED_GROUND tile=%d,%d litter_planned=%llu footprint=%d pure_worker=1 same_native_support=1 same_ground_contact_owner=1 release=0"),Key.X,Key.Y,uint64(Prepared->GroundLitter->Items.size()),int32(Prepared->GroundFootprint.IsSet()));
    }
    const double PlanFinished=FPlatformTime::Seconds();
    if(Run.StreamWitness||Run.StableStreamPacing)UE_LOG(LogTemp,Display,TEXT("STUDIO_STREAM_PLAN frame=%llu tile=%d,%d canopy=%d async=%d pure_ms=%.3f game_plan_ms=%.3f"),
        GFrameCounter,Key.X,Key.Y,int32(Canopy),int32(Precomputed),Precomputed?Prepared->PlanMs:1000.*(PlanFinished-TileStarted),1000.*(PlanFinished-TileStarted));
    // Mandatory parent/child overflow is not a successful partial tile.
    // Optional mass reduction is planned and separately counted.
    if(Plan.Truncated){Failed.Add(Key);UE_LOG(LogTemp,Error,TEXT("STUDIO_ECOLOGY mandatory tile budget overflow tile=%d,%d count=%u"),Key.X,Key.Y,Plan.Truncated);return false;}
    // Two disjoint residency layers share one deterministic complete plan.
    // Never reselect a variant or duplicate physical stems in the foreground.
    // The near ground-litter owner must still know solid structural bedrock
    // after the far/near instance split. Otherwise loose litter could be
    // hidden inside real rocks or create false footstep contact.
    std::vector<WildwoodStudio::GroundLife::DriftShelter> DriftShelters;
    const bool NeedLocalLitterPlan=!Prepared||!Prepared->GroundLitter.IsSet();
    if(NeedLocalLitterPlan&&!Canopy&&(Run.GroundLife.Drifts||Run.GroundLife.Aprons.Enabled)){
        using namespace WildwoodStudio::ForestArt;
        for(const auto& P:Plan.Items){
            const unsigned Kind=Mature(P.Kind)||Young(P.Kind)||P.Kind==Role::Root||P.Kind==Role::ScanRoot||P.Kind==Role::Stump?1u:
                P.Kind==Role::Deadwood||P.Kind==Role::ScanDeadfall?2u:
                P.Kind==Role::Moss||P.Kind==Role::Stone||P.Kind==Role::Cliff?3u:0u;
            if(!Kind||(Run.GroundLife.Aprons.Enabled&&P.Kind==Role::Moss))continue;
            const double Radius=FMath::Clamp(P.HeelRadiusM,.10,2.0),Length=FittedLong(P)?P.HalfLengthM:Radius,Width=FittedLong(P)?P.HalfWidthM:Radius;
            DriftShelters.push_back({P.Id,Kind,P.X,P.Y,FittedLong(P)?P.FootprintYaw:P.Yaw,Length,Width});
        }
    }
    std::vector<WildwoodStudio::ForestArt::Placement> StructuralRock;
    if(NeedLocalLitterPlan&&!Canopy)for(const auto& P:Plan.Items)if(P.Group==WildwoodStudio::ForestArt::Assembly::Bedrock)StructuralRock.push_back(P);
    std::vector<WildwoodStudio::ForestArt::Placement> DuffPhysical;
    if(NeedLocalLitterPlan&&!Canopy&&(Run.GroundLife.Duff||Run.GroundLife.Aprons.Enabled))for(const auto& P:Plan.Items)if(P.Interaction==WildwoodStudio::ForestArt::Contact::Trunk||P.Interaction==WildwoodStudio::ForestArt::Contact::Obstacle)DuffPhysical.push_back(P);
    // Dedicated offscreen young-growth experiment only. Canonical source plans
    // remain unchanged, including mature trees and every original non-young ID.
    std::vector<WildwoodStudio::YoungGrowthPalette::Proposal> YoungRows;
    if(Canopy&&WildwoodStudio::YoungGrowthCommandScope()){
        using namespace WildwoodStudio;
        std::vector<ForestArt::Placement> Halo,Crowns,Midstory;
        for(int32 DY=-1;DY<=1;++DY)for(int32 DX=-1;DX<=1;++DX){
            const auto Canonical=MakeStudioArtPlan(Run,Key+FIntPoint(DX,DY),false);
            if(Canonical.Truncated){Failed.Add(Key);return false;}
            for(const auto& P:Canonical.Items){Halo.push_back(P);if(ForestArt::Mature(P.Kind))Crowns.push_back(P);else if(P.Group==ForestArt::Assembly::Midstory)Midstory.push_back(P);}
        }
        const auto Light=[&](double X,double Y,const ForestArt::Site& H){return ForestArt::GroundLightAt(X,Y,H,Run.Crowns,Crowns,Midstory);};
        auto* NativeTerrain=Cast<UPrimitiveComponent>(&Parent);if(!NativeTerrain){Failed.Add(Key);return false;}
        const auto Clear=[&](const YoungGrowthPalette::Proposal& Q,const YoungGrowthPalette::Profile&){
            if(Q.Seat.Group!=ForestArt::Assembly::Midstory)return false; // one native residency owner
            auto Full=Q.Seat;const auto* Src=YoungGrowthNative::Find(Q.SourceId);if(!Src)return false;
            Full.HeelRadiusM=FMath::Max(Full.HeelRadiusM,.01*FMath::Sqrt(FMath::Square(FMath::Max(FMath::Abs(Src->MinCm.X),FMath::Abs(Src->MaxCm.X)))+FMath::Square(FMath::Max(FMath::Abs(Src->MinCm.Y),FMath::Abs(Src->MaxCm.Y)))));
            return ClearStudioArt(Run,Full);
        };
        const auto Support=[&](const YoungGrowthPalette::Proposal& Q,const YoungGrowthPalette::Profile&,const ForestArt::Site&){const auto* S=YoungGrowthNative::Find(Q.SourceId);FTransform Pose;double Delta=0.;return S&&YoungGrowthNative::PoseAndSupport(*NativeTerrain,Parent.GetComponentTransform(),Q,*S,Pose,Delta);};
        auto Profiles=YoungGrowthNative::Profiles();if(Profiles.empty()){Failed.Add(Key);return false;}
        YoungRows=YoungGrowthPalette::Plan(Plan,Halo,Profiles,Run.PopulationSeed,true,true,Sample,Light,Clear,Support);
        // Replace only exact young anchors; no duplicate original ID or visual
        // fallback after a proposed native source fails actual registration.
        for(const auto& Q:YoungRows)if(Q.ReplacesAnchor){const auto Before=Plan.Items.size();std::erase_if(Plan.Items,[&](const auto& P){return P.Id==Q.Seat.Id&&YoungGrowthPalette::IsAnchor(P)&&P.Group==ForestArt::Assembly::Midstory;});if(Plan.Items.size()+1!=Before){Failed.Add(Key);return false;}}
        if(Plan.Items.size()+YoungRows.size()>ForestArt::TileBudget){Failed.Add(Key);return false;}
    }
    // Private native-scale fern morphologies use original approved ROOTED anchors only.
    // Never modify canonical trees, soil, gameplay collision, far stock or total rooted density.
    std::vector<WildwoodStudio::BrackenNear::Proposal> BrackenRows;WildwoodStudio::BrackenNear::PlanEvidence BrackenEvidence;
    if(!Canopy&&WildwoodStudio::BrackenNearScope()){
        using namespace WildwoodStudio;using namespace ForestArt;
        auto* Terrain=Cast<UPrimitiveComponent>(&Parent);if(!Terrain){Failed.Add(Key);return false;}
        std::vector<Placement> Crowns,Midstory;
        for(const auto& P:Plan.Items){if(Mature(P.Kind))Crowns.push_back(P);else if(P.Group==Assembly::Midstory)Midstory.push_back(P);}
        const auto Light=[&](double X,double Y,const ForestArt::Site& H){return GroundLightAt(X,Y,H,Run.Crowns,Crowns,Midstory);};
        const auto Clear=[&](const Placement& P,const BrackenNear::Form& F){
            const auto* D=Run.Crowns.Scan(P.Kind,P.Variant);if(!D||!D->Valid()||P.NZ<.90)return false;
            // Exact source bounding projection, not an inscribed-circle
            // approximation that rejects every existing native FernBed fan.
            const auto* S=BrackenNearNative::Find(F.Certificate.Variant);if(!S)return false;
            const BrackenNear::NativeEnvelope E{{S->MinCm.X*.01,S->MinCm.Y*.01,S->MinCm.Z*.01},{S->MaxCm.X*.01,S->MaxCm.Y*.01,S->MaxCm.Z*.01},{S->AnchorCm.X*.01,S->AnchorCm.Y*.01,S->AnchorCm.Z*.01}};
            return BrackenNear::FitsOriginalFernEnvelope(P,*D,E)&&ClearStudioArt(Run,P);
        };
        const auto Support=[&](const BrackenNear::Proposal& Q,const BrackenNear::Form&){const auto* S=BrackenNearNative::Find(Q.SourceVariant);FTransform Pose;double Delta=0.;return S&&BrackenNearNative::PoseAndSupport(*Terrain,Parent.GetComponentTransform(),Q,*S,Pose,Delta);};
        BrackenRows=BrackenNear::Plan(Plan,BrackenNearNative::Forms(),Sample,Light,Clear,Support,&BrackenEvidence);
        for(const auto& Q:BrackenRows){const auto N=Plan.Items.size();std::erase_if(Plan.Items,[&](const auto& P){return P.Id==Q.Original.Id&&P.Kind==Role::Fern&&P.Interaction==Contact::Rooted;});if(Plan.Items.size()+1!=N){Failed.Add(Key);return false;}}
    }
    std::erase_if(Plan.Items,[Canopy](const auto& P){return WildwoodStudio::ForestArt::FarLayer(P)!=Canopy;});
    // Optional bounded private observation: source-bound projected geometric
    // coverage of owned items, not an opaque-pixel or shadow claim. Native
    // renderer/plant motion still requires matched visual review.
    if(!Canopy&&FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioGroundFootprintWitness")))
    {
        const auto Coverage=Prepared&&Prepared->GroundFootprint.IsSet()?Prepared->GroundFootprint.GetValue():WildwoodStudio::ForestArt::MeasureGroundCoverage(Key.X*16.,Key.Y*16.,16.,Plan.Items,Run.Crowns,Sample,1.);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_FOOTPRINT tile=%d,%d dry=%u rooted=%u any=%u overlap=%u unknown=%u owned_only=1 step_m=1"),Key.X,Key.Y,Coverage.Dry,Coverage.Rooted,Coverage.Any,Coverage.Overlap,Coverage.Unknown);
    }
    auto Tile=MakeUnique<WildwoodStudio::ForestArt::FNativeTile>();FString Error;
    const double NativeStarted=FPlatformTime::Seconds();double GroundLifeMs=0.;
    if(!WildwoodStudio::ForestArt::BuildTile(Owner,Parent,Plan,*Tile,Error,Run.WindMode)){
        Failed.Add(Key);
        UE_LOG(LogTemp,Error,TEXT("STUDIO_ART failed tile=%d,%d reason=%s"),Key.X,Key.Y,*Error);
        return false;
    }
    if(Plan.HorizonCanonicalCaptured){
        Tile->HorizonCanonicalNear=MoveTemp(Plan.HorizonCanonicalNear);Tile->HorizonCanonicalCaptured=true;
        const auto& OtherMap=Canopy?Run.NearTiles:Run.CanopyTiles;
        if(const auto* Other=OtherMap.Find(Key);Other&&Other->IsValid()){
            const auto& BaseNear=Canopy?**Other:*Tile;const auto& HorizonCanopy=Canopy?*Tile:**Other;
            TSet<uint64> NearIds;for(const auto& S:BaseNear.SeatedItems){if(S.HorizonRoot||NearIds.Contains(S.Id)){WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;}NearIds.Add(S.Id);}
            unsigned ActualHorizon=0;for(const auto& S:HorizonCanopy.SeatedItems)if(S.HorizonRoot){if(NearIds.Contains(S.Id)||!S.Component.IsValid()||!S.Component->IsRegistered()){WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;}++ActualHorizon;}
            if(ActualHorizon!=HorizonCanopy.HorizonRoots||unsigned(BaseNear.SeatedItems.Num())!=BaseNear.Instances){WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_HORIZON_CROSS tile=%d,%d actual_horizon=%u actual_near_ids=%d exact_canonical_near=1 no_actual_duplicate=1 same_structural_contact_owner=1 geometry_recreated=0"),Key.X,Key.Y,ActualHorizon,NearIds.Num());
        }
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(WildwoodStudio::HanamiCloverPocketScope()){
        // This is exactly the already-selected original native layer. Keep
        // bounded resident provenance instead of rebuilding 18 complete plans
        // synchronously for each decorative tile. No canonical IDs change.
        Tile->CloverCanonicalPlan=Plan.Items;Tile->CloverCanonicalPlanCaptured=true;
    }
#endif
    if(Canopy&&WildwoodStudio::YoungGrowthCommandScope()){
        auto* Terrain=Cast<UPrimitiveComponent>(&Parent);
        if(!Terrain||!WildwoodStudio::YoungGrowthNative::Register(Owner,Parent,*Terrain,YoungRows,*Tile,Run.WindMode)){
            WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_YOUNG_TILE tile=%d,%d proposals=%d registered=1 canonical_mature_unchanged=1 release=0"),Key.X,Key.Y,int32(YoungRows.size()));
    }
    if(!Canopy&&WildwoodStudio::BrackenNearScope()){
        auto* Terrain=Cast<UPrimitiveComponent>(&Parent);
        if(!Terrain||!WildwoodStudio::BrackenNearNative::Register(Owner,Parent,*Terrain,BrackenRows,*Tile,Run.WindMode)){WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_BRACKEN_TILE tile=%d,%d exact_original_anchor_replacements=%d original_density_preserved=1 local_planned_light_only=1 release=0"),Key.X,Key.Y,int32(BrackenRows.size()));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_BRACKEN_ELIGIBILITY tile=%d,%d fern_roots=%u canonical_fern_bed=%u form_trials=%u certified=%u habitat=%u root_reserve=%u projected_envelope_clear=%u actual_support=%u accepted=%u exact_box_projection=1 release=0"),Key.X,Key.Y,BrackenEvidence.AllFernRoots,BrackenEvidence.CanonicalFernBedRoots,BrackenEvidence.FormTrials,BrackenEvidence.Certified,BrackenEvidence.Habitat,BrackenEvidence.RootReserve,BrackenEvidence.EnvelopeAndClear,BrackenEvidence.ActualSupport,BrackenEvidence.Accepted);
    }
    if(Tile->MaxSeatDeltaCm>1.5){
        UE_LOG(LogTemp,Error,TEXT("STUDIO_ADAPTIVE_ART rejected tile=%d,%d actual_query_collision_delta_cm=%.6f"),Key.X,Key.Y,Tile->MaxSeatDeltaCm);
        WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;
    }
    if(Canopy&&Run.CGapActive){
        const auto I=Run.CGapStock.ByTile.find({Key.X,Key.Y});
        if(I!=Run.CGapStock.ByTile.end())for(const auto& Row:I->second){
            const auto& P=Row.Item;
            const WildwoodStudio::ForestArt::FSeatedItem* Exact=nullptr;int32 Matches=0;
            for(const auto& Actual:Tile->SeatedItems)if(Actual.Id==P.Id){++Matches;Exact=&Actual;}
            auto* Batch=Exact?Cast<UInstancedSkinnedMeshComponent>(Exact->Component.Get()):nullptr;
            auto* Proxy=Exact?Exact->PhysicalCollider.Get():nullptr;
            FTransform ActualPose;
            const FString ExpectedSource=TEXT("/Game/Megaplant_Library/Tree_Yoshino_Cherry/Tree_Yoshino_Cherry_01/SK_Yoshino_Cherry_01_C.SK_Yoshino_Cherry_01_C");
            if(Matches!=1||!Exact||Exact->Kind!=WildwoodStudio::ForestArt::Role::Yoshino||Exact->Variant!=WildwoodStudio::YoshinoBC::C||
               !Batch||!Batch->IsRegistered()||!Batch->GetSkinnedAsset()||Batch->GetSkinnedAsset()->GetPathName()!=ExpectedSource||
               !Proxy||!Proxy->IsRegistered()||!Proxy->IsQueryCollisionEnabled()||Batch->IsQueryCollisionEnabled()||Proxy->CanEverAffectNavigation()||
               !Batch->GetInstanceTransform(Exact->SkinId,ActualPose,false)||!ActualPose.GetScale3D().Equals(FVector::OneVector,.0001)||
               !FVector2D(ActualPose.GetTranslation().X,ActualPose.GetTranslation().Y).Equals(FVector2D(P.X*100.,P.Y*100.),.02)){
                UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_CGAP_REGISTER_FAIL tile=%d,%d id=%016llx actual_matches=%d"),Key.X,Key.Y,static_cast<unsigned long long>(P.Id),Matches);
                WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;
            }
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CGAP_REGISTERED tile=%d,%d id=%016llx xy_m=%.9f,%.9f canopy=%.9f ground=%.9f native_scale=1 actual_tile_registration=1 actual_exact_id_pose=1 actual_collider=1 source=%s new_stock=1 canonical_replaced=0"),Key.X,Key.Y,static_cast<unsigned long long>(P.Id),P.X,P.Y,Row.CanopyLight,Row.GroundLight,*ExpectedSource);
        }
    }
    const double NativeFinished=FPlatformTime::Seconds();
    const double MaxSeat=Tile->MaxSeatDeltaCm;
    if(WildwoodStudio::HanamiPreview02SurveyScope()){
        // Actual registered seat roster after BuildTile, not source-plan count.
        // Exclude only exact Group.Field-tagged supplemental roots. Preserve
        // original crown/sward/ordinary stock IDs and report both counts.
        const auto RejectStock=[&](){WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;};
        if(unsigned(Tile->SeatedItems.Num())!=Tile->Instances)return RejectStock();
        uint64 StockDigest=0;unsigned StockCount=0,FieldCount=0,RecoveryCount=0,HorizonCount=0;TSet<uint64> StockIds;
        for(const auto& Actual:Tile->SeatedItems){
            if(!Actual.Id||StockIds.Contains(Actual.Id)||!Actual.Component.IsValid()||!Actual.Component->IsRegistered())return RejectStock();
            StockIds.Add(Actual.Id);
            if(Actual.HorizonRoot){if(!Canopy||Actual.BroadFieldRoot||Actual.HabitatRecoveryRoot)return RejectStock();++HorizonCount;continue;}
            if(Actual.BroadFieldRoot&&Actual.HabitatRecoveryRoot)return RejectStock();
            if(Actual.BroadFieldRoot){++FieldCount;continue;}
            if(Actual.HabitatRecoveryRoot){++RecoveryCount;continue;}
            StockDigest^=WildwoodStudio::ForestArt::Mix(Actual.Id);++StockCount;
        }
        if(StockCount+FieldCount+RecoveryCount+HorizonCount!=Tile->Instances||HorizonCount!=Plan.HorizonRoots||FieldCount!=Plan.HanamiFieldRoots||RecoveryCount!=Plan.HabitatRecoveryRoots)return RejectStock();
        if(WildwoodStudio::HanamiPreview02HorizonCandidate()){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_BASE_STOCK tile=%d,%d canopy=%d ordinary_sward=%u baseline_ids=%016llx field=%u total=%u actual_native=1 recovery=%u horizon=%u"),Key.X,Key.Y,int32(Canopy),StockCount,StockDigest,FieldCount,Tile->Instances,RecoveryCount,HorizonCount);}
        else if(Run.Crowns.HanamiGroundGuildRecovery){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_BASE_STOCK tile=%d,%d canopy=%d ordinary_sward=%u baseline_ids=%016llx field=%u total=%u actual_native=1 recovery=%u"),Key.X,Key.Y,int32(Canopy),StockCount,StockDigest,FieldCount,Tile->Instances,RecoveryCount);
        }else{
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_BASE_STOCK tile=%d,%d canopy=%d ordinary_sward=%u baseline_ids=%016llx field=%u total=%u actual_native=1"),Key.X,Key.Y,int32(Canopy),StockCount,StockDigest,FieldCount,Tile->Instances);
        }
    }
    if(Run.Biome.Active()){
        const auto Proposal=PopulationSite(Run,(Key.X+.5)*16.,(Key.Y+.5)*16.);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_BIOME_TILE fingerprint=%016llx tile=%d,%d canopy=%d proposed=%d unbound_mature=%.6f unbound_signature=%.6f actual_instances=%u id_digest=%016llx seat_cm=%.6f"),
            static_cast<uint64>(Run.Biome.Fingerprint()),Key.X,Key.Y,int32(Canopy),int32(Proposal.Biome.Active),
            WildwoodStudio::BiomePopulation::Frozen::UnboundMatureShare(Proposal),Proposal.Biome.SignatureUnbound,Tile->Instances,static_cast<uint64>(Tile->IdDigest),MaxSeat);
        if(Canopy&&WildwoodStudio::HanamiPreview02WoodlandMapArm()){
            using namespace WildwoodStudio::ForestArt;unsigned Planned=0,Registered=0,Spruce=0,Aspen=0,Yoshino=0,LargeSpruce=0,LargeAspen=0;
            for(const auto& P:Plan.Items)if(Mature(P.Kind)){++Planned;bool Exact=false;for(const auto& A:Tile->SeatedItems)if(A.Id==P.Id&&A.Kind==P.Kind&&A.Variant==P.Variant&&A.Component.IsValid()&&A.Component->IsRegistered()&&A.PhysicalCollider.IsValid()&&A.PhysicalCollider->IsRegistered()){Exact=true;break;}if(!Exact){WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;}}
            for(const auto& A:Tile->SeatedItems)if(Mature(A.Kind)){++Registered;Spruce+=A.Kind==Role::Spruce;Aspen+=A.Kind==Role::Aspen;Yoshino+=A.Kind==Role::Yoshino;LargeSpruce+=A.Kind==Role::Spruce&&A.Variant<2;LargeAspen+=A.Kind==Role::Aspen&&A.Variant<2;}
            if(Registered!=Planned){WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_WOODLAND_MAP_TILE arm=%d tile=%d,%d strength=%.6f density=%.6f closure=%.6f bound=%.6f grass=%.6f fern=%.6f planned_mature=%u registered_mature=%u spruce=%u aspen=%u yoshino=%u large_spruce=%u large_aspen=%u actual_id_source_query=1 release=0"),WildwoodStudio::HanamiPreview02WoodlandMapArm(),Key.X,Key.Y,Proposal.Biome.WoodlandMapStrength,Proposal.Biome.Density,Proposal.Biome.Closure,Proposal.Biome.Conifer+Proposal.Biome.Pioneer+Proposal.Biome.YoshinoShare,Proposal.Biome.Grass,Proposal.Biome.Fern,Planned,Registered,Spruce,Aspen,Yoshino,LargeSpruce,LargeAspen);
        }
    }

    if(!Canopy){
        const auto ClearLitter=[&](double X,double Y,double Radius){
            for(const auto& Art:Plan.Items)if(Art.Interaction==WildwoodStudio::ForestArt::Contact::Obstacle&&FVector2D::DistSquared(FVector2D(X,Y),FVector2D(Art.X,Art.Y))<FMath::Square(Radius+Art.HeelRadiusM))return false;
            WildwoodStudio::ForestArt::Placement Loose;Loose.X=X;Loose.Y=Y;Loose.HeelRadiusM=Radius;
            for(const auto& Rock:StructuralRock)if(WildwoodStudio::ForestArt::PhysicalConflict(Loose,Rock))return false;
            return true;
        };
        const auto ClearDuff=[&](double X,double Y,double Radius){
            if(Run.GroundLife.HanamiDuff){
                const auto H=Sample(X,Y);if(!H.Biome.Active||H.Biome.HanamiFloor<.28||H.Biome.Grass>.65||H.Wet||H.Channel||H.WaterDepthM>.001)return false;
                const auto ClearLeg=[&](const Unwritten::Hanami::Point& A,const Unwritten::Hanami::Point& B){
                    const FVector2D Start(A.X,A.Y),D(B.X-A.X,B.Y-A.Y),V=FVector2D(X,Y)-Start;
                    const double T=FMath::Clamp(FVector2D::DotProduct(V,D)/FMath::Max(D.SizeSquared(),1.e-6),0.,1.);
                    return (V-T*D).SizeSquared()>FMath::Square(.90+Radius);};
                if(!Run.HanamiWalk.Found||!ClearLeg(Run.HanamiWalk.Approach,Run.HanamiWalk.Grove)||!ClearLeg(Run.HanamiWalk.Grove,Run.HanamiWalk.Bank))return false;
            }
            if(!ClearLitter(X,Y,Radius))return false;
            const FVector2D D=FVector2D(X,Y)-Run.SpawnM;
            const double Yaw=FMath::DegreesToRadians(Run.SpawnYaw);
            const FVector2D Fwd(FMath::Cos(Yaw),FMath::Sin(Yaw));
            if(D.SizeSquared()<FMath::Square(2.+Radius))return false;
            if(FVector2D::DotProduct(D,Fwd)>-Radius&&FVector2D::DotProduct(D,Fwd)<12.+Radius&&FMath::Abs(Fwd.X*D.Y-Fwd.Y*D.X)<.80+Radius)return false;
            using namespace WildwoodStudio::ForestArt;
            Placement Loose;Loose.X=X;Loose.Y=Y;Loose.HeelRadiusM=Radius;
            for(const auto& Art:DuffPhysical)if(PhysicalConflict(Loose,Art))return false;
            return true;
        };
        if(auto* Physical=Cast<UPrimitiveComponent>(&Parent)){const double GroundStarted=FPlatformTime::Seconds();Run.GroundLife.BuildTile(Owner,*Physical,Key,Run.PopulationSeed,Sample,ClearLitter,DriftShelters,ClearDuff,Prepared&&Prepared->GroundLitter.IsSet()?&Prepared->GroundLitter.GetValue():nullptr);GroundLifeMs=1000.*(FPlatformTime::Seconds()-GroundStarted);}
        using namespace WildwoodStudio::ForestArt;
        if(Run.Crowns.GroundArtTrial||Run.Crowns.HanamiDryBranches){
            unsigned Branch=0,Tuft=0,Broad=0;
            for(const auto& P:Plan.Items){Branch+=unsigned(P.Kind==Role::GroundBranch);Tuft+=unsigned(P.Kind==Role::GroundTuft);Broad+=unsigned(P.Kind==Role::GroundCelandine);}
            if(Run.Crowns.HanamiDryBranches){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DRY_BRANCH_TILE tile=%d,%d actual=%u planned=%u rejected=%u tuft=%u broadleaf=%u replacements=%u near_only=1 optical=0 release=0"),Key.X,Key.Y,Branch,Plan.GroundAccents,Plan.GroundAccentRejected,Tuft,Broad,Plan.GroundVariantReplaced);}
            else {UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_ACCENT_TILE tile=%d,%d branch=%u tuft=%u broadleaf=%u admitted=%u rejected=%u pending_visual=1 added=%u replacements=%u"),Key.X,Key.Y,Branch,Tuft,Broad,Plan.GroundAccents+Plan.GroundVariantReplaced,Plan.GroundAccentRejected,Plan.GroundAccents,Plan.GroundVariantReplaced);}
        }
        unsigned Parents=0,Children=0,Trunks=0,Logs=0,Rocks=0,Bank=0;
        for(const auto& P:Plan.Items)if(Ecological(P.Group)){
            Parents+=unsigned(P.ParentId==0);Children+=unsigned(P.ParentId!=0);
            Trunks+=unsigned(Young(P.Kind));Logs+=unsigned(DeadfallRole(P.Kind));
            Rocks+=unsigned(P.Kind==Role::Cliff);Bank+=unsigned(P.Group==Assembly::RiverShelf);
        }
        if(Run.Crowns.CC0Production){
            unsigned Counts[unsigned(Role::Count)]={};
            for(const auto& P:Plan.Items)++Counts[unsigned(P.Kind)];
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CC0_TILE tile=%d,%d shrub_middle=%u shrub_fringe=%u nettle=%u moss=%u deadfall=%u root=%u requested=%u budget_rejected=%u"),Key.X,Key.Y,
                Counts[unsigned(Role::ShrubMiddle)],Counts[unsigned(Role::ShrubFringe)],Counts[unsigned(Role::Nettle)],Counts[unsigned(Role::LivingMoss)],Counts[unsigned(Role::ScanDeadfall)],Counts[unsigned(Role::ScanRoot)],Plan.CC0Requested,Plan.CC0BudgetRejected);
        }
        if(Run.Crowns.CanopyGroundResponse){
            unsigned Counts[3][6]={};double Minimum[3]={1.,1.,1.},Maximum[3]={0.,0.,0.};
            for(const auto& Plant:Plan.Items){
                if(Plant.GroundCanopyLight<0.)continue;
                if(Plant.GroundCanopyLight>1.){WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;}
                const unsigned Band=GroundLightBand(Plant.GroundCanopyLight);
                const Role Canonical=Plant.OriginalVisualRole!=Role::Count?Plant.OriginalVisualRole:Plant.Kind;
                const unsigned Class=Canonical==Role::Grass?0u:Canonical==Role::Fern?1u:Canonical==Role::Flower?2u:
                    Canonical==Role::ShrubMiddle||Canonical==Role::ShrubFringe?3u:Canonical==Role::Nettle?4u:Canonical==Role::LivingMoss?5u:6u;
                if(Class>=6u){WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;}
                ++Counts[Band][Class];Minimum[Band]=FMath::Min(Minimum[Band],Plant.GroundCanopyLight);Maximum[Band]=FMath::Max(Maximum[Band],Plant.GroundCanopyLight);
            }
            for(unsigned Band=0;Band<3;++Band){
                const unsigned Opportunities=Plan.CanopyGroundOpportunity[Band],Unplanted=Plan.CanopyGroundUnplanted[Band];
                const unsigned Total=Counts[Band][0]+Counts[Band][1]+Counts[Band][2]+Counts[Band][3]+Counts[Band][4]+Counts[Band][5];
                if(Unplanted>Opportunities||Counts[Band][0]+Counts[Band][1]+Counts[Band][2]>Opportunities-Unplanted){WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;}
                UE_LOG(LogTemp,Display,TEXT("STUDIO_CANOPY_GROUND_RESPONSE tile=%d,%d light_band=%u sampled_mass=%u unplanted_by_rule=%u grass=%u fern=%u flower=%u shrub=%u nettle=%u moss=%u light_min=%.6f light_max=%.6f actual_tile_build=1 optical_cover=0"),
                    Key.X,Key.Y,Band,Opportunities,Unplanted,Counts[Band][0],Counts[Band][1],Counts[Band][2],Counts[Band][3],Counts[Band][4],Counts[Band][5],Total?Minimum[Band]:0.,Maximum[Band]);
            }
        }
        if(Run.Crowns.MossColonies){
            unsigned Count=0,ByNiche[5]={};std::uint64_t ColonyIds=0;
            for(const auto& MossItem:Plan.Items)if(MossItem.MossColony!=MossNiche::None){
                ++Count;++ByNiche[unsigned(MossItem.MossColony)];ColonyIds=Mix(ColonyIds^MossItem.Id);
            }
            if(Count!=Plan.MossColonyAccepted||Count>MossColonyTileBudget||Count+Plan.MossColonyRejected!=Plan.MossColonyRequested){WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MOSS_COLONY_TILE tile=%d,%d requested=%u accepted=%u rejected=%u bank=%u root=%u deadfall=%u rock=%u ids=%016llx max_seat_cm=%.6f actual_tile_build=1"),Key.X,Key.Y,
                Plan.MossColonyRequested,Count,Plan.MossColonyRejected,ByNiche[1],ByNiche[2],ByNiche[3],ByNiche[4],static_cast<unsigned long long>(ColonyIds),MaxSeat);
        }
        if(Run.Crowns.SlopePockets){
            unsigned Pockets=0,Grasses=0,Ferns=0;double MinGrade=1.,MaxGrade=0.;std::uint64_t PocketIds=0;
            for(const auto& P:Plan.Items)if(P.SlopePocket){
                const auto H=Sample(P.X,P.Y);++Pockets;Grasses+=unsigned(P.Kind==Role::Grass);Ferns+=unsigned(P.Kind==Role::Fern);
                MinGrade=FMath::Min(MinGrade,H.Slope);MaxGrade=FMath::Max(MaxGrade,H.Slope);PocketIds=Mix(PocketIds^P.Id);
            }
            if(Pockets!=Plan.SlopePocketAccepted||Grasses+Ferns!=Pockets||Pockets>24){WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SLOPE_POCKETS tile=%d,%d requested=%u accepted=%u grasses=%u ferns=%u min_slope=%.6f max_slope=%.6f ids=%016llx max_tile_seat_cm=%.6f actual_tile_build=1"),
                Key.X,Key.Y,Plan.SlopePocketRequested,Pockets,Grasses,Ferns,Pockets?MinGrade:0.,MaxGrade,static_cast<unsigned long long>(PocketIds),MaxSeat);
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_ECOLOGY_TILE tile=%d,%d parents=%u companions=%u young=%u deadfall=%u ledges=%u bank=%u mass_requested=%u mass_budget_rejected=%u mandatory_overflow=%u"),Key.X,Key.Y,Parents,Children,Trunks,Logs,Rocks,Bank,Plan.GroundMassRequested,Plan.GroundMassBudgetRejected,Plan.Truncated);
    }
    if(Canopy){
        using namespace WildwoodStudio::ForestArt;
        unsigned MatureCount=0,YoungCount=0,ShrubCount=0;
        for(const auto& P:Plan.Items){MatureCount+=unsigned(Mature(P.Kind));YoungCount+=unsigned(P.Group==Assembly::Midstory&&Young(P.Kind));ShrubCount+=unsigned(P.Group==Assembly::Midstory&&P.Kind==Role::ShrubMiddle);}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SPATIAL_MIDSTORY tile=%d,%d mature=%u sapling=%u shrub=%u"),Key.X,Key.Y,MatureCount,YoungCount,ShrubCount);
        if(Run.Crowns.OakCohort){
            if(WildwoodStudio::HanamiOakMarginRequested()){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OAK_MARGIN_TILE tile=%d,%d sampled=%u physical_eligible=%u gap_too_close=%u gap_too_far=%u habitat=%u clearance_rejected=%u accepted=%u source_scale=1 release=0"),Key.X,Key.Y,Plan.OakSampled,Plan.OakPhysicalEligible,Plan.OakGapTooClose,Plan.OakGapTooFar,Plan.OakHabitat,Plan.OakClearanceRejected,Plan.OakAccepted);}
            else {UE_LOG(LogTemp,Display,TEXT("STUDIO_OAK_COHORT_TILE tile=%d,%d sampled=%u habitat=%u clearance_rejected=%u accepted=%u"),Key.X,Key.Y,Plan.OakSampled,Plan.OakHabitat,Plan.OakClearanceRejected,Plan.OakAccepted);}
        }
    }
    {
        using namespace WildwoodStudio::ForestArt;
        unsigned BedrockCount=0,ScreeCount=0,CliffCount=0,MossCount=0,Shoulders=0,Outcrops=0,SteepOutcrops=0;double BurialMax=0.;
        // Actual native BuildTile has accepted all these instances and poses.
        // The group/role/contact split makes the shared visual asset batches
        // auditable without guessing which decorative stones belong to scree.
        unsigned GeologyRoles[2][unsigned(Role::Count)][17][4]={};
        for(const auto& P:Plan.Items)if(P.Group==Assembly::Bedrock||P.Group==Assembly::Scree){
            BedrockCount+=unsigned(P.Group==Assembly::Bedrock);ScreeCount+=unsigned(P.Group==Assembly::Scree);
            if(P.Variant>=17||unsigned(P.Kind)>=unsigned(Role::Count)||unsigned(P.Interaction)>=4){WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);return false;}
            ++GeologyRoles[P.Group==Assembly::Bedrock?0:1][unsigned(P.Kind)][P.Variant][unsigned(P.Interaction)];
            Shoulders+=unsigned(P.Geology==GeologyBand::Shoulder);Outcrops+=unsigned(P.Geology==GeologyBand::Outcrop);SteepOutcrops+=unsigned(P.Geology==GeologyBand::SteepOutcrop);
            CliffCount+=unsigned(P.Kind==Role::Cliff);MossCount+=unsigned(P.Kind==Role::Moss);BurialMax=FMath::Max(BurialMax,P.EmbedM);}
        for(unsigned G=0;G<2;++G)for(unsigned R=0;R<unsigned(Role::Count);++R)for(unsigned V=0;V<17;++V)for(unsigned C=0;C<4;++C)
            if(const unsigned N=GeologyRoles[G][R][V][C])
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GEOLOGY_ROLE tile=%d,%d canopy=%d group=%s role=%u variant=%u contact=%u count=%u"),Key.X,Key.Y,int32(Canopy),G==0?TEXT("bedrock"):TEXT("scree"),R,V,C,N);
        if(BedrockCount||ScreeCount||Plan.ScreeRequested)UE_LOG(LogTemp,Display,TEXT("STUDIO_GEOLOGY_TILE tile=%d,%d structural=%u scree=%u cliff=%u moss_rock=%u shoulders=%u outcrops=%u steep_outcrops=%u burial_max_m=%.4f scree_requested=%u scree_budget_rejected=%u"),Key.X,Key.Y,BedrockCount,ScreeCount,CliffCount,MossCount,Shoulders,Outcrops,SteepOutcrops,BurialMax,Plan.ScreeRequested,Plan.ScreeBudgetRejected);
        if(Canopy&&Run.Crowns.GeologicalLayers)UE_LOG(LogTemp,Display,TEXT("STUDIO_GEOLOGY_ADMISSION tile=%d,%d sampled=%u habitat=%u roll_rejected=%u fit_rejected=%u clearance_rejected=%u"),Key.X,Key.Y,Plan.GeologySampled,Plan.GeologyHabitat,Plan.GeologyRollRejected,Plan.GeologyFitRejected,Plan.GeologyClearanceRejected);
    }
    // Private whole-world candidate: attest every registered fern/grass
    // instance, not a screenshot or merely a planned material allocation.
    const auto FernMaterialArm=WildwoodStudio::SSSTrial::Selection(Owner.GetWorld());
    if(!Canopy&&WildwoodStudio::SSSTrial::FernCandidate(FernMaterialArm)){
        using namespace WildwoodStudio::ForestArt;
        const unsigned FernExpectedCount=unsigned(std::count_if(Plan.Items.begin(),Plan.Items.end(),[](const Placement& P){return P.Kind==Role::Fern;}));
        const unsigned GrassExpectedCount=unsigned(std::count_if(Plan.Items.begin(),Plan.Items.end(),[](const Placement& P){return P.Kind==Role::Grass;}));
        unsigned FernCount=0,GrassCount=0;bool Valid=true;
        for(const auto& Item:Tile->SeatedItems){
            if(Item.Kind!=Role::Fern&&Item.Kind!=Role::Grass)continue;
            const bool IsGrass=Item.Kind==Role::Grass;IsGrass?++GrassCount:++FernCount;
            auto* Component=Cast<UHierarchicalInstancedStaticMeshComponent>(Item.Component.Get());FTransform ActualPose;
            const auto* Material=Component?Component->GetMaterial(0):nullptr;
            if(!Component||!Component->IsRegistered()||Item.StaticIndex<0||!Component->GetInstanceTransform(Item.StaticIndex,ActualPose,true)||!Component->GetStaticMesh()||
                !Component->ComponentHasTag(TEXT("GroundContactRooted"))||!Component->bEvaluateWorldPositionOffset||!Material||
                Material->GetPathName()!=WildwoodStudio::SSSTrial::ObjectPath(FernMaterialArm,IsGrass)||
                !Material->IsTwoSided()||!Material->GetShadingModels().HasShadingModel(MSM_TwoSidedFoliage)||
                !FMath::IsNearlyEqual(Material->GetMaxWorldPositionOffsetDisplacement(),45.f)||
                (IsGrass?Material->GetBlendMode()!=BLEND_Opaque:Material->GetBlendMode()!=BLEND_Masked)||
                (!IsGrass&&FernMaterialArm==WildwoodStudio::SSSTrial::Arm::FernPositive&&!FMath::IsNearlyEqual(Material->GetOpacityMaskClipValue(),.5f))){Valid=false;break;}
        }
        if(!Valid||FernCount!=FernExpectedCount||GrassCount!=GrassExpectedCount){WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);UE_LOG(LogTemp,Error,TEXT("STUDIO_FERN_TRANSMISSION_TILE_FAIL tile=%d,%d"),Key.X,Key.Y);return false;}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_FERN_TRANSMISSION_TILE tile=%d,%d arm=%s fern=%u grass=%u ids=%016llx pose=%08x fern_material=%s grass_material=%s actual_registered=1 rooted_wpo=1"),
            Key.X,Key.Y,WildwoodStudio::SSSTrial::Name(FernMaterialArm),FernCount,GrassCount,Tile->IdDigest,Tile->PoseDigest,
            *WildwoodStudio::SSSTrial::ObjectPath(FernMaterialArm,false),*WildwoodStudio::SSSTrial::ObjectPath(FernMaterialArm,true));
    }
    if(!Canopy&&Run.Crowns.HanamiBroadField){
        using namespace WildwoodStudio;unsigned Actual=0,NearTriangleUpper=0,TallTriangleUpper=0;double SourceProjection=0.;
        for(const auto& Item:Plan.Items)if(Item.Group==ForestArt::Assembly::GrassField){
            const auto* S=HanamiBroadField::Find(Item.Variant);if(!S){ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;}++Actual;(S->Tall?TallTriangleUpper:NearTriangleUpper)+=S->Triangles;SourceProjection+=S->ProjectionM2;
        }
        if(Actual!=Plan.HanamiFieldRoots||NearTriangleUpper!=Plan.HanamiFieldNearTriangles||TallTriangleUpper!=Plan.HanamiFieldTallTriangles||!FMath::IsNearlyEqual(SourceProjection,Plan.HanamiFieldSourceProjectionM2,1.e-6)||Actual>HanamiBroadField::RootCap||NearTriangleUpper>HanamiBroadField::NearTriangleCap||TallTriangleUpper>HanamiBroadField::TallTriangleCap||Plan.HanamiFieldPatches>HanamiBroadField::PatchCap){ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BROAD_FIELD_TILE tile=%d,%d patches=%u actual_roots=%u baseline_total=%d actual_tile_total=%d source_triangles_near=%u source_triangles_tall=%u eligible_m2=%.6f source_projection_sum_m2=%.6f source_projection_overlap_unresolved=1 actual_tile_registered=1 optical_cover=0 release=0"),Key.X,Key.Y,Plan.HanamiFieldPatches,Actual,int32(Plan.Items.size()+BrackenRows.size()-Actual),int32(Plan.Items.size()+BrackenRows.size()),NearTriangleUpper,TallTriangleUpper,Plan.HanamiFieldEligibleM2,SourceProjection);
    }
    if(Run.TravelGrass.Enabled){
        Tile->TravelBaseGeneration=++Run.TravelGrass.Generation;
        // If a previously far-only native supplement now has a true near
        // owner, certify the exact same planned near IDs before coexistence.
        if(!Canopy)if(auto* Existing=Run.CanopyTiles.Find(Key);Existing&&Existing->IsValid()&&(*Existing)->TravelGrassSupplement){
            TSet<uint64> Actual;for(const auto& Item:Tile->SeatedItems)Actual.Add(Item.Id);
            const auto& Expected=(*Existing)->TravelExpectedNearIds;
            bool Exact=Actual.Num()==Expected.Num()&&unsigned(Tile->SeatedItems.Num())==Tile->Instances;
            for(auto Id:Expected)if(!Actual.Contains(Id))Exact=false;
            if(!Exact){
                const WildwoodStudio::HanamiTravelGrassStock::Key TravelKey{Key.X,Key.Y,WildwoodStudio::HanamiTravelGrassStock::Role::Horizon};
                const auto It=Run.TravelGrass.Book.Resident().find(TravelKey);
                Run.GroundLife.ReleaseArt(*(*Existing)->TravelGrassSupplement);
                if(It!=Run.TravelGrass.Book.Resident().end()&&WildwoodStudio::ForestArt::FTravelGrassNative::Retire(Owner,**Existing,It->second,true))Run.TravelGrass.Book.CompleteOwnerTrim(It->second,true);
                Run.TravelGrass.Hold=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_TRAVEL_GRASS_HOLD incoming native near ids differ tile=%d,%d"),Key.X,Key.Y);
            }
        }
    }
    if(Canopy&&WildwoodStudio::SharedCanopyAirRequested()){
        auto Snapshot=CaptureCanopyAir(Owner,Plan,*Tile,Key);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_CANOPY_AIR_TILE tile=%d,%d available=%d actual_crowns=%d native_ids=%016llx world_fixed=1 envelope_proxy=1 release=0"),Key.X,Key.Y,int32(Snapshot.Complete),Snapshot.Crowns.Num(),static_cast<uint64>(Snapshot.IdDigest));
        Run.CanopyAirTiles.Add(Key,MoveTemp(Snapshot));
    }
    if(Canopy&&WildwoodStudio::HanamiOuterCanopyNative::Requested()){
        WildwoodStudio::HanamiOuterCanopyStock::Candidate Measured;
        if(WildwoodStudio::HanamiOuterCanopyNative::Measure(Plan,Measured)&&Measured.Stock.Instances==Tile->Instances&&Measured.CanonicalDigest==Tile->IdDigest)Run.OuterCanopyCosts.Add(Key,Measured);
        else Run.OuterCanopyCosts.Remove(Key); // primary behavior stays unchanged
    }
    Tiles.Add(Key,MoveTemp(Tile));
    Run.PhotoRelief.Remember(Key,Canopy,Plan);
    Run.BermudaTrial.Remember(Key,Canopy,Plan);
    Run.SharedSward.Remember(Key,Canopy,Plan);
    Run.WildGrass.Remember(Key,Canopy,Plan);
    Run.RiverDry.Remember(Key,Canopy,Plan);
    if(!Canopy&&Run.Crowns.HanamiSpringHabitatV8){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_V8_GROUND_TILE tile=%d,%d fern_reduced=%u open_sward=%u shade_children=%u shade_requested=%u canopy_owner=1 existing_native_sources=1 actual_registered=1 optical_cover=0"),Key.X,Key.Y,Plan.HanamiV8FernAdjusted,Plan.GrassSwardAccepted,Plan.ShadeUnderstoryAccepted,Plan.ShadeUnderstoryRequested);
    }
    if(!Canopy&&Run.Crowns.BeachRoseTrial)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BEACH_ROSE_TILE tile=%d,%d substitutions=%u A=%u B=%u C=%u D=%u native_scale=1 original_root_identity=1 actual_registered=1 optical_cover=0 release=0"),Key.X,Key.Y,Plan.BeachRoseCount,Plan.BeachRoseVariants[0],Plan.BeachRoseVariants[1],Plan.BeachRoseVariants[2],Plan.BeachRoseVariants[3]);
    if(!Canopy&&Run.Crowns.HanamiUnderstoryGuilds)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_UNDERSTORY_GUILDS tile=%d,%d fern=%u middle_shrub=%u fringe_shrub=%u nettle=%u original_scale=1 actual_registered=1 corridor_envelope_planned=1 optical_cover=0 release=0"),Key.X,Key.Y,Plan.ShadeUnderstoryRoles[0],Plan.ShadeUnderstoryRoles[1],Plan.ShadeUnderstoryRoles[2],Plan.ShadeUnderstoryRoles[3]);
    if(!Canopy&&Run.Crowns.HanamiMeadowV9){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_V9_MEADOW_PATCH tile=%d,%d patches=%u envelope_goal_patches=%u actual_roots=%u eligible_area_m2=%.6f envelope_sum_m2=%.6f cap=512 optical_cover=0 source_alpha_area_known=0"),Key.X,Key.Y,Plan.HanamiV9Patches,Plan.HanamiV9ReachedEnvelopeGoal,Plan.GrassSwardAccepted,Plan.GrassSwardAreaM2,Plan.GrassSwardEnvelopeM2);}
    if(!Canopy&&Run.Crowns.HanamiMeadowEcotone){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_MEADOW_ECOTONE tile=%d,%d patches=%u roots=%u eligible_area_m2=%.6f source_envelope_m2=%.6f actual_habitat_mask=1 optical_cover=0 release=0"),Key.X,Key.Y,Plan.HanamiV9Patches,Plan.GrassSwardAccepted,Plan.GrassSwardAreaM2,Plan.GrassSwardEnvelopeM2);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_MEADOW_ADDITIVE tile=%d,%d baseline_roots=%u added_roots=%u added_patches=%u added_eligible_m2=%.6f actual_registered=1 max_total_roots=512 max_baseline_patches=6 max_total_patches=9 max_added_roots=192 max_added_patches=3 optical_cover=0 release=0"),Key.X,Key.Y,Plan.HanamiV9BaselineRoots,Plan.HanamiV9AdditiveRoots,Plan.HanamiV9AdditivePatches,Plan.HanamiV9AdditiveAreaM2);
    }
    if(!Canopy&&Run.Crowns.HanamiMeadowIrregular)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_V9_IRREGULAR tile=%d,%d proposal_cap=162 actual_roots=%u physical_min_center_cm=18 patch_cap=6 native_root_cap=512 optical_cover=0 release=0"),Key.X,Key.Y,Plan.GrassSwardAccepted);
    if(!Canopy&&Plan.GrassSwardTier){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_GRASS_SWARD_TILE tile=%d,%d tier=%u target=%u requested=%u actual=%u parents=%u suitable_m2=%.6f ellipse_sum_m2=%.6f ordinary=%d total=%d cap=%u actual_tile_build=1 optical_cover=0"),Key.X,Key.Y,Plan.GrassSwardTier,Plan.GrassSwardTarget,Plan.GrassSwardRequested,Plan.GrassSwardAccepted,Plan.GrassSwardParents,Plan.GrassSwardAreaM2,Plan.GrassSwardEnvelopeM2,int32(Plan.Items.size()-Plan.GrassSwardAccepted-Plan.HanamiFieldRoots),int32(Plan.Items.size()-Plan.HanamiFieldRoots),WildwoodStudio::Ecology::GrassSwardCap(Plan.GrassSwardTier));
    }
    if(!Canopy&&Run.Crowns.FernNaturalScale){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_FERN_NATIVE_SCALE tile=%d,%d seen=%u changed=%u planned_juvenile=%u planned_mature=%u planned_hero=%u planned_prior_max_width=%.5f planned_final_max_width=%.5f actual_tile_registered=1 visual_only=1"),
            Key.X,Key.Y,Plan.FernNaturalSeen,Plan.FernNaturalAdjusted,Plan.FernNaturalClasses[0],Plan.FernNaturalClasses[1],Plan.FernNaturalClasses[2],Plan.FernOldMaxWidth,Plan.FernNewMaxWidth);
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_ART tile=%d,%d canopy=%d placements=%d assemblies=%u max_seat_delta_cm=%.6f"),Key.X,Key.Y,int32(Canopy),int32(Plan.Items.size()),Plan.AcceptedAssemblies,MaxSeat);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_ART_TIME tile=%d,%d canopy=%d build_ms=%.3f"),Key.X,Key.Y,int32(Canopy),1000.*(FPlatformTime::Seconds()-TileStarted));
    if(Run.StableStreamPacing)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_STREAM_BUILD frame=%llu tile=%d,%d canopy=%d plan_ms=%.3f native_register_seat_ms=%.3f ground_life_ms=%.3f total_ms=%.3f"),
        GFrameCounter,Key.X,Key.Y,int32(Canopy),1000.*(PlanFinished-TileStarted),1000.*(NativeFinished-NativeStarted),GroundLifeMs,1000.*(FPlatformTime::Seconds()-TileStarted));

    if(Run.StreamWitness)UE_LOG(LogTemp,Display,TEXT("STUDIO_STREAM_REGISTER frame=%llu tile=%d,%d canopy=%d ms=%.3f total_game_ms=%.3f"),GFrameCounter,Key.X,Key.Y,int32(Canopy),1000.*(FPlatformTime::Seconds()-PlanFinished),1000.*(FPlatformTime::Seconds()-TileStarted));
    return true;
}
#include "StudioTravelGrassWorld.inl"
FIntPoint TileAt(const FVector2D& P){return FIntPoint(FMath::FloorToInt(P.X/16.),FMath::FloorToInt(P.Y/16.));}
}
WildwoodStudio::SharedCanopyAir::Sample WildwoodStudio::ReadStudioCanopyAir(const AIsland& Island,double X,double Y)
{
    if(!IsInGameThread()||!SharedCanopyAirRequested()||!Island.StudioWorld||!Island.Ready||!Island.StudioRun||!FMath::IsFinite(X+Y)||X< -StudioExtent||X>=StudioExtent||Y< -StudioExtent||Y>=StudioExtent)return {};
    const auto& Run=*Island.StudioRun;const auto Focus=TileAt(FVector2D(X,Y));SharedCanopyAir::Accum Accum;
    constexpr int32 Bound=int32(StudioExtent/16.);uint64 Roster=1;
    for(int32 DY=-SharedCanopyAir::Halo;DY<=SharedCanopyAir::Halo;++DY)for(int32 DX=-SharedCanopyAir::Halo;DX<=SharedCanopyAir::Halo;++DX){
        const auto Key=Focus+FIntPoint(DX,DY);if(Key.X< -Bound||Key.X>=Bound||Key.Y< -Bound||Key.Y>=Bound)continue;
        const auto* Actual=Run.CanopyTiles.Find(Key);const auto* Cached=Run.CanopyAirTiles.Find(Key);
        if(!Actual||!Actual->IsValid()||!Cached||!Cached->Complete||Cached->IdDigest!=(**Actual).IdDigest)return {};
        Roster=ForestArt::Mix(Roster^Cached->IdDigest^uint64(uint32(Key.X))^(uint64(uint32(Key.Y))<<32));
        for(const auto& C:Cached->Crowns)Accum.Add(C,X,Y);
    }
    const uint64 Revision=ForestArt::Mix(Run.Biome.Fingerprint()^Run.PopulationSeed^0x41495243414e4f50ull)|1ull;
    return Accum.Finish(true,Revision,Roster|1ull);
}
bool AIsland::BuildStudio()
{
    if(!StudioWorld||!WildwoodStudio::Visiting(GetWorld())||!HasAuthority()||!WorldId.IsValid())return false;
    if(WildwoodStudio::LocalPreviewRequested()&&!WildwoodStudio::LocalPreviewEnabled(GetWorld()))return false;
    if(WildwoodStudio::LocalPreviewEnabled(GetWorld())){
        if(WildwoodStudio::ReviewedV2Requested()){UE_LOG(LogTemp,Display,TEXT("STUDIO_LOCAL_PREVIEW policy=V2 cc0=1 ground_art=0 typed_mask=%u private_journey=1"),WildwoodStudio::ReviewedV2CommandMask());}
        else{UE_LOG(LogTemp,Display,TEXT("STUDIO_LOCAL_PREVIEW policy=V1 cc0=1 ground_art=0 experimental_ground=0 private_journey=1"));}
    }
    if(WildwoodStudio::HanamiAttendedPreviewEnabled(GetWorld()))UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ATTENDED admitted=1 research=1 automatic_walk=0 publication=0"));
    const double EntryStarted=FPlatformTime::Seconds();
    Ready=false;
    ClearGenerated();Land->ClearAllMeshSections();Sea->ClearAllMeshSections();Surface=nullptr;
    StudioRun=MakeShared<FWildwoodStudioRun>();
    auto& Run=*StudioRun;
    // FindSun already bound the existing map owner in AIsland::BeginPlay;
    // AIsland::Tick retains ordinary clock/rain updates. No new light owner.
    if(!Run.Lighting.Begin(*GetWorld(),Sun.Get(),Fill.Get(),Mist.Get(),{DayAngle,DayTemperature,DayUsesTemperature,DayIntensity,DayFill}))return false;
    if(!Run.Microclimate.Begin(*this,Mist.Get()))return false;
    WildwoodStudio::TerrainRecipe Spec;Spec.Seed=StudioSeed;Spec.HalfExtentM=StudioExtent;Spec.CellM=4.;
    Spec.ReliefM=84.;Spec.MicroReliefM=.42;Spec.FineReliefM=.055;
    const bool RockShelfTrial=FParse::Param(FCommandLine::Get(),TEXT("StudioRockShelfReliefTrial"));
    if(RockShelfTrial)Spec.Version=WildwoodStudio::RockShelfTerrainVersion;
    if(WildwoodStudio::HanamiYoshinoCommandScope()){if(RockShelfTrial)return false;Spec.Version=WildwoodStudio::RosewaterTerrainVersion;Spec.Seed=0x48414e414d493031ull;}
    // Mapped-water has an independently admitted typed route, deliberately not the full group phase owner.
    const bool MappedWaterDryOwner=WildwoodStudio::HanamiPreview02MappedWaveArm()!=0&&WildwoodStudio::HanamiPreview02LandscapeArm()==WildwoodStudio::HanamiPreview02::LandscapeArm::Candidate&&WildwoodStudio::HanamiPreview02Mask()==WildwoodStudio::HanamiPreview02::GroundGuildCandidate&&FApp::IsUnattended();
    const bool Owner04Physical=WildwoodStudio::HanamiPreview04Owner()&&WildwoodStudio::HanamiAttendedPreviewEnabled(GetWorld());
    const bool DryValleyWitness=Owner04Physical||(WildwoodStudio::HanamiPreview02Scope()&&(WildwoodStudio::HanamiPreview02GroupedScope()||MappedWaterDryOwner)&&FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02DryValleyWitness")));
    Spec.ContinuousDryValley=Owner04Physical||(DryValleyWitness&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ContinuousDryValley")));
    const bool NaturalInletRequested=Owner04Physical||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02NaturalInletBanks"));
    if(NaturalInletRequested&&!Owner04Physical&&(!DryValleyWitness||!Spec.ContinuousDryValley||MappedWaterDryOwner||!WildwoodStudio::HanamiPreview02RichVisual()||!WildwoodStudio::HanamiPreview02MappedWoodlandScope()||!WildwoodStudio::HanamiPreview02GroupedScope()))return false;
    Spec.NaturalInletBanks=NaturalInletRequested;
    Spec.NaturalDryLandforms=WildwoodStudio::HanamiPreview02NaturalDryLandforms();
    if(Spec.NaturalDryLandforms&&(!Spec.NaturalInletBanks||!Spec.ContinuousDryValley||Owner04Physical||MappedWaterDryOwner||WildwoodStudio::HanamiPreview02WoodlandMapArm()!=2))return false;
    if(WildwoodStudio::HanamiPreview02MappedWaveArm()!=0&&(!MappedWaterDryOwner||!DryValleyWitness||!Spec.ContinuousDryValley||WildwoodStudio::HanamiPreview02GroupedScope())){UE_LOG(LogTemp,Error,TEXT("STUDIO_MAPPED_WAVE_DRY_OWNER_HOLD missing exact independent candidate owner"));return false;}
    if(!Run.Field.Build(Spec)||!BeginBiomePopulation(Run,GetWorld(),Spec))return false;
    // Exact scanned ground material admission. Never use the old procedural
    // floor, vertex tint or a placeholder when the private package is absent.
    auto* ForestSoil=WildwoodStudio::GroundMaterial();
    if(!ForestSoil||!CreekMaterial)return false;
    // This opt-in is only admitted after fresh native authoring of the exact
    // original Single Layer Water graph. Existing Wildwood remains unchanged.
    const bool WaterOpticsV1Trial=FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterOpticsTrial"));
    const bool WaterOpticsV2Trial=FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterOpticsV2Trial"));
    const bool WaterOpticsV3Trial=FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterOpticsV3Trial"));
    const bool WaterLocalAirV4Trial=FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterLocalAirTrial"));
    const bool WaterLocalAirSpectrumTrial=FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterLocalAirSpectrumTrial"));
    if(WaterLocalAirV4Trial&&WaterLocalAirSpectrumTrial)return false;
    const bool MappedWaveTrial=WildwoodStudio::HanamiPreview02MappedWaveArm()!=0;
    const bool WaterPixelFootprintTrial=MappedWaveTrial||FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterPixelFootprintTrial"));
    FString InvalidWaveGpu;const bool WaterWaveActionGpuTrial=MappedWaveTrial||FParse::Param(FCommandLine::Get(),TEXT("StudioWaveActionGpuTrial"));
    if(FParse::Value(FCommandLine::Get(),TEXT("StudioWaveActionGpuTrial="),InvalidWaveGpu)||FParse::Value(FCommandLine::Get(),TEXT("StudioWaveActionGpuSteady="),InvalidWaveGpu)||(FParse::Param(FCommandLine::Get(),TEXT("StudioWaveActionGpuSteady"))&&!WaterWaveActionGpuTrial))return false;
    if(WaterWaveActionGpuTrial){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        FString WaveGpuProfile;
        if(!WaterPixelFootprintTrial||!WildwoodStudio::WaveActionGpuNative::VerifyMaterial())return false;
        if(MappedWaveTrial){if(!WildwoodStudio::MappedWaveNative::Scope(GetWorld(),HasAuthority()))return false;}
        else if(!WildwoodStudio::WaveActionPreviewNative::Scope(*this)||
           !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),WaveGpuProfile)||!FPaths::GetCleanFilename(WaveGpuProfile).Contains(TEXT("-ActionGPU-"),ESearchCase::CaseSensitive))return false;
#else
        return false;
#endif
    }
    if(WaterPixelFootprintTrial&&(WaterLocalAirV4Trial||WaterLocalAirSpectrumTrial))return false;
    const bool WaterLocalAirTrial=WaterLocalAirV4Trial||WaterLocalAirSpectrumTrial||WaterPixelFootprintTrial;
    if(int(WaterOpticsV1Trial)+int(WaterOpticsV2Trial)+int(WaterOpticsV3Trial)+int(WaterLocalAirTrial)>1)return false;
    if(WaterLocalAirTrial){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if(!WildwoodStudio::SurfaceWind::WitnessScope(GetWorld(),HasAuthority())||WildwoodStudio::LocalPreviewRequested())return false;
        Run.LocalAirTrial=true;
#else
        return false;
#endif
    }
    if(WaterOpticsV2Trial||WaterOpticsV3Trial){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        // Separate candidate, allowed only in the actual fixed-weather
        // private coverage A/B. Ordinary local preview and V1 remain intact.
        if(!WildwoodStudio::WaterWeatherWitness::FixedWind(GetWorld(),HasAuthority()).IsSet())return false;
#else
        return false;
#endif
    }
    const bool ArtWater=WildwoodStudio::HanamiPreview02ArtOverhaul();
    if(WildwoodStudio::HanamiArtWater::DielectricRequested()&&!ArtWater)return false;
    if(WildwoodStudio::HanamiArtWater::FreshwaterScatteringRequested()&&(!ArtWater||!WildwoodStudio::HanamiArtWater::DielectricRequested()))return false;
    if(ArtWater&&(WaterOpticsV1Trial||WaterOpticsV2Trial||WaterOpticsV3Trial||WaterLocalAirTrial||WaterWaveActionGpuTrial||!WildwoodStudio::HanamiArtWater::ExactSource()))return false;
    if(WildwoodStudio::HanamiArtWater::LocalWaterRequested()){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if(!ArtWater||!WildwoodStudio::SurfaceWind::ArtLocalScope(GetWorld(),HasAuthority())||!Run.HanamiWalk.Found||WaterLocalAirTrial||WaterWaveActionGpuTrial)return false;
        Run.LocalAirTrial=true;
#else
        return false;
#endif
    }
    const bool WaterOpticsTrial=ArtWater||WaterOpticsV1Trial||WaterOpticsV2Trial||WaterOpticsV3Trial||WaterLocalAirTrial;
    const auto ClearFilmArm=WildwoodStudio::WaterClearFilm::Requested(GetWorld(),HasAuthority());
    if(ClearFilmArm==WildwoodStudio::WaterClearFilm::Arm::Invalid||
        (ClearFilmArm!=WildwoodStudio::WaterClearFilm::Arm::Ordinary&&(WaterOpticsTrial||WildwoodStudio::LocalPreviewRequested())))return false;
    UMaterialInterface* StudioWaterMaterial=CreekMaterial;
    if(ClearFilmArm!=WildwoodStudio::WaterClearFilm::Arm::Ordinary){
        if(CreekMaterial->GetPathName()!=WildwoodStudio::WaterClearFilm::Path(WildwoodStudio::WaterClearFilm::Arm::Original))return false;
        if(ClearFilmArm==WildwoodStudio::WaterClearFilm::Arm::Clear)StudioWaterMaterial=LoadObject<UMaterialInterface>(nullptr,WildwoodStudio::WaterClearFilm::Path(ClearFilmArm));
        if(!StudioWaterMaterial||StudioWaterMaterial->GetPathName()!=WildwoodStudio::WaterClearFilm::Path(ClearFilmArm)||!StudioWaterMaterial->GetShadingModels().HasShadingModel(MSM_SingleLayerWater))return false;
    }
    if(WaterOpticsTrial){
        StudioWaterMaterial=LoadObject<UMaterialInterface>(nullptr,ArtWater?WildwoodStudio::HanamiArtWater::MaterialPath():WaterWaveActionGpuTrial?TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterWaveAction.M_WildwoodStudioInlandWaterWaveAction"):WaterPixelFootprintTrial?TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterPixelFootprint.M_WildwoodStudioInlandWaterPixelFootprint"):WaterLocalAirSpectrumTrial?TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterLocalAirSpectrum.M_WildwoodStudioInlandWaterLocalAirSpectrum"):WaterLocalAirTrial?TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterLocalAir.M_WildwoodStudioInlandWaterLocalAir"):WaterOpticsV3Trial?TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterV3.M_WildwoodStudioInlandWaterV3"):WaterOpticsV2Trial?TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterV2.M_WildwoodStudioInlandWaterV2"):TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWater.M_WildwoodStudioInlandWater"));
        if(!StudioWaterMaterial||!StudioWaterMaterial->GetShadingModels().HasShadingModel(MSM_SingleLayerWater))return false;
    }
    if(!Run.WindMode.Begin(*GetWorld()))return false;
    FString CrownError;
    if(!WildwoodStudio::CloverPocket::Admit()){UE_LOG(LogTemp,Error,TEXT("STUDIO_CLOVER_POCKET_FAIL private exact static source approval"));return false;}
    if(!WildwoodStudio::ForestArt::MeasureNativeCrowns(Run.Crowns,CrownError,Run.WindMode)){UE_LOG(LogTemp,Error,TEXT("STUDIO_ART crown admission failed: %s"),*CrownError);Run.WindMode.End();return false;}
    if(!WildwoodStudio::BrackenNearNative::Admit(Run.WindMode,CrownError)){UE_LOG(LogTemp,Error,TEXT("STUDIO_BRACKEN_ADMISSION_FAIL %s"),*CrownError);Run.WindMode.End();return false;}
    if(Run.HanamiWalk.Found&&!Run.Crowns.Yoshino)return false;
    if(WildwoodStudio::HanamiPreview02Scope()||WildwoodStudio::HanamiSpringHabitatV8Scope()){
        if(!Run.HanamiWalk.Found||!Run.Crowns.Yoshino||!Run.Crowns.CC0Production||!Run.Crowns.Valid())return false;
        Run.Crowns.HanamiSpringHabitatV8=true;
        Run.Crowns.HanamiUnderstoryGuilds=WildwoodStudio::HanamiUnderstoryGuildsScope();
        Run.Crowns.HanamiMeadowV9=WildwoodStudio::HanamiPreview02Scope()||WildwoodStudio::HanamiMeadowV9Scope();
        Run.Crowns.HanamiMeadowIrregular=WildwoodStudio::HanamiPreview02Scope()||WildwoodStudio::HanamiMeadowIrregularScope();
        Run.Crowns.HanamiMeadowEcotone=WildwoodStudio::HanamiPreview02Scope()||WildwoodStudio::HanamiMeadowEcotoneScope();
        Run.Crowns.HanamiBroadField=WildwoodStudio::HanamiBroadFieldEnabled()&&!WildwoodStudio::HanamiPreview02ArtOverhaul();
        Run.Crowns.HanamiGroundGuildRecovery=WildwoodStudio::HanamiPreview02Has(WildwoodStudio::HanamiPreview02::GroundGuildRecovery);
        Run.Crowns.HanamiWoodlandExpansion=WildwoodStudio::HanamiPreview02WoodlandMapArm()==2;
        Run.Crowns.HanamiCoherentGeology=WildwoodStudio::HanamiPreview02RichVisual()||(WildwoodStudio::HanamiPreview02Scope()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CoherentGeology")));
        // Additional sparse bank cells require the exact centrally admitted
        // compact fixture and its optional raw arm. Old HST, old owner, and
        // default mapped forest retain only the already reviewed bank rescue.
        Run.Crowns.HanamiRiparianNomination=WildwoodStudio::HanamiPreview02ArtSurfaceRiparianScope()&&
            FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiRiparianNomination"))&&
            FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ForestSoilMicrorelief"))&&
            Run.Crowns.HanamiWoodlandExpansion&&Run.Crowns.HanamiCoherentGeology;
        if(Run.Crowns.HanamiRiparianNomination)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_RIPARIAN_NOMINATION_SCOPE enabled=1 exact_compact_optional=1 existing_crown_owner=1 original_bank_rescue_unchanged=1 release=0"));
        if(Run.Crowns.HanamiCoherentGeology){
            if(!Run.Crowns.SpatialLayers||!Run.Crowns.GeologicalLayers||!Run.Crowns.Scan(WildwoodStudio::ForestArt::Role::Cliff,0)||!Run.Crowns.Scan(WildwoodStudio::ForestArt::Role::Stone,0))return false;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_COHERENT_GEOLOGY enabled=1 source_slab_variants=1 patch_cell_m=24 patch_radius_m=3.25 physical_seat=1 terrain_unchanged=1 water_unchanged=1 release=0"));
        }
        Run.Crowns.HanamiLowForestApron=WildwoodStudio::HanamiPreview02CanopyPassage();
        Run.Crowns.HanamiPhysicalMicroClasts=WildwoodStudio::HanamiPreview02PhysicalMicroClasts();
        Run.Crowns.HanamiLushGuild=WildwoodStudio::HanamiPreview02LushGuildCandidate();
        if(Run.Crowns.HanamiBroadField&&!Run.HanamiWalk.MeadowFound)return false;
        Run.Crowns.HanamiThe8CResearch=WildwoodStudio::HanamiThe8CResearchScope();
        Run.Crowns.GrassSwardTier=WildwoodStudio::HanamiSpringHabitat::SwardTier;
        if(Run.Crowns.HanamiMeadowV9)Run.Crowns.GrassSwardTier=3u;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_V8_HABITAT scope=v7_named root_owner=1 existing_sources=1 sward_cap=%u shade_cap=%u topology_unchanged=1 material_unchanged=1 release=0"),WildwoodStudio::Ecology::GrassSwardCap(Run.Crowns.GrassSwardTier),WildwoodStudio::HanamiSpringHabitat::ShadeCap);
    }
    if(WildwoodStudio::HanamiMappedV4Requested()||WildwoodStudio::HanamiMappedV5Requested()||WildwoodStudio::HanamiMappedV6Requested()||WildwoodStudio::HanamiMappedV7Requested()){Run.Crowns.YoshinoInteriorCohorts=WildwoodStudio::HanamiMappedV7Requested();Run.Crowns.YoshinoConnectedGroves=WildwoodStudio::HanamiMappedV6Requested()||Run.Crowns.YoshinoInteriorCohorts;Run.Crowns.YoshinoRootedMicrocells=WildwoodStudio::HanamiMappedV5Requested()||Run.Crowns.YoshinoConnectedGroves;const auto& Crown=Run.Field.GetRosewaterLayout().IslandCrown;Run.Crowns.YoshinoLandmark=true;Run.Crowns.YoshinoLandmarkX=Crown.X;Run.Crowns.YoshinoLandmarkY=Crown.Y;}
    if(!Run.ShrubPopulation.Begin(*this,Run.Crowns.CC0Production)){UE_LOG(LogTemp,Error,TEXT("STUDIO_SHRUB_POPULATION_FAIL exact private variant approval, scope or graph unavailable"));return false;}
    if(!Run.RiverDry.Begin(*this,Run.Crowns.CC0Production)){UE_LOG(LogTemp,Error,TEXT("STUDIO_RIVERROCK_LIVE_FAIL exact private gravel approval unavailable"));return false;}
    Run.TravelGrass.Enabled=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02TravelGrassStock"));
    if(Run.TravelGrass.Enabled&&(!WildwoodStudio::HanamiPreview02GroupedScope()||!WildwoodStudio::HanamiPreview02RichVisual()||!WildwoodStudio::HanamiPreview02HorizonCandidate()||!Run.Crowns.HanamiBroadField||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02SharedSward"))||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02SharedSwardFollow")))){UE_LOG(LogTemp,Error,TEXT("STUDIO_TRAVEL_GRASS_HOLD incompatible scope or existing atlas owner"));return false;}
    if(Run.TravelGrass.Enabled)UE_LOG(LogTemp,Display,TEXT("STUDIO_TRAVEL_GRASS_SCOPE walker_relative=1 existing_actor=1 static_anchor_bypassed=1 atlas=0 source_unchanged=1 release=0"));
    if(!Run.WildGrass.Begin(*this,WildwoodStudio::HanamiPreview02ArtOverhaul())){UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_WILD_GRASS_HOLD exact original tall source admission"));return false;}
    if(!Run.SharedSward.Begin(*this,Run.Crowns.HanamiBroadField)){UE_LOG(LogTemp,Error,TEXT("STUDIO_SHARED_SWARD_FAILED private graph/source admission"));return false;}
    if(Run.TravelGrass.Enabled&&Run.SharedSward.Active()){UE_LOG(LogTemp,Error,TEXT("STUDIO_TRAVEL_GRASS_HOLD actual atlas owner active"));return false;}
    if(!Run.BermudaTrial.Begin(*this,Run.Crowns.CC0Production)){UE_LOG(LogTemp,Error,TEXT("STUDIO_BERMUDA_FAILED exact private approval, scope or asset/render UV unavailable"));return false;}
#if UE_BUILD_DEVELOPMENT && !WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioCookProof"))&&FApp::IsUnattended()){
        FString PaletteError;
        if(!WildwoodStudio::ForestArt::VerifyPrivateCookedPalette(PaletteError)){UE_LOG(LogTemp,Error,TEXT("STUDIO_ART cooked admission failed: %s"),*PaletteError);return false;}
    }
#endif
    Recipe.Seed=int32(Spec.Seed&0x7fffffffu);Recipe.Radius=float(StudioExtent);Recipe.Relief=float(Spec.ReliefM);Recipe.ForestVersion=0;Recipe.BankEdition=0;
    TArray<FVector> Pos,Normals;TArray<FVector2D> UV,Metres,MapPigmentUV;
    int32 MappedPigmentArm=-1;if(!WildwoodStudio::HanamiMappedPigmentScope(FCommandLine::Get(),MappedPigmentArm))return false;
    const bool LayeredGround=WildwoodStudio::LocalPreviewEnabled(GetWorld())||FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioGroundTrial"));
    TArray<FLinearColor> Colors;TArray<int32> Triangles;TArray<FProcMeshTangent> Tangents;
    WildwoodStudio::AdaptivePlan Plan;
    WildwoodStudio::PhysicalGroundRelief::Stats GroundReliefStats;
    WildwoodStudio::PhysicalMeso::Sources MesoSource;WildwoodStudio::PhysicalMeso::Stats MesoStats;
    const bool PreviewRelief=WildwoodStudio::HanamiPreview02Has(WildwoodStudio::HanamiPreview02::PhysicalRelief);
    const bool PreviewHummocks=WildwoodStudio::HanamiPreview02Has(WildwoodStudio::HanamiPreview02::ForestHummocks);
    const bool ArtMeso=WildwoodStudio::HanamiPreview02ArtOverhaul();
    const bool SoilMantle=WildwoodStudio::HanamiPreview02SoilMantle();
    const bool ShoreMorphology=WildwoodStudio::HanamiPreview02ShoreMorphology();
    WildwoodStudio::ShoreBankMorphology::Stats ShoreMorphologyStats;
    WildwoodStudio::MesoHummockComposition::Stats ArtMesoStats;
    const bool PhysicalMesoTrial=ArtMeso||WildwoodStudio::HanamiPreview02::UsesMeso(WildwoodStudio::HanamiPreview02Mask())||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPhysicalMesoRelief"));
    auto* ReliefSource=PreviewRelief?LoadObject<UMaterialInterface>(nullptr,WildwoodStudio::HanamiSpringFloorMaster):ForestSoil;
    if(PhysicalMesoTrial&&(!ReliefSource||!WildwoodStudio::WholeFloorGeometry::ReadPhysicalMeso(*ReliefSource,MesoSource)))return false;
    const bool PhysicalGroundReliefTrial=PreviewRelief||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPhysicalGroundRelief"));
    FString ForestHummockValue;const bool ForestHummockWitness=FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiForestHummocks="),ForestHummockValue);
    const bool ForestHummockCandidate=PreviewHummocks||(ForestHummockWitness&&ForestHummockValue==TEXT("candidate"));
    if(PreviewHummocks&&(!PreviewRelief||(PhysicalMesoTrial&&!ArtMeso)||ForestHummockWitness))return false;
    WildwoodStudio::ForestHummocks::Stats ForestHummockStats;
    const bool MeadowReliefTrial=Owner04Physical||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02MeadowRelief"));
    if(MeadowReliefTrial&&(!PreviewHummocks||!PreviewRelief||(PhysicalMesoTrial&&!ArtMeso)||!Spec.ContinuousDryValley||
       !WildwoodStudio::HanamiPreview02RichVisual()||(!Owner04Physical&&(!WildwoodStudio::HanamiPreview02MappedWoodlandScope()||!WildwoodStudio::HanamiPreview02GroupedScope()||!FApp::IsUnattended()))))return false;
    if(ForestHummockWitness&&(!PhysicalGroundReliefTrial||PhysicalMesoTrial||(!ForestHummockCandidate&&ForestHummockValue!=TEXT("control"))))return false;
    if(ArtMeso&&(!PreviewRelief||!PreviewHummocks||!MeadowReliefTrial||!Spec.NaturalInletBanks||ForestHummockWitness||!FApp::IsUnattended()))return false;
    WildwoodStudio::TerrainField HistoricalTopology;
    if(Spec.ContinuousDryValley){
        auto OldSpec=Spec;OldSpec.ContinuousDryValley=false;OldSpec.NaturalInletBanks=false;OldSpec.NaturalDryLandforms=false;
        if(!HistoricalTopology.Build(OldSpec)||ForestHummockWitness)return false;
    }
    if(!WildwoodStudio::BuildStudioAdaptive(Run.Field,Run.Mesh,Plan,WildwoodStudio::StudioAdaptiveTriangleBudget,
       PhysicalGroundReliefTrial?&GroundReliefStats:nullptr,PhysicalMesoTrial?&MesoSource:nullptr,PhysicalMesoTrial?&MesoStats:nullptr,ForestHummockCandidate?&ForestHummockStats:nullptr,Spec.ContinuousDryValley?&HistoricalTopology:nullptr,MeadowReliefTrial,ArtMeso?&ArtMesoStats:nullptr,SoilMantle)||Plan.Levels[1]==0||Plan.Levels[2]==0){
        UE_LOG(LogTemp,Error,TEXT("STUDIO_ADAPTIVE_TERRAIN rejected invalid topology budget or missing finer levels"));return false;
    }
    if(ShoreMorphology){
        if(!SoilMantle||!WildwoodStudio::ShoreBankMorphology::Apply(Run.Mesh,Spec.Seed,ShoreMorphologyStats))return false;
        const auto ReclassifyShore=[&](const WildwoodStudio::AdaptiveVertex& V,WildwoodStudio::AdaptiveHabitat& H){
            WildwoodStudio::TerrainSample Q;Q.Valid=true;Q.HeightM=V.HeightM;Q.WaterSurfaceM=V.WaterM;
            Q.WaterDepthM=std::max(0.,Q.WaterSurfaceM-Q.HeightM);Q.Wet=Q.WaterDepthM>.025;
            Q.DrainageDistanceM=V.DrainageM;Q.NormalX=V.NX;Q.NormalY=V.NY;Q.NormalZ=V.NZ;
            if(!Run.Field.ClassifySurface(Q,Run.Mesh.X(V),Run.Mesh.Y(V)))return false;
            H.Moisture=float(Q.Moisture);H.Canopy=float(Q.CanopyPotential);H.Fern=float(Q.FernPotential);
            H.Rock=float(Q.RockPotential);H.Exposure=float(Q.Exposure);return true;
        };
        if(!Run.Mesh.ClassifyHabitat(ReclassifyShore))return false;
    }
    const bool Geomorphology=WildwoodStudio::HanamiPreview02TerrainGeomorphology();
    WildwoodStudio::HanamiTerrainGeomorphology::Stats GeomorphStats;
    const bool HumanLandforms=WildwoodStudio::HanamiPreview02HumanLandforms();WildwoodStudio::HanamiHumanLandformsNative::Witness HumanWitness;
    const bool ForestSoilTrial=WildwoodStudio::HanamiPreview02ForestSoilMicrorelief();WildwoodStudio::HanamiForestSoilNative::Witness ForestSoilWitness;
    struct FGeomorphPoint{double X,Y,Before,Water;bool Wet;unsigned Axis;int Offset;};
    std::vector<FGeomorphPoint> GeomorphBankWitness;
    if(Geomorphology){
        if(!ArtMeso||!SoilMantle||!Spec.NaturalDryLandforms||ShoreMorphology)return false;
        const auto OldRoute=WildwoodStudio::HanamiTerrainGeomorphology::ProtectActualWalk(Run.Mesh,Run.Field);
        if(!OldRoute.Valid)return false;
        const auto Layout=Run.Field.GetRosewaterLayout();
        const auto Authored=WildwoodStudio::Rosewater::FindWalk(Layout,[&](double X,double Y){return Run.Field.SampleMesh(X,Y,1.);});
        const auto Bank=WildwoodStudio::MappedHydraulicAnchors::Bank(Authored.Bank,[&](double X,double Y){return Run.Mesh.Query(X,Y);},[](double,double){return true;});
        if(!Authored.Found||!Bank)return false;
        const double Angle=Bank->YawDegrees*WildwoodStudio::MappedHydraulicAnchors::Pi/180.,DX=std::cos(Angle),DY=std::sin(Angle);
        for(unsigned Axis=0;Axis<2;++Axis)for(int Offset=-16;Offset<=16;++Offset){
            const double D=.5*Offset,X=Bank->P.X+D*(Axis?DX:-DY),Y=Bank->P.Y+D*(Axis?DY:DX);
            const auto Q=Run.Mesh.Query(X,Y);if(!Q.Valid)return false;
            GeomorphBankWitness.push_back({X,Y,Q.HeightM,Q.WaterM,Q.Wet,Axis,Offset});
        }
        if(HumanLandforms&&!WildwoodStudio::HanamiHumanLandformsNative::CaptureOriginal(Run.Mesh,HumanWitness))return false;
        if(!WildwoodStudio::HanamiTerrainGeomorphology::Apply(Run.Mesh,Spec.Seed,OldRoute,GeomorphStats)){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_TERRAIN_GEOMORPHOLOGY_HOLD source_stage=%u release=0"),GeomorphStats.Failure);return false;
        }
        if(GeomorphStats.Above30cm<1000||GeomorphStats.AboveHalfM<300||GeomorphStats.MaxRise<.75||GeomorphStats.MaxDepth<.35||GeomorphStats.Rms<.12)return false;
        if(HumanLandforms&&!WildwoodStudio::HanamiHumanLandformsNative::Prepare(Run.Mesh,OldRoute,Spec.Seed,HumanWitness))return false;
        if(ForestSoilTrial&&!WildwoodStudio::HanamiForestSoilNative::Prepare(Run.Mesh,OldRoute,Spec.Seed,ForestSoilWitness))return false;
    }
    const bool DryCutbanks=WildwoodStudio::HanamiPreview02BankCutbanks();WildwoodStudio::HanamiBankCutbanksNative::Witness CutbankWitness;
    if(DryCutbanks&&(!Geomorphology||!WildwoodStudio::HanamiBankCutbanksNative::Prepare(Run.Mesh,Run.Field,Spec.Seed,CutbankWitness)))return false;
    const bool PhysicalMicro=WildwoodStudio::HanamiPreview02PhysicalMicroClasts();
    WildwoodStudio::AdaptiveMesh::MicroStats MicroStats;std::size_t MicroOldFaces=0,MicroOldVertices=0;
    if(PhysicalMicro){
        if(!ArtMeso||!SoilMantle||!Spec.NaturalDryLandforms||ShoreMorphology)return false;
        const auto WetBefore=WildwoodStudio::BuildWaterMesh(Run.Mesh,true);
        MicroOldFaces=Run.Mesh.Indices().size()/3;MicroOldVertices=Run.Mesh.Vertices().size();
        if(!WildwoodStudio::HanamiGroundMicroGeometry::Apply(Run.Mesh,MesoSource,Spec.Seed,MicroStats)||
           !WildwoodStudio::ShoreBankMorphology::SameWet(WetBefore,WildwoodStudio::BuildWaterMesh(Run.Mesh,true))||
           MicroStats.Refined<2000||MicroStats.Above2mm<300||MicroStats.PositiveTiles<50||Run.Mesh.Indices().size()/3!=MicroOldFaces+2*MicroStats.Refined||Run.Mesh.Vertices().size()!=MicroOldVertices+MicroStats.Refined)return false;
        const auto ReclassifyMicro=[&](const WildwoodStudio::AdaptiveVertex& V,WildwoodStudio::AdaptiveHabitat& H){
            WildwoodStudio::TerrainSample Q;Q.Valid=true;Q.HeightM=V.HeightM;Q.WaterSurfaceM=V.WaterM;Q.WaterDepthM=std::max(0.,Q.WaterSurfaceM-Q.HeightM);Q.Wet=Q.WaterDepthM>.025;Q.Channel=V.Channel&&Q.Wet;
            Q.DrainageDistanceM=V.DrainageM;Q.NormalX=V.NX;Q.NormalY=V.NY;Q.NormalZ=V.NZ;
            if(!Run.Field.ClassifySurface(Q,Run.Mesh.X(V),Run.Mesh.Y(V)))return false;
            H.Moisture=float(Q.Moisture);H.Canopy=float(Q.CanopyPotential);H.Fern=float(Q.FernPotential);H.Rock=float(Q.RockPotential);H.Exposure=float(Q.Exposure);return true;
        };
        if(!Run.Mesh.ClassifyHabitat(ReclassifyMicro))return false;
    }
    WildwoodStudio::AdaptiveMesh AlternateHummockMesh;
    if(ForestHummockWitness){
        WildwoodStudio::AdaptivePlan AlternatePlan;WildwoodStudio::PhysicalGroundRelief::Stats AlternateMacro;
        WildwoodStudio::ForestHummocks::Stats AlternateHummocks;
        if(!WildwoodStudio::BuildStudioAdaptive(Run.Field,AlternateHummockMesh,AlternatePlan,WildwoodStudio::StudioAdaptiveTriangleBudget,&AlternateMacro,nullptr,nullptr,ForestHummockCandidate?nullptr:&AlternateHummocks)||
           AlternatePlan.Cell!=Plan.Cell||AlternateMacro.Raised!=GroundReliefStats.Raised||AlternateMacro.MaximumM!=GroundReliefStats.MaximumM)return false;
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(MappedWaveTrial){
        const auto& WaveLayout=Run.Field.GetRosewaterLayout();
        const auto WaveQuery=[&](double X,double Y){const auto Q=Run.Mesh.Query(X,Y);return WildwoodStudio::MappedWaveCorridor::Surface{Q.Valid,Q.Wet,Q.Channel,Q.HeightM,Q.WaterM,Q.DepthM,Q.NZ};};
        const auto WavePlan=WildwoodStudio::MappedWaveCorridor::Find(WaveLayout.LakeCenter.X,WaveLayout.LakeCenter.Y,WaveLayout.Stage,WaveQuery);
        if(!WavePlan||!WildwoodStudio::MappedWaveNative::Configure(GetWorld(),GetActorTransform(),*WavePlan))return false;
    }
#endif
    const auto& MeshVertices=Run.Mesh.Vertices();const auto& MeshIndices=Run.Mesh.Indices();
    if(MeshVertices.size()>std::size_t(MAX_int32)||MeshIndices.size()>std::size_t(MAX_int32))return false;
    const int32 Count=int32(MeshVertices.size());
    Pos.Reserve(Count);Normals.Reserve(Count);UV.Reserve(Count);Metres.Reserve(Count);Colors.Reserve(Count);Tangents.Reserve(Count);
    Triangles.Reserve(int32(MeshIndices.size()));
    // One mapped ecology sample per 4m lattice node, not per fine vertex.
    // This is authored habitat potential, never measured visible canopy.
    constexpr int32 PigmentGrid=129;
    TArray<FVector2D> PigmentSamples,LitterSamples,MapLitterUV,FarSamples,MapFarUV;TArray<double> CanopySamples;int32 PigmentDryNodes=0,PigmentPositiveVertices=0;
    FString SubstrateValue;const bool RawSubstrateRequested=FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02TerrainSubstrate="),SubstrateValue);
    const bool RichSubstrate=WildwoodStudio::HanamiPreview02RichVisual();
    if(RichSubstrate&&RawSubstrateRequested)return false;
    const bool SubstrateRequested=RichSubstrate||RawSubstrateRequested;
    const int32 SubstrateArm=RichSubstrate?1:!SubstrateRequested?-1:SubstrateValue==TEXT("reference")?0:SubstrateValue==TEXT("candidate")?1:-2;
    if(SubstrateRequested&&(SubstrateArm<0||!WildwoodStudio::HanamiPreview02Scope()||(!Owner04Physical&&(!FApp::IsUnattended()||!WildwoodStudio::HanamiPreview02GroupedScope()))||WildwoodStudio::HanamiPreview02LandscapeArm()!=WildwoodStudio::HanamiPreview02::LandscapeArm::Candidate))return false;
    int32 PhysDryNodes=0,SubstrateUnmappedDry=0,MeadowQuarter=0,MeadowHalf=0,ForestQuarter=0,ForestHalf=0;
    double MeadowSum=0.,ForestSum=0.;
    const int32 ContinuityArm=WildwoodStudio::HanamiGroundContinuityArm(FCommandLine::Get());
    if(SubstrateRequested&&ContinuityArm!=3)return false;
    const bool ArtOpenSubstrate=WildwoodStudio::HanamiArtOpenSubstrateNative::Requested();
    if(ArtOpenSubstrate&&(!SubstrateRequested||SubstrateArm!=1||ContinuityArm!=3))return false;
    const bool CoherentOpen=ArtOpenSubstrate&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ArtCoherentOpenSubstrate"));
    if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ArtCoherentOpenSubstrate"))&&!CoherentOpen)return false;
    const bool LivingMeadowContinuity=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02LivingMeadowContinuity"));
    if(LivingMeadowContinuity&&(!CoherentOpen||!WildwoodStudio::HanamiArtOpenSubstrateNative::LivingRequested()))return false;
    int32 LivingMeadowGains=0;double LivingMeadowPrior=0.,LivingMeadowNext=0.;
    const bool VertexLivingMeadow=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02VertexLivingMeadow"));
    if(VertexLivingMeadow&&!LivingMeadowContinuity)return false;
    TArray<uint8> VertexMeadowMappedDry;
    int32 VertexMeadowEligible=0,VertexMeadowGains=0;double VertexMeadowPriorSum=0.,VertexMeadowNextSum=0.;

    int32 CanopyChangedNodes=0;double CanopyPriorSum=0.,CanopyAlignedSum=0.,MeadowPriorSum=0.;
    if(CoherentOpen)CanopySamples.SetNum(PigmentGrid*PigmentGrid);
    if(VertexLivingMeadow)VertexMeadowMappedDry.Init(0,PigmentGrid*PigmentGrid);
    if(ContinuityArm>=0){FarSamples.SetNum(PigmentGrid*PigmentGrid);MapFarUV.Reserve(Count);}
    const int32 FarSubstrateArm=WildwoodStudio::HanamiFarSubstrateArm(FCommandLine::Get());
    const int32 LitterCoatArm=WildwoodStudio::HanamiLitterCoatArm(FCommandLine::Get());
    if(FarSubstrateArm>=0||LitterCoatArm>=0){if(MappedPigmentArm!=1)return false;LitterSamples.SetNum(PigmentGrid*PigmentGrid);MapLitterUV.Reserve(Count);}
    if(MappedPigmentArm>=0){
        if(!Run.Biome.Active()||Spec.HalfExtentM!=256.||!Run.HanamiWalk.Found)return false;
        PigmentSamples.SetNum(PigmentGrid*PigmentGrid);MapPigmentUV.Reserve(Count);
        for(int32 Y=0;Y<PigmentGrid;++Y)for(int32 X=0;X<PigmentGrid;++X){
            const auto Site=PopulationSite(Run,X*4.-256.,Y*4.-256.);
            FVector2D Data=FVector2D::ZeroVector,LitterData=FVector2D::ZeroVector,FarData=FVector2D::ZeroVector;
            if(Site.Valid&&Site.Biome.Active&&!Site.Wet&&!Site.Channel&&Site.WaterDepthM<=.001){
                if(!FMath::IsFinite(Site.Biome.HanamiFloor)||!FMath::IsFinite(Site.Biome.Grass))return false;
                Data=FVector2D(FMath::Clamp(Site.Biome.HanamiFloor,0.,1.),FMath::Clamp(Site.Biome.Grass,0.,1.));
                if(LitterCoatArm>=0){if(!FMath::IsFinite(Site.Biome.Litter)||!FMath::IsFinite(Site.CanopyPotential))return false;
                    LitterData=FVector2D(FMath::Clamp(Site.Biome.Litter,0.,1.),FMath::Clamp(Site.CanopyPotential,0.,1.));}
                if(FarSubstrateArm>=0){
                    // Material-only actual habitat proposal, independent of streaming radius and camera.
                    // Restrict even on the mapped open field: no grass on channel, bank cliff, or dry rock.
                    const auto S=[](double A,double B,double X){const double T=FMath::Clamp((X-A)/(B-A),0.,1.);return T*T*(3.-2.*T);};
                    const double G=Site.Biome.Grass,C=Site.CanopyPotential,M=Site.Moisture,R=Site.RockPotential,L=Site.Biome.Litter,N=Site.NormalZ,Q=Site.Slope,D=Site.DrainageDistanceM;
                    if(!FMath::IsFinite(G)||!FMath::IsFinite(C)||!FMath::IsFinite(M)||!FMath::IsFinite(R)||!FMath::IsFinite(L)||!FMath::IsFinite(N)||!FMath::IsFinite(Q)||!FMath::IsFinite(D))return false;
                    const double DrySlope=S(1.9,6.4,D)*(1.-S(.28,.52,Q))*S(.85,.97,N)*(1.-S(.28,.66,R));
                    const double Meadow=DrySlope*S(.20,.64,G)*(1.-S(.28,.68,C))*S(.16,.46,M);
                    const double Forest=DrySlope*S(.22,.65,L)*S(.22,.62,C)*(1.-S(.48,.86,G))*(.55+.45*S(.18,.60,M));
                    FarData=FVector2D(Meadow,Forest);if(ContinuityArm<0)LitterData=FarData;
                }
                ++PigmentDryNodes;
            }
            if(SubstrateRequested){
                const auto Contact=PhysicalSite(Run,X*4.-256.,Y*4.-256.);
                const bool Dry=Contact.Valid&&!Contact.Wet&&!Contact.Channel&&!Contact.Pond&&Contact.WaterDepthM<=.001;
                const bool Mapped=Site.Valid&&Site.Biome.Active;
                const auto SubstrateRole=WildwoodStudio::HanamiTerrainSubstrate::Evaluate({Dry,Mapped,Contact.Moisture,Contact.RockPotential,Contact.NormalZ,Contact.Slope,Contact.DrainageDistanceM,Mapped?Site.CanopyPotential:Contact.CanopyPotential,Mapped?Site.Biome.Grass:0.,Mapped?Site.Biome.Litter:0.});
                if(!SubstrateRole.Valid)return false;
                if(SubstrateArm==1)FarData=FVector2D(SubstrateRole.Meadow,SubstrateRole.Woodland);
                if(ArtOpenSubstrate){const WildwoodStudio::HanamiTerrainSubstrate::Site MeadowSite{Dry,Mapped,Contact.Moisture,Contact.RockPotential,Contact.NormalZ,Contact.Slope,Contact.DrainageDistanceM,Mapped?Site.CanopyPotential:Contact.CanopyPotential,Mapped?Site.Biome.Grass:0.,Mapped?Site.Biome.Litter:0.};FarData.X=WildwoodStudio::HanamiArtOpenSubstrate::Meadow(MeadowSite);}
                double MaterialCanopy=Mapped?Site.CanopyPotential:Contact.CanopyPotential;
                if(CoherentOpen){
                    const WildwoodStudio::HanamiTerrainSubstrate::Site GroundSite{Dry,Mapped,Contact.Moisture,Contact.RockPotential,Contact.NormalZ,Contact.Slope,Contact.DrainageDistanceM,MaterialCanopy,Mapped?Site.Biome.Grass:0.,Mapped?Site.Biome.Litter:0.};
                    const double MappedDensity=Mapped?Site.Biome.Density:0.,MappedClosure=Mapped?Site.Biome.Closure:0.;
                    const auto PreviousCover=WildwoodStudio::HanamiArtOpenSubstrate::Coherent(GroundSite,MappedDensity,MappedClosure);
                    const auto Cover=LivingMeadowContinuity?WildwoodStudio::HanamiArtOpenSubstrate::ContinuousMeadow(GroundSite,MappedDensity,MappedClosure):PreviousCover;
                    if(LivingMeadowContinuity&&Dry&&Mapped){LivingMeadowPrior+=PreviousCover.Meadow;LivingMeadowNext+=Cover.Meadow;LivingMeadowGains+=Cover.Meadow>=PreviousCover.Meadow+.10;}
                    if(VertexLivingMeadow&&Dry&&Mapped)VertexMeadowMappedDry[Y*PigmentGrid+X]=1;
                    if(!Cover.Valid)return false;
                    CanopySamples[Y*PigmentGrid+X]=Dry&&Mapped?Cover.Canopy:Contact.CanopyPotential;
                    if(Dry&&Mapped){CanopyChangedNodes+=FMath::Abs(MaterialCanopy-Cover.Canopy)>.01;CanopyPriorSum+=MaterialCanopy;CanopyAlignedSum+=Cover.Canopy;MeadowPriorSum+=FarData.X;MaterialCanopy=Cover.Canopy;FarData=FVector2D(Cover.Meadow,Cover.Woodland);if(LitterCoatArm>=0)LitterData.Y=MaterialCanopy;}
                }
                if(WildwoodStudio::HanamiPreview02ArtOverhaul()&&Dry&&Mapped){
                    // Material-only broadleaf mantle in physically dry rooted
                    // woodland. Actual terrain slope/normal and rock gate,
                    // including dry bank land; no wet mesh or bare cliff paint.
                    const auto S=[](double A,double B,double X){const double T=FMath::Clamp((X-A)/(B-A),0.,1.);return T*T*(3.-2.*T);};
                    const double Wood=(1.-S(.40,.66,Contact.Slope))*S(.83,.94,Contact.NormalZ)*(1.-S(.35,.70,Contact.RockPotential))*S(.20,.50,MaterialCanopy)*(1.-S(.60,.88,Site.Biome.Grass))*(.70+.30*S(.15,.50,Contact.Moisture));
                    FarData.Y=FMath::Max(FarData.Y,FMath::Clamp(Wood,0.,1.));
                }
                if(Dry){++PhysDryNodes;SubstrateUnmappedDry+=!Mapped;MeadowSum+=FarData.X;ForestSum+=FarData.Y;MeadowQuarter+=FarData.X>=.25;MeadowHalf+=FarData.X>=.5;ForestQuarter+=FarData.Y>=.25;ForestHalf+=FarData.Y>=.5;}
                // Frozen world grid nodes bracketing actual HST Bank far RIDGE and moderate
                // exposed floor pixel reprojection. No camera-dependent material decision.
                if(VertexLivingMeadow&&((X==46&&Y==73)||(X==61&&Y==71)||(X==72&&Y==99)||(X==100&&Y==78)))
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_VERTEX_MEADOW_SITE x_m=%d y_m=%d dry=%d mapped=%d slope=%.6f nz=%.6f rock=%.6f moisture=%.6f drainage=%.6f source_canopy=%.6f aligned_canopy=%.6f grass=%.6f meadow=%.6f wood=%.6f release=0"),
                        X*4-256,Y*4-256,int32(Dry),int32(Mapped),Contact.Slope,Contact.NormalZ,Contact.RockPotential,Contact.Moisture,Contact.DrainageDistanceM,Mapped?Site.CanopyPotential:Contact.CanopyPotential,MaterialCanopy,Mapped?Site.Biome.Grass:0.,FarData.X,FarData.Y);
                if(X==56&&Y==82)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SUBSTRATE_GRID_SITE x_m=-32 y_m=72 arm=%d dry=%d mapped=%d slope=%.6f nz=%.6f rock=%.6f moisture=%.6f drainage_m=%.6f canopy=%.6f mapped_grass=%.6f meadow=%.6f woodland=%.6f source_grid=1 actual_optical_cover=0 release=0"),SubstrateArm,int32(Dry),int32(Mapped),Contact.Slope,Contact.NormalZ,Contact.RockPotential,Contact.Moisture,Contact.DrainageDistanceM,Mapped?Site.CanopyPotential:Contact.CanopyPotential,Mapped?Site.Biome.Grass:0.,FarData.X,FarData.Y);
            }
            PigmentSamples[Y*PigmentGrid+X]=Data;if(FarSubstrateArm>=0||LitterCoatArm>=0)LitterSamples[Y*PigmentGrid+X]=LitterData;if(ContinuityArm>=0)FarSamples[Y*PigmentGrid+X]=FarData;
        }
    }
    if(LivingMeadowContinuity)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LIVING_MEADOW_CONTINUITY grid_dry=%d gains10=%d prior_sum=%.6f candidate_sum=%.6f same_canopy=1 same_woodland=1 same_geometry=1 no_root_claim=1 no_gpu_cover_claim=1 release=0"),PhysDryNodes,LivingMeadowGains,LivingMeadowPrior,LivingMeadowNext);
    for(const auto& V:MeshVertices)
    {
        const double MX=Run.Mesh.X(V),MY=Run.Mesh.Y(V);
        Pos.Emplace(MX*100.,MY*100.,double(V.HeightM)*100.);
        UV.Emplace(MX*.5,MY*.5);Metres.Emplace(MX,MY);
        double MaterialCanopy=V.Canopy;
        if(MappedPigmentArm>=0){
            const double GX=FMath::Clamp((MX+256.)*.25,0.,128.),GY=FMath::Clamp((MY+256.)*.25,0.,128.);
            const int32 IX=FMath::Min(127,FMath::FloorToInt(GX)),IY=FMath::Min(127,FMath::FloorToInt(GY));
            if(CoherentOpen&&!V.Channel&&V.WaterM<=V.HeightM+.001f){const auto CanopyAt=[&](int32 J){return FMath::Lerp(CanopySamples[J*PigmentGrid+IX],CanopySamples[J*PigmentGrid+IX+1],GX-IX);};MaterialCanopy=FMath::Clamp(FMath::Lerp(CanopyAt(IY),CanopyAt(IY+1),GY-IY),0.,1.);}
            const auto LerpAt=[&](int32 Y){return FMath::Lerp(PigmentSamples[Y*PigmentGrid+IX],PigmentSamples[Y*PigmentGrid+IX+1],GX-IX);};
            const FVector2D Pigment=V.Channel||V.WaterM>V.HeightM+.001f?FVector2D::ZeroVector:FMath::Lerp(LerpAt(IY),LerpAt(IY+1),GY-IY);
            if(Pigment.X>.01)++PigmentPositiveVertices;
            MapPigmentUV.Add(Pigment);
            if(FarSubstrateArm>=0||LitterCoatArm>=0){const auto At=[&](int32 Y){return FMath::Lerp(LitterSamples[Y*PigmentGrid+IX],LitterSamples[Y*PigmentGrid+IX+1],GX-IX);};
                MapLitterUV.Add(V.Channel||V.WaterM>V.HeightM+.001f||(FarSubstrateArm>=0&&ContinuityArm<0&&(V.NZ<.85f||V.Rock>.66f))?FVector2D::ZeroVector:FMath::Lerp(At(IY),At(IY+1),GY-IY));}
            if(ContinuityArm>=0){const auto AtFar=[&](int32 Y){return FMath::Lerp(FarSamples[Y*PigmentGrid+IX],FarSamples[Y*PigmentGrid+IX+1],GX-IX);};
                FVector2D FarUV=V.Channel||V.WaterM>V.HeightM+.001f||(SubstrateArm==1?(V.NZ<.62f||V.Rock>.90f):(V.NZ<.85f||V.Rock>.66f))?FVector2D::ZeroVector:FMath::Lerp(AtFar(IY),AtFar(IY+1),GY-IY);
                if(ArtOpenSubstrate&&(V.NZ<.74f||V.Rock>.72f))FarUV.X=0.;
                if(VertexLivingMeadow){
                    const bool SignedQuad=VertexMeadowMappedDry[IY*PigmentGrid+IX]&&VertexMeadowMappedDry[IY*PigmentGrid+IX+1]&&
                        VertexMeadowMappedDry[(IY+1)*PigmentGrid+IX]&&VertexMeadowMappedDry[(IY+1)*PigmentGrid+IX+1];
                    const bool ActualDry=!V.Channel&&V.WaterM<=V.HeightM+.001f;
                    const double SiteNZ=FMath::Clamp(double(V.NZ),0.,1.);
                    const double MeshGrade=SiteNZ>0.?FMath::Sqrt(FMath::Max(0.,1.-SiteNZ*SiteNZ))/SiteNZ:1.e6;
                    const WildwoodStudio::HanamiTerrainSubstrate::Site LocalMeadowSite{ActualDry,SignedQuad,V.Moisture,V.Rock,SiteNZ,MeshGrade,V.DrainageM,MaterialCanopy,Pigment.Y,0.};
                    const double Before=FarUV.X,After=WildwoodStudio::HanamiArtOpenSubstrate::VertexMeadow(Before,SignedQuad,LocalMeadowSite);
                    if(SignedQuad&&ActualDry){++VertexMeadowEligible;VertexMeadowPriorSum+=Before;VertexMeadowNextSum+=After;VertexMeadowGains+=After>=Before+.10;}
                    FarUV.X=After;
                }
                MapFarUV.Add(FarUV);}
        }
        // Original scan material receives authored neutral vertex color; only our explicit layered trial consumes ecology RGBA.
        Colors.Add(LayeredGround?FLinearColor(V.Moisture,float(MaterialCanopy),V.Rock,V.Exposure):FLinearColor::White);
        Normals.Emplace(V.NX,V.NY,V.NZ);
        Tangents.Emplace(FVector(1.,0.,-double(V.NX)/V.NZ).GetSafeNormal(),false);
    }
    if(VertexLivingMeadow)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_VERTEX_LIVING_MEADOW eligible_vertices=%d gains10=%d prior_sum=%.6f candidate_sum=%.6f actual_mesh_normal_rock_moisture=1 signed_quad=1 mapped_grass=1 same_woodland=1 geometry_unchanged=1 no_root_claim=1 release=0"),
        VertexMeadowEligible,VertexMeadowGains,VertexMeadowPriorSum,VertexMeadowNextSum);
    for(const auto Index:MeshIndices)Triangles.Add(int32(Index));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_VERTEX_COLOR ecological=%d neutral_reference=%d"),int32(LayeredGround),int32(!LayeredGround));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_ADAPTIVE_TERRAIN coarse=%llu half=%llu quarter=%llu vertices=%d triangles=%d budget=%llu fine_relief_m=%.3f"),
        uint64(Plan.Levels[0]),uint64(Plan.Levels[1]),uint64(Plan.Levels[2]),Pos.Num(),Triangles.Num()/3,uint64(PhysicalMicro?2300000u:Plan.Budget),Spec.FineReliefM);
    // Scenic but physically conservative arrival: same actual terrain/forest
    // sample authority as rendering and collision; no authored clearing or
    // changed geography selected just for favorable screenshots.
    const auto ArrivalSample=[&](double X,double Y){return PopulationSite(Run,X,Y);};
    WildwoodStudio::ArrivalPlan Arrival;
    if(Run.HanamiWalk.Found){const auto& W=Run.HanamiWalk;Arrival.Valid=true;Arrival.X=W.Approach.X;Arrival.Y=W.Approach.Y;Arrival.Height=W.Approach.Z;Arrival.Score=0.;Arrival.YawDegrees=FMath::RadiansToDegrees(FMath::Atan2(W.Grove.Y-W.Approach.Y,W.Grove.X-W.Approach.X));}
    else Arrival=WildwoodStudio::RankStudioArrival(Run.PopulationSeed,ArrivalSample,Run.Crowns,176,Run.Biome.Active());
    if(!Arrival.Valid)return false;
    Run.SpawnM=FVector2D(Arrival.X,Arrival.Y);Run.SpawnYaw=Arrival.YawDegrees;
    if(ForestHummockWitness){
        if(!FindHummockNativeRoute(Run,ForestHummockCandidate?AlternateHummockMesh:Run.Mesh,ForestHummockCandidate?Run.Mesh:AlternateHummockMesh))return false;
        AlternateHummockMesh=WildwoodStudio::AdaptiveMesh{}; // comparison only during entry, no live geometry duplication
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_ARRIVAL_PLAN scenic=%d xy_m=%.2f,%.2f height_m=%.3f heading=%.2f mature_near=%d mature_ahead=%d rooted_ahead=%d species_ahead=%d score=%.4f"),
        int32(Arrival.Scenic),Arrival.X,Arrival.Y,Arrival.Height,Arrival.YawDegrees,Arrival.MatureNear,Arrival.MatureAhead,Arrival.RootedAhead,Arrival.SpeciesAhead,Arrival.Score);
    Surface=NewObject<UGenesisTerrain>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
    Surface->SetupAttachment(Land);Surface->SetCollisionProfileName(TEXT("BlockAll"));Surface->bUseAsyncCooking=false;
    Generated.Add(Surface);
    FSHA1 Hash;Hash.Update(reinterpret_cast<const uint8*>(Pos.GetData()),Pos.Num()*sizeof(FVector));
    Hash.Update(reinterpret_cast<const uint8*>(Triangles.GetData()),Triangles.Num()*sizeof(int32));Hash.Final();
    uint8 Bytes[20];Hash.GetHash(Bytes);Surface->GeometryKey=TEXT("Studio03Hydraulic_")+BytesToHex(Bytes,20);
    Digest=(uint32(Bytes[0])<<24)|(uint32(Bytes[1])<<16)|(uint32(Bytes[2])<<8)|uint32(Bytes[3]);
    if(Owner04Physical&&Digest!=0xef95cfb9u){UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_PREVIEW04_OWNER_GEOMETRY_HOLD actual=%08x expected=ef95cfb9"),Digest);return false;}
    if(MappedWaterDryOwner&&Digest!=0x4b8e24dcu){UE_LOG(LogTemp,Error,TEXT("STUDIO_MAPPED_WAVE_DRY_OWNER_HOLD geometry=%08x expected=4b8e24dc"),Digest);return false;}
    if(RockShelfTrial)UE_LOG(LogTemp,Display,TEXT("STUDIO_ROCK_SHELF_REVISION revision=%u geometry_digest=%08x max_added_relief_m=.24 physical_geometry=1 distinct_revision=1"),Spec.Version,Digest);
    const double CollisionStarted=FPlatformTime::Seconds();
    // UE5.9 FProcMeshVertex exposes only UV0..UV3. Main terrain UV1=2*UV0
    // is not consumed by the exact coat graph. Only this admitted fixture repurposes
    // it for a distinct continuous far role pair; other components never share it.
    if(ContinuityArm>=0&&MapFarUV.Num()!=Count)return false;
    Surface->CreateMeshSection_LinearColor(0,Pos,Triangles,Normals,UV,ContinuityArm>=0?MapFarUV:Metres,MapPigmentUV,MapLitterUV,Colors,Tangents,true);
    if(CoherentOpen){
        const auto* Actual=Surface->GetProcMeshSection(0);if(!Actual||Actual->ProcVertexBuffer.Num()!=Count||CanopyChangedNodes<=0)return false;
        int32 Exact=0,Changed=0;for(int32 Index=0;Index<Count;++Index){const FColor C=Colors[Index].ToFColor(false);const FColor Prior=FLinearColor(MeshVertices[Index].Moisture,MeshVertices[Index].Canopy,MeshVertices[Index].Rock,MeshVertices[Index].Exposure).ToFColor(false);const FColor Read=Actual->ProcVertexBuffer[Index].Color;if(Read!=C||Read.R!=Prior.R||Read.B!=Prior.B||Read.A!=Prior.A)return false;++Exact;Changed+=Read.G!=Prior.G;}
        if(Changed<=0)return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_COHERENT_OPEN_SUBSTRATE actual_color_vertices=%d changed_canopy_vertices=%d changed_grid_nodes=%d grid_dry=%d prior_canopy_sum=%.8f aligned_canopy_sum=%.8f prior_meadow_sum=%.8f aligned_meadow_sum=%.8f same_moisture_rock_exposure=1 mapped_density_closure=1 actual_crown_claim=0 geometry_unchanged=1 release=0"),Exact,Changed,CanopyChangedNodes,PhysDryNodes,CanopyPriorSum,CanopyAlignedSum,MeadowPriorSum,MeadowSum);
    }
    Surface->SetMaterial(0,ForestSoil);Surface->RegisterComponent();
    if(FParse::Param(FCommandLine::Get(),TEXT("StudioSlopeFaceWitness"))&&!WildwoodStudio::SlopeFaceWitness(Surface->GetProcMeshSection(0)))return false;
    if(!ValidateAdaptiveCollision(Run,Plan,*Surface))return false;
    if(HumanLandforms&&!WildwoodStudio::HanamiHumanLandformsNative::Validate(Run.Mesh,*Surface,HumanWitness))return false;
    if(ForestSoilTrial&&!WildwoodStudio::HanamiForestSoilNative::Validate(Run.Mesh,*Surface,ForestSoilWitness))return false;
    if(DryCutbanks&&!WildwoodStudio::HanamiBankCutbanksNative::Validate(Run.Mesh,*Surface,CutbankWitness))return false;
    if(Geomorphology){
        const FTransform GeomorphFrame=Surface->GetComponentTransform();unsigned DryContacts=0,WetContacts=0;double MaxError=0.;
        for(const auto& P:GeomorphBankWitness){
            const auto Q=Run.Mesh.Query(P.X,P.Y);if(!Q.Valid||Q.Wet!=P.Wet||Q.WaterM!=P.Water||(P.Wet&&Q.HeightM!=P.Before))return false;
            const FVector Sample(P.X*100.,P.Y*100.,Q.HeightM*100.);FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioGeomorphBank),true);FHitResult Hit;
            if(!Surface->LineTraceComponent(Hit,GeomorphFrame.TransformPosition(Sample+FVector(0,0,100.)),GeomorphFrame.TransformPosition(Sample-FVector(0,0,100.)),Params)||Hit.GetComponent()!=Surface.Get())return false;
            const double Error=std::abs(GeomorphFrame.InverseTransformPosition(Hit.ImpactPoint).Z-Sample.Z);if(Error>1.5)return false;MaxError=std::max(MaxError,Error);if(P.Wet)++WetContacts;else ++DryContacts;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_GEOMORPH_BANK_NATIVE axis=%u offset_m=%.1f x_m=%.6f y_m=%.6f old_height_m=%.6f new_height_m=%.6f water_stage_m=%.6f wet=%d actual_contact_cm=%.6f actual_shared_collision=1 release=0"),P.Axis,.5*P.Offset,P.X,P.Y,P.Before,Q.HeightM,Q.WaterM,int32(P.Wet),Error);
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TERRAIN_GEOMORPHOLOGY actual_raised=%llu actual_lowered=%llu above30cm=%llu above50cm=%llu max_rise_m=%.6f max_cut_m=%.6f rms_m=%.6f actual_added_grade=%.6f actual_final_grade=%.6f bank_dry_contacts=%u bank_wet_contacts=%u max_contact_cm=%.6f exact_wet_source=1 same_shared_collision=1 physical_geometry=1 optical=0 release=0"),uint64(GeomorphStats.Raised),uint64(GeomorphStats.Lowered),uint64(GeomorphStats.Above30cm),uint64(GeomorphStats.AboveHalfM),GeomorphStats.MaxRise,GeomorphStats.MaxDepth,GeomorphStats.Rms,GeomorphStats.AddedGrade,GeomorphStats.FinalGrade,DryContacts,WetContacts,MaxError);
    }
    if(PhysicalMicro){
        const auto MicroFrame=Surface->GetComponentTransform();std::array<unsigned,4> MicroHits{};double MicroMaxError=0.,MicroMinDot=1.;
        for(std::size_t K=MicroOldFaces*3;K<MeshIndices.size();K+=3){
            const auto& VA=MeshVertices[MeshIndices[K]];const auto& VB=MeshVertices[MeshIndices[K+1]];const auto& VC=MeshVertices[MeshIndices[K+2]];
            const double MX=(Run.Mesh.X(VA)+Run.Mesh.X(VB)+Run.Mesh.X(VC))/3.,MY=(Run.Mesh.Y(VA)+Run.Mesh.Y(VB)+Run.Mesh.Y(VC))/3.;
            const unsigned Quad=unsigned(MX>=0.)+2u*unsigned(MY>=0.);if(MicroHits[Quad]>=12)continue;
            const auto Sample=Run.Mesh.Query(MX,MY);if(!Sample.Valid||Sample.Face!=K/3||Sample.Wet||Sample.Channel)return false;
            const FVector MicroPoint(MX*100.,MY*100.,Sample.HeightM*100.);FCollisionQueryParams MicroParams(SCENE_QUERY_STAT(StudioMicroSurface),true);FHitResult MicroHit;
            if(!Surface->LineTraceComponent(MicroHit,MicroFrame.TransformPosition(MicroPoint+FVector(0,0,100.)),MicroFrame.TransformPosition(MicroPoint-FVector(0,0,100.)),MicroParams)||MicroHit.GetComponent()!=Surface.Get())return false;
            const double MicroError=std::abs(MicroFrame.InverseTransformPosition(MicroHit.ImpactPoint).Z-MicroPoint.Z),MicroDot=FVector::DotProduct(MicroFrame.InverseTransformVectorNoScale(MicroHit.ImpactNormal).GetSafeNormal(),FVector(Sample.NX,Sample.NY,Sample.NZ));
            if(MicroError>1.5||MicroDot<.95)return false;++MicroHits[Quad];MicroMaxError=std::max(MicroMaxError,MicroError);MicroMinDot=std::min(MicroMinDot,MicroDot);
        }
        if(!std::all_of(MicroHits.begin(),MicroHits.end(),[](unsigned N){return N==12;}))return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PHYSICAL_MICROGEOMETRY actual_refined=%llu old_faces=%llu current_faces=%llu above2mm=%llu raised=%llu lowered=%llu actual_positive_tiles=%llu max_relief_m=%.6f rms_m=%.6f actual_added_grade=%.6f actual_final_grade=%.6f source_area_m2=%.6f actual_complex_contacts=48 max_contact_cm=%.6f normal_dot=%.6f exact_wet_source_faces=1 original_edges=1 same_collision_owner=1 source_relative=1 optical=0 release=0"),uint64(MicroStats.Refined),uint64(MicroOldFaces),uint64(MeshIndices.size()/3),uint64(MicroStats.Above2mm),uint64(MicroStats.Raised),uint64(MicroStats.Lowered),uint64(MicroStats.PositiveTiles),MicroStats.MaximumM,MicroStats.RmsM,MicroStats.MaximumAddedGrade,MicroStats.MaximumFinalGrade,MicroStats.AreaM2,MicroMaxError,MicroMinDot);
    }
    if(DryValleyWitness){
        const auto& ValleyLayout=Run.Field.GetRosewaterLayout();const FTransform ValleyFrame=Surface->GetComponentTransform();
        if(!ValleyLayout.Valid||!Surface->IsRegistered()||!Surface->IsPhysicsStateCreated())return false;
        constexpr std::array<double,3> ValleySections{-.35,-.54,-.72};
        for(unsigned ValleySection=0;ValleySection<ValleySections.size();++ValleySection){
            const double ValleyY=ValleySections[ValleySection]*ValleyLayout.E;
            const double ValleyCenter=WildwoodStudio::Rosewater::CenterX(ValleyLayout,ValleyY);
            for(int ValleyOffset=-96;ValleyOffset<=96;ValleyOffset+=2){
                const auto ValleyPoint=ValleyLayout.World(ValleyCenter+double(ValleyOffset),ValleyY);
                const auto ValleySample=Run.Mesh.Query(ValleyPoint.X,ValleyPoint.Y);
                if(!ValleySample.Valid||ValleySample.NZ<=0.)return false;
                const FVector ValleyFloor(ValleyPoint.X*100.,ValleyPoint.Y*100.,ValleySample.HeightM*100.);
                FHitResult ValleyHit;
                if(!Surface->LineTraceComponent(ValleyHit,ValleyFrame.TransformPosition(ValleyFloor+FVector(0,0,200.)),ValleyFrame.TransformPosition(ValleyFloor-FVector(0,0,200.)),FCollisionQueryParams::DefaultQueryParam)||ValleyHit.GetComponent()!=Surface.Get())return false;
                const FVector ValleyActual=ValleyFrame.InverseTransformPosition(ValleyHit.ImpactPoint);
                const double ValleyError=FMath::Abs(ValleyActual.Z-ValleyFloor.Z);
                if(ValleyError>1.5)return false;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DRY_VALLEY_SECTION candidate=%d section=%u offset_m=%d xy_m=%.9f,%.9f physical_height_m=%.9f native_ground_m=%.9f water_stage_m=%.9f depth_m=%.9f wet=%d grade=%.9f contact_error_cm=%.9f actual_collision=1 release=0"),
                    int32(Spec.ContinuousDryValley),ValleySection,ValleyOffset,ValleyPoint.X,ValleyPoint.Y,ValleySample.HeightM,ValleyActual.Z*.01,ValleySample.WaterM,ValleySample.DepthM,int32(ValleySample.Wet),std::hypot(ValleySample.NX,ValleySample.NY)/ValleySample.NZ,ValleyError);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CONTINUOUS_DRY_VALLEY candidate=%d baseline_topology_intents=1 single_collision_owner=1 wet_source_retained=1 actual_sections=3 actual_samples=291 geometry_digest=%08x native_geometry=1 release=0"),int32(Spec.ContinuousDryValley),Digest);
        if(Spec.NaturalInletBanks){
            constexpr std::array<double,3> InletSections{.40,.52,.64};
            unsigned InletContacts=0;double InletMaxError=0.;
            for(unsigned InletSection=0;InletSection<InletSections.size();++InletSection){
                const double InletY=InletSections[InletSection]*ValleyLayout.E;
                const double InletCenter=WildwoodStudio::Rosewater::CenterX(ValleyLayout,InletY);
                const double InletWidth=WildwoodStudio::Rosewater::ChannelHalfWidth(ValleyLayout,InletY);
                for(const int InletSide:{-1,1})for(int InletOffset=2;InletOffset<=22;InletOffset+=2){
                    const auto InletPoint=ValleyLayout.World(InletCenter+InletSide*(InletWidth+InletOffset),InletY);
                    const auto InletSample=Run.Mesh.Query(InletPoint.X,InletPoint.Y);
                    if(!InletSample.Valid||InletSample.Wet||InletSample.Channel||InletSample.DepthM>.001||InletSample.NZ<=0.)return false;
                    const FVector InletFloor(InletPoint.X*100.,InletPoint.Y*100.,InletSample.HeightM*100.);FHitResult InletHit;
                    if(!Surface->LineTraceComponent(InletHit,ValleyFrame.TransformPosition(InletFloor+FVector(0,0,200.)),ValleyFrame.TransformPosition(InletFloor-FVector(0,0,200.)),FCollisionQueryParams::DefaultQueryParam)||InletHit.GetComponent()!=Surface.Get())return false;
                    const double InletError=FMath::Abs(ValleyFrame.InverseTransformPosition(InletHit.ImpactPoint).Z-InletFloor.Z);if(InletError>1.5)return false;
                    ++InletContacts;InletMaxError=FMath::Max(InletMaxError,InletError);
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_NATURAL_INLET_CONTACT section=%u side=%d offset_m=%d xy_m=%.9f,%.9f height_m=%.9f grade=%.9f contact_error_cm=%.9f dry=1 actual_collision=1 release=0"),InletSection,InletSide,InletOffset,InletPoint.X,InletPoint.Y,InletSample.HeightM,std::hypot(InletSample.NX,InletSample.NY)/InletSample.NZ,InletError);
                }
            }
            if(InletContacts!=66)return false;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_NATURAL_INLET_BANKS candidate=1 sections=3 contacts=%u max_contact_cm=%.9f geometry_digest=%08x single_collision_owner=1 physical_native=1 same_camera_claim=0 release=0"),InletContacts,InletMaxError,Digest);
        }
    }
    if(PhysicalGroundReliefTrial)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PHYSICAL_GROUND_RELIEF raised=%llu vertices=%llu triangles=%llu max_rise_m=%.6f rms_m=%.6f max_added_edge_grade=%.6f geometry_digest=%08x shared_collision=1 deformed_before_placement=1 water_stage_unchanged=1 release=0"),
        uint64(GroundReliefStats.Raised),uint64(MeshVertices.size()),uint64(MeshIndices.size()/3),GroundReliefStats.MaximumM,GroundReliefStats.RmsM,GroundReliefStats.AddedGrade,Digest);
    if(PhysicalMesoTrial)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PHYSICAL_MESO raised=%llu one_cm=%llu two_cm=%llu max_m=%.6f rms_m=%.6f added_edge_grade=%.6f source_relative=1 physical_shared_collision=1 fixed_world_mesh=1 role_prior_not_gpu_weight=1 geometry_digest=%08x release=0"),
        uint64(MesoStats.Raised),uint64(MesoStats.OneCm),uint64(MesoStats.TwoCm),MesoStats.Maximum,MesoStats.Rms,MesoStats.AddedGrade,Digest);
    if(ShoreMorphology){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SHORE_MORPHOLOGY segments=%u protected_faces=%u raised=%u lowered=%u max_rise_m=%.6f max_cut_m=%.6f max_added_grade=%.6f max_changed_grade=%.6f physical_reclassified=1 exact_wet_source=1 shared_collision=1 geometry_digest=%08x release=0"),ShoreMorphologyStats.ShoreSegments,ShoreMorphologyStats.ProtectedFaces,ShoreMorphologyStats.Raised,ShoreMorphologyStats.Lowered,ShoreMorphologyStats.MaxRise,ShoreMorphologyStats.MaxCut,ShoreMorphologyStats.MaxAdded,ShoreMorphologyStats.MaxGrade,Digest);}
    if(Spec.NaturalDryLandforms){
        const auto& HeadLayout=Run.Field.GetRosewaterLayout();const FTransform HeadFrame=Surface->GetComponentTransform();
        unsigned HeadContacts=0,HeadWet=0;double HeadSourceMax=0.,HeadNativeMax=0.,HeadErrorMax=0.;
        for(int Along=-4;Along<=4;++Along)for(int Across=-6;Across<=6;++Across){
            const double HeadY=.82*HeadLayout.E+Along;
            const auto HeadPoint=HeadLayout.World(WildwoodStudio::Rosewater::CenterX(HeadLayout,HeadY)+Across,HeadY);
            const auto HeadSample=Run.Mesh.Query(HeadPoint.X,HeadPoint.Y);
            if(!HeadSample.Valid||HeadSample.NZ<=0.)return false;
            if(HeadSample.Wet){++HeadWet;continue;}
            const FVector HeadFloor(HeadPoint.X*100.,HeadPoint.Y*100.,HeadSample.HeightM*100.);FHitResult HeadHit;
            if(!Surface->LineTraceComponent(HeadHit,HeadFrame.TransformPosition(HeadFloor+FVector(0,0,200.)),HeadFrame.TransformPosition(HeadFloor-FVector(0,0,200.)),FCollisionQueryParams::DefaultQueryParam)||HeadHit.GetComponent()!=Surface.Get())return false;
            const FVector HeadNormal=HeadFrame.InverseTransformVectorNoScale(HeadHit.ImpactNormal);
            if(HeadNormal.Z<=0.)return false;
            const double HeadError=FMath::Abs(HeadFrame.InverseTransformPosition(HeadHit.ImpactPoint).Z-HeadFloor.Z);
            const double HeadSourceGrade=std::hypot(HeadSample.NX,HeadSample.NY)/HeadSample.NZ,HeadNativeGrade=std::hypot(HeadNormal.X,HeadNormal.Y)/HeadNormal.Z;
            if(HeadError>1.5||HeadSourceGrade>1.5||HeadNativeGrade>1.5){UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_NATURAL_LANDFORMS_HOLD terminal_head along=%d across=%d source_grade=%.6f native_grade=%.6f contact_cm=%.6f"),Along,Across,HeadSourceGrade,HeadNativeGrade,HeadError);return false;}
            ++HeadContacts;HeadSourceMax=FMath::Max(HeadSourceMax,HeadSourceGrade);HeadNativeMax=FMath::Max(HeadNativeMax,HeadNativeGrade);HeadErrorMax=FMath::Max(HeadErrorMax,HeadError);
        }
        if(HeadContacts<90||HeadContacts+HeadWet!=117)return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_NATURAL_LANDFORMS_ACTUAL revision=9 geometry_digest=%08x shared_physical_mesh=1 native_collision=1 actual_head_contacts=%u wet_skips=%u max_source_grade=%.6f max_native_grade=%.6f max_contact_cm=%.6f new_population_identity=1 release=0"),Digest,HeadContacts,HeadWet,HeadSourceMax,HeadNativeMax,HeadErrorMax);
    }
    if(SoilMantle){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SOIL_MANTLE actual_features=%llu meadow_features=%llu raised=%llu lowered=%llu above10cm=%llu below5cm=%llu max_rise_m=%.6f max_cut_m=%.6f protected_faces=%llu actual_added_grade=%.6f actual_final_grade=%.6f same_signed_topology=1 same_shared_collision=1 water_stage_unchanged=1 soil_morphology_prior=1 actual_tree_root_mesh=0 actual_micro_flow=0 geometry_digest=%08x release=0"),uint64(ForestHummockStats.MantleFeatures),uint64(ForestHummockStats.MeadowFeatures),uint64(ForestHummockStats.Raised),uint64(ForestHummockStats.Lowered),uint64(ForestHummockStats.AboveTenCm),uint64(ForestHummockStats.BelowFiveCm),ForestHummockStats.MaxRiseM,ForestHummockStats.MaxCutM,uint64(ForestHummockStats.ProtectedFaces),ForestHummockStats.MaxAddedGrade,ArtMesoStats.MaxFinalGrade,Digest);}
    if(ArtMeso){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_MESO raised=%llu one_cm=%llu max_m=%.6f rms_m=%.6f protected_faces=%llu changed_faces=%llu limited_faces=%llu extra_face_grade=%.6f total_added_face_grade=%.6f final_face_grade=%.6f actual_shared_collision=1 inherited_hummocks=1 source_relative=1 geometry_digest=%08x release=0"),uint64(MesoStats.Raised),uint64(MesoStats.OneCm),MesoStats.Maximum,MesoStats.Rms,uint64(ArtMesoStats.ProtectedFaces),uint64(ArtMesoStats.ChangedFaces),uint64(ArtMesoStats.GradeLimitedFaces),MesoStats.AddedGrade,ArtMesoStats.MaxTotalAddedGrade,ArtMesoStats.MaxFinalGrade,Digest);
    }
    if(MeadowReliefTrial){
        if(!Run.HanamiWalk.MeadowFound||!ForestHummockStats.MeadowFeatures)return false;
        const auto& MeadowAnchor=Run.HanamiWalk.Meadow;const FTransform MeadowFrame=Surface->GetComponentTransform();
        unsigned MeadowContacts=0;double MeadowMaxContact=0.;
        for(int DY=-1;DY<=1;++DY)for(int DX=-1;DX<=1;++DX){
            const FVector2D XY(MeadowAnchor.X+DX,MeadowAnchor.Y+DY);const auto Sample=Run.Mesh.Query(XY.X,XY.Y);
            if(!Sample.Valid||Sample.Wet||Sample.Channel||Sample.DepthM>.001||Sample.NZ<=0.)return false;
            const FVector Floor(XY.X*100.,XY.Y*100.,Sample.HeightM*100.);FHitResult Hit;
            if(!Surface->LineTraceComponent(Hit,MeadowFrame.TransformPosition(Floor+FVector(0,0,200.)),MeadowFrame.TransformPosition(Floor-FVector(0,0,200.)),FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=Surface)return false;
            const double ContactError=FMath::Abs(MeadowFrame.InverseTransformPosition(Hit.ImpactPoint).Z-Floor.Z);
            if(ContactError>1.5)return false;++MeadowContacts;MeadowMaxContact=FMath::Max(MeadowMaxContact,ContactError);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_MEADOW_RELIEF_SEAT dx=%d dy=%d xy_m=%.6f,%.6f height_m=%.6f grade=%.6f contact_error_cm=%.6f dry=1 actual_collision=1 release=0"),DX,DY,XY.X,XY.Y,Sample.HeightM,std::hypot(Sample.NX,Sample.NY)/Sample.NZ,ContactError);
        }
        for(const auto* MeadowCensus:{&ForestHummockStats.MeadowGlobal,&ForestHummockStats.MeadowNamed}){
            const auto& C=*MeadowCensus;UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_MEADOW_RELIEF_CENSUS named=%d centers=%llu dry_centers=%llu physically_eligible=%llu prior_habitat=%llu prior_draw=%llu new_habitat=%llu new_draw=%llu halo_rejected=%llu admitted=%llu source_only=1 optical=0 release=0"),int32(MeadowCensus==&ForestHummockStats.MeadowNamed),uint64(C.Candidates),uint64(C.DryCenters),uint64(C.PhysicallyEligible),uint64(C.PriorHabitat),uint64(C.PriorDraw),uint64(C.NewHabitat),uint64(C.NewDraw),uint64(C.HaloRejected),uint64(C.Admitted));
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_MEADOW_RELIEF features=%llu same_signed_owner=1 source_open_soil=1 native_contacts=%u max_contact_error_cm=%.6f geometry_digest=%08x fixed_world_mesh=1 water_source_unchanged=1 release=0"),uint64(ForestHummockStats.MeadowFeatures),MeadowContacts,MeadowMaxContact,Digest);
    }
    if(ForestHummockWitness||PreviewHummocks)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FOREST_HUMMOCKS candidate=%d features=%llu raised=%llu lowered=%llu above_ten_cm=%llu below_five_cm=%llu protected_faces=%llu max_rise_m=%.6f max_cut_m=%.6f rms_m=%.6f max_added_face_grade=%.6f max_changed_face_grade=%.6f signed_volume_m3=%.6f fine_vertices=%llu mid_vertices=%llu coarse_vertices=%llu geometry_digest=%08x physical_shared_collision=1 fixed_world_mesh=1 topology_unchanged=1 actual_terrain_erosion_history=0 actual_root_cause=0 release=0"),
        int32(ForestHummockCandidate),uint64(ForestHummockStats.Features),uint64(ForestHummockStats.Raised),uint64(ForestHummockStats.Lowered),uint64(ForestHummockStats.AboveTenCm),uint64(ForestHummockStats.BelowFiveCm),uint64(ForestHummockStats.ProtectedFaces),ForestHummockStats.MaxRiseM,ForestHummockStats.MaxCutM,ForestHummockStats.RmsM,ForestHummockStats.MaxAddedGrade,ForestHummockStats.MaxChangedFaceGrade,ForestHummockStats.SignedVolumeM3,uint64(ForestHummockStats.ChangedByLargestEdge[0]),uint64(ForestHummockStats.ChangedByLargestEdge[1]),uint64(ForestHummockStats.ChangedByLargestEdge[2]),Digest);
    Soil=Surface->CreateDynamicMaterialInstance(0,ForestSoil);
    if(LitterCoatArm>=0){
        if(!Soil||MapLitterUV.Num()!=Count)return false;
        Soil->SetScalarParameterValue(TEXT("StudioLitterCoatActive"),float(LitterCoatArm));
        float Actual=-1.f;const auto* Sec=Surface->GetProcMeshSection(0);
        if(!Sec||Sec->ProcVertexBuffer.Num()!=Count||!Soil->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioLitterCoatActive")),Actual)||Actual!=float(LitterCoatArm))return false;
        int32 Exact=0,WetZero=0,DryPositive=0;
        for(int32 i=0;i<Count;++i){const auto& V=MeshVertices[i];if(Sec->ProcVertexBuffer[i].UV3.Equals(MapLitterUV[i],.00001))++Exact;
            if(V.Channel||V.WaterM>V.HeightM+.001f){if(!MapLitterUV[i].IsNearlyZero(.00001))return false;++WetZero;}
            else if(MapLitterUV[i].X>.01)++DryPositive;}
        if(Exact!=Count||WetZero<=0||DryPositive<=0)return false;
        FSHA1 CoatHash;CoatHash.Update(reinterpret_cast<const uint8*>(MapLitterUV.GetData()),MapLitterUV.Num()*sizeof(FVector2D));CoatHash.Final();uint8 CoatBytes[20];CoatHash.GetHash(CoatBytes);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LITTER_COAT arm=%d actual_scalar=%.0f uv3_exact=%d vertices=%d wet_zero=%d dry_positive=%d uv3_sha1=%s geometry_digest=%08x source=authored_litter_and_canopy_proposal same_pbr=1 geometry_unchanged=1 optical_cover=0 release=0"),LitterCoatArm,Actual,Exact,Count,WetZero,DryPositive,*BytesToHex(CoatBytes,20),Digest);
    }
    if(FarSubstrateArm>=0){
        const auto& FarUV=ContinuityArm>=0?MapFarUV:MapLitterUV;
        if(!Soil||FarUV.Num()!=Count)return false;
        Soil->SetScalarParameterValue(TEXT("StudioFarSubstrateActive"),float(FarSubstrateArm));
        float Read=-1.f;const auto* Sec=Surface->GetProcMeshSection(0);
        if(!Sec||Sec->ProcVertexBuffer.Num()!=Count||!Soil->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioFarSubstrateActive")),Read)||Read!=float(FarSubstrateArm))return false;
        int32 Exact=0,WetZero=0,MeadowPositive=0,ForestPositive=0;
        for(int32 i=0;i<Count;++i){const auto& V=MeshVertices[i];if((ContinuityArm>=0?Sec->ProcVertexBuffer[i].UV1:Sec->ProcVertexBuffer[i].UV3).Equals(FarUV[i],.00001))++Exact;
            if(V.Channel||V.WaterM>V.HeightM+.001f){if(!FarUV[i].IsNearlyZero(.00001))return false;++WetZero;}
            else{if(FarUV[i].X>.01)++MeadowPositive;if(FarUV[i].Y>.01)++ForestPositive;}}
        if(Exact!=Count||WetZero<=0||MeadowPositive<=0||ForestPositive<=0)return false;
        FSHA1 FarUVHash;FarUVHash.Update(reinterpret_cast<const uint8*>(FarUV.GetData()),FarUV.Num()*sizeof(FVector2D));FarUVHash.Final();uint8 FarUVBytes[20];FarUVHash.GetHash(FarUVBytes);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FAR_SUBSTRATE arm=%d scalar=%.0f vertices=%d actual_uv_channel=%d uv_exact=%d wet_zero=%d meadow_positive=%d forest_positive=%d uv_sha1=%s geometry_digest=%08x camera_independent=1 authored_habitat=1 physical_roots_claim=0 release=0"),FarSubstrateArm,Read,Count,ContinuityArm>=0?1:3,Exact,WetZero,MeadowPositive,ForestPositive,*BytesToHex(FarUVBytes,20),Digest);
    }
    if(SubstrateRequested){
        if(PhysDryNodes<=0)return false;
        int32 VertMeadow25=0,VertMeadow50=0,VertWood25=0,VertWood50=0;double VertMeadowSum=0.,VertWoodSum=0.;
        for(const FVector2D& V:MapFarUV){VertMeadow25+=V.X>=.25;VertMeadow50+=V.X>=.5;VertWood25+=V.Y>=.25;VertWood50+=V.Y>=.5;VertMeadowSum+=V.X;VertWoodSum+=V.Y;}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SUBSTRATE_ROLE_HIST arm=%d grid_dry=%d grid_unmapped_dry=%d grid_meadow25=%d grid_meadow50=%d grid_wood25=%d grid_wood50=%d grid_meadow_mean=%.8f grid_wood_mean=%.8f vertices=%d vertex_meadow25=%d vertex_meadow50=%d vertex_wood25=%d vertex_wood50=%d vertex_meadow_mean=%.8f vertex_wood_mean=%.8f physical_root_claim=0 pixel_cover_claim=0 same_pbr=1 geometry_unchanged=1 release=0"),SubstrateArm,PhysDryNodes,SubstrateUnmappedDry,MeadowQuarter,MeadowHalf,ForestQuarter,ForestHalf,MeadowSum/PhysDryNodes,ForestSum/PhysDryNodes,Count,VertMeadow25,VertMeadow50,VertWood25,VertWood50,VertMeadowSum/Count,VertWoodSum/Count);
    }
    const int32 AntiRepeatArm=WildwoodStudio::HanamiGroundAntiRepeatArm(FCommandLine::Get());
    if(AntiRepeatArm>=0){if(!Soil||ContinuityArm!=3||FarSubstrateArm!=1)return false;Soil->SetScalarParameterValue(TEXT("StudioAntiRepeatActive"),float(AntiRepeatArm));float RepeatRead=-1.f;if(!Soil->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioAntiRepeatActive")),RepeatRead)||RepeatRead!=float(AntiRepeatArm))return false;UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_GROUND_ANTIREPEAT arm=%d actual_scalar=%.0f roles=2 texture_bindings=24 shared_pbr_phase=1 tile_scale_unchanged=1 geometry_unchanged=1 release=0"),AntiRepeatArm,RepeatRead);}
    const int32 Repeat3mArm=WildwoodStudio::HanamiGroundAntiRepeat3mArm(FCommandLine::Get());
    if(Repeat3mArm>=0){if(!Soil||AntiRepeatArm!=1)return false;Soil->SetScalarParameterValue(TEXT("StudioAntiRepeat3mActive"),float(Repeat3mArm));float Repeat3mRead=-1.f;if(!Soil->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioAntiRepeat3mActive")),Repeat3mRead)||Repeat3mRead!=float(Repeat3mArm))return false;UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_GROUND_ANTIREPEAT3M arm=%d actual_scalar=%.0f moss_litter_tile_m=3.001 rock_tile_m=3.0 texture_bindings=24 prior_antirepeat=1 shared_pbr_phase=1 geometry_unchanged=1 release=0"),Repeat3mArm,Repeat3mRead);}
    const int32 RockMossFinishArm=WildwoodStudio::HanamiRockMossFinishArm(FCommandLine::Get());
    if(RockMossFinishArm>=0){if(!Soil||Repeat3mArm!=1)return false;Soil->SetScalarParameterValue(TEXT("StudioRockMossFinishActive"),float(RockMossFinishArm));float MossFinishRead=-1.f;if(!Soil->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioRockMossFinishActive")),MossFinishRead)||MossFinishRead!=float(RockMossFinishArm))return false;UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ROCK_MOSS_FINISH arm=%d actual_scalar=%.0f moss001_tile_m=.45 rock_tile_m=3.0 texture_bindings=24 prior_antirepeat3m=1 wet_gate=1 actual_habitat_prior=1 geometry_unchanged=1 optical_cover_claim=0 release=0"),RockMossFinishArm,MossFinishRead);}
    if(WildwoodStudio::HanamiPreview02ArtOverhaul()){
        if(!Soil||ContinuityArm!=3||RockMossFinishArm!=1||FarSubstrateArm!=1)return false;
        Soil->SetScalarParameterValue(TEXT("StudioArtForestFloorActive"),1.f);float Read=-1.f;
        if(!Soil->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioArtForestFloorActive")),Read)||Read!=1.f)return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_FOREST_FLOOR scalar=%.0f authentic_leaf_role=leaves_forest_ground source_tile_m=1.26 actual_height_blend=1 authentic_normal_roughness_ao=1 texture_bindings=24 physical_dry_habitat=1 no_global_tint=1 no_fake_geometry=1 release=0"),Read);
    }
    if(ArtOpenSubstrate){
        if(!Soil||FarSubstrateArm!=1||ContinuityArm!=3)return false;
        Soil->SetScalarParameterValue(TEXT("StudioArtOpenSubstrateActive"),1.f);float OpenRead=-1.f;
        if(!Soil->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioArtOpenSubstrateActive")),OpenRead)||OpenRead!=1.f)return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_OPEN_SUBSTRATE scalar=%.0f source=Grass001 tile_cm=140 mapped_dry_soil_role=1 original_pbr_normal_rough_ao=1 hard_rock_wet_shade_protected=1 geometry_unchanged=1 physical_roots_claim=0 optical_pending=1 release=0"),OpenRead);
    }
    if(WildwoodStudio::HanamiArtOpenSubstrateNative::LivingRequested()){
        if(!Soil||!ArtOpenSubstrate||!CoherentOpen||ContinuityArm!=3||FarSubstrateArm!=1)return false;
        Soil->SetScalarParameterValue(TEXT("StudioLivingSurfaceRolesActive"),1.f);float LivingRead=-1.f;
        if(!Soil->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioLivingSurfaceRolesActive")),LivingRead)||LivingRead!=1.f)return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LIVING_SURFACE_ROLES scalar=%.0f existing_meadow=Grass001 existing_moss=Moss001 physical_habitat_uv=1 weights_normalized=1 native_optical_pending=1 no_global_tint=1 geometry_unchanged=1 release=0"),LivingRead);
    }
    if(ContinuityArm>=0)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_GROUND_CONTINUITY arm=%d coat=%d far=%d coat_uv=3 far_uv=1 same_geometry=1 physical_roots_claim=0 release=0"),ContinuityArm,LitterCoatArm,FarSubstrateArm);
    if(MappedPigmentArm>=0){
        if(!Soil||MapPigmentUV.Num()!=Count||PigmentDryNodes<=0||PigmentPositiveVertices<=0)return false;
        Soil->SetScalarParameterValue(TEXT("StudioMappedPigmentActive"),float(MappedPigmentArm));
        const int32 MeadowSurfaceArm=WildwoodStudio::HanamiMeadowSurfaceArm(FCommandLine::Get());
        if(MeadowSurfaceArm>=0){
            Soil->SetScalarParameterValue(TEXT("StudioMeadowSurfaceActive"),float(MeadowSurfaceArm));float MeadowRead=-1.f;
            if(!Soil->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioMeadowSurfaceActive")),MeadowRead)||MeadowRead!=float(MeadowSurfaceArm))return false;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_MEADOW_SURFACE arm=%d actual_scalar=%.0f source=Grass001 tile_cm=140 geometry_unchanged=1 rooted_grass_claim=0 release=0"),MeadowSurfaceArm,MeadowRead);
        }
        float Read=-1.f;const auto* Section=Surface->GetProcMeshSection(0);
        if(!Section||Section->ProcVertexBuffer.Num()!=Count||!Soil->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioMappedPigmentActive")),Read)||Read!=float(MappedPigmentArm))return false;
        int32 ExactUV=0;
        for(int32 Index=0;Index<Count;++Index)if(Section->ProcVertexBuffer[Index].UV2.Equals(MapPigmentUV[Index],.00001))++ExactUV;
        if(ExactUV!=Count)return false;
        FSHA1 PigmentHash;PigmentHash.Update(reinterpret_cast<const uint8*>(MapPigmentUV.GetData()),MapPigmentUV.Num()*sizeof(FVector2D));PigmentHash.Final();uint8 PigmentBytes[20];PigmentHash.GetHash(PigmentBytes);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_MAPPED_PIGMENT arm=%d actual_scalar=%.0f map_grid=%d valid_dry_nodes=%d vertex_uv2_exact=%d vertices=%d positive_vertex=%d uv2_sha1=%s source=authored_ecology geometry_digest=%08x geometry_unchanged=1 source_pbr_unchanged=1 weather_changed=0 release=0"),MappedPigmentArm,Read,PigmentGrid*PigmentGrid,PigmentDryNodes,ExactUV,Count,PigmentPositiveVertices,*BytesToHex(PigmentBytes,20),Digest);
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    int32 SlopeMode=-1;
    if(FParse::Value(FCommandLine::Get(),TEXT("StudioSlopeDiagnosticMode="),SlopeMode)){
        if(!Soil||SlopeMode<0||SlopeMode>12)return false;
        Soil->SetScalarParameterValue(TEXT("StudioSlopeDiagnosticMode"),float(SlopeMode));
        float ActualSlopeMode=-1.;
        if(!Soil->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StudioSlopeDiagnosticMode")),ActualSlopeMode)||ActualSlopeMode!=float(SlopeMode))return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SLOPE_DIAGNOSTIC_ACTUAL mode=%d actual_scalar=%.0f material=%s world_origin_cm=%.3f,%.3f,%.3f geometry=unchanged readback_only=1"),SlopeMode,ActualSlopeMode,*Soil->GetMaterial()->GetPathName(),GetActorLocation().X,GetActorLocation().Y,GetActorLocation().Z);
    }
#endif

    const double CollisionFinished=FPlatformTime::Seconds();

    // Exact shared hydraulic mesh, clipped at native terrain depth zero.
    // Shared vertices remove faceted lighting without flattening real grade.
    const auto HydraulicMesh=WildwoodStudio::BuildWaterMesh(Run.Mesh,true);
    if(DryValleyWitness){
        FSHA1 ValleyWaterHash;
        const auto AddValleyWater=[&](const auto& Value){ValleyWaterHash.Update(reinterpret_cast<const uint8*>(&Value),sizeof(Value));};
        for(const auto& WV:HydraulicMesh.Vertices){AddValleyWater(WV.X);AddValleyWater(WV.Y);AddValleyWater(WV.Z);AddValleyWater(WV.Depth);AddValleyWater(WV.NX);AddValleyWater(WV.NY);AddValleyWater(WV.NZ);}
        for(const auto VIndex:HydraulicMesh.Indices)AddValleyWater(VIndex);
        for(const auto VFace:HydraulicMesh.SourceFaces)AddValleyWater(VFace);
        ValleyWaterHash.Final();uint8 ValleyWaterBytes[20];ValleyWaterHash.GetHash(ValleyWaterBytes);
        const FString ValleyWaterIdentity=BytesToHex(ValleyWaterBytes,20);
        if(Spec.NaturalInletBanks){
            if(ValleyWaterIdentity!=TEXT("883973368DF7A46EC57C16D1F9A4AC8F87D69941")||HydraulicMesh.Vertices.size()!=38028||HydraulicMesh.Faces!=66511)return false;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_NATURAL_INLET_WATER source_sha1=%s source_vertices=%llu source_faces=%u exact_previous_wet_source=1 release=0"),*ValleyWaterIdentity,uint64(HydraulicMesh.Vertices.size()),HydraulicMesh.Faces);
        }
        if(MappedWaterDryOwner){
            if(ValleyWaterIdentity!=TEXT("883973368DF7A46EC57C16D1F9A4AC8F87D69941")||HydraulicMesh.Vertices.size()!=38028||HydraulicMesh.Faces!=66511){UE_LOG(LogTemp,Error,TEXT("STUDIO_MAPPED_WAVE_DRY_OWNER_HOLD water_sha1=%s"),*ValleyWaterIdentity);return false;}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_DRY_OWNER geometry=%08x source_sha1=%s source_vertices=%llu source_faces=%u continuous_candidate=1 full_group=0 actual_owner=1 release=0"),Digest,*ValleyWaterIdentity,uint64(HydraulicMesh.Vertices.size()),HydraulicMesh.Faces);
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DRY_VALLEY_WATER candidate=%d source_sha1=%s source_vertices=%llu source_faces=%u local_stage_geometry=1 flow_solved=0 release=0"),int32(Spec.ContinuousDryValley),*BytesToHex(ValleyWaterBytes,20),uint64(HydraulicMesh.Vertices.size()),HydraulicMesh.Faces);
    }
    const auto HydraulicRoles=WildwoodStudio::SeparateRapids(Run.Field,Run.Mesh,HydraulicMesh);
    int32 HydraulicSubmittedVertices=0,HydraulicSubmittedFaces=0;
    if(!WildwoodStudio::BindHydraulicSections(*Sea,HydraulicMesh,HydraulicRoles,HydraulicSubmittedVertices,HydraulicSubmittedFaces))return false;
    Sea->SetMaterial(0,StudioWaterMaterial);StreamWater=Sea->CreateDynamicMaterialInstance(0,StudioWaterMaterial);
    if(!StreamWater)return false;
    if(ArtWater&&!WildwoodStudio::HanamiArtWater::Read(*StreamWater,true,TEXT("Bind"),false))return false;
    for(int32 HydraulicRoleIndex=1;HydraulicRoleIndex<WildwoodStudio::HydraulicSectionCount;++HydraulicRoleIndex)Sea->SetMaterial(HydraulicRoleIndex,StreamWater);
    // No coastal tidal or runoff WPO on this shared physical inland surface.
    StreamWater->SetScalarParameterValue(TEXT("Runoff"),0.f);
    StreamWater->SetScalarParameterValue(TEXT("SwellGain"),0.f);
    StreamWater->SetScalarParameterValue(TEXT("SwashReach"),0.f);
    StreamWater->SetVectorParameterValue(TEXT("RiverJet"),FLinearColor(0.f,0.f,0.f,0.f));
    if(ClearFilmArm!=WildwoodStudio::WaterClearFilm::Arm::Ordinary&&!WildwoodStudio::WaterClearFilm::Read(*Sea,ClearFilmArm,TEXT("Bind"),true))return false;
    if(WaterOpticsTrial){
        const double LocalTime=GetWorld()->GetTimeSeconds();const auto* ClockState=GetWorld()->GetGameState();
        const double ServerTime=ClockState?ClockState->GetServerWorldTimeSeconds():LocalTime;
        const auto InitialWind=WindAt(ServerTime);
        const FLinearColor WindVector(InitialWind.X,InitialWind.Y,0.f);
        const float InitialOffset=float(ServerTime-LocalTime);
        StreamWater->SetVectorParameterValue(TEXT("WindVelocity"),WindVector);
        StreamWater->SetScalarParameterValue(TEXT("TimeOffset"),InitialOffset);
        FLinearColor ReadWind;float ReadOffset=0.f;
        if(!StreamWater->GetVectorParameterValue(FHashedMaterialParameterInfo(FName(TEXT("WindVelocity"))),ReadWind)||
           !StreamWater->GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("TimeOffset"))),ReadOffset)||
           ReadWind!=WindVector||ReadOffset!=InitialOffset)return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_WATER_OPTICS_BIND material=%s abi=neutral_rg_depth_b_a0 wind_mps=%.5f,%.5f time_offset=%.5f water_model=single_layer flow_solved=0"),*StudioWaterMaterial->GetPathName(),ReadWind.R,ReadWind.G,ReadOffset);
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(Run.LocalAirTrial&&!Run.LocalAirTexture.Begin(*StreamWater))return false;
    if(WildwoodStudio::HanamiArtWater::LocalWaterRequested()){
        const auto& Wet=Run.HanamiWalk.WetReach;
        const auto Actual=Run.Mesh.Query(Wet.X,Wet.Y);
        if(!Actual.Valid||!Actual.Wet||Actual.Channel||Actual.DepthM<=.025)return false;
        const auto WorldCenter=Surface->GetComponentTransform().TransformPosition(FVector(Wet.X*100.,Wet.Y*100.,Actual.WaterM*100.))*.01;
        if(WorldCenter.ContainsNaN())return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_LOCAL_WATER_BEGIN xy_m=%.6f,%.6f world_xy_m=%.6f,%.6f expected_grid_origin_m=%.6f,%.6f actual_depth_m=%.6f actual_water_stage_m=%.6f fixed_wet_patch=1 side=9 spacing_m=8 shared_air=1 action_atlas=0 no_camera_anchor=1 release=0"),Wet.X,Wet.Y,WorldCenter.X,WorldCenter.Y,8.*std::floor(WorldCenter.X/8.)-32.,8.*std::floor(WorldCenter.Y/8.)-32.,Actual.DepthM,Actual.WaterM);
    }
#endif
    unsigned LoweredNodes=0,ChannelNodes=0,LoweredPondNodes=0;double MaximumDrop=0.,MaximumPondDrop=0.;
    TSet<uint64> PondBasins;
    for(const auto& N:Run.Field.Nodes()){
        if(N.Channel){++ChannelNodes;const double Drop=N.WaterSurfaceM-N.MeshWaterStageM;if(Drop>1.e-9)++LoweredNodes;MaximumDrop=FMath::Max(MaximumDrop,Drop);}
        if(N.PondBasin!=WildwoodStudio::NoReceiver){PondBasins.Add(uint64(N.PondBasin));const double Drop=N.FilledHeightM-N.MeshPondStageM;if(Drop>1.e-9)++LoweredPondNodes;MaximumPondDrop=FMath::Max(MaximumPondDrop,Drop);}
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_STAGE revision=1 design_channel_nodes=%u bankfull_lowered=%u max_drop_m=%.4f new_terrain_digest=%08x"),ChannelNodes,LoweredNodes,MaximumDrop,Digest);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_PONDS basins=%d lowered_nodes=%u max_drop_m=%.4f connected_spill=1"),PondBasins.Num(),LoweredPondNodes,MaximumPondDrop);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_MESH vertices=%d source_unique_vertices=%d faces=%d wet_area_m2=%.3f steep_area_m2=%.3f max_grade=%.6f material=%s inland_uv=1 flow_solved=0"),HydraulicSubmittedVertices,int32(HydraulicMesh.Vertices.size()),HydraulicSubmittedFaces,HydraulicMesh.AreaM2,HydraulicMesh.SteepAreaM2,HydraulicMesh.MaximumGrade,*StudioWaterMaterial->GetPathName());
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_RAPIDS ordinary_faces=%d rapid_faces=%u shallow_edge_faces=%u rapid_area_m2=%.6f shallow_area_m2=%.6f unsupported_faces=%u unsupported_steep_m2=%.6f design_width_m=%.6f actual_width_m=%.6f edge_overshoot_m=%.6f max_cross=%.6f max_grade=%.6f flow_solved=0"),
        int32(HydraulicRoles.OrdinaryIndices.size()/3),HydraulicRoles.RapidFaceCount,HydraulicRoles.RapidEdgeFaceCount,HydraulicRoles.RapidAreaM2,HydraulicRoles.RapidEdgeAreaM2,
        HydraulicRoles.UnsupportedFaceCount,HydraulicRoles.UnsupportedSteepAreaM2,HydraulicRoles.MaxRapidWidthM,HydraulicRoles.MaxRapidActualWidthM,HydraulicRoles.MaxRapidEdgeOvershootM,HydraulicRoles.MaxRapidCrossGrade,HydraulicRoles.MaxRapidGrade);
    const FIntPoint Key=TileAt(Run.SpawnM);
    if(Surface){FString DenseArm;const bool DenseRequested=WildwoodStudio::HanamiPreview02Has(WildwoodStudio::HanamiPreview02::DenseDryLitter)||FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiDenseLitter="),DenseArm);const bool GroundLifeReady=Run.GroundLife.Begin(*this,SprayMaterial,*Surface);if((WildwoodStudio::HanamiPreview02Scope()||Run.GroundLife.Duff||Run.GroundLife.HanamiPetals.Requested||DenseRequested)&&!GroundLifeReady)return false;}
    if(WildwoodStudio::HanamiPreview02PetalDepositUndercoat()){if(!Soil||!Run.GroundLife.HanamiPetals.BeginUndercoat(*Soil,true))return false;UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_DEPOSIT_OWNER registered=1 same_ground_contact_owner=1 native_accepted_seats_only=1 actual_stock_unchanged=1 release=0"));}
    if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPetalAggregateSurface"))){const auto& W=Run.HanamiWalk;
        if(!Surface||!Run.GroundLife.HanamiPetals.BeginAggregate(Run.Mesh,Run.SpawnM,Run.SpawnYaw,{W.Approach.X,W.Approach.Y},{W.Grove.X,W.Grove.Y},{W.Bank.X,W.Bank.Y})){UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_PETAL_AGGREGATE_HOLD native_private_material_or_lattice=0"));return false;}}
    if(!Run.PhotoRelief.Begin(*this,*ForestSoil)||!Run.WholeFloor.Begin(*this,*ForestSoil))return false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(WildwoodStudio::HanamiPreview02Scope()||WildwoodStudio::HanamiOpenMeadowWalkScope()){
        // Freeze the same exact physical cherry-margin route before any
        // additive field tiles are admitted, and cache it for the HUD.
        Run.PreplanningOpenMeadow=true;TArray<FStudioMixedWalkRoute> Preplanned;
        const bool Found=StudioMixedWalkPlans(Preplanned);Run.PreplanningOpenMeadow=false;
        if(!Found||Preplanned.Num()!=1||Preplanned[0].Points.Num()!=5)return false;
        Run.OpenMeadowRoute=Preplanned[0].Points;Run.OpenMeadowLength=Preplanned[0].Length;
        if(WildwoodStudio::HanamiPreview02Scope()){
            const auto Forest=Run.HanamiWalk.Approach;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_FROZEN_ANCHORS field_m=%.9f,%.9f forest_m=%.9f,%.9f prior_field_m=35.268229,100.049948 prior_forest_m=6.059606,-106.426886 same_preview_physical_owner=1 source_only=1 release=0"),Run.OpenMeadowRoute[2].X,Run.OpenMeadowRoute[2].Y,Forest.X,Forest.Y);
        }
        if(Run.Crowns.HanamiBroadField){
            Run.Crowns.HanamiBroadFieldX=Run.OpenMeadowRoute[2].X;Run.Crowns.HanamiBroadFieldY=Run.OpenMeadowRoute[2].Y;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BROAD_FIELD_SCOPE anchor_m=%.6f,%.6f signed_tile_radius=1 max_tiles=9 per_tile_roots=640 near_source_tri_cap=1600000 tall_source_tri_cap=90000 native_scale=1 optical_cover=0 release=0"),Run.Crowns.HanamiBroadFieldX,Run.Crowns.HanamiBroadFieldY);
        }
    }
#endif
    if(!PrepareHorizonBudget(Run))return false;
    // Private unattended exact signed-world preparation, one immutable worker.
    // No attendee/ordinary path pays this cost and no tile re-plans the survey.
    if(WildwoodStudio::HanamiCGapRequested()){
        if(!WildwoodStudio::HanamiBCScope()||!Run.Crowns.YoshinoBC||!Run.Biome.Active())return false;
        Run.Crowns.YoshinoCGapStock=true;
        const double StartC=FPlatformTime::Seconds();
        auto Future=Async(EAsyncExecution::ThreadPool,[State=&Run](){
            const auto Sample=[&](double X,double Y){return PopulationSite(*State,X,Y);};
            const auto Clear=[&](const WildwoodStudio::ForestArt::Placement& P){return ClearStudioArt(*State,P);};
            return WildwoodStudio::YoshinoCGap::PrepareStock(State->PopulationSeed,Sample,Clear,State->Crowns);
        });
        Run.CGapStock=Future.Get();unsigned Accepted=0;
        for(const auto& Pair:Run.CGapStock.ByTile)Accepted+=unsigned(Pair.second.size());
        const auto& G=Run.CGapStock.Counts;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CGAP_STOCK valid=%d canonical_a=%u canonical_b=%u canonical_c=%u sampled=%u habitat=%u seat=%u canopy=%u ground=%u farclear=%u nearclear=%u candidate=%u budget_rejected=%u accepted=%u preparation_ms=%.3f new_stock=1 canonical_replaced=0 world_pending=1"),int32(Run.CGapStock.Valid),Run.CGapStock.CanonicalA,Run.CGapStock.CanonicalB,Run.CGapStock.CanonicalC,G.Sampled,G.Habitat,G.Seat,G.CanopyLight,G.GroundLight,G.FarClear,G.NearClear,G.Accepted,Run.CGapStock.BudgetRejected,Accepted,1000.*(FPlatformTime::Seconds()-StartC));
        if(!Run.CGapStock.Valid||Accepted==0)return false;
        // Exact immutable planned roster, not native instance evidence. The
        // later per-tile registration and BC source/capsule witness must match.
        for(const auto& Pair:Run.CGapStock.ByTile)for(const auto& Row:Pair.second){
            const auto& P=Row.Item;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CGAP_CANDIDATE tile=%d,%d id=%016llx xy_m=%.9f,%.9f canopy=%.9f ground=%.9f native_scale=1 new_stock=1 canonical_replaced=0 actual_registered=0"),Pair.first.first,Pair.first.second,static_cast<unsigned long long>(P.Id),P.X,P.Y,Row.CanopyLight,Row.GroundLight);
        }
        Run.CGapActive=true;
    }
    const double ArtStarted=FPlatformTime::Seconds();
    // Native assets in the arrival's nearest tiles must all be admitted. No
    // old procedural tree appears if the private palette failed.
    for(int32 DY=-1;DY<=1;++DY)for(int32 DX=-1;DX<=1;++DX)
        if(!BuildArt(*this,*Surface,Run,Key+FIntPoint(DX,DY),true)||!BuildArt(*this,*Surface,Run,Key+FIntPoint(DX,DY),false))return false;
    if(!Run.CC0Textures.Begin(Run.Crowns.CC0Production))return false;
    const auto TrialSample=[&](double X,double Y){return ArtSite(Run,X,Y);};
    if(!Run.CC0Trial.Begin(*this,*Surface,Run.SpawnM,Run.SpawnYaw,TrialSample,Run.NearTiles))return false;
    // The real synchronous spawn 3x3 collision/visual bootstrap and source
    // admission above remain mandatory. Only an exact typed disposable
    // observation may parallelize the remaining curtain halo planning.
    Run.ColdPlanning=WildwoodStudio::HanamiPreview02Scope()&&FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ColdPlanning"));
    Ready=true;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_WORLD_TIMING prepare_ms=%.3f physical_mesh_cook_register_ms=%.3f initial_art_ms=%.3f total_ms=%.3f"),1000.*(CollisionStarted-EntryStarted),1000.*(CollisionFinished-CollisionStarted),1000.*(FPlatformTime::Seconds()-ArtStarted),1000.*(FPlatformTime::Seconds()-EntryStarted));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_WORLD ready=1 version=2 seed=%016llx digest=%08x mesh_vertices=%d triangles=%d water_triangles=%d arrival_m=%.1f,%.1f exact_scan=1"),
        Spec.Seed,Digest,Pos.Num(),Triangles.Num()/3,HydraulicSubmittedFaces,Run.SpawnM.X,Run.SpawnM.Y);
    return true;
}
bool AIsland::StudioGround(const FVector& WorldPosition,double& Height,FCoastalWater* Contact,FVector* Normal) const
{
    if(!StudioRun||!Ready)return false;
    const FVector Local=GetActorTransform().InverseTransformPosition(WorldPosition);
    FStudioPlane P;if(!Query(*StudioRun,Local.X*.01,Local.Y*.01,P))return false;
    Height=P.H*100.;if(Normal)*Normal=P.Normal;
    if(Contact&&P.W>P.H+.025){
        Contact->Valid=true;Contact->IsCreek=true;Contact->MeanDepth=(P.W-P.H)*100.;
        Contact->SurfaceZ=GetActorTransform().TransformPosition(FVector(Local.X,Local.Y,P.W*100.)).Z;
        Contact->HasSwell=false;
        // Actual rivulet transport remains a future authority; never invent a
        // current velocity from a decorative water shader.
    }
    return true;
}
float AIsland::StudioElevation(FVector2D M) const
{
    FStudioPlane P;return StudioRun&&Query(*StudioRun,M.X,M.Y,P)?float(P.H):-24.f;
}
bool AIsland::StudioGroundTextureReadback(const FString& Stage,bool Log) const
{
    if(!StudioWorld||!Surface||!StudioRun)return false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(Stage==TEXT("HanamiBankOpticalPostMeasure")){
        using namespace WildwoodStudio;using namespace WildwoodStudio::ForestArt;
        constexpr uint64 TargetId=UINT64_C(15680316710231158667);
        const auto Hold=[&](const TCHAR* Reason){UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_BANK_OPTICAL_HOLD id=%016llx cause=%s branch_material_id=0 release=0"),TargetId,Reason);return false;};
        const auto& Run=*StudioRun;
        if(!Log||!HanamiPreview02ArtSurfaceRiparianScope()||!Run.Crowns.HanamiRiparianNomination||
           !FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiRiparianNomination"))||
           HanamiPreview02GroupPhase()!=HanamiPreview02::GroupPhase::Done||!Sea||!Sea->IsRegistered()||
           !Surface->IsRegistered()||Digest!=0xa529a4f1u||Run.Mesh.Vertices().size()!=834603||Run.Mesh.Indices().size()!=5001468||
           Run.PopulationSeed!=UINT64_C(0x732c0925086de310)||
           Mix(Key(0,-11,Run.PopulationSeed,UINT64_C(0x524950415249414e)))!=TargetId)return Hold(TEXT("exact_a529_post_measure_authority"));
        if(Sea->GetNumSections()!=3)return Hold(TEXT("actual_hydraulic_sections"));
        int64 WaterIndices=0;
        for(int32 I=0;I<3;++I){const auto* S=Sea->GetProcMeshSection(I);if(!S||S->bEnableCollision||!S->bSectionVisible)return Hold(TEXT("actual_hydraulic_section_invalid"));WaterIndices+=S->ProcIndexBuffer.Num();}
        if(WaterIndices!=66511*3)return Hold(TEXT("exact_hydraulic_triangle_count"));
        const FVector2D Coarse(3.,-84.);const auto* Entry=Run.CanopyTiles.Find(TileAt(Coarse));
        if(!Entry||!Entry->IsValid())return Hold(TEXT("exact_target_tile_not_resident"));
        const auto& Tile=**Entry;const FSeatedItem* Selected=nullptr;
        for(const auto& Item:Tile.SeatedItems)if(Item.Id==TargetId){if(Selected)return Hold(TEXT("duplicate_target_id"));Selected=&Item;}
        if(!Selected||Selected->Kind!=Role::Aspen||Selected->Variant!=0)return Hold(TEXT("exact_target_not_registered"));
        auto* Batch=Cast<UInstancedSkinnedMeshComponent>(Selected->Component.Get());
        auto* Mesh=Batch?Cast<USkeletalMesh>(Batch->GetSkinnedAsset()):nullptr;
        if(!Batch||!Mesh||!Batch->IsRegistered()||!Selected->SkinId.IsValid())return Hold(TEXT("actual_target_component"));
        const auto ActorPose=GetActorTransform();
        if(!ActorPose.GetScale3D().Equals(FVector(1.),.0001)||!ActorPose.GetRotation().GetUpVector().Equals(FVector::UpVector,.0001))return Hold(TEXT("orthographic_world_alignment"));
        // The unchanged signed-cell identity may now have a refined native
        // seat within +/- .75m. Recover only the recorded actual heel and
        // prove it remains on the exact quarter-metre nomination lattice.
        const FVector RegisteredLocal=ActorPose.InverseTransformPosition(Selected->InitialHeelWorld)*.01;
        const FVector2D Local(FMath::RoundToDouble(RegisteredLocal.X*4.)*.25,FMath::RoundToDouble(RegisteredLocal.Y*4.)*.25);
        if(RegisteredLocal.ContainsNaN()||FMath::Abs(Local.X-Coarse.X)>.75||FMath::Abs(Local.Y-Coarse.Y)>.75||
           FVector2D::Distance(Local,FVector2D(RegisteredLocal.X,RegisteredLocal.Y))>.01||
           FMath::FloorToInt(Local.X/8.)!=0||FMath::FloorToInt(Local.Y/8.)!=-11||TileAt(Local)!=TileAt(Coarse))
           return Hold(TEXT("actual_refined_seat_identity"));
        const auto Sample=[&](double X,double Y){return PopulationSite(Run,X,Y);};
        const auto H=Sample(Local.X,Local.Y);const auto* D=Run.Crowns.Scan(Role::Aspen,0);
        if(!D)return Hold(TEXT("exact_native_source_dimensions"));
        const auto Bank=HanamiBankTreeSeats::Admit(Local.X,Local.Y,H,HanamiBankTreeSeats::Species::Aspen,.60,1.,D->WidthM,D->DepthM,D->HeightM,Sample);
        if(!Bank.Valid||!FMath::IsNearlyEqual(Bank.RootRadiusM,.70,1.e-6))return Hold(TEXT("exact_dry_bank_support"));
        const FVector WorldProbe=ActorPose.TransformPosition(FVector(Local.X*100.,Local.Y*100.,H.HeightM*100.));
        FSeatProof Native;
        if(!ReadNearestSeat(Tile,*Surface,WorldProbe,Role::Aspen,Native,20.)||Native.Id!=TargetId||!Native.Seated||!Native.SurfaceReadback||Native.MeshQueryCollision||
           FVector::Dist2D(Native.TerrainWorld,WorldProbe)>2.)return Hold(TEXT("actual_target_heel_readback"));
        auto* Trunk=Selected->PhysicalCollider.Get();
        if(!Trunk||!Trunk->IsRegistered()||Trunk->GetOwner()!=this||!Trunk->IsQueryCollisionEnabled()||Trunk->CanEverAffectNavigation())return Hold(TEXT("actual_target_trunk_identity"));
        FCollisionQueryParams ContactParams(SCENE_QUERY_STAT(StudioBankOpticalRoot),true);
        ContactParams.AddIgnoredComponent(Trunk); // ignore ONLY this already qualified native trunk, never terrain owner
        RiverSuccession::ShoreContactReadback RootContact;FHitResult RootHit;
        if(!RiverSuccession::ExactShoreTerrainContact(*Surface,Native.ActualHeelWorld+FVector(0,0,100.),Native.ActualHeelWorld-FVector(0,0,100.),ContactParams,RootHit,RootContact)||
           FMath::Abs(Native.ActualHeelWorld.Z-RootHit.ImpactPoint.Z+Native.BurialCm)>1.||
           FVector::Dist(RootHit.ImpactPoint,Native.TerrainWorld)>1.5)return Hold(TEXT("actual_target_dual_root_contact"));
        FTransform Current;
        if(!Batch->GetInstanceTransform(Selected->SkinId,Current,true)||!Current.GetScale3D().Equals(FVector(1.),.0001))return Hold(TEXT("native_scale_actual_pose"));
        // Show-only is component-level; conservatively exclude each other
        // registered instance's projected expanded native source bounds.
        const FBox SourceBounds=Mesh->GetBounds().GetBox();if(!SourceBounds.IsValid)return Hold(TEXT("actual_source_bounds"));
        const FBox TargetBounds=SourceBounds.TransformBy(Current).ExpandBy(100.);
        TArray<FBox> OtherBounds;int32 ActualBatch=0;
        for(const auto& Item:Tile.SeatedItems)if(Item.Component.Get()==Batch){
            ++ActualBatch;if(Item.Id==TargetId)continue;
            FTransform Pose;if(!Item.SkinId.IsValid()||!Batch->GetInstanceTransform(Item.SkinId,Pose,true))return Hold(TEXT("other_batch_instance_unverified"));
            OtherBounds.Add(SourceBounds.TransformBy(Pose).ExpandBy(100.));
        }
        if(ActualBatch!=Batch->GetInstanceCount())return Hold(TEXT("actual_batch_roster_ambiguous"));
        const auto Pixel=[&](const FVector& World){
            const FVector L=ActorPose.InverseTransformPosition(World);const auto P=PhysicalSite(Run,L.X*.01,L.Y*.01);
            if(!P.Valid)return BankOpticalNative::FPhysicalPixel{};
            const double GZ=ActorPose.TransformPosition(FVector(L.X,L.Y,P.HeightM*100.)).Z;
            const double WZ=ActorPose.TransformPosition(FVector(L.X,L.Y,P.WaterSurfaceM*100.)).Z;
            return BankOpticalNative::FPhysicalPixel{true,P.Wet&&P.WaterDepthM>.025,GZ,WZ,P.RockPotential};
        };
        return BankOpticalNative::Measure(*const_cast<AIsland*>(this),*Batch,*Surface,*Sea,TargetId,Native.TerrainWorld,Bank.RootRadiusM,TargetBounds,OtherBounds,Pixel);
    }
    if(Stage==TEXT("WaterGustSeriesBegin")||Stage==TEXT("WaterGustSeriesEnd")){
        if(!Log||(!WildwoodStudio::MappedWaveNative::Scope(GetWorld(),HasAuthority())&&!FParse::Param(FCommandLine::Get(),TEXT("StudioWaterGustSeries")))||!StudioRun->LocalAirTrial||!StreamWater)return false;
        const auto* Clock=GetWorld()->GetGameState();
        const double ServerNow=Clock?Clock->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
        return Stage==TEXT("WaterGustSeriesBegin")?StudioRun->LocalAirTexture.BeginStationSeries(ServerNow):StudioRun->LocalAirTexture.EndStationSeries(ServerNow);
    }
#endif
    bool ReadyGround=WildwoodStudio::GroundTextureReadback(Surface->GetMaterial(0),Stage,Log);
    if(Stage.StartsWith(TEXT("HanamiStation"))&&StudioRun->GroundLife.HanamiPetals.Requested){
        const auto* PC=GetWorld()->GetFirstPlayerController();const auto* Pawn=PC?PC->GetPawn().Get():nullptr;
        if(!Pawn||StudioRun->GroundLife.HanamiPetals.Failed)return false;
        const FVector Local=Surface->GetComponentTransform().InverseTransformPosition(Pawn->GetActorLocation())*.01;
        ReadyGround&=StudioRun->GroundLife.HanamiPetals.ReadyAt(TileAt(FVector2D(Local.X,Local.Y)));
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("StudioGroundWetFilmWitness"))){
        const bool bWetFilmTrial=FParse::Param(FCommandLine::Get(),TEXT("StudioGroundWetFilmTrial"));
        const auto* WeatherClock=GetWorld()->GetGameState();
        const double WeatherTime=WeatherClock?WeatherClock->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
        const float OwnerFilm=GroundWetness(WeatherTime);float ReadFilm=-1.f;
        const FString BasePath=Soil&&Soil->GetMaterial()?Soil->GetMaterial()->GetPathName():FString();
        const bool HasFilm=Soil&&Soil->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("GroundWetness")),ReadFilm);
        const bool FilmReady=Soil&&Surface->GetMaterial(0)==Soil&&LastWetness>=0.f&&FMath::IsNearlyEqual(LastWetness,OwnerFilm,.002f)&&
            BasePath==(bWetFilmTrial?TEXT("/Game/Foundry/StudioTerrain/WetFilm/M_WildwoodStudioGroundWetFilm.M_WildwoodStudioGroundWetFilm"):TEXT("/Game/Foundry/StudioTerrain/M_WildwoodStudioGround.M_WildwoodStudioGround"))&&
            (!bWetFilmTrial||(HasFilm&&FMath::IsNearlyEqual(ReadFilm,LastWetness,.0001f)));
        if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_WET_FILM stage=%s trial=%d ready=%d has_scalar=%d scalar=%.6f owner=%.6f written=%.6f rain=%.6f base=%s"),*Stage,int32(bWetFilmTrial),int32(FilmReady),int32(HasFilm),ReadFilm,OwnerFilm,LastWetness,RainStrength(WeatherTime),*BasePath);
        ReadyGround=ReadyGround&&FilmReady;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("StudioDuffHabitatOpticsWitness"))){
        const bool bHabitatTrial=FParse::Param(FCommandLine::Get(),TEXT("StudioDuffHabitatOpticsTrial"));
        const auto* HabitatClock=GetWorld()->GetGameState();
        const double HabitatTime=HabitatClock?HabitatClock->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
        const float OwnerHabitatFilm=GroundWetness(HabitatTime);float ReadHabitatFilm=-1.f;
        auto* HabitatMaster=Soil?Soil->GetMaterial():nullptr;
        const FString HabitatBase=HabitatMaster?HabitatMaster->GetPathName():FString();
        // UE MID SetScalarParameterValue can record an inert override even if the
        // authored master does not declare that shader parameter. The shared
        // weather owner writes GroundWetness to both arms; distinguish declaration
        // from the actual MID value instead of treating override presence as a shader.
        float HabitatMasterFilm=-1.f;
        const bool HasHabitatFilm=HabitatMaster&&HabitatMaster->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("GroundWetness")),HabitatMasterFilm);
        const bool HasHabitatMID=Soil&&Soil->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("GroundWetness")),ReadHabitatFilm);
        const bool HabitatReady=WildwoodStudio::DuffHabitatOpticsScope(FCommandLine::Get())&&Soil&&Surface->GetMaterial(0)==Soil&&LastWetness>=0.f&&
            FMath::IsNearlyEqual(LastWetness,OwnerHabitatFilm,.002f)&&HabitatBase==(bHabitatTrial?WildwoodStudio::DuffHabitatMaster:WildwoodStudio::DuffTileableMaster)&&
            HasHabitatFilm==bHabitatTrial&&HasHabitatMID&&FMath::IsNearlyEqual(ReadHabitatFilm,LastWetness,.0001f);
        if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_DUFF_HABITAT_OWNER stage=%s trial=%d ready=%d has_scalar=%d master_scalar=%.6f has_mid_scalar=%d scalar=%.6f owner=%.6f written=%.6f rain=%.6f base=%s"),*Stage,int32(bHabitatTrial),int32(HabitatReady),int32(HasHabitatFilm),HabitatMasterFilm,int32(HasHabitatMID),ReadHabitatFilm,OwnerHabitatFilm,LastWetness,RainStrength(HabitatTime),*HabitatBase);
        ReadyGround=ReadyGround&&HabitatReady;
    }
    const bool CC0Ready=StudioRun->CC0Trial.TextureReady(Stage,Log)&&StudioRun->CC0Textures.Ready(Stage,Log);
    bool ReadyWater=true;
    const auto ClearFilmArm=WildwoodStudio::WaterClearFilm::Requested(GetWorld(),HasAuthority());
    if(ClearFilmArm!=WildwoodStudio::WaterClearFilm::Arm::Ordinary){
        if(ClearFilmArm==WildwoodStudio::WaterClearFilm::Arm::Invalid||!WildwoodStudio::WaterClearFilm::Read(*Sea,ClearFilmArm,Stage,Log))return false;
    }
    const bool WaterOpticsV2Read=FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterOpticsV2Trial"));
    const bool WaterOpticsV3Read=FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterOpticsV3Trial"));
    const bool WaterLocalAirSpectrumRead=FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterLocalAirSpectrumTrial"));
    const bool MappedWaveRead=WildwoodStudio::HanamiPreview02MappedWaveArm()!=0;
    const bool WaterPixelFootprintRead=MappedWaveRead||FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterPixelFootprintTrial"));
    const bool WaterWaveActionGpuRead=MappedWaveRead||FParse::Param(FCommandLine::Get(),TEXT("StudioWaveActionGpuTrial"));
    const bool WaterLocalAirRead=WaterPixelFootprintRead||WaterLocalAirSpectrumRead||FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterLocalAirTrial"));
    const bool ArtWaterRead=WildwoodStudio::HanamiPreview02ArtOverhaul();
    if(ArtWaterRead||WaterLocalAirRead||WaterOpticsV3Read||WaterOpticsV2Read||FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterOpticsTrial"))){
        FLinearColor WindRead=FLinearColor::Black,Jet=FLinearColor::Black;float TimeRead=0.f,RunoffRead=0.f,SwellRead=0.f,SwashRead=0.f;
        const auto VectorRead=[&](const TCHAR* Key,FLinearColor& V){return StreamWater&&StreamWater->GetVectorParameterValue(FHashedMaterialParameterInfo(FName(Key)),V);};
        const auto ScalarRead=[&](const TCHAR* Key,float& V){return StreamWater&&StreamWater->GetScalarParameterValue(FHashedMaterialParameterInfo(FName(Key)),V);};
        const double LocalClock=GetWorld()->GetTimeSeconds();const auto* ClockState=GetWorld()->GetGameState();
        const double ServerClock=ClockState?ClockState->GetServerWorldTimeSeconds():LocalClock;const auto OwnerWind=WindAt(ServerClock);
        ReadyWater=StreamWater&&Sea->GetMaterial(0)==StreamWater&&StreamWater->GetMaterial()&&StreamWater->GetMaterial()->GetPathName()==(ArtWaterRead?WildwoodStudio::HanamiArtWater::MaterialPath():WaterWaveActionGpuRead?TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterWaveAction.M_WildwoodStudioInlandWaterWaveAction"):WaterPixelFootprintRead?TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterPixelFootprint.M_WildwoodStudioInlandWaterPixelFootprint"):WaterLocalAirSpectrumRead?TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterLocalAirSpectrum.M_WildwoodStudioInlandWaterLocalAirSpectrum"):WaterLocalAirRead?TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterLocalAir.M_WildwoodStudioInlandWaterLocalAir"):WaterOpticsV3Read?TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterV3.M_WildwoodStudioInlandWaterV3"):WaterOpticsV2Read?TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterV2.M_WildwoodStudioInlandWaterV2"):TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWater.M_WildwoodStudioInlandWater"))&&
            VectorRead(TEXT("WindVelocity"),WindRead)&&ScalarRead(TEXT("TimeOffset"),TimeRead)&&VectorRead(TEXT("RiverJet"),Jet)&&
            ScalarRead(TEXT("Runoff"),RunoffRead)&&ScalarRead(TEXT("SwellGain"),SwellRead)&&ScalarRead(TEXT("SwashReach"),SwashRead)&&
            WindRead.Equals(FLinearColor(OwnerWind.X,OwnerWind.Y,0.f),.005f)&&FMath::IsNearlyEqual(TimeRead,float(ServerClock-LocalClock),.005f)&&
            Jet==FLinearColor(0.f,0.f,0.f,0.f)&&RunoffRead==0.f&&SwellRead==0.f&&SwashRead==0.f;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if((WaterLocalAirRead||WildwoodStudio::HanamiArtWater::LocalWaterRequested())&&(Stage==TEXT("CoverageBank")||(MappedWaveRead&&Stage==TEXT("MappedWaveReady")))&&Log)
            ReadyWater=ReadyWater&&StudioRun->LocalAirTexture.Readback(*StreamWater,ServerClock,Stage);
#endif
        if(ArtWaterRead)ReadyWater=ReadyWater&&WildwoodStudio::HanamiArtWater::Read(*StreamWater,false,Stage,Log);
        if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_WATER_OPTICS_READ stage=%s ready=%d wind_read=%.5f,%.5f wind_owner=%.5f,%.5f offset=%.5f runoff=%.5f swell=%.5f swash=%.5f jet=%.5f,%.5f,%.5f,%.5f flow_solved=0"),*Stage,int32(ReadyWater),WindRead.R,WindRead.G,OwnerWind.X,OwnerWind.Y,TimeRead,RunoffRead,SwellRead,SwashRead,Jet.R,Jet.G,Jet.B,Jet.A);
    }
    if(Log){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if(Stage==TEXT("CoverageBank")&&FParse::Param(FCommandLine::Get(),TEXT("StudioWaterLocalAirWitness"))){
            const auto* Walker=UGameplayStatics::GetPlayerPawn(this,0);
            if(!Walker||!WildwoodStudio::SurfaceWind::Read(*this,Walker->GetActorLocation(),Stage))return false;
        }
#endif
        StudioRun->Lighting.Read(*this,Stage);
        StudioRun->CC0Trial.Read(*Surface,Stage);
        if(StudioRun->Lighting.IsDiagnostic()){
            const double Now=WildwoodStudio::Preview02ClimateTime(GetWorld(),HasAuthority(),GetWorld()->GetTimeSeconds());
            const auto* View=UGameplayStatics::GetPlayerCameraManager(this,0);
            const FVector Where=View?View->GetCameraLocation():GetActorLocation();
            const auto Wind=WindAt(Now);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if(const auto Fixed=WildwoodStudio::WaterWeatherWitness::FixedWind(GetWorld(),HasAuthority());Fixed.IsSet()){
                if(!Wind.Equals(Fixed.GetValue(),1.e-6))return false;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_WATER_WEATHER_WITNESS stage=%s requested=%s wind_owner=%.6f,%.6f actual_owner=1"),*Stage,Fixed.GetValue().IsNearlyZero()?TEXT("calm"):TEXT("breeze"),Wind.X,Wind.Y);
            }
#endif
            UE_LOG(LogTemp,Display,TEXT("STUDIO_LIGHT_CLIMATE stage=%s time=%.4f rain=%.6f wet=%.6f wind=%.6f,%.6f"),
                *Stage,Now,RainAt(Where,Now),GroundWetness(Now),Wind.X,Wind.Y);
        }
    }
    if(StudioRun->PhotoRelief.Witness&&Log){
        const auto* Cam=UGameplayStatics::GetPlayerCameraManager(this,0);
        if(!Cam)return false;
        const FVector C=Cam->GetCameraLocation();const FRotator R=Cam->GetCameraRotation();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_PHOTOGRAPHIC_RELIEF_VIEW stage=%s geometry=%s location_cm=%.6f,%.6f,%.6f rotation_deg=%.6f,%.6f,%.6f fov=%.6f trial=%d"),
            *Stage,*Surface->GeometryKey,C.X,C.Y,C.Z,R.Pitch,R.Yaw,R.Roll,Cam->GetFOVAngle(),int32(StudioRun->PhotoRelief.Active));
    }
    return ReadyGround&&CC0Ready&&ReadyWater&&StudioRun->PhotoRelief.Ready(Stage,Log)&&StudioRun->WholeFloor.Ready(*Stage,Log)&&StudioRun->GroundLife.Dense.Ready(*Stage,Log);
}
double AIsland::StudioArrivalYaw() const{return StudioRun?StudioRun->SpawnYaw:0.;}
bool AIsland::StudioArrivalResident(int32& Near,int32& Canopy) const
{
    if(!StudioRun||!Ready)return false;
    const auto& Run=*StudioRun;Near=Run.NearTiles.Num();Canopy=Run.CanopyTiles.Num();
    if(Run.ColdPlanning)return false; // full halo AND drained cold work before reveal/route
    const FIntPoint K=TileAt(Run.SpawnM);constexpr int32 Bound=int32(StudioExtent/16.);
    if(!Run.WildGrass.ReadyAt(K))return false;
    const int32 ReadyRadius=Run.StableStreamPacing?WildwoodStudio::StableStreaming::CanopyFull:8;
    for(int32 Y=-ReadyRadius;Y<=ReadyRadius;++Y)for(int32 X=-ReadyRadius;X<=ReadyRadius;++X){
        const auto N=K+FIntPoint(X,Y);if(N.X< -Bound||N.X>=Bound||N.Y< -Bound||N.Y>=Bound)continue;
        if(!Run.CanopyTiles.Contains(N))return false;
        if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))<=4&&!Run.NearTiles.Contains(N))return false;
    }
    return true;
}
bool AIsland::StudioLanding(FVector& Location,int32 Offset) const
{
    if(!StudioRun||!Surface||!Ready||Offset<0||Offset>=8)return false;
    const auto M=StudioRun->SpawnM+FVector2D((Offset/3)*.4,(Offset%3-1)*.4);
    FStudioPlane P;if(!Query(*StudioRun,M.X,M.Y,P)||P.Normal.Z<.85||P.W>P.H)return false;
    const FVector Center=GetActorTransform().TransformPosition(FVector(M.X*100.,M.Y*100.,P.H*100.));
    FHitResult Hit;
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Center+FVector(0,0,400),Center-FVector(0,0,100),ECC_Visibility)||
       Hit.GetComponent()!=Surface||FMath::Abs(Hit.ImpactPoint.Z-Center.Z)>3.)return false;
    Location=Hit.ImpactPoint+FVector(0,0,112);
    return !GetWorld()->OverlapBlockingTestByChannel(Location,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(44.f,100.f));
}
namespace {
void ChallengeRegisteredLowerWood(AIsland& Owner,FWildwoodStudioRun& Run,FIntPoint Focus,double Now)
{
#if STUDIO_HANAMI_PASSAGE_PIN
    using namespace WildwoodStudio;
    using namespace WildwoodStudio::ForestArt;
    // Diagnostic only. Neither canonical first-person optical poses nor owner
    // camera movement are changed. Ordinary live arm collision stays separate.
    if(!FApp::IsUnattended()||!HanamiPreview02CanopyPassage()||!HanamiPreview02GroupedScope()||
       Run.KnownWoodChallengeComplete||Now<Run.NextKnownWoodChallenge)return;
    Run.NextKnownWoodChallenge=Now+1.;
    const auto& Profile=HanamiPassage::Private::AProfile;
    const auto Challenge=HanamiPassage::FindKnownWoodCameraChallenge(Profile);
    if(!Challenge.Valid)return;
    for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){
        const auto K=Focus+FIntPoint(X,Y);
        if(K.X< -16||K.X>=16||K.Y< -16||K.Y>=16)continue;
        const auto* Tile=Run.CanopyTiles.Find(K);if(!Tile||!Tile->IsValid())return;
    }
    for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){
        const auto* Tile=Run.CanopyTiles.Find(Focus+FIntPoint(X,Y));if(!Tile||!Tile->IsValid())continue;
        for(const auto& I:(**Tile).SeatedItems){
            if(I.Kind!=Role::Yoshino||I.Variant!=0||!I.Id)continue;
            const auto* Skin=Cast<UInstancedSkinnedMeshComponent>(I.Component.Get());FTransform Pose;
            if(!Skin||!Skin->IsRegistered()||Skin->GetOwner()!=&Owner||!I.SkinId.IsValid()||!Skin->GetInstanceTransform(I.SkinId,Pose,true)||Pose.ContainsNaN()||!Pose.GetScale3D().Equals(FVector::OneVector,.0001))continue;
            const auto* Mesh=Cast<USkeletalMesh>(Skin->GetSkinnedAsset());const TCHAR* Source=SourcePackage(I.Kind,I.Variant);
            if(!Mesh||!Source||Mesh->GetOutermost()->GetName()!=Source||FVector::Dist(Pose.TransformPosition(I.SourceHeel),I.InitialHeelWorld)>.20)continue;
            const auto World=[&](HanamiPassage::GroundPoint P){return Pose.TransformPosition(I.SourceHeel+FVector(P.X*100.,P.Y*100.,P.Z*100.));};
            const FVector WorldStart=World(Challenge.Start),WorldEnd=World(Challenge.End);
            const FVector SA=(Pose.InverseTransformPosition(WorldStart)-I.SourceHeel)*.01,SB=(Pose.InverseTransformPosition(WorldEnd)-I.SourceHeel)*.01;
            const auto Test=HanamiPassage::KnownWoodCameraRay(Profile,{SA.X,SA.Y,SA.Z},{SB.X,SB.Y,SB.Z},.16);
            if(!Test.Valid||!Test.Hit||Test.StartsInside||Test.Fraction<=0.||Test.Fraction>=1.)continue;
            Run.KnownWoodChallengeComplete=true;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_KNOWN_WOOD_CAMERA_CHALLENGE actual_registered_tree=%016llx source_cells=%u outer_radius_m=%.6f band=%u hit_fraction=%.6f native_pose_scale=1 actual_source_ray=1 diagnostic_ray_not_camera=1 full_crown_clearance=0 stock_mutation=0 release=0"),static_cast<unsigned long long>(I.Id),unsigned(Profile.Cells.size()),Challenge.OuterM,Challenge.Band,Test.Fraction);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_KNOWN_WOOD_CAMERA_CHALLENGE_OWNER frame=%llu actual_world_pose=1 actual_source_match=1 actual_heel_match=1 fixed_optics_unchanged=1 actual_camera_clamp=0"),GFrameCounter);
            return;
        }
    }
#else
    (void)Owner;(void)Run;(void)Focus;(void)Now;
#endif
}
}
namespace {
bool AdvanceOuterCanopy(AIsland& Owner,USceneComponent& Surface,FWildwoodStudioRun& Run,FIntPoint Focus,double Now){
    namespace O=WildwoodStudio::HanamiOuterCanopyStock;
    if(!WildwoodStudio::HanamiOuterCanopyNative::Requested()||Run.OuterCanopyHold||Run.StreamPrefetch||Run.ColdPlanning)return false;
    const O::Key Here{Focus.X,Focus.Y};
    // Never begin outer while the old complete physical/visual ring is absent.
    // Existing failed keys are not silently complete. No per-frame source scan.
    for(int32 Y=-4;Y<=4;++Y)for(int32 X=-4;X<=4;++X){const O::Key K{Focus.X+X,Focus.Y+Y};if(O::Valid(K)&&!Run.NearTiles.Contains(FIntPoint(K.X,K.Y)))return false;}
    for(int32 Y=-O::PrimaryRadius;Y<=O::PrimaryRadius;++Y)for(int32 X=-O::PrimaryRadius;X<=O::PrimaryRadius;++X){const O::Key K{Focus.X+X,Focus.Y+Y};if(O::Valid(K)&&!Run.CanopyTiles.Contains(FIntPoint(K.X,K.Y)))return false;}
    const auto JobsBusy=[](const auto& Jobs){for(const auto& J:Jobs)if(J.Result.IsValid())return true;return false;};
    if(JobsBusy(Run.AttendedNearJobs)||JobsBusy(Run.AttendedCanopyJobs))return false;
    for(auto It=Run.OuterCanopyCommitted.CreateIterator();It;++It){const auto K=*It;if(O::Primary({K.X,K.Y},Here)){
        const auto* Tile=Run.CanopyTiles.Find(K);const auto* Cost=Run.OuterCanopyCosts.Find(K);if(!Tile||!Tile->IsValid()||!Cost||Cost->CanonicalDigest!=(**Tile).IdDigest){Run.OuterCanopyHold=true;return false;}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OUTER_CANOPY_HANDOFF tile=%d,%d ids=%016llx retained_same_owner=1 native_duplicate=0"),K.X,K.Y,(**Tile).IdDigest);It.RemoveCurrent();
    }}
    O::Cost Primary{},Used{};
    for(const auto& Pair:Run.CanopyTiles){const O::Key K{Pair.Key.X,Pair.Key.Y};const auto* Cost=Run.OuterCanopyCosts.Find(Pair.Key);
        if(O::Primary(K,Here)){if(!Cost)return false;Primary=O::Add(Primary,Cost->Stock);}
        else if(Run.OuterCanopyCommitted.Contains(Pair.Key)){if(!Cost){Run.OuterCanopyHold=true;return false;}Used=O::Add(Used,Cost->Stock);}
    }
    // Additional complement cannot consume more than five percent of the
    // actual complete primary source and conventional triangle workload.
    const O::Cost Limit{O::MaxOuterTiles,O::MaxOuterInstances,O::MaxOuterMature,Primary.FallbackTriangles/20,Primary.SourceTriangles/20};
    // The new physical primary ring can carry less source work than the old
    // ring. Reconcile actual retained outer stock before declaring a settled
    // within-budget stock or planning any additional tile. One real canonical
    // retirement per existing streaming slice; never evict current primary.
    if(!O::Fits({},Used,Limit)){
        std::vector<O::Candidate> Live;
        for(const auto& K:Run.OuterCanopyCommitted){const auto* C=Run.OuterCanopyCosts.Find(K);if(!C){Run.OuterCanopyHold=true;return false;}Live.push_back(*C);}
        O::Key Victim;
        if(Run.TravelGrass.Enabled||!O::ReconcileVictim(Here,Live,Used,Limit,Victim)){Run.OuterCanopyHold=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_OUTER_CANOPY_HOLD no_actual_outer_budget_victim=1"));return false;}
        const FIntPoint K(Victim.X,Victim.Y);auto* Native=Run.CanopyTiles.Find(K);const auto* Cost=Run.OuterCanopyCosts.Find(K);
        if(!Native||!Native->IsValid()||!Cost||O::Primary(Victim,Here)||(**Native).IdDigest!=Cost->CanonicalDigest){Run.OuterCanopyHold=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_OUTER_CANOPY_HOLD invalid_actual_budget_victim=1"));return false;}
        const auto Removed=Cost->Stock;const auto Id=(**Native).IdDigest;
        Run.GroundLife.Aprons.Retire(K,Run.GroundLife.Contact,false);Run.GroundLife.ReleaseArt(**Native);
        Run.PhotoRelief.Forget(Owner,K,true);Run.BermudaTrial.Forget(Owner,K,true);Run.WildGrass.Forget(Owner,K,true);Run.SharedSward.Forget(Owner,K,true);Run.RiverDry.Forget(Owner,K,true);
        WildwoodStudio::ForestArt::RetireTile(Owner,**Native);
        Run.CanopyTiles.Remove(K);Run.CanopyAirTiles.Remove(K);Run.OuterCanopyCosts.Remove(K);Run.OuterCanopyCommitted.Remove(K);
        const auto After=O::Subtract(Used,Removed);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OUTER_CANOPY_BUDGET_RETIRE focus=%d,%d tile=%d,%d ids=%016llx before_source=%llu after_source=%llu source_limit=%llu before_fallback=%llu after_fallback=%llu fallback_limit=%llu actual_retired=1 primary_retired=0 remaining_over=%d optical=0"),Focus.X,Focus.Y,K.X,K.Y,Id,Used.SourceTriangles,After.SourceTriangles,Limit.SourceTriangles,Used.FallbackTriangles,After.FallbackTriangles,Limit.FallbackTriangles,int32(!O::Fits({},After,Limit)));
        return true;
    }
    if(Now-Run.OuterCanopyLastLog>=2.){Run.OuterCanopyLastLog=Now;UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OUTER_CANOPY_STOCK focus=%d,%d primary=%u primary_source=%llu primary_fallback=%llu outer_tiles=%u outer_instances=%u outer_mature=%u outer_source=%llu outer_fallback=%llu source_limit=%llu fallback_limit=%llu primary_complete=1 same_owner=1 optical=0"),Focus.X,Focus.Y,Primary.Tiles,Primary.SourceTriangles,Primary.FallbackTriangles,Used.Tiles,Used.Instances,Used.Mature,Used.SourceTriangles,Used.FallbackTriangles,Limit.SourceTriangles,Limit.FallbackTriangles);}
    if(Run.OuterCanopyFocus!=Focus){
        Run.OuterCanopyFocus=Focus;Run.OuterCanopyCursor=0;Run.OuterCanopySearch.Reset();
        std::array<TArray<FIntPoint>,8> Sectors;
        for(int32 Radius=O::PrimaryRadius+1;Radius<=O::OuterRadius;++Radius)for(int32 Y=-Radius;Y<=Radius;++Y)for(int32 X=-Radius;X<=Radius;++X){
            if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))!=Radius)continue;const O::Key K{Focus.X+X,Focus.Y+Y};if(O::Outer(K,Here))Sectors[O::Sector(K,Here)].Add(FIntPoint(K.X,K.Y));}
        int32 Count=0;for(const auto& Sector:Sectors)Count=FMath::Max(Count,Sector.Num());
        for(int32 I=0;I<Count;++I)for(const auto& Sector:Sectors)if(Sector.IsValidIndex(I))Run.OuterCanopySearch.Add(Sector[I]);
    }
    if(Run.OuterCanopyPending){
        if(!Run.PendingCanopy.IsValid()){Run.OuterCanopyHold=true;return false;}
        if(!Run.PendingCanopy.IsReady())return false;
        auto Prepared=Run.PendingCanopy.Consume();Run.OuterCanopyPending=false;const auto K=Prepared.Key;
        if(!O::Outer({K.X,K.Y},Here)||Run.CanopyTiles.Contains(K)||Run.FailedCanopy.Contains(K))return true;
        O::Candidate Candidate;
        if(!WildwoodStudio::HanamiOuterCanopyNative::Measure(Prepared.Plan,Candidate)||!Candidate.Stock.Mature||!O::Fits(Candidate.Stock,Used,Limit)){
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OUTER_CANOPY_REJECT tile=%d,%d reason=source_or_residual outer_never_primary=1"),K.X,K.Y);return true;}
        const auto Habitat=PopulationSite(Run,(K.X+.5)*16.,(K.Y+.5)*16.);Candidate.MappedWoodland=Habitat.Biome.Active?Habitat.Biome.Density*Habitat.Biome.Closure:0.;
        const auto Selected=O::Choose(Here,{Candidate},{Limit.Tiles-Used.Tiles,Limit.Instances-Used.Instances,Limit.Mature-Used.Mature,Limit.FallbackTriangles-Used.FallbackTriangles,Limit.SourceTriangles-Used.SourceTriangles},{});
        if(!Selected.Valid||Selected.Keys.empty())return true;
        const bool Built=BuildArt(Owner,Surface,Run,K,true,&Prepared);const auto* Tile=Run.CanopyTiles.Find(K);const auto* Actual=Run.OuterCanopyCosts.Find(K);
        if(!Built||!Tile||!Tile->IsValid()||!Actual||Actual->CanonicalDigest!=Candidate.CanonicalDigest||(**Tile).IdDigest!=Candidate.CanonicalDigest||(**Tile).Instances!=Candidate.Stock.Instances||Actual->Stock.FallbackTriangles!=Candidate.Stock.FallbackTriangles||Actual->Stock.SourceTriangles!=Candidate.Stock.SourceTriangles){
            Run.OuterCanopyHold=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_OUTER_CANOPY_HOLD tile=%d,%d actual_same_source_owner=0"),K.X,K.Y);return true;}
        Run.OuterCanopyCommitted.Add(K);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OUTER_CANOPY_TILE tile=%d,%d ids=%016llx instances=%u mature=%u fallback_source=%llu native_source=%llu pose=%08x same_canonical_owner=1 actual_source_cost=1 optical=0"),K.X,K.Y,Candidate.CanonicalDigest,Candidate.Stock.Instances,Candidate.Stock.Mature,Candidate.Stock.FallbackTriangles,Candidate.Stock.SourceTriangles,(**Tile).PoseDigest);return true;
    }
    if(Run.PendingCanopy.IsValid()||Used.Tiles>=Limit.Tiles||Used.Instances>=Limit.Instances||Used.Mature>=Limit.Mature||Used.FallbackTriangles>=Limit.FallbackTriangles||Used.SourceTriangles>=Limit.SourceTriangles)return false;
    // At most four cheap world-fixed habitat proposals per existing slice;
    // exactly one existing async planning slot, never synchronous PlanTile.
    for(int32 Step=0;Step<4&&Run.OuterCanopyCursor<Run.OuterCanopySearch.Num();++Step){const auto K=Run.OuterCanopySearch[Run.OuterCanopyCursor++];if(Run.CanopyTiles.Contains(K)||Run.FailedCanopy.Contains(K))continue;
        const auto Habitat=PopulationSite(Run,(K.X+.5)*16.,(K.Y+.5)*16.);if(!Habitat.Valid||Habitat.Wet||Habitat.Channel||!Habitat.Biome.Active||Habitat.Biome.Density*Habitat.Biome.Closure<=.05)continue;
        Run.OuterCanopyPending=true;Run.PendingCanopyKey=K;const auto* State=&Run;
        Run.PendingCanopy=Async(EAsyncExecution::ThreadPool,[State,K](){const double Started=FPlatformTime::Seconds();auto Plan=MakeStudioArtPlan(*State,K,true);return FWildwoodStudioRun::FPreparedCanopy{K,MoveTemp(Plan),1000.*(FPlatformTime::Seconds()-Started)};});return true;
    }
    return false;
}
void LogOuterCanopyBank(const FWildwoodStudioRun& Run){
    using namespace WildwoodStudio;
    if(HanamiOuterCanopyNative::LODStudyRequested()&&!HanamiOuterCanopyNative::AuditFallbackSources(Run.CanopyTiles))
        UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_OUTER_LOD_HOLD actual_source_audit=0 tier_change=0"));
    const std::array<FVector2D,4> Points{{FVector2D(136.10,155.28),FVector2D(-102.89,164.08),FVector2D(-21.47,206.20),FVector2D(-51.18,171.09)}};
    for(const auto& P:Points){const auto Ground=PhysicalSite(Run,P.X,P.Y);const auto Site=PopulationSite(Run,P.X,P.Y);const FIntPoint K=TileAt(P);const auto* Tile=Run.CanopyTiles.Find(K);const auto* Cost=Run.OuterCanopyCosts.Find(K);unsigned ActualMature=0,Extended=0;
        if(Tile&&Tile->IsValid())for(const auto& Item:(**Tile).SeatedItems)if(ForestArt::Mature(Item.Kind)){const auto* Batch=Cast<UInstancedSkinnedMeshComponent>(Item.Component.Get());if(!Batch||!Batch->IsRegistered()||!Item.SkinId.IsValid())continue;FTransform Pose;if(!Batch->GetInstanceTransform(Item.SkinId,Pose,true))continue;++ActualMature;int32 Start=0,End=0;Batch->GetCullDistances(Start,End);Extended+=Start==27000&&End==35000;}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OUTER_CANOPY_BANK_SITE xy=%.2f,%.2f tile=%d,%d physical=%d wet=%d grade=%.6f rock=%.6f moisture=%.6f density=%.6f closure=%.6f mapped_canopy=%.6f resident=%d actual_mature=%u extended_cull=%u source=%llu ids=%016llx outer=%d raw_visible_claim=0"),P.X,P.Y,K.X,K.Y,int32(Ground.Valid),int32(Ground.Wet),Ground.Slope,Ground.RockPotential,Ground.Moisture,Site.Biome.Density,Site.Biome.Closure,Site.CanopyPotential,int32(Tile&&Tile->IsValid()),ActualMature,Extended,Cost?Cost->Stock.SourceTriangles:0ull,Tile&&Tile->IsValid()?(**Tile).IdDigest:0ull,int32(Run.OuterCanopyCommitted.Contains(K)));}
}
}
void AIsland::AdvanceStudio(float Delta)
{
    if(!StudioRun||!Ready)return;
    auto& Run=*StudioRun;APlayerController* PC=UGameplayStatics::GetPlayerController(this,0);
    if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiOuterCanopyStock"))&&!WildwoodStudio::HanamiOuterCanopyNative::Requested()){if(!Run.OuterCanopyHold){Run.OuterCanopyHold=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_OUTER_CANOPY_HOLD explicit private scope refused"));}return;}
    // The admitted shared character-MPC lease must clear even with no pawn.
    if(!Run.BermudaTrial.AdvanceVendorInteraction(*this))return;
    APawn* Walker=PC?PC->GetPawn().Get():nullptr;if(!Walker)return;
    const double Now=GetWorld()->GetTimeSeconds();
    // PN material is a consumer of the SAME current owner sample. Publish
    // through the existing shared owner before its strict readback, not
    // one frame after it. Other scopes keep their previous tile cadence.
    const bool ImmediateGrassWind=Run.WildGrass.NeedsCurrentWindSample();
    const FVector2D CurrentStudioWind=WindAt(Now);
    if(ImmediateGrassWind)WildwoodStudio::ForestArt::SetStudioWind(*GetWorld(),CurrentStudioWind);
    if(Run.WildGrass.Active()&&Surface){const auto Frame=Surface->GetComponentTransform();const auto Local=Frame.InverseTransformPosition(Walker->GetActorLocation())*.01,WildVelocity=Frame.InverseTransformVectorNoScale(Walker->GetVelocity())*.01;
        const TFunction<WildwoodStudio::ForestArt::Site(double,double)> Sample=[State=&Run](double X,double Y){return PopulationSite(*State,X,Y);};
        if(!Run.WildGrass.Tick(*this,*Surface,FVector2D(Local.X,Local.Y),FVector2D(WildVelocity.X,WildVelocity.Y),CurrentStudioWind,Now,Run.PopulationSeed,Run.Crowns,Run.SpawnM,Run.SpawnYaw,Sample)){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_WILD_GRASS_HOLD actual native geometry or owner"));Run.WildGrass.End(*this);FPlatformMisc::RequestExitWithStatus(false,1);return;}}
    if(Run.Microclimate.Enabled){
        const auto Sample=[&](double X,double Y){const auto P=PhysicalSite(Run,X,Y);return Radiance::Microclimate::Ground{P.Valid,P.Wet,P.HeightM,P.WaterSurfaceM,P.WaterDepthM,P.Moisture,P.CanopyPotential};};
        if(!Run.Microclimate.Tick(*this,Sample)){UE_LOG(LogTemp,Error,TEXT("STUDIO_MICROCLIMATE_FAIL actual local owner/surface readback"));Run.Microclimate.End(*this);FPlatformMisc::RequestExitWithStatus(false,1);return;}
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(Run.LocalAirTrial&&StreamWater){
        FVector Focus=Walker->GetActorLocation();
        if(WildwoodStudio::HanamiArtWater::LocalWaterRequested()){
            const auto& Wet=Run.HanamiWalk.WetReach;
            const auto Q=Run.Mesh.Query(Wet.X,Wet.Y);
            if(!Q.Valid||!Q.Wet||Q.Channel||!Surface){UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_ART_LOCAL_WATER_HOLD fixed wet source changed"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
            Focus=Surface->GetComponentTransform().TransformPosition(FVector(Wet.X*100.,Wet.Y*100.,Q.WaterM*100.));
        }
        Run.LocalAirTexture.Tick(*this,Focus,*StreamWater);
    }
#endif
    const bool SharedFloorTrial=(WildwoodStudio::HanamiPreview02Mask()==WildwoodStudio::HanamiPreview02::Transformation||WildwoodStudio::HanamiPreview02Mask()==WildwoodStudio::HanamiPreview02::GroundGuildCandidate);
    const auto FloorTurn=SharedFloorTrial?WildwoodStudio::HanamiPreview02::SelectFloorTurn(Now>=Run.NextTile,Run.GroundLife.NextDenseTurn):WildwoodStudio::HanamiPreview02::FloorTurn{true,true};
    if(auto* Character=Cast<ACharacter>(Walker);Character&&Surface){
        const auto Sample=[State=&Run](double X,double Y){return PopulationSite(*State,X,Y);};
        Run.GroundLife.Tick(*this,*Surface,Run.NearTiles,*Character,Sample,Delta,Now,GroundWetness(Now),RainAt(Walker->GetActorLocation(),Now),Run.CC0Trial.Active?&Run.CC0Trial.ContactGroups:nullptr,&Run.CanopyTiles,FloorTurn.Petals);
        if(!Run.DetachedPetals.Tick(*this,*Surface,Run.CanopyTiles,Run.GroundLife.HanamiPetals,Walker->GetActorLocation(),Delta,Now,[&Run](double X,double Y){return PhysicalSite(Run,X,Y);},[&Run](double X,double Y,double& Top){return Run.Mesh.SurfaceCellCeiling(X,Y,Top);})){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_DETACHED_AIR_HOLD native study admission or registration"));Run.DetachedPetals.End(*this);FPlatformMisc::RequestExitWithStatus(false,1);return;}
        if(SharedFloorTrial&&!Run.GroundLife.VerifySharedFloorBudget()){UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_SHARED_FLOOR_FAIL actual registered budget"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
    }
    const bool StableMoving=Run.StableStreamPacing&&Run.StableMotion.Update(Now,Walker->GetVelocity().Size2D());
    if(Now<Run.NextTile)return;
    Run.NextTile=Now+.025;
    if(!ImmediateGrassWind)WildwoodStudio::ForestArt::SetStudioWind(*GetWorld(),CurrentStudioWind);
    const FVector Local=GetActorTransform().InverseTransformPosition(Walker->GetActorLocation());
    const FIntPoint Focus=TileAt(FVector2D(Local.X*.01,Local.Y*.01));
    ChallengeRegisteredLowerWood(*this,Run,Focus,Now);
    if(Run.GroundLife.Dense.Active&&Surface&&FloorTurn.Dense){
        const auto DenseSample=[State=&Run](double X,double Y){return PopulationSite(*State,X,Y);};
        if(!Run.GroundLife.Dense.Advance(*this,*Surface,Local.X*.01,Local.Y*.01,Run.PopulationSeed,DenseSample,Run.GroundLife.Palette,Run.NearTiles,Run.CanopyTiles,Run.GroundLife.LitterGroups,Run.GroundLife.Contact)){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_DENSE_LITTER_FAIL actual bounded tile registration"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
        if(SharedFloorTrial&&!Run.GroundLife.VerifySharedFloorBudget()){UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_SHARED_FLOOR_FAIL actual registered budget"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
    }
    if(Run.WholeFloor.Active&&Surface){
        const auto Sample=[Mesh=&Run.Mesh](double X,double Y){
            const auto Q=Mesh->Query(X,Y);WildwoodStudio::WholeFloorGeometry::Seat H;
            H.Valid=Q.Valid;H.Wet=Q.Wet;H.Channel=Q.Channel;H.HeightM=Q.HeightM;H.NormalZ=Q.NZ;H.Moisture=Q.Moisture;H.Canopy=Q.Canopy;H.Rock=Q.Rock;H.Exposure=Q.Exposure;H.DepthM=Q.DepthM;return H;
        };
        const unsigned BeforeFloorBuilds=Run.WholeFloor.Builds;
        if(!Run.WholeFloor.Advance(*this,*Surface,Local.X*.01,Local.Y*.01,Sample)){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_WHOLE_FLOOR_FAIL actual tile admission"));FPlatformMisc::RequestExitWithStatus(false,1);return;
        }
        if(Run.WholeFloor.Builds!=BeforeFloorBuilds){
            using namespace WildwoodStudio::ForestArt;
            // Select a real registered root/stone once; subsequent refreshes
            // read the SAME stable ID and original probe, never reseat it.
            if(!Run.WholeFloorAnchorId){
                double Best=600.;
                for(bool Canopy:{true,false})for(int32 Dy=-1;Dy<=1;++Dy)for(int32 Dx=-1;Dx<=1;++Dx){
                    const FIntPoint K=Focus+FIntPoint(Dx,Dy);const auto& Map=Canopy?Run.CanopyTiles:Run.NearTiles;
                    const auto* Entry=Map.Find(K);if(!Entry||!Entry->IsValid())continue;
                    for(WildwoodStudio::ForestArt::Role Kind:{WildwoodStudio::ForestArt::Role::Yoshino,WildwoodStudio::ForestArt::Role::ScanRoot,WildwoodStudio::ForestArt::Role::Root,WildwoodStudio::ForestArt::Role::Stone,WildwoodStudio::ForestArt::Role::Cliff}){
                        FSeatProof P;
                        if(!ReadNearestSeat(**Entry,*Surface,Walker->GetActorLocation(),Kind,P,600.)||!P.NativeInstance||!P.SurfaceReadback||!P.Seated||P.DistanceCm>Best)continue;
                        if(P.DistanceCm==Best&&Run.WholeFloorAnchorId&&P.Id>=Run.WholeFloorAnchorId)continue;
                        Best=P.DistanceCm;Run.WholeFloorAnchorId=P.Id;Run.WholeFloorAnchorTile=K;Run.WholeFloorAnchorRole=Kind;Run.WholeFloorAnchorCanopy=Canopy;Run.WholeFloorAnchorProbe=P.ActualHeelWorld;
                    }
                }
            }
            if(Run.WholeFloorAnchorId){
                const auto& Map=Run.WholeFloorAnchorCanopy?Run.CanopyTiles:Run.NearTiles;
                const auto* Entry=Map.Find(Run.WholeFloorAnchorTile);FSeatProof P;
                const bool Actual=Entry&&Entry->IsValid()&&ReadNearestSeat(**Entry,*Surface,Run.WholeFloorAnchorProbe,Run.WholeFloorAnchorRole,P,100.)&&P.Id==Run.WholeFloorAnchorId&&P.NativeInstance&&P.SurfaceReadback&&P.Seated;
                const FVector AnchorLocal=Surface->GetComponentTransform().InverseTransformPosition(Run.WholeFloorAnchorProbe);
                double VisibleZ=0.;unsigned LOD=0;FString AnchorGeometryDigest;
                const bool Visible=Actual&&Run.WholeFloor.HeightAt(AnchorLocal.X*.01,AnchorLocal.Y*.01,VisibleZ,LOD,AnchorGeometryDigest);
                const double Gap=Visible?VisibleZ-Surface->GetComponentTransform().InverseTransformPosition(P.TerrainWorld).Z:0.;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WHOLE_FLOOR_ANCHOR frame=%llu id=%016llx role=%u actual_native=%d source=%s fixed_probe_cm=%.6f,%.6f,%.6f actual_heel_cm=%.6f,%.6f,%.6f physical_floor_cm=%.6f,%.6f,%.6f overlay_valid=%d overlay_z_local_cm=%.6f gap_cm=%.6f lod=%u geometry_sha1=%s"),
                    uint64(GFrameCounter),Run.WholeFloorAnchorId,unsigned(Run.WholeFloorAnchorRole),int32(Actual),Actual?*P.Source:TEXT("absent"),
                    Run.WholeFloorAnchorProbe.X,Run.WholeFloorAnchorProbe.Y,Run.WholeFloorAnchorProbe.Z,P.ActualHeelWorld.X,P.ActualHeelWorld.Y,P.ActualHeelWorld.Z,
                    P.TerrainWorld.X,P.TerrainWorld.Y,P.TerrainWorld.Z,int32(Visible),VisibleZ,Gap,LOD,AnchorGeometryDigest.IsEmpty()?TEXT("none"):*AnchorGeometryDigest);
            }
        }
    }
    if(Run.PhotoRelief.Active&&Surface){
        const auto Sample=[&](double X,double Y){return PhysicalSite(Run,X,Y);};
        Run.PhotoRelief.Advance(*this,*Surface,FVector2D(Local.X*.01,Local.Y*.01),Run.SpawnM,Run.SpawnYaw,Now,Run.PopulationSeed,Sample);
    }
    if(Run.SharedSward.Active()&&Surface){
        // Shared sward requires the same frozen mapped biome as canonical
        // population, over the unchanged actual physical terrain sample.
        const auto Sample=[State=&Run](double X,double Y){return PopulationSite(*State,X,Y);};
        Run.SharedSward.Advance(*this,*Surface,FVector2D(Local.X*.01,Local.Y*.01),Run.SpawnM,Run.SpawnYaw,Now,Run.PopulationSeed,Run.Crowns,Sample);
    }
    if(Run.BermudaTrial.Active&&Surface){
        const auto Sample=[&](double X,double Y){return ArtSite(Run,X,Y);};
        Run.BermudaTrial.Advance(*this,*Surface,FVector2D(Local.X*.01,Local.Y*.01),Run.SpawnM,Run.SpawnYaw,Now,Run.PopulationSeed,Run.Crowns,Sample,WindAt(Now));
    }
    constexpr int32 NearRadius=4,CanopyRadius=14,Bound=int32(StudioExtent/16.);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* StreamArgs=FCommandLine::Get();FString StreamDir;
    Run.StreamWitness=WildwoodStudio::Visiting(GetWorld())&&!WildwoodStudio::LocalPreviewRequested()&&FApp::IsUnattended()&&
        FParse::Param(StreamArgs,TEXT("StudioCanopyStreamWitness"))&&FParse::Param(StreamArgs,TEXT("StudioTemporal1600"))&&
        FParse::Param(StreamArgs,TEXT("WildwoodStudioCoverage"))&&FParse::Param(StreamArgs,TEXT("RenderOffscreen"))&&
        FParse::Param(StreamArgs,TEXT("WaymarkTest"))&&FParse::Value(StreamArgs,TEXT("UserDir="),StreamDir)&&
        FPaths::IsSamePath(FPaths::GetPath(StreamDir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(StreamDir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-"));
    Run.StreamPrefetch=Run.StreamWitness&&FParse::Param(StreamArgs,TEXT("StudioCanopyPlanPrefetch"));
#endif
    const auto FindNearest=[&](bool Canopy,int32 Radius)->TOptional<FIntPoint>{
        const auto& Tiles=Canopy?Run.CanopyTiles:Run.NearTiles;const auto& Failed=Canopy?Run.FailedCanopy:Run.FailedNear;
        for(int32 R=0;R<=Radius;++R)for(int32 DY=-R;DY<=R;++DY)for(int32 DX=-R;DX<=R;++DX){
            if(FMath::Max(FMath::Abs(DX),FMath::Abs(DY))!=R)continue;
            const FIntPoint Key=Focus+FIntPoint(DX,DY);
            if(Key.X< -Bound||Key.X>=Bound||Key.Y< -Bound||Key.Y>=Bound||Tiles.Contains(Key)||Failed.Contains(Key))continue;
            return Key;
        }
        return {};
    };
    const auto RadiusFromFocus=[&](FIntPoint Key){const FIntPoint D=Key-Focus;return FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y));};
    const double SliceStarted=FPlatformTime::Seconds();int32 SliceAction=0;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(Run.StableStreamPacing&&WildwoodStudio::HanamiYoshinoCommandScope()&&(WildwoodStudio::HanamiPreview02LongWalk()||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiAsyncLongWalk")))&&Now-Run.LastLongStreamLog>=.25){
        Run.LastLongStreamLog=Now;
        const auto Missing=[&](bool Canopy,int Radius){
            const auto& Tiles=Canopy?Run.CanopyTiles:Run.NearTiles;int Count=0;
            for(int Y=-Radius;Y<=Radius;++Y)for(int X=-Radius;X<=Radius;++X){
                const auto K=Focus+FIntPoint(X,Y);
                if(K.X>=-Bound&&K.X<Bound&&K.Y>=-Bound&&K.Y<Bound&&!Tiles.Contains(K))++Count;
            }return Count;
        };
        const auto Identity=[&](bool Canopy,uint64& Ids,uint32& Instances){
            const auto& Tiles=Canopy?Run.CanopyTiles:Run.NearTiles;
            for(int Y=-2;Y<=2;++Y)for(int X=-2;X<=2;++X){
                const auto K=Focus+FIntPoint(X,Y);if(const auto* Tile=Tiles.Find(K);Tile&&Tile->IsValid()){
                    Ids=WildwoodStudio::ForestArt::Mix(Ids^(**Tile).IdDigest);Instances+=(**Tile).Instances;
                }
            }
        };
        uint64 NearIds=0,FarIds=0;uint32 NearInstances=0,FarInstances=0;Identity(false,NearIds,NearInstances);Identity(true,FarIds,FarInstances);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_LONG_RESIDENT frame=%llu focus=%d,%d speed_cmps=%.3f near_missing2=%d near_missing3=%d near_missing4=%d canopy_missing2=%d canopy_missing8=%d canopy_missing14=%d near=%d canopy=%d near2_ids=%016llx canopy2_ids=%016llx near2_instances=%u canopy2_instances=%u"),
            GFrameCounter,Focus.X,Focus.Y,Walker->GetVelocity().Size2D(),Missing(false,2),Missing(false,3),Missing(false,4),Missing(true,2),Missing(true,8),Missing(true,14),Run.NearTiles.Num(),Run.CanopyTiles.Num(),NearIds,FarIds,NearInstances,FarInstances);
    }
#endif

    // Prime only an exact next distant canopy key after the original slice.
    // Never delay a native admission, never queue more than one pure plan.
    ON_SCOPE_EXIT {
        if(Run.StreamWitness){
            int32 MissingNear=0,MissingCanopy8=0,MissingCanopy14=0;
            for(int32 DY=-CanopyRadius;DY<=CanopyRadius;++DY)for(int32 DX=-CanopyRadius;DX<=CanopyRadius;++DX){
                const FIntPoint K=Focus+FIntPoint(DX,DY);if(K.X< -Bound||K.X>=Bound||K.Y< -Bound||K.Y>=Bound)continue;
                const int32 R=FMath::Max(FMath::Abs(DX),FMath::Abs(DY));
                if(R<=NearRadius&&!Run.NearTiles.Contains(K))++MissingNear;
                if(!Run.CanopyTiles.Contains(K)){++MissingCanopy14;if(R<=8)++MissingCanopy8;}
            }
            UE_LOG(LogTemp,Display,TEXT("STUDIO_STREAM_SLICE frame=%llu prefetch=%d focus=%d,%d action=%d near=%d canopy=%d missing_near4=%d missing_canopy8=%d missing_canopy14=%d issued=%u consumed=%u discarded=%u fallback=%u queue=%d ms=%.3f"),
                GFrameCounter,int32(Run.StreamPrefetch),Focus.X,Focus.Y,SliceAction,Run.NearTiles.Num(),Run.CanopyTiles.Num(),MissingNear,MissingCanopy8,MissingCanopy14,
                Run.StreamIssued,Run.StreamConsumed,Run.StreamDiscarded,Run.StreamFallback,int32(Run.PendingCanopy.IsValid()),1000.*(FPlatformTime::Seconds()-SliceStarted));
        }
        if(Run.StreamPrefetch){
            // Immediate near/canopy safety ring always uses baseline priority.
            const auto Candidate=FindNearest(true,CanopyRadius);
            const bool Eligible=Candidate.IsSet()&&RadiusFromFocus(Candidate.GetValue())>8&&!FindNearest(false,NearRadius).IsSet();
            if(Run.PendingCanopy.IsValid()&&Run.PendingCanopy.IsReady()&&(!Eligible||Run.PendingCanopyKey!=Candidate.GetValue())){
                Run.PendingCanopy.Reset();++Run.StreamDiscarded;
            }
            if(Eligible&&!Run.PendingCanopy.IsValid()){
                Run.PendingCanopyKey=Candidate.GetValue();Run.PendingCanopyIssued=FPlatformTime::Seconds();++Run.StreamIssued;
                const auto* State=&Run;const FIntPoint Key=Run.PendingCanopyKey;
                Run.PendingCanopy=Async(EAsyncExecution::ThreadPool,[State,Key](){
                    const double Started=FPlatformTime::Seconds();auto Plan=MakeStudioArtPlan(*State,Key,true);
                    return FWildwoodStudioRun::FPreparedCanopy{Key,MoveTemp(Plan),1000.*(FPlatformTime::Seconds()-Started)};
                });
            }
        }
    };
    const auto BuildNearest=[&](bool Canopy,int32 Radius){
        const auto Candidate=FindNearest(Canopy,Radius);if(!Candidate.IsSet())return false;
        const FIntPoint Key=Candidate.GetValue();SliceAction=Canopy?2:1;
        if(Run.StreamPrefetch&&Canopy&&RadiusFromFocus(Key)>8&&Run.PendingCanopy.IsValid()&&Run.PendingCanopyKey==Key&&Run.PendingCanopy.IsReady()){
            auto Prepared=Run.PendingCanopy.Consume();++Run.StreamConsumed;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_STREAM_CONSUME frame=%llu tile=%d,%d queue_ms=%.3f pure_ms=%.3f"),GFrameCounter,Key.X,Key.Y,1000.*(FPlatformTime::Seconds()-Run.PendingCanopyIssued),Prepared.PlanMs);
            BuildArt(*this,*Surface,Run,Key,true,&Prepared);
        }else{
            if(Run.StreamPrefetch&&Canopy&&RadiusFromFocus(Key)>8)++Run.StreamFallback;
            BuildArt(*this,*Surface,Run,Key,Canopy);
        }
        return true;
    };
    // Retire distant tiles before admitting more. Bound both rings and maintain
    // near collision coverage before incrementally revealing a wide canopy.
    const auto Trim=[&](FWildwoodStudioRun::FTileMap& Tiles,int32 Radius){
        for(auto It=Tiles.CreateIterator();It;++It)
        {
            const auto D=It.Key()-Focus;if(FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))<=Radius)continue;
            if(&Tiles==&Run.CanopyTiles&&Run.OuterCanopyCommitted.Contains(It.Key())&&WildwoodStudio::HanamiOuterCanopyStock::Outer({It.Key().X,It.Key().Y},{Focus.X,Focus.Y}))continue;
            SliceAction=&Tiles==&Run.CanopyTiles?4:3;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_ART_RETIRE tile=%d,%d canopy=%d pose=%08x ids=%016llx"),It.Key().X,It.Key().Y,int32(&Tiles==&Run.CanopyTiles),It.Value()->PoseDigest,It.Value()->IdDigest);
            if(&Tiles==&Run.NearTiles)Run.GroundLife.RetireTile(It.Key(),*It.Value());
            else {Run.GroundLife.Aprons.Retire(It.Key(),Run.GroundLife.Contact,false);Run.GroundLife.ReleaseArt(*It.Value());}
            Run.PhotoRelief.Forget(*this,It.Key(),&Tiles==&Run.CanopyTiles);
            Run.BermudaTrial.Forget(*this,It.Key(),&Tiles==&Run.CanopyTiles);
            Run.WildGrass.Forget(*this,It.Key(),&Tiles==&Run.CanopyTiles);
            Run.SharedSward.Forget(*this,It.Key(),&Tiles==&Run.CanopyTiles);
            Run.RiverDry.Forget(*this,It.Key(),&Tiles==&Run.CanopyTiles);
            if(Run.TravelGrass.Enabled&&It.Value()->TravelGrassSupplement){
                const WildwoodStudio::HanamiTravelGrassStock::Key TravelKey{It.Key().X,It.Key().Y,&Tiles==&Run.CanopyTiles?WildwoodStudio::HanamiTravelGrassStock::Role::Horizon:WildwoodStudio::HanamiTravelGrassStock::Role::Broad};
                const auto Lease=Run.TravelGrass.Book.Resident().find(TravelKey);
                if(Lease==Run.TravelGrass.Book.Resident().end()||!WildwoodStudio::ForestArt::FTravelGrassNative::Retire(*this,*It.Value(),Lease->second,true)||!Run.TravelGrass.Book.CompleteOwnerTrim(Lease->second,true)){
                    Run.TravelGrass.Hold=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_TRAVEL_GRASS_HOLD owner trim ledger mismatch tile=%d,%d"),It.Key().X,It.Key().Y);
                }
            }
            if(&Tiles==&Run.CanopyTiles){Run.CanopyAirTiles.Remove(It.Key());Run.OuterCanopyCosts.Remove(It.Key());Run.OuterCanopyCommitted.Remove(It.Key());}
            WildwoodStudio::ForestArt::RetireTile(*this,*It.Value());It.RemoveCurrent();return true;
        }
        return false;
    };

    // Only the explicitly admitted private attended scene changes scheduling.
    // Ordinary geography and the historical offscreen diagnostic keep their
    // original admission and evidence; no authored placement/radius is changed.
    if(Run.StableStreamPacing&&(WildwoodStudio::HanamiAttendedPreviewEnabled(GetWorld())||Run.AttendedAsyncDiagnostic)){
        namespace AsyncPace=WildwoodStudio::AttendedAsyncStream;
        using AK=AsyncPace::Key;
        if(!Run.AttendedAsyncStarted){
            const auto Complete=[&](bool Canopy,int32 Radius){
                const auto& Tiles=Canopy?Run.CanopyTiles:Run.NearTiles;
                return WildwoodStudio::StableStreaming::Complete(Focus.X,Focus.Y,Radius,Bound,[&](int X,int Y){return Tiles.Contains(FIntPoint(X,Y));});
            };
            // The original full arrival ring must exist before handing off.
            // No live synchronous fallback once that initial ring is registered.
            const bool FullNear=Complete(false,NearRadius),FullCanopy=Complete(true,CanopyRadius);
            if(Run.ColdPlanning&&!Run.ColdPlanningLogged){
                Run.ColdPlanningLogged=true;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_COLD_PLAN_BEGIN frame=%llu near=%d canopy=%d near_jobs=%d canopy_jobs=%d real_bootstrap=1 release=0"),
                    GFrameCounter,Run.NearTiles.Num(),Run.CanopyTiles.Num(),AsyncPace::NearJobs,AsyncPace::ColdCanopyJobs);
            }
            const auto PendingCold=[](const auto& Jobs){int Count=0;for(const auto& Job:Jobs)Count+=int(Job.Result.IsValid());return Count;};
            if(Run.ColdPlanning&&(Run.FailedNear.Num()||Run.FailedCanopy.Num())){
                UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_COLD_PLAN_FAIL near=%d canopy=%d"),Run.FailedNear.Num(),Run.FailedCanopy.Num());
                FPlatformMisc::RequestExitWithStatus(false,1);return;
            }
            // In cold mode wait by ticking, never by blocking a future. At
            // full real halo, Prepare harvests stale completed work and
            // drops cached tiles before the exact normal live handoff.
            const bool FullDrained=AsyncPace::ColdHandoff(FullNear,FullCanopy,PendingCold(Run.AttendedNearJobs),PendingCold(Run.AttendedCanopyJobs),Run.AttendedNearCache.Num(),Run.AttendedCanopyCache.Num());
            if(FullNear&&FullCanopy&&(!Run.ColdPlanning||FullDrained)){
                if(Run.ColdPlanning){
                    Run.ColdPlanning=false;
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_COLD_PLAN_END frame=%llu near=%d canopy=%d issued=%u consumed=%u discarded=%u queues_drained=1 full_halo=1 release=0"),
                        GFrameCounter,Run.NearTiles.Num(),Run.CanopyTiles.Num(),Run.AttendedIssued,Run.AttendedConsumed,Run.AttendedDiscarded);
                }
                Run.AttendedAsyncStarted=true;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ASYNC begin frame=%llu near=%d canopy=%d near_jobs=%d canopy_jobs=%d near_cache=%d canopy_cache=%d no_live_sync=1"),GFrameCounter,Run.NearTiles.Num(),Run.CanopyTiles.Num(),AsyncPace::NearJobs,AsyncPace::CanopyJobs,AsyncPace::NearCache,AsyncPace::CanopyCache);
            }
        }
        if(Run.AttendedAsyncStarted||Run.ColdPlanning){
            const AK Here{Focus.X,Focus.Y};
            const FVector LV=GetActorTransform().InverseTransformVectorNoScale(Walker->GetVelocity())*.01;
            const AK Ahead=Run.ColdPlanning?Here:AsyncPace::Predict(Here,Local.X*.01,Local.Y*.01,LV.X,LV.Y,Bound);
            const auto ToUE=[](AK K){return FIntPoint(K.X,K.Y);};
            const auto ToKey=[](FIntPoint K){return AK{K.X,K.Y};};
            const auto Prepare=[&](bool Canopy,auto& Jobs,auto& Cache,int Radius,int SafeRadius,int CacheCap,int JobLimit){
                const auto& Tiles=Canopy?Run.CanopyTiles:Run.NearTiles;
                const auto& Failed=Canopy?Run.FailedCanopy:Run.FailedNear;
                const auto Wanted=[&](FIntPoint K){return AsyncPace::Wanted(ToKey(K),Here,Ahead,Radius,Bound);};
                // Stale completions are discarded only after they actually finish.
                // No cancellation races with the read-only world recipe.
                for(auto It=Cache.CreateIterator();It;++It)if(!Wanted(It.Key())||Tiles.Contains(It.Key())||Failed.Contains(It.Key())){It.RemoveCurrent();++Run.AttendedDiscarded;}
                for(auto& Job:Jobs)if(Job.Result.IsValid()&&Job.Result.IsReady()){
                    auto Prepared=Job.Result.Consume();
                    if(Prepared.Key!=Job.Key||Prepared.Canopy!=Canopy||Prepared.Plan.X!=Job.Key.X||Prepared.Plan.Y!=Job.Key.Y){
                        UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_ASYNC invalid_completion tile=%d,%d canopy=%d"),Job.Key.X,Job.Key.Y,int32(Canopy));++Run.AttendedDiscarded;continue;}
                    if(Wanted(Job.Key)&&!Tiles.Contains(Job.Key)&&!Failed.Contains(Job.Key)&&!Cache.Contains(Job.Key)&&Cache.Num()<CacheCap)Cache.Add(Job.Key,MoveTemp(Prepared));
                    else ++Run.AttendedDiscarded;
                }
                const auto Eligible=[&](AK A){
                    const auto K=ToUE(A);
                    if(Tiles.Contains(K)||Failed.Contains(K)||Cache.Contains(K))return false;
                    for(const auto& Job:Jobs)if(Job.Result.IsValid()&&Job.Key==K)return false;
                    return true;
                };
                // Bound both running jobs AND total retained results. The pool
                // never has an unbounded queue even on fast turns/teleports.
                for(auto& Job:Jobs)if(!Job.Result.IsValid()){
                    int Running=0;for(const auto& Other:Jobs)Running+=int(Other.Result.IsValid());
                    if(Cache.Num()+Running>=CacheCap||Running>=JobLimit)break;
                    auto Candidate=AsyncPace::Next(Here,Ahead,SafeRadius,Bound,Eligible);
                    if(!Candidate)Candidate=AsyncPace::Next(Here,Ahead,Radius,Bound,Eligible);
                    if(!Candidate)break;
                    Job.Key=ToUE(*Candidate);const auto* State=&Run;const FIntPoint Key=Job.Key;
                    ++Run.AttendedIssued;
                    const bool PrepareNear=!Canopy&&WildwoodStudio::HanamiPreview02RichVisual();
                    const bool PrepareFootprint=PrepareNear&&FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioGroundFootprintWitness"));
                    Job.Result=Async(EAsyncExecution::ThreadPool,[State,Key,Canopy,PrepareNear,PrepareFootprint](){
                        const double Started=FPlatformTime::Seconds();auto Plan=MakeStudioArtPlan(*State,Key,Canopy);
                        FWildwoodStudioRun::FPreparedCanopy Result{Key,MoveTemp(Plan),0.,Canopy};
                        if(PrepareNear&&!Result.Plan.Truncated){
                            Result.GroundLitter=PrepareStudioNearLitter(*State,Key,Result.Plan);
                            if(PrepareFootprint){
                                auto Items=Result.Plan.Items;std::erase_if(Items,[](const auto& P){return WildwoodStudio::ForestArt::FarLayer(P);});
                                const auto Sample=[&](double X,double Y){return PopulationSite(*State,X,Y);};
                                Result.GroundFootprint=WildwoodStudio::ForestArt::MeasureGroundCoverage(Key.X*16.,Key.Y*16.,16.,Items,State->Crowns,Sample,1.);
                            }
                        }
                        Result.PlanMs=1000.*(FPlatformTime::Seconds()-Started);return Result;
                    });
                }
            };
            // Prioritize current/predicted safety ring, then replenish the
            // original full visual ring even in motion. No extra density or
            // reduced far radius: only planning and registration order change.
            Prepare(false,Run.AttendedNearJobs,Run.AttendedNearCache,NearRadius,AsyncPace::NearSafe,AsyncPace::NearCache,AsyncPace::NearJobs);
            Prepare(true,Run.AttendedCanopyJobs,Run.AttendedCanopyCache,CanopyRadius,AsyncPace::CanopySafe,AsyncPace::CanopyCache,AsyncPace::CanopyJobLimit(Run.ColdPlanning));
            const auto Missing=[&](bool Canopy,int Radius){
                const auto& Tiles=Canopy?Run.CanopyTiles:Run.NearTiles;int Count=0;
                for(int DY=-Radius;DY<=Radius;++DY)for(int DX=-Radius;DX<=Radius;++DX){
                    const auto K=Focus+FIntPoint(DX,DY);if(AsyncPace::InWorld(ToKey(K),Bound)&&!Tiles.Contains(K))++Count;
                }return Count;
            };
            const auto Pending=[](const auto& Jobs){int N=0;for(const auto& Job:Jobs)N+=int(Job.Result.IsValid());return N;};
            if(Now-Run.LastAttendedAsyncLog>=.25){
                Run.LastAttendedAsyncLog=Now;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ASYNC state frame=%llu focus=%d,%d ahead=%d,%d speed_cmps=%.3f near_missing2=%d near_missing3=%d near_missing4=%d canopy_missing2=%d canopy_missing8=%d canopy_missing14=%d near_jobs=%d canopy_jobs=%d near_cache=%d canopy_cache=%d issued=%u consumed=%u discarded=%u game_plan_fallback=0"),
                    GFrameCounter,Focus.X,Focus.Y,Ahead.X,Ahead.Y,Walker->GetVelocity().Size2D(),Missing(false,2),Missing(false,3),Missing(false,4),Missing(true,2),Missing(true,8),Missing(true,14),Pending(Run.AttendedNearJobs),Pending(Run.AttendedCanopyJobs),Run.AttendedNearCache.Num(),Run.AttendedCanopyCache.Num(),Run.AttendedIssued,Run.AttendedConsumed,Run.AttendedDiscarded);
            }
            // Existing hard residency bounds and actual game-thread BuildArt.
            // Commit at most one complete tile per existing 25ms stream slice.
            // Do not wait on a future or fabricate a resident safety tile.
            const auto Consume=[&](bool Canopy,int Radius){
                auto& Cache=Canopy?Run.AttendedCanopyCache:Run.AttendedNearCache;
                const auto& Tiles=Canopy?Run.CanopyTiles:Run.NearTiles;
                const int Retain=Canopy?CanopyRadius+2:NearRadius+2;
                if(Tiles.Num()>=(2*Retain+1)*(2*Retain+1))return false;
                const auto Candidate=AsyncPace::Pick(Here,Radius,Bound,[&](AK A){return Cache.Contains(ToUE(A));});
                if(!Candidate)return false;
                const FIntPoint K=ToUE(*Candidate);auto Prepared=MoveTemp(Cache.FindChecked(K));Cache.Remove(K);
                ++Run.AttendedConsumed;SliceAction=Canopy?2:1;
                const double Started=FPlatformTime::Seconds();
                const bool Registered=BuildArt(*this,*Surface,Run,K,Canopy,&Prepared);
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ASYNC commit frame=%llu tile=%d,%d canopy=%d pure_ms=%.3f game_ms=%.3f registered=%d"),GFrameCounter,K.X,K.Y,int32(Canopy),Prepared.PlanMs,1000.*(FPlatformTime::Seconds()-Started),int32(Registered));
                return true;
            };
            // Physical inner ring, safe rings, then outer near. Keep retirement
            // bounded and allow only one register OR retirement in a slice.
            if(Consume(true,2)||Consume(false,2))return;
            // Art shore has no collision of its own, but requires exact living
            // near/canopy halo. Give a ready shore tile one serial supplemental
            // slice before outer streaming, never before critical radius2.
            if(Run.RiverDry.ShoreArt&&Run.RiverDry.Active&&Surface&&Missing(false,2)==0&&Missing(true,2)==0&&Run.RiverDry.Advance(*this,*Surface,FVector2D(Local.X*.01,Local.Y*.01),Run.SpawnM,Run.SpawnYaw,Now,Run.PopulationSeed,Run.Field,Run.Mesh,Run.NearTiles,Run.CanopyTiles))return;
            if(Consume(false,AsyncPace::NearSafe)||Consume(true,AsyncPace::CanopySafe)||Consume(false,NearRadius))return;
            if(Trim(Run.NearTiles,NearRadius+2)||Trim(Run.CanopyTiles,CanopyRadius+2))return;
            // Same stream slice; at most one original native tile OR one
            // supplemental child operation, never both. No live sync plan.
            if(!Run.ColdPlanning&&Run.TravelGrass.Enabled&&Surface&&Missing(false,2)==0&&Missing(true,2)==0&&AdvanceTravelGrass(*this,*Surface,Run,FVector2D(Local.X*.01,Local.Y*.01),Focus,Now))return;
            if(Consume(true,CanopyRadius))return;
            if(!StableMoving&&Surface)AdvanceOuterCanopy(*this,*Surface,Run,Focus,Now);
            return;
        }
    }

    if(Run.ShrubPopulation.Active){TOptional<FIntPoint> RetireKey;for(const auto& Pair:Run.ShrubPopulation.Tiles)if(RadiusFromFocus(Pair.Key)>1){RetireKey=Pair.Key;break;}
        if(RetireKey.IsSet()){Run.ShrubPopulation.Retire(*this,RetireKey.GetValue());return;}}
    if(Run.Crowns.ShadeCoverage){
        for(auto It=Run.ShadeAreaTiles.CreateIterator();It;++It)if(RadiusFromFocus(It.Key())>1){
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHADE_AREA_RETIRE tile=%d,%d id_digest=%016llx"),It.Key().X,It.Key().Y,static_cast<uint64>(It.Value()->IdDigest));
            WildwoodStudio::ForestArt::RetireTile(*this,*It.Value());It.RemoveCurrent();return;
        }
    }
    if(Trim(Run.NearTiles,NearRadius+2)||Trim(Run.CanopyTiles,CanopyRadius+2))return;
    if(BuildNearest(true,2)||BuildNearest(false,2))return;
    if(Run.RiverDry.Active&&Surface&&Run.RiverDry.Advance(*this,*Surface,FVector2D(Local.X*.01,Local.Y*.01),Run.SpawnM,Run.SpawnYaw,Now,Run.PopulationSeed,Run.Field,Run.Mesh,Run.NearTiles,Run.CanopyTiles))return;
    if(Run.StableStreamPacing&&StableMoving){
        namespace Pace=WildwoodStudio::StableStreaming;
        const bool NearReady=Pace::Complete(Focus.X,Focus.Y,Pace::NearSafe,Bound,[&](int X,int Y){return Run.NearTiles.Contains(FIntPoint(X,Y));});
        const bool CanopyReady=Pace::Complete(Focus.X,Focus.Y,Pace::CanopySafe,Bound,[&](int X,int Y){return Run.CanopyTiles.Contains(FIntPoint(X,Y));});
        const auto Action=Pace::Choose(true,true,NearReady,CanopyReady);
        if(Action==Pace::Work::CriticalNear){BuildNearest(false,Pace::NearSafe);return;}
        if(Action==Pace::Work::CriticalCanopy){BuildNearest(true,Pace::CanopySafe);return;}
        if(Action==Pace::Work::DeferOuter){
            if(Now-Run.LastStableStreamLog>=.5){Run.LastStableStreamLog=Now;UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_STREAM_DEFER frame=%llu focus=%d,%d actual_speed_cmps=%.4f near_safe=1 canopy_safe=1 resident_near=%d resident_canopy=%d deferred_outer_only=1"),
                GFrameCounter,Focus.X,Focus.Y,Walker->GetVelocity().Size2D(),Run.NearTiles.Num(),Run.CanopyTiles.Num());}
            return;
        }
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(WildwoodStudio::HanamiCloverPocketScope()&&Surface){
        using namespace WildwoodStudio::ForestArt;
        namespace CP=WildwoodStudio::CloverPocket;
        if(Run.Biome.Name()!="rosewater-hollow-v7"||!Run.HanamiWalk.Found){FPlatformMisc::RequestExitWithStatus(false,1);return;}
        // At most 5x5 decorative pockets retained (800 source instances);
        // canonical near/canopy ownership and streaming radii are unchanged.
        for(auto& Pair:Run.NearTiles)if(Pair.Value.IsValid()&&Pair.Value->CloverPocketProcessed&&RadiusFromFocus(Pair.Key)>2){CP::Retire(*this,*Pair.Value);return;}
        int32 Retained=0;for(const auto& Pair:Run.NearTiles)if(Pair.Value.IsValid()&&Pair.Value->CloverPocketProcessed)++Retained;
        for(int32 R=0;R<=1;++R)for(int32 Y=-R;Y<=R;++Y)for(int32 X=-R;X<=R;++X){
            if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))!=R)continue;
            const FIntPoint K=Focus+FIntPoint(X,Y);if(K.X<=-Bound||K.X>=Bound-1||K.Y<=-Bound||K.Y>=Bound-1)continue;
            auto* Target=Run.NearTiles.Find(K);if(!Target||!Target->IsValid()||(*Target)->CloverPocketProcessed)continue;
            bool Resident=true;TArray<FVector> ActualRoots,ActualCherryRoots;uint32 HaloNative=0,HaloSeats=0;
            for(int32 DY=-1;DY<=1;++DY)for(int32 DX=-1;DX<=1;++DX){
                const auto H=K+FIntPoint(DX,DY);const auto* N=Run.NearTiles.Find(H);const auto* F=Run.CanopyTiles.Find(H);
                if(!N||!F||!N->IsValid()||!F->IsValid()){Resident=false;continue;}
                for(const auto* T:{N->Get(),F->Get()}){
                    for(const auto& C:T->Components)if(!C.IsValid()||!C->IsRegistered())Resident=false;
                    HaloNative+=T->Instances;HaloSeats+=unsigned(T->SeatedItems.Num());
                    if(unsigned(T->SeatedItems.Num())!=T->Instances)Resident=false;
                    for(const auto& Item:T->SeatedItems){
                        if(!Item.Component.IsValid()||!Item.Component->IsRegistered()){Resident=false;continue;}
                        const FVector RootM=GetActorTransform().InverseTransformPosition(Item.InitialHeelWorld)*.01;
                        ActualRoots.Add(RootM);if(Item.Kind==Role::Yoshino)ActualCherryRoots.Add(RootM);
                    }
                }
            }
            if(!Resident)continue;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_POCKET_HALO tile=%d,%d near_tiles=9 far_tiles=9 registered=%u seats=%u cherry_roots=%d complete=1"),K.X,K.Y,HaloNative,HaloSeats,ActualCherryRoots.Num());
            if(Retained>=25){UE_LOG(LogTemp,Error,TEXT("STUDIO_CLOVER_POCKET_FAIL resident cap"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
            std::vector<Placement> Occupied,Crowns,Midstory;
            for(int32 DY=-1;DY<=1;++DY)for(int32 DX=-1;DX<=1;++DX)for(bool Far:{false,true}){
                const auto H=K+FIntPoint(DX,DY);const auto* Layer=(Far?Run.CanopyTiles:Run.NearTiles).Find(H);
                if(!Layer||!Layer->IsValid()||!(*Layer)->CloverCanonicalPlanCaptured){FPlatformMisc::RequestExitWithStatus(false,1);return;}
                for(const auto& A:(*Layer)->CloverCanonicalPlan){
                    if(FarLayer(A)!=Far){FPlatformMisc::RequestExitWithStatus(false,1);return;}
                    Occupied.push_back(A);if(Mature(A.Kind))Crowns.push_back(A);else if(A.Group==Assembly::Midstory)Midstory.push_back(A);
                }
            }
            const auto Q=[&](double A,double B){return PopulationSite(Run,A,B);};
            const auto Light=[&](double A,double B,const Site& H){return GroundLightAt(A,B,H,Run.Crowns,Crowns,Midstory);};
            const auto CherryDistance=[&](double A,double B){double D=1.e9;for(const auto& C:ActualCherryRoots)D=FMath::Min(D,FMath::Square(A-C.X)+FMath::Square(B-C.Y));return FMath::Sqrt(D);};
            const auto Clear=[&](double A,double B,double Radius,uint64 Id){
                Placement P;P.Id=Id;P.X=A;P.Y=B;P.HeelRadiusM=Radius;
                if(!ClearStudioArt(Run,P))return false;
                const auto& W=Run.HanamiWalk;const double H=FMath::DegreesToRadians(Run.SpawnYaw);
                if(!WildwoodStudio::HanamiSpringHabitat::MediumShrubRouteClear({A,B},Radius,{Run.SpawnM.X,Run.SpawnM.Y},
                   {Run.SpawnM.X+12.*FMath::Cos(H),Run.SpawnM.Y+12.*FMath::Sin(H)},{W.Approach.X,W.Approach.Y},{W.Grove.X,W.Grove.Y},{W.Bank.X,W.Bank.Y}))return false;
                for(const auto& E:Occupied)if(E.Id==Id||PhysicalConflict(P,E)||FMath::Square(A-E.X)+FMath::Square(B-E.Y)<FMath::Square(Radius+FMath::Max(.08,E.HeelRadiusM)))return false;
                for(const auto& E:ActualRoots)if(FMath::Square(A-E.X)+FMath::Square(B-E.Y)<FMath::Square(Radius+.08))return false;
                const FVector PWorld=GetActorTransform().TransformPosition(FVector(A*100.,B*100.,Q(A,B).HeightM*100.+8.));
                return !GetWorld()->OverlapBlockingTestByChannel(PWorld,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(float(Radius*100.)),FCollisionQueryParams::DefaultQueryParam);
            };
            if(!CP::Register(*this,*Surface,K,Run.PopulationSeed,Q,Light,CherryDistance,Clear,**Target)){FPlatformMisc::RequestExitWithStatus(false,1);return;}
            const auto* Prev=Run.CloverPocketFrozenIds.Find(K);if(Prev&&*Prev!=(*Target)->CloverPocketIds){UE_LOG(LogTemp,Error,TEXT("STUDIO_CLOVER_POCKET_FAIL reentry ids differ"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
            Run.CloverPocketFrozenIds.FindOrAdd(K)=(*Target)->CloverPocketIds;return;
        }
    }
    if(Run.Crowns.ShadeCoverage&&Surface){
        using namespace WildwoodStudio::ForestArt;
        // Nine separately owned presentation tiles max; one serial submission
        // per existing stream slice, canonical near/far always have priority.
        for(int32 R=0;R<=1;++R)for(int32 Y=-R;Y<=R;++Y)for(int32 X=-R;X<=R;++X){
            if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))!=R)continue;
            const FIntPoint K=Focus+FIntPoint(X,Y);if(K.X<=-Bound||K.X>=Bound-1||K.Y<=-Bound||K.Y>=Bound-1||Run.ShadeAreaTiles.Contains(K))continue;
            bool Resident=true;for(int32 DY=-1;DY<=1;++DY)for(int32 DX=-1;DX<=1;++DX){const auto H=K+FIntPoint(DX,DY);Resident=Resident&&Run.NearTiles.Contains(H)&&Run.CanopyTiles.Contains(H);}
            if(!Resident)continue;
            if(Run.ShadeAreaTiles.Num()>=int32(ShadeResidentTileCap)){UE_LOG(LogTemp,Error,TEXT("STUDIO_SHADE_AREA_FAIL native owner cap"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
            const double Started=FPlatformTime::Seconds();auto Trial=MakeStudioArtPlan(Run,K,false,true);
            if(Trial.Truncated||Trial.ShadePresentation.size()!=Trial.ShadeCoverageFootprints.size()||Trial.ShadePresentation.size()>ShadeCoverageCap){UE_LOG(LogTemp,Error,TEXT("STUDIO_SHADE_AREA_FAIL invalid portable plan"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
            TilePlan Extra;Extra.X=K.X;Extra.Y=K.Y;Extra.ShadeUnderstoryRequested=unsigned(Trial.ShadePresentation.size());
            auto Covered=Trial.ShadeCoverageBeforeMask;unsigned After=Trial.ShadeBeforeCells,Rejected=0;
            const auto Frame=Surface->GetComponentTransform();FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(StudioShadeAreaSeat),true);if(Walker)QueryParams.AddIgnoredActor(Walker);
            for(std::size_t I=0;I<Trial.ShadePresentation.size();++I){const auto& P=Trial.ShadePresentation[I];
                const FVector Predicted=Frame.TransformPosition(FVector(P.X*100.,P.Y*100.,(P.Z+P.EmbedM)*100.));FHitResult Hit;
                // Required actual first hit is terrain, not a root/rock proxy.
                // Distinct native body query catches physical geometry even if
                // it was not present in the portable placement neighborhood.
                if(!GetWorld()->LineTraceSingleByChannel(Hit,Predicted+FVector(0,0,35),Predicted-FVector(0,0,35),ECC_Visibility,QueryParams)||Hit.GetComponent()!=Surface||FVector::Dist(Hit.ImpactPoint,Predicted)>1.5||
                    GetWorld()->OverlapBlockingTestByChannel(Predicted+FVector(0,0,30),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(float(FMath::Clamp(P.HeelRadiusM*100.,4.,16.))),QueryParams)){++Rejected;continue;}
                Extra.Items.push_back(P);++Extra.ShadeUnderstoryAccepted;++Extra.ShadeUnderstoryRoles[ShadeRoleIndex(P.Kind)];
                for(unsigned Cell:Trial.ShadeCoverageFootprints[I])if(Cell<Covered.size()&&!Covered[Cell]){Covered[Cell]=true;++After;}
            }
            auto Native=MakeUnique<FNativeTile>();FString Failure;
            if(!Extra.Items.empty()&&(!BuildTile(*this,*Surface,Extra,*Native,Failure,Run.WindMode)||Native->Instances!=Extra.Items.size()||Native->TreeColliders||Native->PhysicalScanInstances||Native->FallbackScanColliders||Native->MaxSeatDeltaCm>1.5)){
                RetireTile(*this,*Native);UE_LOG(LogTemp,Error,TEXT("STUDIO_SHADE_AREA_FAIL native registration tile=%d,%d reason=%s"),K.X,K.Y,*Failure);FPlatformMisc::RequestExitWithStatus(false,1);return;}
            if(const auto* Previous=Run.ShadeAreaFrozenIds.Find(K);Previous&&*Previous!=Native->IdDigest){RetireTile(*this,*Native);UE_LOG(LogTemp,Error,TEXT("STUDIO_SHADE_AREA_FAIL reentry ids differ"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
            Run.ShadeAreaFrozenIds.FindOrAdd(K)=Native->IdDigest;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHADE_AREA_TILE tile=%d,%d eligible_cells=%u target_cells=%u before_cells=%u planned_after_cells=%u registered_after_cells=%u cell_m2=0.0625 planned=%u native=%u physical_rejected=%u fern=%u shrub=%u fringe=%u nettle=%u resident=%d cap=96 cull_start_cm=900 cull_end_cm=1400 optical_area_measured=0 canonical_unchanged=1 build_ms=%.3f"),K.X,K.Y,Trial.ShadeEligibleCells,Trial.ShadeTargetCells,Trial.ShadeBeforeCells,Trial.ShadeAfterCells,After,unsigned(Trial.ShadePresentation.size()),Native->Instances,Rejected,Extra.ShadeUnderstoryRoles[0],Extra.ShadeUnderstoryRoles[1],Extra.ShadeUnderstoryRoles[2],Extra.ShadeUnderstoryRoles[3],Run.ShadeAreaTiles.Num()+1,1000.*(FPlatformTime::Seconds()-Started));
            Run.ShadeAreaTiles.Add(K,MoveTemp(Native));return;
        }
    }
#endif

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(Run.ShrubPopulation.Active&&Surface){
        using namespace WildwoodStudio::Ecology::Shrub03;
        auto& Population=Run.ShrubPopulation;
        // A separate three-by-three near ring. Existing terrain, art, collision
        // and litter streaming have first priority. At most ONE shrub tile per
        // normal stream slice, never one actor per shrub.
        for(int32 R=0;R<=1;++R)for(int32 Y=-R;Y<=R;++Y)for(int32 X=-R;X<=R;++X){
            if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))!=R)continue;
            const FIntPoint K=Focus+FIntPoint(X,Y);if(K.X< -Bound||K.X>=Bound||K.Y< -Bound||K.Y>=Bound||Population.Tiles.Contains(K))continue;
            const auto* Own=Run.NearTiles.Find(K);if(!Own||!Own->IsValid())continue;
            const bool Edge=K.X<=-Bound||K.X>=Bound-1||K.Y<=-Bound||K.Y>=Bound-1;
            bool Resident=true;
            if(!Edge)for(int32 DY=-1;DY<=1;++DY)for(int32 DX=-1;DX<=1;++DX){const auto H=K+FIntPoint(DX,DY);
                Resident=Resident&&Run.NearTiles.Contains(H)&&Run.CanopyTiles.Contains(H);}
            if(!Resident)continue;
            const unsigned Ordinary=(**Own).Instances,Spare=Ordinary<WildwoodStudio::ForestArt::TileBudget?WildwoodStudio::ForestArt::TileBudget-Ordinary:0;
            const auto HabitatSample=[&](double MX,double MY){const auto Q=ArtSite(Run,MX,MY);
                return WildwoodStudio::Ecology::Shrub03::Site{Q.Valid,Q.Wet,Q.Channel,FVector2D::Distance(FVector2D(MX,MY),Run.SpawnM)>=36.,Q.HeightM,Q.Slope,Q.WaterDepthM,Q.Moisture,Q.Exposure,Q.CanopyPotential,Q.RockPotential,Q.DrainageDistanceM};};
            struct FProvenRoot{FVector2D XY;FVector Root;};TArray<FProvenRoot> Proven;
            const auto Clear=[&](double MX,double MY,double Radius){FVector Root;const FVector2D XY(MX,MY);
                if(Radius>.25||!StudioShrubRootSeat(XY,0,Walker,Root))return false;
                Proven.Add({XY,Root});return true;};
            TArray<WildwoodStudio::ShrubPopulation::FAccentSeat> Seats;PlanDiagnostics Opportunities;bool Reentry=false;
            if(const auto* Frozen=Population.FrozenSeats.Find(K)){
                const auto* Previous=Run.ShrubOpportunities.Find(K);if(!Previous){UE_LOG(LogTemp,Error,TEXT("STUDIO_SHRUB_POPULATION_FAIL frozen opportunity absent"));FPlatformMisc::RequestExitWithStatus(false,1);return;}Opportunities=*Previous;Reentry=true;
                // Exact re-entry must reproduce previous accepted IDs/poses.
                // A newly blocked physical seat fails this diagnostic instead
                // of silently replacing or relocating that visual instance.
                for(const auto& S:*Frozen){FVector Rechecked;if(!StudioShrubRootSeat(FVector2D(S.Accent.RootX,S.Accent.RootY),0,Walker,Rechecked)||FVector::Dist(Rechecked,S.Root)>.01){
                    UE_LOG(LogTemp,Error,TEXT("STUDIO_SHRUB_POPULATION_FAIL frozen reentry root changed tile=%d,%d"),K.X,K.Y);FPlatformMisc::RequestExitWithStatus(false,1);return;}}
                Seats=*Frozen;
            }else if(!Edge)for(const auto& P:WildwoodStudio::Ecology::Shrub03::Plan(Run.PopulationSeed,K.X,K.Y,Population.Admission,Population.Native,Spare,HabitatSample,Clear,true,&Opportunities)){
                const auto* Hit=Proven.FindByPredicate([&](const FProvenRoot& Root){return Root.XY.Equals(FVector2D(P.RootX,P.RootY),.0000001);});
                if(!Hit||P.Variant!=0){UE_LOG(LogTemp,Error,TEXT("STUDIO_SHRUB_POPULATION_FAIL planned root lacked native seat"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
                Seats.Add({P,Hit->Root});
            }
            if(!Reentry)Run.ShrubOpportunities.Add(K,Opportunities);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_POPULATION_OPPORTUNITY tile=%d,%d sampled=%u habitat=%u variant_rejected=%u patch_rejected=%u fit_rejected=%u ranked=%u desired=%u support_rejected=%u physical_attempted=%u physical_rejected=%u accepted=%u untried=%u spare=%u edge=%d reentry=%d"),
                K.X,K.Y,Opportunities.Sampled,Opportunities.HabitatEligible,Opportunities.VariantRejected,Opportunities.PatchRejected,Opportunities.FitRejected,Opportunities.Ranked,Opportunities.Desired,Opportunities.SupportRejected,Opportunities.PhysicalAttempted,Opportunities.PhysicalRejected,Opportunities.Accepted,Opportunities.Untried,Spare,int32(Edge),int32(Reentry));
            for(const auto& S:Seats){const auto& A=S.Accent;const auto Q=ArtSite(Run,A.RootX,A.RootY);
                UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_POPULATION_HABITAT tile=%d,%d id=%016llx root_m=%.6f,%.6f valid=%d wet=%d channel=%d depth_m=%.6f slope=%.6f moisture=%.6f exposure=%.6f canopy=%.6f rock=%.6f drainage=%.6f arrival_distance=%.6f"),
                    K.X,K.Y,static_cast<unsigned long long>(A.Id),A.RootX,A.RootY,int32(Q.Valid),int32(Q.Wet),int32(Q.Channel),Q.WaterDepthM,Q.Slope,Q.Moisture,Q.Exposure,Q.CanopyPotential,Q.RockPotential,Q.DrainageDistanceM,FVector2D::Distance(FVector2D(A.RootX,A.RootY),Run.SpawnM));}
            if(!Population.Build(*this,*Surface,K,Seats,Ordinary,Edge)){
                UE_LOG(LogTemp,Error,TEXT("STUDIO_SHRUB_POPULATION_FAIL actual tile registration tile=%d,%d"),K.X,K.Y);FPlatformMisc::RequestExitWithStatus(false,1);}
            return;
        }
    }
#endif
    // Alternating far canopy and near detail, at most one new tile per slice.
    const bool CanopyFirst=(Run.CanopyTiles.Num()<Run.NearTiles.Num()*3);
    if(CanopyFirst){if(BuildNearest(true,CanopyRadius)||BuildNearest(false,NearRadius))return;}
    else if(BuildNearest(false,NearRadius)||BuildNearest(true,CanopyRadius))return;
    if(!StableMoving&&Surface)AdvanceOuterCanopy(*this,*Surface,Run,Focus,Now);
}
void AIsland::EndStudio()
{
    if(!StudioRun)return;
    StudioRun->FinishCanopyPlanning();
    StudioRun->ShrubPopulation.End(*this);
    StudioRun->RiverDry.End(*this);
    StudioRun->BermudaTrial.End(*this);
    StudioRun->WildGrass.End(*this);
    StudioRun->SharedSward.End(*this);
    StudioRun->PhotoRelief.End(*this);
    StudioRun->WholeFloor.End(*this);
    StudioRun->Microclimate.End(*this);
    StudioRun->GroundLife.Dense.End(*this,StudioRun->GroundLife.Contact);
    StudioRun->DetachedPetals.End(*this);
    StudioRun->GroundLife.End();
    StudioRun->CC0Trial.End();
    StudioRun->CC0Textures.End();
    for(auto* Tiles:{&StudioRun->ShadeAreaTiles,&StudioRun->NearTiles,&StudioRun->CanopyTiles})
        for(auto& Pair:*Tiles)if(Pair.Value)WildwoodStudio::ForestArt::RetireTile(*this,*Pair.Value);
    StudioRun->WindMode.End();
    StudioRun->Lighting.End({DayAngle,DayTemperature,DayUsesTemperature,DayIntensity,DayFill});
    StudioRun.Reset();
}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
// Private diagnostic geographic witness only. No altered terrain, tree pose,
// world rules, actor spawn policy or saved journey is generated by this query.
bool AIsland::StudioCanopyTransectPlans(TArray<FStudioCanopyTransectCandidate>& Out) const
{
    Out.Reset();if(!StudioRun||!Ready)return false;
    const auto& Run=*StudioRun;using namespace WildwoodStudio::ForestArt;
    const auto Sample=[&](double X,double Y){return PopulationSite(Run,X,Y);};
    const auto Clear=[&](const Placement& P){return ClearStudioArt(Run,P);};
    struct FCandidate{FVector2D Start,Dir;double Rank;};TArray<FCandidate> Candidates;
    const auto HabitatOK=[](const Site& H){return H.Valid&&!H.Wet&&!H.Channel&&H.WaterDepthM<=.001&&H.Slope<.36&&H.RockPotential<.65&&H.Moisture>.12;};
    for(int32 Y=-216;Y<=216;Y+=8)for(int32 X=-216;X<=216;X+=8){
        const FVector2D Origin(X,Y);const auto A=Sample(X,Y);if(!HabitatOK(A)||A.CanopyPotential<.52)continue;
        for(int32 N=0;N<8;++N){const double Heading=N*PI/4.;const FVector2D Dir(FMath::Cos(Heading),FMath::Sin(Heading));
            const auto E=Sample(X+32.*Dir.X,Y+32.*Dir.Y);if(!HabitatOK(E)||E.CanopyPotential>.56||A.CanopyPotential-E.CanopyPotential<.12)continue;
            bool Dry=true;for(int32 I=1;I<=16;++I){const auto M=Origin+Dir*(2.*I);if(!HabitatOK(Sample(M.X,M.Y))){Dry=false;break;}}
            if(Dry)Candidates.Add({Origin,Dir,A.CanopyPotential-E.CanopyPotential+.15*E.Exposure});
        }
    }
    Candidates.StableSort([](const FCandidate&A,const FCandidate&B){return A.Rank>B.Rank;});
    TMap<FIntPoint,std::vector<Placement>> Cache;
    const auto Crowns=[&](FIntPoint K)->const std::vector<Placement>&{if(const auto* Entry=Cache.Find(K))return *Entry;
        auto Plan=PlanTile(Run.PopulationSeed,K.X,K.Y,Sample,Clear,&Run.Crowns,true,true,true,Run.Biome.Active());
        std::erase_if(Plan.Items,[](const Placement& P){return !Mature(P.Kind)&&!Young(P.Kind);});
        return Cache.Add(K,MoveTemp(Plan.Items));};
    const auto At=[&](const FVector2D& M){std::vector<Placement> Near;const auto K=TileAt(M);
        for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X){const auto& C=Crowns(K+FIntPoint(X,Y));Near.insert(Near.end(),C.begin(),C.end());}
        return GroundLightAt(M.X,M.Y,Sample(M.X,M.Y),Run.Crowns,Near,{});};
    for(int32 C=0;C<FMath::Min(256,Candidates.Num())&&Out.Num()<12;++C){const auto& Candidate=Candidates[C];TArray<double> Values;
        for(int32 I=0;I<=16;++I)Values.Add(At(Candidate.Start+Candidate.Dir*(2.*I)));
        // Require a genuine dense start, intermediate thinning and sustained field opening; never label a one-point crown gap a field.
        if(Values[0]>.30||Values[1]>.42||Values[14]<.72||Values[15]<.72||Values[16]<.72)continue;
        int32 Mid=0,Boundary=0;double Drop=0.;for(int32 I=1;I<17;++I){if(Values[I]>=.34&&Values[I]<=.67)++Mid;Drop=FMath::Max(Drop,Values[I-1]-Values[I]);if(TileAt(Candidate.Start+Candidate.Dir*(2.*I))!=TileAt(Candidate.Start+Candidate.Dir*(2.*(I-1))))++Boundary;}
        if(Mid<3||Boundary<1||Drop>.45)continue;
        if(Out.ContainsByPredicate([&](const FStudioCanopyTransectCandidate& Prior){return FVector2D::DistSquared(Prior.Start,Candidate.Start)<64.&&FVector2D::DotProduct(Prior.Direction,Candidate.Dir)>.80;}))continue;
        Out.Add({Candidate.Start,Candidate.Dir,MoveTemp(Values),Mid,Boundary});
    }
    // Planned candidates only. The actual walker, resident collision and full capsule sweep decide which one may begin the witness.
    UE_LOG(LogTemp,Display,TEXT("STUDIO_CANOPY_TRANSECT_CANDIDATES count=%d planner_not_optical=1"),Out.Num());return !Out.IsEmpty();
}
namespace MW=WildwoodStudio::MixedWalk;
bool AIsland::StudioCloverSurveySeed() const
{
    return StudioRun&&Ready&&WildwoodStudio::HanamiCloverPocketScope()&&StudioRun->Biome.Name()=="rosewater-hollow-v7"&&StudioRun->Field.GetRecipe().Seed==UINT64_C(0x48414e414d493031);
}
bool AIsland::StudioCloverSurveyRead(const FStudioCloverTarget& Target,FVector& Heel) const
{
    if(!StudioCloverSurveySeed()||!Surface)return false;
    const auto* Tile=StudioRun->NearTiles.Find(Target.Tile);
    if(!Tile||!Tile->IsValid())return false;
    const auto& T=**Tile;auto* Batch=Cast<UInstancedStaticMeshComponent>(T.CloverPocketComponent.Get());
    const auto* S=WildwoodStudio::HanamiThe8FloorNative::Source(3);
    if(!T.CloverPocketProcessed||T.CloverPocketCount<16||T.CloverPocketCount>32||T.CloverPocketIds!=Target.Digest||
       !Batch||!Batch->IsRegistered()||Batch->IsQueryCollisionEnabled()||Batch->bEvaluateWorldPositionOffset||
       Batch->GetInstanceCount()!=int32(T.CloverPocketCount)||!Batch->GetStaticMesh()||Batch->GetStaticMesh()->GetPathName()!=S->Mesh||
       !Batch->GetMaterial(0)||Batch->GetMaterial(0)->GetPathName()!=S->Material)return false;
    FTransform Pose;double Gap=0.,Bury=0.;
    if(Target.Index<0||Target.Index>=Batch->GetInstanceCount()||!Batch->GetInstanceTransform(Target.Index,Pose,true)||
       !Pose.GetScale3D().Equals(FVector::OneVector,.001)||!WildwoodStudio::CloverPocket::Supports(*Surface,Pose,Gap,Bury))return false;
    Heel=Pose.TransformPosition(FVector(0,0,S->RootPlaneCm));
    const auto P=GetActorTransform().InverseTransformPosition(Heel)*.01;
    const auto H=PopulationSite(*StudioRun,P.X,P.Y);
    // Complete registration previously required the exact native cherry halo,
    // light, collision and all six supports for this specific item. Recheck
    // unchanged native pose/root plus current physical terrain and source gates.
    return H.Valid&&H.Biome.Active&&H.Biome.HanamiFloor>.45&&!H.Wet&&!H.Channel&&H.WaterDepthM<=.001&&H.Slope<=.24&&H.NormalZ>=.95&&
        H.Moisture>=.28&&H.Moisture<=.80&&H.RockPotential<.42;
}
bool AIsland::StudioCloverSurveyTarget(const FVector2D& LocalM,FStudioCloverTarget& Out) const
{
    if(!StudioCloverSurveySeed())return false;
    const auto K=TileAt(LocalM);double Best=1.e9;bool Found=false;
    for(int32 DY=-1;DY<=1;++DY)for(int32 DX=-1;DX<=1;++DX){
        const auto Cell=K+FIntPoint(DX,DY);const auto* Entry=StudioRun->NearTiles.Find(Cell);
        if(!Entry||!Entry->IsValid())continue;const auto& T=**Entry;
        auto* Batch=Cast<UInstancedStaticMeshComponent>(T.CloverPocketComponent.Get());
        if(!T.CloverPocketProcessed||T.CloverPocketCount<16||!Batch||!Batch->IsRegistered())continue;
        const auto* S=WildwoodStudio::HanamiThe8FloorNative::Source(3);
        for(int32 I=0;I<int32(T.CloverPocketCount);++I){
            FTransform Pose;if(!Batch->GetInstanceTransform(I,Pose,true))continue;
            const FVector Estimated=Pose.TransformPosition(FVector(0,0,S->RootPlaneCm));
            const FVector P=GetActorTransform().InverseTransformPosition(Estimated)*.01;
            const double D=FVector2D::Distance(LocalM,FVector2D(P.X,P.Y));
            if(D<3.2||D>5.5)continue;const double Cost=FMath::Abs(D-4.);
            if(Cost>=Best)continue;
            FStudioCloverTarget Candidate{Cell,I,FVector::ZeroVector,T.CloverPocketIds};FVector Heel;
            if(!StudioCloverSurveyRead(Candidate,Heel)||FVector::Dist(Heel,Estimated)>.05)continue;
            Best=Cost;Candidate.Heel=Heel;Out=Candidate;Found=true;
        }
    }
    return Found;
}
bool AIsland::StudioMixedWalkPlans(TArray<FStudioMixedWalkRoute>& Out) const
{
    Out.Reset();if(!StudioRun||(!Ready&&!StudioRun->PreplanningOpenMeadow))return false;
    if(!StudioRun->ForestHummockRoute.IsEmpty()){
        FStudioMixedWalkRoute Cached;Cached.Points=StudioRun->ForestHummockRoute;Cached.Length=StudioRun->ForestHummockRouteLength;Out.Add(MoveTemp(Cached));return true;
    }
    if((WildwoodStudio::HanamiPreview02FieldSurvey()||WildwoodStudio::HanamiOpenMeadowWalkScope())&&!StudioRun->PreplanningOpenMeadow&&!StudioRun->OpenMeadowRoute.IsEmpty()){
        FStudioMixedWalkRoute Cached;Cached.Points=StudioRun->OpenMeadowRoute;Cached.Length=StudioRun->OpenMeadowLength;Out.Add(MoveTemp(Cached));return true;
    }
    const bool LongHanami=!StudioRun->PreplanningOpenMeadow&&(WildwoodStudio::HanamiPreview02LongWalk()||(WildwoodStudio::HanamiYoshinoCommandScope()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiAsyncLongWalk"))));
    const bool OpenMeadow=(WildwoodStudio::HanamiPreview02Scope()&&StudioRun->PreplanningOpenMeadow)||WildwoodStudio::HanamiPreview02FieldSurvey()||WildwoodStudio::HanamiOpenMeadowWalkScope();
    FString TraceHash;
    if(LongHanami&&FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiOwnerTrajectory="),TraceHash)){
        // Exact private actual owner path, not a fabricated development route.
        // Receipt bytes live only in the separately isolated test profile.
        const bool Prefix=TraceHash.Equals(TEXT("14417e02bec5f71502fde671b90fcb261f19e45a"),ESearchCase::IgnoreCase);FString Dir;if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||(!Prefix&&!TraceHash.Equals(TEXT("1b39ca7af06ef629a6fea4a16c3fb0dd0fdce54e"),ESearchCase::IgnoreCase)))return false;
        const FString File=Dir/TEXT("HanamiOwnerTrajectory.txt");TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.Num()<32||Bytes.Num()>8192)return false;
        uint8 TraceDigest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),TraceDigest);
        if(!BytesToHex(TraceDigest,20).Equals(TraceHash,ESearchCase::IgnoreCase))return false;
        for(uint8 B:Bytes)if(B!=10&&(B<32||B>126))return false;
        Bytes.Add(0);const FString Text(UTF8_TO_TCHAR(reinterpret_cast<const char*>(Bytes.GetData())));
        TArray<FString> Lines;Text.ParseIntoArrayLines(Lines,true);
        if(Prefix?(Lines.Num()!=27||Lines[0]!=TEXT("ROOT04_PRIVATE_NATIVE_PREFIX_V3")):(Lines.Num()!=59||Lines[0]!=TEXT("ROOT04_PRIVATE_DRY_ENDPOINTS_V2")))return false;
        FStudioMixedWalkRoute Route;int64 PreviousFrame=0;const auto Frame=GetActorTransform();
        for(int32 I=1;I<Lines.Num();++I){
            TArray<FString> Col;Lines[I].ParseIntoArray(Col,TEXT(","),false);int64 ActualFrame=0;double X=0.,Y=0.,Z=0.;
            if(Col.Num()!=4||!LexTryParseString(ActualFrame,*Col[0])||!LexTryParseString(X,*Col[1])||!LexTryParseString(Y,*Col[2])||!LexTryParseString(Z,*Col[3])||!FMath::IsFinite(X+Y+Z)||ActualFrame<=PreviousFrame)return false;
            PreviousFrame=ActualFrame;
            const FVector P=Frame.InverseTransformPosition(FVector(X,Y,Z))*.01;FStudioPlane Floor;
            const bool Valid=Query(*StudioRun,P.X,P.Y,Floor);
            if(!Valid||Floor.Site.Wet||Floor.Site.Channel||Floor.Site.DepthM>.001||P.Z-Floor.H<.5||P.Z-Floor.H>1.8){
                UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_OWNER_TRACE_REJECT index=%d source_frame=%lld valid=%d wet=%d channel=%d depth_m=%.9f source_floor_delta_m=%.9f"),I-1,ActualFrame,int32(Valid),int32(Floor.Site.Wet),int32(Floor.Site.Channel),Floor.Site.DepthM,P.Z-Floor.H);return false;
            }
            const FVector2D Q(P.X,P.Y);
            if(!Route.Points.IsEmpty()){const double D=FVector2D::Distance(Q,Route.Points.Last());if(D<1.2||D>9.)return false;Route.Length+=D;}
            Route.Points.Add(Q);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OWNER_TRACE_POINT index=%d source_frame=%lld local_m=%.6f,%.6f source_floor_delta_m=%.6f"),I-1,ActualFrame,Q.X,Q.Y,P.Z-Floor.H);
        }
        if(Prefix){
            if(Route.Points.Num()!=26||FMath::Abs(Route.Length-55.41789482413301)>.002)return false;
            for(int32 I=24;I>=0;--I){const FVector2D Q=Route.Points[I];Route.Length+=FVector2D::Distance(Q,Route.Points.Last());Route.Points.Add(Q);}
            if(Route.Points.Num()!=51||FMath::Abs(Route.Length-110.83578964826602)>.002)return false;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OWNER_TRACE_ADMITTED sha1=%s points=%d planned_m=%.6f historical_play_sample=1 dry_endpoint_route=1 native_prefix_backtrack=1 source_points=26 native_corridor_pending=1 release=0"),*TraceHash,Route.Points.Num(),Route.Length);
        }else{
            if(Route.Points.Num()!=58||FMath::Abs(Route.Length-126.85747004)>.002)return false;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OWNER_TRACE_ADMITTED sha1=%s points=%d planned_m=%.6f historical_play_sample=1 dry_endpoint_route=1 native_corridor_pending=1 release=0"),*TraceHash,Route.Points.Num(),Route.Length);
        }
        Out.Add(MoveTemp(Route));return true;
    }
    if(WildwoodStudio::HanamiYoshinoCommandScope()&&!LongHanami&&!OpenMeadow){
        const auto& W=StudioRun->HanamiWalk;if(!W.Found||!StudioRun->Crowns.Yoshino)return false;
        FStudioMixedWalkRoute R;R.Points.Add(FVector2D(W.Approach.X,W.Approach.Y));R.Points.Add(FVector2D(W.Grove.X,W.Grove.Y));R.Points.Add(FVector2D(W.Bank.X,W.Bank.Y));R.Points.Add(FVector2D(W.Grove.X,W.Grove.Y));R.Points.Add(FVector2D(W.Approach.X,W.Approach.Y));
        for(int32 I=1;I<R.Points.Num();++I)R.Length+=FVector2D::Distance(R.Points[I-1],R.Points[I]);
        Out.Add(MoveTemp(R));return true;
    }
    if((LongHanami||OpenMeadow)?!StudioRun->Crowns.Yoshino:(!WildwoodStudio::OakCohortCommandScope()||!StudioRun->Crowns.OakCohort))return false;
    if(LongHanami&&!OpenMeadow&&WildwoodStudio::HanamiPreview02Scope()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02AsyncRoute"))){
        auto& RouteOwner=*StudioRun;
        if(RouteOwner.LongRouteFinished){Out=RouteOwner.LongRouteCache;return !Out.IsEmpty();}
        if(!RouteOwner.LongRouteStarted){
            RouteOwner.LongRouteStarted=true;
            const auto* State=&RouteOwner;
            const bool LandscapeMemo=WildwoodStudio::HanamiPreview02LandscapeArm()!=WildwoodStudio::HanamiPreview02::LandscapeArm::Off;
            RouteOwner.PendingLongRoute=Async(EAsyncExecution::ThreadPool,[State,LandscapeMemo](){
                FWildwoodStudioRun::FPreparedLongRoute Prepared;
                const double Started=FPlatformTime::Seconds();
                const auto SourceSample=[&](double X,double Y){return PopulationSite(*State,X,Y);};
                std::optional<WildwoodStudio::RouteSampleMemo::Cache<WildwoodStudio::ForestArt::Site>> RouteMemo;
                if(LandscapeMemo)RouteMemo.emplace();
                const auto Sample=[&](double X,double Y){return RouteMemo?RouteMemo->Read(X,Y,SourceSample):SourceSample(X,Y);};
                const auto Cancel=[&](){return State->LongRouteCancel.load(std::memory_order_relaxed);};
                uint32 CompletedRouteTiles=0;
                const auto Tile=[&](int X,int Y,bool Canopy){const double At=FPlatformTime::Seconds();
                    auto Plan=MakeStudioArtPlanWithSample(*State,FIntPoint(X,Y),Canopy,false,true,Sample);Prepared.TileMs+=(FPlatformTime::Seconds()-At)*1000.;
                    ++CompletedRouteTiles;
                    if(CompletedRouteTiles%64u==0u)
                        UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_ASYNC_PROGRESS tiles=%u elapsed_ms=%.3f tile_plan_ms=%.3f canceled=%d immutable_source=1 fallback=0"),
                            CompletedRouteTiles,(FPlatformTime::Seconds()-Started)*1000.,Prepared.TileMs,int32(Cancel()));
                    return Plan;};
                Prepared.Plan=WildwoodStudio::MixedRoutePhysical::Build(Sample,Tile,Cancel,WildwoodStudio::ForestArt::Role::Yoshino);
                Prepared.PlanMs=(FPlatformTime::Seconds()-Started)*1000.;
                if(RouteMemo)UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_ASYNC_MEMO requests=%llu misses=%llu hits=%llu bytes=%llu exact_xy_bits=1 worker_local=1 canceled=%d fallback=0"),
                    uint64(RouteMemo->Requests()),uint64(RouteMemo->Misses()),uint64(RouteMemo->Hits()),uint64(RouteMemo->Bytes()),int32(Cancel()));
                return Prepared;
            });
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_ASYNC_PLAN_BEGIN jobs=1 immutable_source=1 fallback=0"));
            return false;
        }
        if(!RouteOwner.PendingLongRoute.IsValid()||!RouteOwner.PendingLongRoute.IsReady())return false;
        const auto Prepared=RouteOwner.PendingLongRoute.Consume();const auto& Result=Prepared.Plan;
        RouteOwner.LongRouteFinished=true;
        for(const auto& Candidate:Result.Routes){FStudioMixedWalkRoute Route;Route.Length=Candidate.Length;Route.OakStations=int32(Candidate.OakStations);
            for(const auto& P:Candidate.Points)Route.Points.Add(FVector2D(P.X,P.Y));RouteOwner.LongRouteCache.Add(MoveTemp(Route));}
        Out=RouteOwner.LongRouteCache;
        for(auto D:{Result.Coarse,Result.Fine})if(D.GridStepM)UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_SEARCH step_m=%d dry=%u oak_starts=%u components=%u largest_component=%u attempts=%u no_path=%u edge_tests=%u edge_rejected=%u max_geodesic_m=%.6f found=%u planner_only=1"),D.GridStepM,D.DryNodes,D.OakStarts,D.Components,D.LargestComponent,D.Attempts,D.NoPath,D.EdgeTests,D.EdgeRejected,D.LongestGeodesicM,D.Found);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_SEARCH reject_dry=%u reject_height=%u reject_side=%u reject_obstacle=%u planner_only=1"),Result.DryReject,Result.HeightReject,Result.SideReject,Result.ObstacleReject);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_PLANS candidates=%d cached_tiles=%u near_cached=%u planner_only=1"),Out.Num(),Result.CanopyTiles,Result.NearTiles);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_ASYNC_PLAN_COMPLETE plan_ms=%.3f tile_plan_ms=%.3f canceled=%d budget_truncated_tiles=%u cache_canopy=%u cache_near=%u candidates=%d fallback=0"),Prepared.PlanMs,Prepared.TileMs,int32(Result.Canceled),Result.BudgetTruncatedTiles,Result.CanopyTiles,Result.NearTiles,Out.Num());
        return !Result.Canceled&&!Out.IsEmpty();
    }
    const auto& Run=*StudioRun;using namespace WildwoodStudio::ForestArt;
    const auto Sample=[&](double X,double Y){return PopulationSite(Run,X,Y);};
    const auto Habitat=[&](MW::Point P){const auto H=Sample(P.X,P.Y);
        return MW::Habitat{Safe(H,.32,1.2)&&!H.Wet&&H.WaterDepthM<=.001&&H.RockPotential<.70,H.HeightM,H.CanopyPotential,H.Exposure};};
    TMap<FIntPoint,std::vector<Placement>> Cache,NearCache;
    const auto At=[&](FIntPoint K,bool Canopy)->const std::vector<Placement>&{
        auto& Layer=Canopy?Cache:NearCache;if(const auto* C=Layer.Find(K))return *C;
        const auto RoutePlan=[&](){
            if(!OpenMeadow)return MakeStudioArtPlan(Run,K,Canopy);
            // Only baseline actual source geometry contributes to diagnostic
            // route discovery. The candidate's additive grass cannot change
            // the selected camera/path or increase route planning cost.
            auto RouteCrowns=Run.Crowns;RouteCrowns.HanamiMeadowEcotone=false;RouteCrowns.HanamiBroadField=false;RouteCrowns.HanamiGroundGuildRecovery=false;RouteCrowns.HanamiLushGuild=false;
            const auto Clear=[&](const Placement& Item){return ClearStudioArt(Run,Item);};
            return PlanTile(Run.PopulationSeed,K.X,K.Y,Sample,Clear,&RouteCrowns,!Canopy,true,Canopy,Run.Biome.Active());
        };
        auto Plan=RoutePlan();
        std::erase_if(Plan.Items,[&](const Placement& P){return P.Interaction!=Contact::Trunk&&P.Interaction!=Contact::Obstacle&&!(OpenMeadow&&(Mature(P.Kind)||Young(P.Kind)||P.Group==Assembly::Midstory));});
        return Layer.Add(K,MoveTemp(Plan.Items));};
    const bool FrozenHumanFieldReplay=OpenMeadow&&WildwoodStudio::HanamiPreview02HumanLandforms()&&Run.Field.GetRecipe().Seed==WildwoodStudio::HanamiHumanLandforms::FrozenFieldSeed;
    const auto FrozenFieldTerrainReject=[&](const TCHAR* Reason,MW::Point P){if(!FrozenHumanFieldReplay)return;const auto Q=Sample(P.X,P.Y);UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_HUMAN_FROZEN_FIELD_REJECT reason=%s xy_m=%.6f,%.6f valid=%d wet=%d channel=%d depth=%.6f slope=%.6f rock=%.6f drainage=%.6f normal_z=%.6f exposure=%.6f release=0"),Reason,P.X,P.Y,int32(Q.Valid),int32(Q.Wet),int32(Q.Channel),Q.WaterDepthM,Q.Slope,Q.RockPotential,Q.DrainageDistanceM,Q.NormalZ,Q.Exposure);};
    uint32 DryReject=0,HeightReject=0,SideReject=0,ObstacleReject=0;
    const auto Edge=[&](MW::Point A,MW::Point B){
        const double Distance=MW::Distance(A,B);if(Distance<=0.)return false;
        const double DX=(B.X-A.X)/Distance,DY=(B.Y-A.Y)/Distance;
        const int32 Samples=FMath::CeilToInt(Distance);double Previous=Habitat(A).Height;
        for(int32 I=0;I<=Samples;++I){
            const MW::Point P{A.X+DX*Distance*I/Samples,A.Y+DY*Distance*I/Samples};const auto H=Habitat(P);
            if(!H.Dry){++DryReject;FrozenFieldTerrainReject(TEXT("center_dry"),P);return false;}if(FMath::Abs(H.Height-Previous)>.35){++HeightReject;FrozenFieldTerrainReject(TEXT("height_step"),P);return false;}Previous=H.Height;
            for(double Side:{-.65,.65})if(!Habitat({P.X-DY*Side,P.Y+DX*Side}).Dry){++SideReject;FrozenFieldTerrainReject(TEXT("shoulder_dry"),{P.X-DY*Side,P.Y+DX*Side});return false;}
            Placement Probe;Probe.X=P.X;Probe.Y=P.Y;Probe.HeelRadiusM=.75;Probe.Kind=Role::Grass;Probe.Interaction=Contact::Obstacle;
            const auto Cell=TileAt(FVector2D(P.X,P.Y));
            for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X)for(bool Canopy:{true,false})for(const auto& Art:At(Cell+FIntPoint(X,Y),Canopy))if((Art.Interaction==Contact::Trunk||Art.Interaction==Contact::Obstacle)&&PhysicalConflict(Probe,Art)){++ObstacleReject;if(FrozenHumanFieldReplay)UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_HUMAN_FROZEN_FIELD_OBSTACLE id=%016llx role=%u xy_m=%.6f,%.6f probe_xy_m=%.6f,%.6f release=0"),Art.Id,unsigned(Art.Kind),Art.X,Art.Y,P.X,P.Y);return false;}
        }
        return true;
    };
    if(OpenMeadow){
        const auto& Walk=Run.HanamiWalk;if(!Walk.Found||!Walk.MeadowFound)return false;
        // Actual adapted source field, existing real canopy source extents,
        // no altered geography, no teleport after one initial diagnostic seat.
        // Bounded radial search around the authored physical Meadow landmark.
        const auto LightAt=[&](MW::Point P){
            const auto Cell=TileAt(FVector2D(P.X,P.Y));std::vector<Placement> Canopies,Midstories;TSet<uint64> Seen;
            for(int32 CY=-1;CY<=1;++CY)for(int32 CX=-1;CX<=1;++CX)for(bool FarLayerQuery:{true,false})for(const auto& Art:At(Cell+FIntPoint(CX,CY),FarLayerQuery)){
                if(Seen.Contains(Art.Id))continue;
                if(Mature(Art.Kind)){Seen.Add(Art.Id);Canopies.push_back(Art);}
                else if(Art.Group==Assembly::Midstory){Seen.Add(Art.Id);Midstories.push_back(Art);}
            }
            return GroundLightAt(P.X,P.Y,Sample(P.X,P.Y),Run.Crowns,Canopies,Midstories);
        };
        MW::Point BestStart{},BestMiddle{},BestOpen{};double BestScore=-1.;int32 Tried=0,MarginRejected=0;
        const bool FieldOnly=WildwoodStudio::HanamiPreview02Scope()||WildwoodStudio::StudioOpenFieldOnlyScope();
        if(FieldOnly){

        // Fixed signed angles and physical path lengths, ranked before optical
        // rendering; root/plant population flags cannot choose a nicer camera.
        const auto SearchFieldOpen=[&](MW::Point Open,int32 Radius,double HeadingPhase,int32 FixedDirection){
            const auto OpenSite=Sample(Open.X,Open.Y);if(!Habitat(Open).Dry||OpenSite.Exposure<.48){FrozenFieldTerrainReject(TEXT("endpoint_dry_exposure"),Open);return;}
            const double EndLight=LightAt(Open);if(EndLight<.82||!WildwoodStudio::HanamiSpringHabitat::Meadow(OpenSite,EndLight)){if(FrozenHumanFieldReplay)UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_HUMAN_FROZEN_FIELD_LIGHT reason=endpoint light=%.6f release=0"),EndLight);return;}
            int32 OpenSamples=0;
            for(double OY:{-1.,0.,1.})for(double OX:{-1.,0.,1.}){
                const MW::Point Probe{Open.X+OX,Open.Y+OY};const auto ProbeSite=Sample(Probe.X,Probe.Y);
                if(WildwoodStudio::HanamiMeadowEcotone::OpenOpportunity(ProbeSite,LightAt(Probe),.5)>=WildwoodStudio::HanamiMeadowEcotone::OpenMinimumOpportunity)++OpenSamples;
            }
            if(OpenSamples<5){if(FrozenHumanFieldReplay)UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_HUMAN_FROZEN_FIELD_LIGHT reason=open_opportunity samples=%d release=0"),OpenSamples);return;}
            const auto TryDirection=[&](double Theta){
                const double VX=FMath::Cos(Theta),VY=FMath::Sin(Theta);
                const MW::Point Start{Open.X-16.*VX,Open.Y-16.*VY},Middle{Open.X-8.*VX,Open.Y-8.*VY};
                if(!Habitat(Start).Dry||!Habitat(Middle).Dry){FrozenFieldTerrainReject(TEXT("start_middle_dry"),!Habitat(Start).Dry?Start:Middle);return;}
                const double BeginLight=LightAt(Start),MiddleLight=LightAt(Middle);
                if(BeginLight>.77||EndLight-BeginLight<.16||MiddleLight<BeginLight-.06||MiddleLight>EndLight+.06){if(FrozenHumanFieldReplay)UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_HUMAN_FROZEN_FIELD_LIGHT reason=transition start=%.6f middle=%.6f end=%.6f release=0"),BeginLight,MiddleLight,EndLight);return;}
                ++Tried;if(!Edge(Start,Middle)||!Edge(Middle,Open))return;
                const double Score=EndLight-BeginLight-.01*Radius;
                if(Score>BestScore){BestScore=Score;BestStart=Start;BestMiddle=Middle;BestOpen=Open;}
            };
            if(FixedDirection>=0)TryDirection(2.*PI*FixedDirection/16.);
            else for(int32 Direction=0;Direction<16;++Direction)TryDirection(2.*PI*(Direction+HeadingPhase)/16.);
        };
        const auto SearchFieldRing=[&](int32 Radius,double EndpointPhase,double HeadingPhase){
            for(int32 AngleIndex=0;AngleIndex<16;++AngleIndex){
                if(Radius==0&&AngleIndex>0)continue;
                const double Angle=2.*PI*(AngleIndex+EndpointPhase)/16.,DX=FMath::Cos(Angle),DY=FMath::Sin(Angle);
                SearchFieldOpen({Walk.Meadow.X+Radius*DX,Walk.Meadow.Y+Radius*DY},Radius,HeadingPhase,-1);
            }
        };
        // Exact previously native path for this fixed mapped seed, not a new
        // route chosen after visual-only role changes. Re-admit its actual
        // current physical shoulders, root obstacles and crown light first.
        if(FrozenHumanFieldReplay){
            namespace H=WildwoodStudio::HanamiHumanLandforms;
            SearchFieldOpen({H::FrozenFieldOpen.X,H::FrozenFieldOpen.Y},4,0.,9);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_HUMAN_FROZEN_FIELD_ROUTE candidates=%d dry_reject=%u height_reject=%u side_reject=%u obstacle_reject=%u found=%d same_corridor=1 same_source_checks=1 release=0"),Tried,DryReject,HeightReject,SideReject,ObstacleReject,int32(BestScore>=0.));
            if(BestScore<0.)return false;
        }else{
        for(int32 Radius:{0,4,8})SearchFieldRing(Radius,0.,0.);
        // New physical terrain may invalidate every former straight corridor.
        // Preserve the legacy search and its whole admission predicate before
        // widening only this explicit HumanLandforms fixture search. No altered
        // grade, wet, light, source-obstacle or corridor-width requirements.
        if(BestScore<0.&&WildwoodStudio::HanamiPreview02HumanLandforms()){
            for(int32 Radius:{0,4,8,12,16,20,24}){
                const int32 Before=Tried;
                if(Radius>=12)SearchFieldRing(Radius,0.,0.);
                if(BestScore<0.)SearchFieldRing(Radius,0.,.5);
                if(BestScore<0.&&Radius>0)SearchFieldRing(Radius,.5,0.);
                if(BestScore<0.&&Radius>0)SearchFieldRing(Radius,.5,.5);
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_HUMAN_FIELD_ROUTE_SEARCH radius_m=%d additional_candidates=%d total_candidates=%d dry_reject=%u height_reject=%u side_reject=%u obstacle_reject=%u found=%d same_corridor=1 same_source_checks=1 release=0"),Radius,Tried-Before,Tried,DryReject,HeightReject,SideReject,ObstacleReject,int32(BestScore>=0.));
                if(BestScore>=0.)break;
            }
        }
        }
        if(BestScore<0.){UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_OPEN_MEADOW_ROUTE_HOLD candidates=%d dry_reject=%u height_reject=%u side_reject=%u obstacle_reject=%u"),Tried,DryReject,HeightReject,SideReject,ObstacleReject);return false;}

            UE_LOG(LogTemp,Display,TEXT("STUDIO_OPEN_FIELD_ONLY_PLAN verified_candidate_corridors=%d open_anchor_m=%.6f,%.6f cherry_margin_claim=0 native_residency_pending=1 release=0"),Tried,BestOpen.X,BestOpen.Y);
        }else{

        // Search actual planned Yoshino roots around the authored Meadow.
        // Real source placement, not a generic canopy-opacity surrogate.
        struct FMarginRoot{uint64 Id;MW::Point Point;double Distance;};
        TArray<FMarginRoot> Roots;TSet<uint64> RootIds;
        // Scan true mapped districts across the whole bounded physical world.
        // Cheap mapped-site prefilter first; this ranks search effort only,
        // never changes any ecology or physical acceptance.
        struct FFrontierTile{FIntPoint Key;double Score;};TArray<FFrontierTile> Frontier;
        for(int32 TY=-16;TY<16;++TY)for(int32 TX=-16;TX<16;++TX){
            double CherryShare=0.,OpenHint=0.;
            for(double OY:{2.,8.,14.})for(double OX:{2.,8.,14.}){
                const auto H=Sample(TX*16.+OX,TY*16.+OY);
                if(!H.Valid||H.Wet||H.Channel)continue;
                CherryShare=FMath::Max(CherryShare,H.Biome.YoshinoShare);
                if(H.Slope<.32&&H.RockPotential<.70&&H.Exposure>=.48)OpenHint=FMath::Max(OpenHint,H.Exposure*(1.-H.CanopyPotential));
            }
            if(CherryShare<=0.)continue;
            for(double D:{-24.,24.})for(bool EastWest:{true,false}){
                const auto H=Sample(TX*16.+8.+(EastWest?D:0.),TY*16.+8.+(EastWest?0.:D));
                if(H.Valid&&!H.Wet&&!H.Channel&&H.Slope<.32&&H.RockPotential<.70&&H.Exposure>=.48)OpenHint=FMath::Max(OpenHint,H.Exposure*(1.-H.CanopyPotential));
            }
            const double Distance=MW::Distance({Walk.Meadow.X,Walk.Meadow.Y},{TX*16.+8.,TY*16.+8.});
            Frontier.Add({FIntPoint(TX,TY),2.*OpenHint+.1*CherryShare-.0002*Distance});
        }
        Frontier.Sort([](const FFrontierTile&A,const FFrontierTile&B){return A.Score==B.Score?(A.Key.Y==B.Key.Y?A.Key.X<B.Key.X:A.Key.Y<B.Key.Y):A.Score>B.Score;});
        const int32 FrontierLimit=FMath::Min(196,Frontier.Num());
        for(int32 TileIndex=0;TileIndex<FrontierLimit;++TileIndex)
            for(const auto& Art:At(Frontier[TileIndex].Key,true))if(Art.Kind==Role::Yoshino&&!RootIds.Contains(Art.Id)){
                RootIds.Add(Art.Id);Roots.Add({Art.Id,{Art.X,Art.Y},MW::Distance({Walk.Meadow.X,Walk.Meadow.Y},{Art.X,Art.Y})});
            }
        // Preserve the ranked mapped frontier order rather than rediscovering
        // only the previously failed four nearest cherries at the old field.
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OPEN_MEADOW_FRONTIER map_tiles=%d tested_tiles=%d actual_source_roots=%d source_only=1 release=0"),Frontier.Num(),FrontierLimit,Roots.Num());
        const auto MixedMargin=[&](MW::Point P){
            const auto Cell=TileAt(FVector2D(P.X,P.Y));bool Cherry=false,Other=false;
            for(int32 CY=-2;CY<=2;++CY)for(int32 CX=-2;CX<=2;++CX)for(const auto& Art:At(Cell+FIntPoint(CX,CY),true)){
                if(MW::Distance(P,{Art.X,Art.Y})>14.25)continue; // retain actual 15m gate with walk error reserve
                Cherry|=Art.Kind==Role::Yoshino;Other|=Art.Kind==Role::Spruce||Art.Kind==Role::Aspen;
            }
            return Cherry&&Other;
        };
        const int32 Limit=FMath::Min(128,Roots.Num());
        for(int32 R=0;R<Limit;++R)for(int32 Direction=0;Direction<16;++Direction){
            const double Theta=2.*PI*Direction/16.,VX=FMath::Cos(Theta),VY=FMath::Sin(Theta);
            const auto& Root=Roots[R].Point;
            const MW::Point Start{Root.X+7.*VX,Root.Y+7.*VY},Middle{Root.X+15.*VX,Root.Y+15.*VY},Open{Root.X+23.*VX,Root.Y+23.*VY};
            const auto OpenSite=Sample(Open.X,Open.Y);if(!Habitat(Open).Dry||OpenSite.Exposure<.48||!Habitat(Start).Dry||!Habitat(Middle).Dry)continue;
            const double EndLight=LightAt(Open);if(EndLight<.82||!WildwoodStudio::HanamiSpringHabitat::Meadow(OpenSite,EndLight))continue;
            const double BeginLight=LightAt(Start),MiddleLight=LightAt(Middle);
            if(BeginLight>.77||EndLight-BeginLight<.16||MiddleLight<BeginLight-.06||MiddleLight>EndLight+.06)continue;
            if(!MixedMargin(Start)&&!MixedMargin(Middle)){++MarginRejected;continue;}
            int32 OpenSamples=0;
            for(double OY:{-1.,0.,1.})for(double OX:{-1.,0.,1.}){
                const MW::Point Probe{Open.X+OX,Open.Y+OY};const auto ProbeSite=Sample(Probe.X,Probe.Y);
                if(WildwoodStudio::HanamiMeadowEcotone::OpenOpportunity(ProbeSite,LightAt(Probe),.5)>=WildwoodStudio::HanamiMeadowEcotone::OpenMinimumOpportunity)++OpenSamples;
            }
            if(OpenSamples<5)continue;
            ++Tried;if(!Edge(Start,Middle)||!Edge(Middle,Open))continue;
            const double Score=EndLight-BeginLight-.001*Roots[R].Distance;
            if(Score>BestScore){BestScore=Score;BestStart=Start;BestMiddle=Middle;BestOpen=Open;}
        }
        if(BestScore<0.){UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_OPEN_MEADOW_ROUTE_HOLD actual_source_roots=%d tested_roots=%d mixed_margin_reject=%d candidates=%d dry_reject=%u height_reject=%u side_reject=%u obstacle_reject=%u"),Roots.Num(),Limit,MarginRejected,Tried,DryReject,HeightReject,SideReject,ObstacleReject);return false;}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OPEN_MEADOW_MARGIN_PLAN actual_source_roots=%d tested_roots=%d verified_candidate_corridors=%d mixed_source_near=1 source_distance_limit_m=14.25 open_anchor_m=%.6f,%.6f native_residency_pending=1 release=0"),Roots.Num(),Limit,Tried,BestOpen.X,BestOpen.Y);
        }
        FStudioMixedWalkRoute Route;for(const auto& P:{BestStart,BestMiddle,BestOpen,BestMiddle,BestStart}){
            const auto H=Sample(P.X,P.Y);const double L=LightAt(P);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OPEN_MEADOW_PLAN index=%d local_m=%.6f,%.6f planned_crown_light=%.6f exposure=%.6f moisture=%.6f height_m=%.6f dry=1 actual_optical_lux=0"),Route.Points.Num(),P.X,P.Y,L,H.Exposure,H.Moisture,H.HeightM);
            if(!Route.Points.IsEmpty())Route.Length+=FVector2D::Distance(Route.Points.Last(),FVector2D(P.X,P.Y));
            Route.Points.Add(FVector2D(P.X,P.Y));
        }
        if(FMath::Abs(Route.Length-32.)>.01)return false;
        Out.Add(MoveTemp(Route));return true;
    }
    const auto OakNear=[&](MW::Point P){const auto Cell=TileAt(FVector2D(P.X,P.Y));
        for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X)for(const auto& Art:At(Cell+FIntPoint(X,Y),true))if(Art.Kind==(LongHanami?Role::Yoshino:Role::OakCohort)&&FVector2D::DistSquared(FVector2D(P.X,P.Y),FVector2D(Art.X,Art.Y))<=225.)return true;return false;};
    MW::Diagnostics Coarse,Fine;for(const auto& Candidate:MW::Plan(Habitat,Edge,OakNear,&Coarse,&Fine)){
        FStudioMixedWalkRoute R;R.Length=Candidate.Length;R.OakStations=int32(Candidate.OakStations);for(const auto& P:Candidate.Points)R.Points.Add(FVector2D(P.X,P.Y));Out.Add(MoveTemp(R));}
    for(auto D:{Coarse,Fine})if(D.GridStepM)UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_SEARCH step_m=%d dry=%u oak_starts=%u components=%u largest_component=%u attempts=%u no_path=%u edge_tests=%u edge_rejected=%u max_geodesic_m=%.6f found=%u planner_only=1"),D.GridStepM,D.DryNodes,D.OakStarts,D.Components,D.LargestComponent,D.Attempts,D.NoPath,D.EdgeTests,D.EdgeRejected,D.LongestGeodesicM,D.Found);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_SEARCH reject_dry=%u reject_height=%u reject_side=%u reject_obstacle=%u planner_only=1"),DryReject,HeightReject,SideReject,ObstacleReject);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_PLANS candidates=%d cached_tiles=%d near_cached=%d planner_only=1"),Out.Num(),Cache.Num(),NearCache.Num());return !Out.IsEmpty();
}
bool WildwoodStudio::StudioMixedWalkPlansPending(const AIsland& Owner)
{
    const auto& Run=Owner.StudioRun;
    return Run&&Run->LongRouteStarted&&!Run->LongRouteFinished&&Run->PendingLongRoute.IsValid();
}
void WildwoodStudio::StudioCancelMixedWalkPlans(const AIsland& Owner)
{
    if(StudioMixedWalkPlansPending(Owner))Owner.StudioRun->LongRouteCancel.store(true,std::memory_order_relaxed);
}
namespace {
bool ReadMeadowStrip(const AIsland& Owner,const FWildwoodStudioRun& Run,UPrimitiveComponent& Terrain,const FVector2D& StationM,int32 Station){
    namespace D=WildwoodStudio::HanamiMeadowStripDiagnostic;namespace A=WildwoodStudio::ForestArt;namespace B=WildwoodStudio::HanamiBroadField;
    if(Run.OpenMeadowRoute.Num()!=5)return false;
    std::array<D::Point,5> Route{};for(int32 I=0;I<5;++I)Route[unsigned(I)]={Run.OpenMeadowRoute[I].X,Run.OpenMeadowRoute[I].Y};
    const auto Strip=D::Make(Route);if(!Strip.Valid)return false;
    // Only signed tiles touching the fixed 16m x 1m corridor. No world scan
    // and no per-frame planning/resampling. The native root is the actual
    // registered instance's source heel transformed by its actual pose.
    auto BoundsMin=D::At(Strip,0.,-.5),BoundsMax=BoundsMin;
    for(const double A0:{0.,Strip.LengthM})for(const double C0:{-.5,.5}){const auto P=D::At(Strip,A0,C0);BoundsMin.X=FMath::Min(BoundsMin.X,P.X);BoundsMin.Y=FMath::Min(BoundsMin.Y,P.Y);BoundsMax.X=FMath::Max(BoundsMax.X,P.X);BoundsMax.Y=FMath::Max(BoundsMax.Y,P.Y);}
    const FIntPoint Lo=TileAt(FVector2D(BoundsMin.X,BoundsMin.Y)),Hi=TileAt(FVector2D(BoundsMax.X,BoundsMax.Y));
    if((Hi.X-Lo.X+1)*(Hi.Y-Lo.Y+1)>6)return false;
    std::vector<D::RootRecord> Roots;bool Complete=true;TMap<FString,uint32> Sources;
    const auto ReadTile=[&](const FWildwoodStudioRun::FTileMap& Tiles,FIntPoint Key,bool HorizonOnly){
        const auto* Native=Tiles.Find(Key);if(!Native||!Native->IsValid()){Complete=false;return true;}
        for(const auto& Seat:(*Native)->SeatedItems)if(Seat.Kind==A::Role::Grass&&(!HorizonOnly||Seat.HorizonRoot)){
            // Initial root position is used only to cheaply skip unrelated
            // records; the included position must match actual registered HISM.
            const FVector Prior=Owner.GetActorTransform().InverseTransformPosition(Seat.InitialHeelWorld)*.01;
            const double PX=Prior.X-Strip.Start.X,PY=Prior.Y-Strip.Start.Y,Along=PX*Strip.UX+PY*Strip.UY,Cross=-PX*Strip.UY+PY*Strip.UX;
            if(Along<-.002||Along>Strip.LengthM+.002||FMath::Abs(Cross)>.502)continue;
            const auto* Batch=Cast<UHierarchicalInstancedStaticMeshComponent>(Seat.Component.Get());FTransform Pose;
            if(!Batch||!Batch->IsRegistered()||!Batch->GetStaticMesh()||Seat.StaticIndex<0||Seat.StaticIndex>=Batch->GetInstanceCount()||!Batch->GetInstanceTransform(Seat.StaticIndex,Pose,true))return false;
            const FVector Actual=Pose.TransformPosition(Seat.SourceHeel);if(!Seat.Id||FVector::Dist(Actual,Seat.InitialHeelWorld)>.1)return false;
            const FVector Local=Owner.GetActorTransform().InverseTransformPosition(Actual)*.01;if(D::Bin(Strip,{Local.X,Local.Y})<0)continue;
            const auto Kind=Seat.HorizonRoot?D::Kind::Horizon:Seat.HabitatRecoveryRoot?D::Kind::HabitatRecovery:Seat.BroadFieldRoot?D::Kind::BroadField:D::Kind::OrdinaryOrV9;
            const auto* Stock=B::Find(Seat.Variant);double Raw=-1.;
            // Only the independently measured original broad source is
            // labelled with its raw source projection (untransformed sum).
            if(Kind==D::Kind::BroadField){if(!Stock||!Pose.GetScale3D().Equals(FVector::OneVector,.001))return false;Raw=Stock->ProjectionM2;}
            const FBox NativeBox=Batch->GetStaticMesh()->GetBoundingBox().TransformBy(Pose*Owner.GetActorTransform().Inverse());const FVector Size=NativeBox.GetSize();const double Envelope=Size.X*Size.Y*.0001;
            if(!NativeBox.IsValid||!std::isfinite(Envelope)||Envelope<=0.)return false;
            Roots.push_back({Seat.Id,0u,std::numeric_limits<std::uint32_t>::max(),std::uint32_t(Kind),Seat.Variant,Local.X,Local.Y,Local.Z,Raw,Envelope});
            ++Sources.FindOrAdd(FString::Printf(TEXT("%u:%u:%s"),unsigned(Kind),Seat.Variant,*Batch->GetStaticMesh()->GetPathName()));
        }
        return true;
    };
    for(int Y=Lo.Y;Y<=Hi.Y;++Y)for(int X=Lo.X;X<=Hi.X;++X){
        if(!ReadTile(Run.NearTiles,FIntPoint(X,Y),false))return false;
        if(WildwoodStudio::HanamiPreview02HorizonCandidate()&&!ReadTile(Run.CanopyTiles,FIntPoint(X,Y),true))return false;
    }
    for(const auto& Pair:Sources)UE_LOG(LogTemp,Display,TEXT("STUDIO_MEADOW_STRIP_NATIVE_SOURCE station=%d role_variant_source=%s actual_root_centres=%u source_projection_not_optical=1"),Station,*Pair.Key,Pair.Value);
    const auto Sample=[&](double X,double Y){return PopulationSite(Run,X,Y);};
    return Run.SharedSward.StripWitness(Owner,Terrain,Strip,StationM,Station,Run.SpawnM,Run.SpawnYaw,Run.PopulationSeed,Run.Crowns,Sample,MoveTemp(Roots),Complete);
}
}
bool WildwoodStudio::HanamiKnownWoodCameraClamp(UWorld& World,const FVector& Start,const FVector& End,double ProbeRadiusCm,double& SafeCm)
{
    SafeCm=FVector::Distance(Start,End);
#if STUDIO_HANAMI_PASSAGE_PIN
    if(!IsInGameThread()||!HanamiPreview02CanopyPassage()||Start.ContainsNaN()||End.ContainsNaN()||SafeCm>1200.)return false;
    const auto Unknown=[](const TCHAR* Why){
        if(GFrameCounter%24==1)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_KNOWN_WOOD_CAMERA_EVAL complete=0 reason=%s known_hit=0 actual_camera_clamp=0 full_crown_clearance=0 release=0"),Why);
        return false;};
    const AIsland* Site=nullptr;for(TActorIterator<AIsland> It(&World);It;++It)if(It->StudioWorld&&It->Ready&&It->StudioRun){if(Site)return Unknown(TEXT("multiple_world_owners"));Site=*It;}
    if(!Site||!HanamiPassage::Private::AProfile.Valid())return Unknown(TEXT("no_ready_source_owner"));
    const auto& Run=*Site->StudioRun;const auto Frame=Site->GetActorTransform();const FVector L=Frame.InverseTransformPosition((Start+End)*.5)*.01;
    const FIntPoint Key=TileAt(FVector2D(L.X,L.Y));double First=1.;unsigned ActualTrees=0;bool Hit=false,StartsInside=false;
    const bool Stock=HanamiPreview02StockCanopyCamera();bool UpperEnvelope=false;unsigned EnvelopeTrees=0;
    for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){
        const FIntPoint K=Key+FIntPoint(X,Y);if(K.X< -16||K.X>=16||K.Y< -16||K.Y>=16)continue;
        const auto* Tile=Run.CanopyTiles.Find(K);if(!Tile||!Tile->IsValid())return Unknown(TEXT("incomplete_halo"));
        for(const auto& I:(**Tile).SeatedItems){
            if(I.Kind!=ForestArt::Role::Yoshino)continue;
            if(FVector::DistSquared2D(I.InitialHeelWorld,(Start+End)*.5)>FMath::Square(1500.))continue;
            if(I.Variant!=0)return Unknown(TEXT("unknown_source_variant")); // unreviewed source geometry cannot claim clearance
            const auto* Skin=Cast<UInstancedSkinnedMeshComponent>(I.Component.Get());FTransform Pose;
            if(!Skin||!Skin->IsRegistered()||!Skin->GetSkinnedAsset()||!I.SkinId.IsValid()||!Skin->GetInstanceTransform(I.SkinId,Pose,true)||!Pose.GetScale3D().Equals(FVector::OneVector,.0001))return Unknown(TEXT("native_pose_unavailable"));
            const FVector A=(Pose.InverseTransformPosition(Start)-I.SourceHeel)*.01,B=(Pose.InverseTransformPosition(End)-I.SourceHeel)*.01;
            if(Stock){
                // The exact actual registered original A source bounding box is
                // a conservative camera-envelope precaution, not a triangle hit.
                const auto* Asset=Skin->GetSkinnedAsset();
                if(Asset->GetPathName()!=TEXT("/Game/Megaplant_Library/Tree_Yoshino_Cherry/Tree_Yoshino_Cherry_01/SK_Yoshino_Cherry_01_A.SK_Yoshino_Cherry_01_A"))return Unknown(TEXT("stock_source_path"));
                const auto Box=Asset->GetBounds().GetBox();if(!Box.IsValid)return Unknown(TEXT("stock_native_bounds"));
                if(B.Z>1.8&&Box.ExpandBy(ProbeRadiusCm).IsInsideOrOn(Pose.InverseTransformPosition(End))){UpperEnvelope=true;++EnvelopeTrees;}
            }
            // Actual reviewed static lower wood, with a small motion margin; no full
            // deformed crown, unsupported leaves or above-slab visibility claim.
            const auto Q=HanamiPassage::KnownWoodCameraRay(HanamiPassage::Private::AProfile,{A.X,A.Y,A.Z},{B.X,B.Y,B.Z},FMath::Clamp(ProbeRadiusCm*.01+.08,.12,.40));
            if(!Q.Valid)return Unknown(TEXT("invalid_source_sweep"));++ActualTrees;Hit|=Q.Hit;StartsInside|=Q.StartsInside;First=FMath::Min(First,Q.Fraction);
        }
    }
    if(GFrameCounter%24==1)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_KNOWN_WOOD_CAMERA_EVAL complete=1 actual_registered_trees=%u known_hit=%d starts_inside=%d actual_camera_clamp=%d full_crown_clearance=0 release=0"),ActualTrees,int32(Hit),int32(StartsInside),int32(Hit&&!StartsInside));
    if(StartsInside)return false;
    if(Stock&&UpperEnvelope){
        const auto Ground=Site->SampleEnvironment(Start);if(!Ground.bValid||Ground.Water.Valid)return false;
        const auto C=HanamiStockCamera::ElevatedCrownCompression(Ground.FloorZ*.01,Start.Z*.01,End.Z*.01,SafeCm*.01,true);
        if(GFrameCounter%24==1)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_STOCK_CAMERA_CANDIDATE actual_registered_trees=%u upper_envelope_trees=%u ground_m=%.6f pivot_z_m=%.6f desired_z_m=%.6f desired_cm=%.6f conservative_fraction=%.6f policy_candidate=%d source_bounds_only=1 full_crown_clearance=0 release=0"),ActualTrees,EnvelopeTrees,Ground.FloorZ*.01,Start.Z*.01,End.Z*.01,SafeCm,C.Fraction,int32(C.Valid));
        if(C.Valid){
            const double Requested=SafeCm;SafeCm=FMath::Max(0.,Requested*FMath::Min(First,C.Fraction)-1.);
            if(SafeCm<80.)return false; // stock view remains if camera/body clearance cannot be preserved
            if(GFrameCounter%24==1)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_STOCK_CAMERA_ENVELOPE actual_registered_trees=%u upper_envelope_trees=%u ground_m=%.6f requested_z_m=%.6f chosen_z_m=%.6f requested_cm=%.6f chosen_cm=%.6f lower_known_hit=%d upper_triangle_hit_claim=0 stock_mutation=0 release=0"),ActualTrees,EnvelopeTrees,Ground.FloorZ*.01,End.Z*.01,(Start+(End-Start).GetSafeNormal()*SafeCm).Z*.01,Requested,SafeCm,int32(Hit));
            return true;
        }
    }
    if(!Hit)return false;
    SafeCm=FMath::Max(0.,SafeCm*First-1.);
    if(GFrameCounter%24==1)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_KNOWN_WOOD_CAMERA actual_registered_trees=%u known_hit=1 safe_cm=%.6f source_lower_slab_m=1.8 full_crown_clearance=0 stock_mutation=0 release=0"),ActualTrees,SafeCm);
    return true;
#else
    return false;
#endif
}
bool WildwoodStudio::HanamiActualForestEyeCover(const AIsland& Island,const FVector& Eye,const FVector& Aim,float& Local,float& Ahead)
{
    Local=Ahead=0.f;
    if(!IsInGameThread()||!Island.StudioRun||!Island.Ready||!Island.StudioWorld)return false;
    using namespace ForestArt;
    const auto& Run=*Island.StudioRun;
    const FVector P=Island.GetActorTransform().InverseTransformPosition(Eye)*.01;
    const FVector F=Island.GetActorTransform().InverseTransformVectorNoScale(Aim).GetSafeNormal2D();
    if(F.IsNearlyZero())return false;
    const FIntPoint Key=TileAt(FVector2D(P.X,P.Y));
    Ecology::GroundCrownLight C[3];const FVector Points[]={P,P+F*4.,P+F*8.};
    for(int Y=-2;Y<=2;++Y)for(int X=-2;X<=2;++X){
        const auto* Tile=Run.CanopyTiles.Find(Key+FIntPoint(X,Y));if(!Tile||!Tile->IsValid())return false;
        for(const auto& I:(**Tile).SeatedItems){
            if(!Mature(I.Kind))continue;
            const FVector Hint=Island.GetActorTransform().InverseTransformPosition(I.InitialHeelWorld)*.01;
            if(FVector::DistSquared2D(Hint,P)>FMath::Square(32.))continue;
            const auto* Skin=Cast<UInstancedSkinnedMeshComponent>(I.Component.Get());FTransform Pose;
            const auto* D=Run.Crowns.Scan(I.Kind,I.Variant);
            if(!Skin||!Skin->IsRegistered()||!Skin->GetSkinnedAsset()||!I.SkinId.IsValid()||!D||!D->Valid()||!Skin->GetInstanceTransform(I.SkinId,Pose,true))return false;
            const FVector Heel=Island.GetActorTransform().InverseTransformPosition(Pose.TransformPosition(I.SourceHeel))*.01;
            const auto Scale=Pose.GetScale3D();const double Yaw=FMath::DegreesToRadians(Island.GetActorTransform().InverseTransformRotation(Pose.GetRotation()).Rotator().Yaw);
            if(Heel.Z+D->HeightM*Scale.Z<=P.Z+1.)continue;
            const double Opacity=I.Kind==Role::Spruce?.87:.70;
            for(int J=0;J<3;++J)C[J].Add(Points[J].X-Heel.X,Points[J].Y-Heel.Y,D->WidthM*Scale.X,D->DepthM*Scale.Y,Yaw,Opacity);
        }
    }
    Local=float(1.-C[0].Transmission);Ahead=float(1.-.5*(C[1].Transmission+C[2].Transmission));return true;
}
// Read-only S06 station audit. Native instance transforms and exact source
// bounds are real; their horizontal envelope is NOT leaf opacity, render
// depth, or proof a forest passage is blocked. Existing physical walking
// and reverse-route witness retain that authority. No new stock or collision.
static void LogAstraUnderstoryScreen(const AIsland& Site,const FWildwoodStudioRun& Run,UPrimitiveComponent& Terrain,const FVector2D& LocalM,const TCHAR* Scene,int32 Station)
{
    using namespace WildwoodStudio;using namespace WildwoodStudio::ForestArt;namespace Screen=WildwoodStudio::AstraScreen;
    const auto Q=Run.Mesh.Query(LocalM.X,LocalM.Y);if(!Q.Valid||Q.Wet||Q.Channel||Q.DepthM>.001){UE_LOG(LogTemp,Display,TEXT("STUDIO_ASTRA_S06_HOLD scene=%s station=%d reason=dry_site"),Scene,Station);return;}
    const auto Frame=Site.GetActorTransform(),Inv=Frame.Inverse();
    const FVector Floor=Frame.TransformPosition(FVector(LocalM.X,LocalM.Y,Q.HeightM)*100.);FHitResult SeatHit;
    if(!Terrain.LineTraceComponent(SeatHit,Floor+FVector(0,0,200),Floor-FVector(0,0,200),FCollisionQueryParams::DefaultQueryParam)||SeatHit.GetComponent()!=&Terrain||FVector::Dist(SeatHit.ImpactPoint,Floor)>1.5){UE_LOG(LogTemp,Display,TEXT("STUDIO_ASTRA_S06_HOLD scene=%s station=%d reason=physical_floor"),Scene,Station);return;}
    const auto Relevant=[](Role R){return R==Role::SpruceYoung||R==Role::AspenYoung||R==Role::AlderYoung||R==Role::Fern||R==Role::ShrubMiddle||R==Role::ShrubFringe||R==Role::Nettle||R==Role::BeachRose;};
    std::vector<Screen::Box> Bounds;TSet<uint64> Ids;unsigned RefSkin=0,Static=0,Invalid=0;
    // Within a bounded root neighborhood. Do not enumerate distant canopy or
    // turn an omitted supplemental foliage system into an empty sightline.
    for(const auto& Row:Run.NearTiles){
        if(!Row.Value.IsValid())continue;
        for(const auto& Item:Row.Value->SeatedItems){
            if(!Relevant(Item.Kind)||FVector::DistSquared2D(Item.InitialHeelWorld,Floor)>FMath::Square(2600.))continue;
            auto* C=Item.Component.Get();FTransform Actual;FBox Source(ForceInit);FString Package;bool Skeletal=false;
            if(!C||!C->IsRegistered()||C->GetOwner()!=&Site||!Item.Id||Ids.Contains(Item.Id)){++Invalid;continue;}
            if(auto* Skin=Cast<UInstancedSkinnedMeshComponent>(C)){
                auto* Mesh=Skin->GetSkinnedAsset();if(!Mesh||!Item.SkinId.IsValid()||!Skin->GetInstanceTransform(Item.SkinId,Actual,true)){++Invalid;continue;}
                Source=Mesh->GetBounds().GetBox();Package=Mesh->GetOutermost()->GetName();Skeletal=true;
            }else if(auto* Batch=Cast<UHierarchicalInstancedStaticMeshComponent>(C)){
                auto* Mesh=Batch->GetStaticMesh().Get();if(!Mesh||Item.StaticIndex<0||Item.StaticIndex>=Batch->GetInstanceCount()||!Batch->GetInstanceTransform(Item.StaticIndex,Actual,true)){++Invalid;continue;}
                Source=Mesh->GetBoundingBox();Package=Mesh->GetOutermost()->GetName();
            }else{++Invalid;continue;}
            const TCHAR* Expected=SourcePackage(Item.Kind,Item.Variant);
            if(!Expected||Package!=Expected||Actual.ContainsNaN()||!Source.IsValid||!Actual.TransformPosition(Item.SourceHeel).Equals(Item.InitialHeelWorld,.1)){++Invalid;continue;}
            const FBox Local=Source.TransformBy(Actual).TransformBy(Inv);
            if(!Local.IsValid||Local.Min.ContainsNaN()||Local.Max.ContainsNaN()){++Invalid;continue;}
            Ids.Add(Item.Id);if(Skeletal)++RefSkin;else ++Static;
            Bounds.push_back({Local.Min.X*.01,Local.Min.Y*.01,Local.Min.Z*.01,Local.Max.X*.01,Local.Max.Y*.01,Local.Max.Z*.01,Item.Id,unsigned(Item.Kind)});
        }
    }
    const auto Habitat=PopulationSite(Run,LocalM.X,LocalM.Y);const auto Art=ArtSite(Run,LocalM.X,LocalM.Y);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_ASTRA_S06_STATION scene=%s station=%d xy_m=%.6f,%.6f root_ids=%d static=%u skeletal_ref=%u invalid=%u canopy_potential=%.6f mapped_closure=%.6f exposure=%.6f actual_floor=1 root_window_m=26 stock_unchanged=1 optical=0 supplemental_excluded=1"),Scene,Station,LocalM.X,LocalM.Y,Ids.Num(),Static,RefSkin,Invalid,Art.CanopyPotential,Habitat.Biome.Closure,Art.Exposure);
    for(int32 Height=0;Height<int32(Screen::Heights.size());++Height)for(unsigned Bearing=0;Bearing<Screen::Bearings;++Bearing){
        const double Angle=double(Bearing)*ForestArt::Pi/4.,DX=std::cos(Angle),DY=std::sin(Angle),Z=Q.HeightM+Screen::Heights[Height];
        const FVector Start=Frame.TransformPosition(FVector(LocalM.X,LocalM.Y,Z)*100.),End=Frame.TransformPosition(FVector(LocalM.X+DX*Screen::Reach,LocalM.Y+DY*Screen::Reach,Z)*100.);
        double Loaded=Screen::Reach;
        // Audit every tile along the segment; once a tile is absent, never
        // represent its unknown understory as open sky.
        for(double D=0.;D<=Screen::Reach;D+=.25){const auto* T=Run.NearTiles.Find(TileAt(FVector2D(LocalM.X+DX*D,LocalM.Y+DY*D)));if(!T||!T->IsValid()){Loaded=FMath::Max(0.,D-.25);break;}}
        FHitResult Hit,WorldHit;double Land=Screen::Reach,Solid=Screen::Reach;
        if(Terrain.LineTraceComponent(Hit,Start,End,FCollisionQueryParams::DefaultQueryParam)&&Hit.GetComponent()==&Terrain)Land=FVector::Dist(Start,Hit.ImpactPoint)*.01;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(AstraScreenSolid),true);if(const auto* PC=Site.GetWorld()->GetFirstPlayerController())if(const auto* Pawn=PC->GetPawn().Get())Params.AddIgnoredActor(Pawn);if(Site.GetWorld()->LineTraceSingleByChannel(WorldHit,Start,End,ECC_Visibility,Params)&&WorldHit.bBlockingHit)Solid=FVector::Dist(Start,WorldHit.ImpactPoint)*.01;
        Screen::Hit First;
        const double Known=std::min({Loaded,Land,Screen::Reach});
        if(Known>0.)for(const auto& B:Bounds)Screen::Nearest(First,Screen::Intersect(B,LocalM.X,LocalM.Y,Z,DX,DY,Known));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_ASTRA_S06_BEARING scene=%s station=%d height_m=%.2f bearing_deg=%u resident_reach_m=%.3f terrain_hit_m=%.3f physical_visibility_hit_m=%.3f nearest_root_id=%016llx role=%d envelope_hit_m=%.3f resident_ray_tiles_complete=%d proxy_only=1 optical=0"),Scene,Station,Screen::Heights[Height],Bearing*45u,Loaded,Land,Solid,First.Id,First.Id?int32(First.Role):-1,First.Id?First.Distance:-1.,int32(Loaded==Screen::Reach&&Invalid==0));
    }
}

bool AIsland::StudioMixedWalkWitness(const FVector2D& LocalM,int32 SampleIndex) const
{
    const bool Hanami=WildwoodStudio::HanamiYoshinoCommandScope();
    if(!StudioRun||!Ready||(!Hanami&&!WildwoodStudio::OakCohortCommandScope()))return false;
    int32 Near=0,Far=0;if(!StudioCoverageResident(LocalM,Near,Far))return false;
    const auto& Run=*StudioRun;const auto H=ArtSite(Run,LocalM.X,LocalM.Y);if(!H.Valid||H.Wet||H.Channel||H.WaterDepthM>.001)return false;
    if(WildwoodStudio::HanamiPreview02ArtSurfaceRiparianScope()&&Surface)LogAstraUnderstoryScreen(*this,Run,*Surface,LocalM,WildwoodStudio::HanamiPreview02FieldSurvey()?TEXT("FieldWalk"):TEXT("ForestWalk"),SampleIndex);
    if(WildwoodStudio::HanamiPreview02FieldSurvey()||WildwoodStudio::HanamiOpenMeadowWalkScope()){
        const auto ActualHabitat=PopulationSite(Run,LocalM.X,LocalM.Y);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_OPEN_MEADOW_STATION index=%d xy_m=%.6f,%.6f exposure=%.6f moisture=%.6f canopy_habitat=%.6f slope=%.6f dry=1 resident=1 actual_optical_lux=0"),SampleIndex,LocalM.X,LocalM.Y,ActualHabitat.Exposure,ActualHabitat.Moisture,ActualHabitat.CanopyPotential,ActualHabitat.Slope);
    }
    if(WildwoodStudio::HanamiPreview02SurveyScope()){
        const bool FieldSurvey=WildwoodStudio::HanamiPreview02FieldSurvey();
        const bool Candidate=WildwoodStudio::HanamiPreview02Has(WildwoodStudio::HanamiPreview02::BroadField);
        const auto Tile=TileAt(LocalM);int32 FieldRoots=0;uint64 FieldIds=0;double ClosestCm=MAX_dbl;
        const auto WorldFloor=GetActorTransform().TransformPosition(FVector(LocalM.X*100.,LocalM.Y*100.,H.HeightM*100.));
        for(int32 DY=-1;DY<=1;++DY)for(int32 DX=-1;DX<=1;++DX){
            const auto* Native=Run.NearTiles.Find(Tile+FIntPoint(DX,DY));if(!Native||!Native->IsValid())continue;
            for(const auto& Seat:(*Native)->SeatedItems)if(Seat.BroadFieldRoot){
                const auto* Batch=Cast<UHierarchicalInstancedStaticMeshComponent>(Seat.Component.Get());FTransform Pose;
                if(!Batch||!Batch->IsRegistered()||!Batch->GetStaticMesh()||Seat.StaticIndex<0||Seat.StaticIndex>=Batch->GetInstanceCount()||!Batch->GetInstanceTransform(Seat.StaticIndex,Pose,true))return false;
                const FVector Heel=Pose.TransformPosition(Seat.SourceHeel);const double Distance=FVector::Dist2D(Heel,WorldFloor);
                if(Distance>600.)continue;
                if(!Seat.Id||FVector::Dist(Heel,Seat.InitialHeelWorld)>.1)return false;
                ++FieldRoots;FieldIds^=WildwoodStudio::ForestArt::Mix(Seat.Id);ClosestCm=FMath::Min(ClosestCm,Distance);
            }
        }
        const auto DenseKey=WildwoodStudio::DenseLitter::FOwner::NativeKey(WildwoodStudio::DenseLitter::At(LocalM.X,LocalM.Y));
        const auto* DenseTile=Run.GroundLife.Dense.Tiles.Find(DenseKey);unsigned DenseActual=0;
        if(DenseTile)for(const auto& Weak:DenseTile->Groups){const auto* Group=Weak.Get();if(!Group||!Group->IsRegistered()||!Group->GetStaticMesh())return false;DenseActual+=unsigned(Group->GetInstanceCount());}
        if(DenseTile&&DenseActual!=DenseTile->Count)return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_SURVEY station=%d field_survey=%d candidate=%d local_m=%.6f,%.6f field_roots_within6m=%d field_ids=%016llx nearest_cm=%.6f dense_center_actual=%u dense_center_ids=%016llx physical=1 visible_claim=0"),SampleIndex,int32(FieldSurvey),int32(Candidate),LocalM.X,LocalM.Y,FieldRoots,FieldIds,FieldRoots?ClosestCm:-1.,DenseActual,DenseTile?DenseTile->Digest:uint64(0));
        if(!Run.SharedSward.Witness(GetWorld(),WindAt(GetWorld()->GetTimeSeconds()),LocalM,SampleIndex,FieldSurvey))return false;
        if(FieldSurvey&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02MeadowStripReadback"))&&(!Candidate||!Surface||!ReadMeadowStrip(*this,Run,*Surface,LocalM,SampleIndex)))return false;
        if(!Candidate&&(FieldRoots||DenseActual))return false;
        unsigned WildRoots=0;const bool WildArt=Run.WildGrass.Active();
        if(WildArt&&!Run.WildGrass.Witness(LocalM,SampleIndex,FieldSurvey,WildRoots))return false;
        if(Candidate&&FieldSurvey&&SampleIndex==2&&(WildArt?!WildRoots:!FieldRoots))return false;
        if(Candidate&&!FieldSurvey&&SampleIndex==0&&!DenseActual)return false;
    }
    if(Hanami&&SampleIndex==2){
        const auto& Layout=Run.Field.GetRosewaterLayout();
        // Read the actual registered water section and terrain collision from
        // the shared native witness. No independent landscape or fake stage.
        const auto HanamiWaterWitness=[&](const WildwoodStudio::Rosewater::Point& P,const TCHAR* Label){FStudioCoveragePoint Q;Q.LocalM=FVector2D(P.X,P.Y);return StudioHydraulicWaterWitness(Q,Label);};
        // Canonical optical comparisons use the genuine same known geography
        // station, not the player's frame-dependent walk termination point.
        // Prove the actual walked sample separately with the existing physical
        // dry/1.5cm collision criterion; no sample is silently snapped.
        const bool FixedHydraulicAnchor=WildwoodStudio::HanamiPreview02SurveyScope()||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiCanonicalEye"));
        const auto BankProbe=FixedHydraulicAnchor?WildwoodStudio::Rosewater::Point{Run.HanamiWalk.Bank.X,Run.HanamiWalk.Bank.Y,Run.HanamiWalk.Bank.Z}:WildwoodStudio::Rosewater::Point{LocalM.X,LocalM.Y,H.HeightM};
        if(FixedHydraulicAnchor){
            const auto ActualWalkSite=Run.Mesh.Query(LocalM.X,LocalM.Y);if(!ActualWalkSite.Valid||ActualWalkSite.Wet||ActualWalkSite.Channel||ActualWalkSite.DepthM>.001||!Surface)return false;
            const FVector ActualFloor=GetActorTransform().TransformPosition(FVector(LocalM.X*100.,LocalM.Y*100.,ActualWalkSite.HeightM*100.));FHitResult ActualWalkHit;
            if(!Surface->LineTraceComponent(ActualWalkHit,ActualFloor+FVector(0,0,200.),ActualFloor-FVector(0,0,200.),FCollisionQueryParams::DefaultQueryParam)||ActualWalkHit.GetComponent()!=Surface.Get())return false;
            const double ActualWalkError=FVector::Dist(ActualFloor,ActualWalkHit.ImpactPoint);FCoastalWater WalkContact{};double ActualWalkGroundCm=0.;
            if(ActualWalkError>1.5||!StudioGround(ActualFloor,ActualWalkGroundCm,&WalkContact,nullptr)||WalkContact.Valid||FMath::Abs(ActualWalkGroundCm-ActualWalkSite.HeightM*100.)>1.5)return false;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FIXED_HYDRAULIC_ANCHOR scene=HanamiBank nominal_m=%.9f,%.9f actual_walk_m=%.9f,%.9f actual_walk_error_cm=%.9f actual_walk_depth_m=%.9f actual_walk_collision=1 actual_walk_dry=1 fixed_geographic_sample=1 pawn_relocated=0"),BankProbe.X,BankProbe.Y,LocalM.X,LocalM.Y,ActualWalkError,ActualWalkSite.DepthM);
        }
        if(!HanamiWaterWitness(Layout.LakeCenter,TEXT("HanamiLakeCenter"))||!HanamiWaterWitness(Layout.FallsTop,TEXT("HanamiFallsTop"))||!HanamiWaterWitness(Layout.FallsFoot,TEXT("HanamiFallsFoot"))||!HanamiWaterWitness(Layout.OutletSill,TEXT("HanamiOutlet"))||
           !HanamiWaterWitness(BankProbe,TEXT("HanamiBank")))return false;
        const auto Seat=[&](const WildwoodStudio::Rosewater::Point& P,const TCHAR* Label){
            const auto Q=Run.Mesh.Query(P.X,P.Y);if(!Q.Valid||Q.Wet||Q.DepthM>.001||!Surface)return false;
            const FVector Floor=GetActorTransform().TransformPosition(FVector(P.X*100.,P.Y*100.,Q.HeightM*100.));FHitResult Hit;
            if(!Surface->LineTraceComponent(Hit,Floor+FVector(0,0,200.),Floor-FVector(0,0,200.),FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=Surface.Get())return false;
            const double Delta=FVector::Dist(Floor,Hit.ImpactPoint);FCoastalWater Contact{};double GroundCm=0.;
            if(Delta>1.5||!StudioGround(Floor,GroundCm,&Contact,nullptr)||Contact.Valid||FMath::Abs(GroundCm-Q.HeightM*100.)>1.5)return false;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DRY_GEOGRAPHY scene=%s xy_m=%.6f,%.6f height_m=%.6f error_cm=%.6f actual_collision=1 actual_dry=1 access_qualified=0"),Label,P.X,P.Y,Q.HeightM,Delta);return true;};
        if(!Seat(Layout.IslandCrown,TEXT("IslandCrown")))return false;
        const auto Top=Run.Mesh.Query(Layout.FallsTop.X,Layout.FallsTop.Y),Foot=Run.Mesh.Query(Layout.FallsFoot.X,Layout.FallsFoot.Y);
        if(!Top.Valid||!Foot.Valid||!Top.Wet||!Foot.Wet||Top.WaterM-Foot.WaterM<5.)return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WATER_HEAD top_m=%.6f foot_m=%.6f head_m=%.6f actual_contact=1 flow_solved=0"),Top.WaterM,Foot.WaterM,Top.WaterM-Foot.WaterM);
        // Separate strict optional survey. First walk remains the short native
        // approach/grove/bank/return; this is physical geography, NOT a claimed
        // boat landing, water flow solution, island tree, or second walk.
        if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiGeographySurvey"))){
            if(!Sea||!Sea->IsRegistered()||Sea->GetNumSections()!=WildwoodStudio::HydraulicSectionCount)return false;
            struct FSurveyPoint{FString Name;WildwoodStudio::Rosewater::Point P;bool Wet=false;WildwoodStudio::AdaptiveQuery Q;int32 NativeFaces=0;double NativeError=0.;};
            TArray<FSurveyPoint> Samples;
            const auto Add=[&](FString Name,WildwoodStudio::Rosewater::Point P,bool Wet){Samples.Add(FSurveyPoint{MoveTemp(Name),P,Wet,Run.Mesh.Query(P.X,P.Y),0,0.});};
            Add(TEXT("IslandCrown"),Layout.IslandCrown,false);Add(TEXT("IslandLanding"),Layout.IslandLanding,false);
            Add(TEXT("Meadow"),Layout.Meadow,false);Add(TEXT("Ridge"),Layout.Ridge,false);
            for(int32 I=0;I<16;++I){const double Angle=2.*PI*I/16.;Add(FString::Printf(TEXT("IslandRing%02d"),I),
                Layout.World(Layout.IX+1.35*Layout.IRX*FMath::Cos(Angle),Layout.IY+1.35*Layout.IRY*FMath::Sin(Angle)),true);}
            for(int32 I=0;I<5;++I){
                const double Up=(.30+.10*I)*Layout.E,Down=-(.30+.16*I)*Layout.E;
                Add(FString::Printf(TEXT("Inlet%02d"),I),Layout.World(WildwoodStudio::Rosewater::CenterX(Layout,Up),Up),true);
                Add(FString::Printf(TEXT("Outlet%02d"),I),Layout.World(WildwoodStudio::Rosewater::CenterX(Layout,Down),Down),true);
            }
            // Read every actual registered water triangle once and test XY
            // coverage at fixed geographic points; do not substitute the
            // source mesh/analytical water plane for rendered water geometry.
            const FTransform ActorFrame=GetActorTransform(),SeaFrame=Sea->GetComponentTransform();
            const auto CrossXY=[](FVector2D A,FVector2D B){return A.X*B.Y-A.Y*B.X;};
            for(int32 SectionIndex=0;SectionIndex<WildwoodStudio::HydraulicSectionCount;++SectionIndex){
                const auto* Section=Sea->GetProcMeshSection(SectionIndex);if(!Section||!Section->bSectionVisible||Section->bEnableCollision||Section->ProcIndexBuffer.Num()%3)return false;
                TArray<FVector> V;V.Reserve(Section->ProcVertexBuffer.Num());
                for(const auto& Vertex:Section->ProcVertexBuffer){const FVector P=ActorFrame.InverseTransformPosition(SeaFrame.TransformPosition(Vertex.Position))*.01;if(P.ContainsNaN())return false;V.Add(P);}
                for(int32 I=0;I<Section->ProcIndexBuffer.Num();I+=3){
                    const uint32 IA=Section->ProcIndexBuffer[I],IB=Section->ProcIndexBuffer[I+1],IC=Section->ProcIndexBuffer[I+2];
                    if(IA>=uint32(V.Num())||IB>=uint32(V.Num())||IC>=uint32(V.Num()))return false;
                    const FVector& A=V[int32(IA)];const FVector& B=V[int32(IB)];const FVector& C=V[int32(IC)];
                    const FVector2D AB(B.X-A.X,B.Y-A.Y),AC(C.X-A.X,C.Y-A.Y);const double Det=CrossXY(AB,AC);
                    if(FMath::Abs(Det)<1.e-12)continue;
                    for(auto& Sample:Samples){
                        if(Sample.P.X<FMath::Min3(A.X,B.X,C.X)-1.e-6||Sample.P.X>FMath::Max3(A.X,B.X,C.X)+1.e-6||Sample.P.Y<FMath::Min3(A.Y,B.Y,C.Y)-1.e-6||Sample.P.Y>FMath::Max3(A.Y,B.Y,C.Y)+1.e-6)continue;
                        const FVector2D AP(Sample.P.X-A.X,Sample.P.Y-A.Y);const double U=CrossXY(AP,AC)/Det,VV=CrossXY(AB,AP)/Det;
                        if(U< -1.e-7||VV< -1.e-7||U+VV>1.+1.e-7)continue;
                        ++Sample.NativeFaces;Sample.NativeError=FMath::Max(Sample.NativeError,FMath::Abs(A.Z+U*(B.Z-A.Z)+VV*(C.Z-A.Z)-Sample.Q.WaterM)*100.);
                    }
                }
            }
            bool SurveyOK=true;double PreviousInlet=-1.e9,PreviousOutlet=1.e9;
            for(const auto& Sample:Samples){
                const auto& Q=Sample.Q;const auto& P=Sample.P;const FVector Floor=ActorFrame.TransformPosition(FVector(P.X*100.,P.Y*100.,Q.HeightM*100.));FHitResult Hit;
                FCoastalWater Contact{};double GroundCm=0.;const bool FloorHit=Surface->LineTraceComponent(Hit,Floor+FVector(0,0,200.),Floor-FVector(0,0,200.),FCollisionQueryParams::DefaultQueryParam)&&Hit.GetComponent()==Surface.Get();
                const double GroundError=FloorHit?FVector::Dist(Floor,Hit.ImpactPoint):1.e9;
                const FVector At=ActorFrame.TransformPosition(FVector(P.X*100.,P.Y*100.,(Sample.Wet?Q.WaterM:Q.HeightM)*100.));
                const bool OwnerValid=StudioGround(At,GroundCm,&Contact,nullptr);const double OwnerError=OwnerValid?FMath::Abs(GroundCm-Q.HeightM*100.):1.e9;
                const double WaterError=Contact.Valid?FMath::Max(FMath::Abs(Contact.SurfaceZ-At.Z),FMath::Abs(Contact.MeanDepth-Q.DepthM*100.)):0.;
                bool Good=Q.Valid&&FloorHit&&OwnerValid&&GroundError<=1.5&&OwnerError<=1.5;
                if(Sample.Wet)Good=Good&&Q.Wet&&Q.DepthM>.20&&Sample.NativeFaces>0&&Sample.NativeError<=1.5&&Contact.Valid&&Contact.IsCreek&&!Contact.HasSwell&&WaterError<=1.5;
                else Good=Good&&!Q.Wet&&Q.DepthM<=.001&&Sample.NativeFaces==0&&!Contact.Valid;
                if(Sample.Name.StartsWith(TEXT("IslandRing")))Good=Good&&FMath::Abs(Q.WaterM-Layout.Stage)<=.015;
                if(Sample.Name.StartsWith(TEXT("Inlet"))){Good=Good&&Q.WaterM>=PreviousInlet-.015;PreviousInlet=Q.WaterM;}
                if(Sample.Name.StartsWith(TEXT("Outlet"))){Good=Good&&Q.WaterM<=PreviousOutlet+.015;PreviousOutlet=Q.WaterM;}
                const double Grade=Q.NZ>0.?FMath::Sqrt(Q.NX*Q.NX+Q.NY*Q.NY)/Q.NZ:1.e9;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_GEOGRAPHY_SURVEY_POINT name=%s xy_m=%.6f,%.6f expected_wet=%d actual_wet=%d height_m=%.6f water_m=%.6f depth_m=%.6f grade=%.6f native_water_faces=%d water_mesh_error_cm=%.6f terrain_error_cm=%.6f owner_error_cm=%.6f water_contact_error_cm=%.6f actual_collision=%d actual_contact=%d pass=%d access_qualified=0"),*Sample.Name,P.X,P.Y,int32(Sample.Wet),int32(Q.Wet),Q.HeightM,Q.WaterM,Q.DepthM,Grade,Sample.NativeFaces,Sample.NativeError,GroundError,OwnerError,WaterError,int32(FloorHit),int32(Contact.Valid),int32(Good));
                SurveyOK=SurveyOK&&Good;
            }
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_GEOGRAPHY_SURVEY_RESULT points=%d ring=16 dry=4 inlet=5 outlet=5 pass=%d physical_point_samples_only=1 walk_access=0 island_tree=0 optical_reveal=0 flow_solved=0 release=0"),Samples.Num(),int32(SurveyOK));
            if(!SurveyOK)return false;
        }

    }
    const auto K=TileAt(LocalM);unsigned Oaks=0,Props=0;double NearestOak=1.e9;TMap<FString,int32> Sources;TMap<FString,UTexture2D*> CherryTextures,OakTextures;
    for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X){
        const auto Cell=K+FIntPoint(X,Y);const auto* N=Run.NearTiles.Find(Cell);const auto* F=Run.CanopyTiles.Find(Cell);
        if(!N||!F||!N->IsValid()||!F->IsValid())return false;
        for(const auto& W:(**F).Components){
            auto* C=Cast<UInstancedSkinnedMeshComponent>(W.Get());if(!C||!C->IsRegistered()||!C->ComponentHasTag(TEXT("StudioNativeTree"))||!C->GetSkinnedAsset())continue;
            Sources.FindOrAdd(C->GetSkinnedAsset()->GetPathName())+=C->GetInstanceCount();
            if(!Hanami&&OakTextures.IsEmpty()&&C->GetSkinnedAsset()->GetPathName().EndsWith(TEXT("SK_English_Oak_Forest_01_A.SK_English_Oak_Forest_01_A"))){if(!WildwoodStudio::OakRuntimeMaterialEvidence::ReadPair(C->GetMaterial(0),C->GetMaterial(1),OakTextures))return false;}
            if(Hanami&&CherryTextures.IsEmpty()&&C->GetSkinnedAsset()->GetPathName().EndsWith(TEXT("SK_Yoshino_Cherry_01_A.SK_Yoshino_Cherry_01_A"))){
                const auto* Mesh=Cast<USkeletalMesh>(C->GetSkinnedAsset());if(!Mesh)return false;
                for(const auto& Slot:Mesh->GetMaterials())if(auto* Material=Slot.MaterialInterface.Get()){
                    TArray<UTexture*> Used;Material->GetUsedTextures(Used);
                    for(auto* T:Used)if(auto* Tex=Cast<UTexture2D>(T)){const FString Path=Tex->GetPathName();
                        if(Path.StartsWith(TEXT("/Game/Megaplant_Library/Tree_Yoshino_Cherry/"))&&Path.Contains(TEXT("T_Yoshino_Cherry_01_")))CherryTextures.FindOrAdd(Path)=Tex;}
                }
            }
        }
        for(const auto& Item:(**F).SeatedItems)if(Item.Kind==(Hanami?WildwoodStudio::ForestArt::Role::Yoshino:WildwoodStudio::ForestArt::Role::OakCohort)){
            if(!Item.Component.IsValid()||!Item.PhysicalCollider.IsValid())return false;
            const auto P=GetActorTransform().InverseTransformPosition(Item.InitialHeelWorld)*.01;NearestOak=FMath::Min(NearestOak,FVector2D::Distance(LocalM,FVector2D(P.X,P.Y)));++Oaks;}
        Props+=unsigned((**N).SeatedItems.Num());
    }
    if(Hanami){
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_RESIDENT station=%d cherry_count=%u nearest_cherry_m=%.6f near=%d far=%d"),SampleIndex,Oaks,NearestOak,Near,Far);
        if(Run.GroundLife.HanamiPetals.Requested){const auto& Petals=Run.GroundLife.HanamiPetals;if(!Petals.ReadyAt(K))return false;unsigned Count=0;for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X)Count+=Petals.CountAt(K+FIntPoint(X,Y));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_STATION station=%d local=%u near=%u initial_game_prior=1 airborne=0 optical_pending=1"),SampleIndex,Petals.CountAt(K),Count);}
        if(Oaks){
            if(CherryTextures.Num()!=4)return false;
            for(const auto& Pair:CherryTextures){
                const auto* Tex=Pair.Value;const bool Valid=Tex&&Tex->GetResource()&&!Tex->IsDefaultTexture()&&Tex->GetNumMips()>0&&Tex->GetNumResidentMips()>0;
                if(!Valid)return false;const auto Size=Tex->GetImportedSize();
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_TEXTURE station=%d path=%s imported=%dx%d platform=%dx%d resident=%d available=%d default=0 actual_bound=1 fully=%d forced=0"),SampleIndex,*Pair.Key,Size.X,Size.Y,Tex->GetSizeX(),Tex->GetSizeY(),Tex->GetNumResidentMips(),Tex->GetNumMips(),int32(Tex->GetNumResidentMips()==Tex->GetNumMips()));
            }
        }
    }
    if(!Hanami&&Oaks){
        if(OakTextures.Num()!=4)return false;
        for(const auto& Pair:OakTextures){const auto* Tex=Pair.Value;
            if(!Tex||!Tex->GetResource()||Tex->IsDefaultTexture()||Tex->GetNumMips()<=0||Tex->GetNumResidentMips()<=0)return false;
            const auto Size=Tex->GetImportedSize();
            UE_LOG(LogTemp,Display,TEXT("STUDIO_OAK_RUNTIME_TEXTURE station=%d path=%s imported=%dx%d platform=%dx%d resident=%d available=%d default=0 actual_bound=1 fully=%d forced=0"),
                SampleIndex,*Pair.Key,Size.X,Size.Y,Tex->GetSizeX(),Tex->GetSizeY(),Tex->GetNumResidentMips(),Tex->GetNumMips(),int32(Tex->GetNumResidentMips()==Tex->GetNumMips()));
        }
    }
    for(const auto& Pair:Sources)UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_SOURCE eye_station=%d source=%s instances=%d actual_registered=1"),SampleIndex,*Pair.Key,Pair.Value);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_RESIDENT station=%d xy=%.6f,%.6f near=%d far=%d source_count=%d oak_count=%u nearest_oak_m=%.6f near_seated=%u habitat_canopy=%.6f moisture=%.6f ground=1 optical_visibility=0"),SampleIndex,LocalM.X,LocalM.Y,Near,Far,Sources.Num(),Oaks,NearestOak,Props,H.CanopyPotential,H.Moisture);
    return Sources.Num()>0;
}
bool AIsland::StudioVendorInteractionPatch(const FVector2D& NearM,uint64 Wanted,WildwoodStudio::FStudioVendorInteractionPatch& Out) const
{
    return StudioRun&&Ready&&StudioRun->BermudaTrial.VendorInteractionPatch(NearM,Wanted,Out);
}
bool AIsland::StudioCanopyTransectWitness(const FVector2D& LocalM,int32 SampleIndex) const
{
    if(!StudioRun||!Ready)return false;const auto& Run=*StudioRun;using namespace WildwoodStudio::ForestArt;
    int32 Near=0,Far=0;if(!StudioCoverageResident(LocalM,Near,Far))return false;
    const auto Q=ArtSite(Run,LocalM.X,LocalM.Y);if(!Q.Valid||Q.Wet||Q.Channel||Q.WaterDepthM>.001)return false;
    const auto K=TileAt(LocalM);unsigned Counts[unsigned(Role::Count)]{};unsigned SignedNear=0,SignedFar=0;
    for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X){const auto Cell=K+FIntPoint(X,Y);
        const auto* N=Run.NearTiles.Find(Cell);const auto* F=Run.CanopyTiles.Find(Cell);if(!N||!F||!N->IsValid()||!F->IsValid())return false;
        for(const auto& Item:(**N).SeatedItems){if(!Item.Component.IsValid())return false;const auto Root=GetActorTransform().InverseTransformPosition(Item.InitialHeelWorld)*.01;
            if(FVector2D::DistSquared(LocalM,FVector2D(Root.X,Root.Y))<=36.)++Counts[unsigned(Item.Kind)];}
        ++SignedNear;++SignedFar;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CANOPY_TRANSECT_TILE sample=%d tile=%d,%d near_ids=%016llx near_pose=%08x near_items=%d far_ids=%016llx far_pose=%08x far_items=%d"),SampleIndex,Cell.X,Cell.Y,(**N).IdDigest,(**N).PoseDigest,(**N).SeatedItems.Num(),(**F).IdDigest,(**F).PoseDigest,(**F).SeatedItems.Num());
    }
    if(!Run.BermudaTrial.VendorWitness(LocalM,SampleIndex))return false;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_CANOPY_TRANSECT_RESIDENT sample=%d xy=%.6f,%.6f near=%d far=%d signed_near=%u signed_far=%u canopy_habitat=%.6f moisture=%.6f slope=%.6f rock=%.6f grass=%u fern=%u flower=%u shrub=%u nettle=%u moss=%u young=%u tuft=%u celandine=%u radius_m=6 actual_registered=1"),SampleIndex,LocalM.X,LocalM.Y,Near,Far,SignedNear,SignedFar,Q.CanopyPotential,Q.Moisture,Q.Slope,Q.RockPotential,Counts[unsigned(Role::Grass)],Counts[unsigned(Role::Fern)],Counts[unsigned(Role::Flower)],Counts[unsigned(Role::ShrubMiddle)]+Counts[unsigned(Role::ShrubFringe)],Counts[unsigned(Role::Nettle)],Counts[unsigned(Role::LivingMoss)],Counts[unsigned(Role::AspenYoung)]+Counts[unsigned(Role::SpruceYoung)]+Counts[unsigned(Role::AlderYoung)],Counts[unsigned(Role::GroundTuft)],Counts[unsigned(Role::GroundCelandine)]);return true;
}
bool AIsland::StudioCoverageProbe(int32 Kind,TArrayView<const FVector2D> Avoid,FStudioCoveragePoint& Out) const
{
    if(!StudioWorld||!StudioRun||!Ready||!WildwoodStudio::Visiting(GetWorld())||Kind<0||Kind>4)return false;
    const auto& Run=*StudioRun;const bool MappedWoodland=Kind==0&&WildwoodStudio::HanamiPreview02MappedWoodlandScope();struct FScored{double Rank;FStudioCoveragePoint Point;};TArray<FScored> Candidates;
    if(Kind==1&&WildwoodStudio::HanamiPreview02Scope()){
        if(!Run.HanamiWalk.Found)return false;
        const auto Sample=[&](double X,double Y){return Run.Mesh.Query(X,Y);};
        const auto Allow=[&](double X,double Y){const FVector2D M(X,Y);
            // Named mapped Bank is deliberately close to arrival; keep a distinct 12m anchor and original 28m separation from other geographic sites.
            if(FVector2D::DistSquared(M,Run.SpawnM)<FMath::Square(12.))return false;
            for(const auto& Prior:Avoid)if(FVector2D::DistSquared(M,Prior)<FMath::Square(28.))return false;
            return true;};
        const auto Bank=WildwoodStudio::MappedHydraulicAnchors::Bank({Run.HanamiWalk.Bank.X,Run.HanamiWalk.Bank.Y,Run.HanamiWalk.Bank.Z},Sample,Allow);
        if(!Bank)return false;const auto Q=ArtSite(Run,Bank->P.X,Bank->P.Y);
        Out=FStudioCoveragePoint{};Out.LocalM=FVector2D(Bank->P.X,Bank->P.Y);Out.PlannedArtM=Out.LocalM;
        Out.World=GetActorTransform().TransformPosition(FVector(Bank->P.X*100.,Bank->P.Y*100.,Q.HeightM*100.+112.));
        Out.HeightM=Q.HeightM;Out.Canopy=Q.CanopyPotential;Out.Fern=Q.FernPotential;Out.Rock=Q.RockPotential;Out.Moisture=Q.Moisture;
        Out.Exposure=Q.Exposure;Out.Slope=Q.Slope;Out.WetDistanceM=Bank->Distance;Out.LookYaw=Bank->YawDegrees;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_MAPPED_HYDRAULIC_ANCHOR scene=Bank xy_m=%.6f,%.6f wet_m=%.6f,%.6f source_dry=1 source_wet=1 native_seat_pending=1"),Bank->P.X,Bank->P.Y,Bank->Wet.X,Bank->Wet.Y);
        return true;
    }

    FString ShrubDir;const bool ShrubAnchor=WildwoodStudio::ShrubOptical::Scope(*const_cast<AIsland*>(this),ShrubDir);
    if(ShrubAnchor&&Kind==1&&Avoid.Num()>=4)return false;
    const bool ShelfSite=Kind==3&&FParse::Param(FCommandLine::Get(),TEXT("StudioRockShelfSiteWitness"));
    const bool ShelfTrial=FParse::Param(FCommandLine::Get(),TEXT("StudioRockShelfReliefTrial"));
    int32 ShelfX=0,ShelfY=0;
    const bool HasX=FParse::Value(FCommandLine::Get(),TEXT("StudioRockShelfSiteX="),ShelfX);
    const bool HasY=FParse::Value(FCommandLine::Get(),TEXT("StudioRockShelfSiteY="),ShelfY);
    if(ShelfSite&&(ShelfTrial?(HasX||HasY):(!HasX||!HasY||ShelfX%4||ShelfY%4||ShelfX< -216||ShelfX>216||ShelfY< -216||ShelfY>216)))return false;
    // The actual registered adaptive mesh retains exact baseline XY and index
    // topology. Reconstruct baseline at precisely its source triangle rather
    // than compare the non-linear analytical field at the face centroid.
    const auto ShelfDelta=[&](double X,double Y,double& Raise,std::size_t& Face){
        const auto Q=Run.Mesh.Query(X,Y);
        const auto& V=Run.Mesh.Vertices();const auto& I=Run.Mesh.Indices();
        if(!Q.Valid||Q.Wet||Q.Channel||Q.DepthM>.025||Q.Face>=I.size()/3)return false;
        Face=Q.Face;const auto& A=V[I[Face*3]];const auto& B=V[I[Face*3+1]];const auto& C=V[I[Face*3+2]];
        const double AX=Run.Mesh.X(A),AY=Run.Mesh.Y(A),BX=Run.Mesh.X(B)-AX,BY=Run.Mesh.Y(B)-AY,CX=Run.Mesh.X(C)-AX,CY=Run.Mesh.Y(C)-AY;
        const double Den=BX*CY-BY*CX;if(FMath::Abs(Den)<1.e-12)return false;
        const double VB=((X-AX)*CY-(Y-AY)*CX)/Den,VC=(BX*(Y-AY)-BY*(X-AX))/Den,VA=1.-VB-VC;
        if(VA< -1.e-9||VB< -1.e-9||VC< -1.e-9)return false;
        const auto Base=[&](const auto& Vertex){return double(float(Run.Field.SurfaceSample(Run.Mesh.X(Vertex),Run.Mesh.Y(Vertex)).HeightM));};
        Raise=Q.HeightM-(VA*Base(A)+VB*Base(B)+VC*Base(C));
        return std::isfinite(Raise)&&(ShelfTrial?(Raise>.05&&Raise<=.24001):FMath::Abs(Raise)<.0001);
    };
    const int32 CandidateStep=ShelfSite||(ShrubAnchor&&Kind==1)?4:8;
    for(int32 Y=-216;Y<=216;Y+=CandidateStep)for(int32 X=-216;X<=216;X+=CandidateStep)
    {
        const FVector2D M(X,Y);
        if(ShelfSite&&!ShelfTrial&&(X!=ShelfX||Y!=ShelfY))continue;
        if(FVector2D::DistSquared(M,Run.SpawnM)<FMath::Square(36.))continue;
        if(Kind==4&&Avoid.Num()>0&&FVector2D::DistSquared(M,Avoid[0])<FMath::Square(128.))continue;
        bool Separated=true;for(const auto& A:Avoid)if(FVector2D::DistSquared(M,A)<FMath::Square(28.)){Separated=false;break;}if(!Separated)continue;
        const auto Q=ArtSite(Run,X,Y);
        if(!Q.Valid||Q.Wet||Q.Channel||Q.WaterDepthM>.025||Q.NormalZ<.83||Q.HeightM<1.5)continue;
        double Rank=0.,Wet=0.,LookYaw=Kind*37.;
        if(Kind==0){if(MappedWoodland){const auto H=PopulationSite(Run,X,Y);if(!WildwoodStudio::HanamiMappedWoodland::Eligible(Q,H))continue;Rank=WildwoodStudio::HanamiMappedWoodland::Rank(Q,H);if(WildwoodStudio::HanamiPreview02HumanLandforms()&&Run.Field.GetRecipe().Seed==WildwoodStudio::HanamiHumanLandforms::FrozenFieldSeed&&X==-72&&Y==-72)Rank+=100.;}else{if(Q.CanopyPotential<.5||Q.Moisture<.48||Q.FernPotential<.42)continue;Rank=Q.CanopyPotential+.45*Q.FernPotential+.20*Q.Moisture;}}
        if(Kind==1){
            if(ShrubAnchor){if(!ShrubHabitat(Q))continue;
                // Balanced moisture and partial light, moderate slope, low
                // bare mineral rock. These are rank only; final exact dry
                // root, support ring, registered halo and collision still gate.
                Rank=3.-FMath::Abs(Q.Moisture-.62)-FMath::Abs(Q.CanopyPotential-.48)-FMath::Abs(Q.Exposure-.55)-Q.Slope-Q.RockPotential*.5;
            }else{
            if(Q.DrainageDistanceM>16.)continue;
            Wet=99.;
            for(double D:{2.,4.,6.,8.,12.})for(const FVector2D V:{FVector2D(1,0),FVector2D(-1,0),FVector2D(0,1),FVector2D(0,-1),FVector2D(.707,.707),FVector2D(-.707,.707),FVector2D(.707,-.707),FVector2D(-.707,-.707)})
            {
                const auto W=ArtSite(Run,X+V.X*D,Y+V.Y*D);
                if(W.Valid&&W.Channel&&W.WaterDepthM>.1&&D<Wet){Wet=D;LookYaw=FMath::RadiansToDegrees(FMath::Atan2(V.Y,V.X));}
            }
            if(Wet>12.)continue;Rank=1.-Wet/12.+.2*Q.Moisture;
            if(FParse::Param(FCommandLine::Get(),TEXT("StudioHydraulicWitness"))&&X==32&&Y==24){
                // Actual prior 59c Bank anchor; only the ordinary dry/wet
                // habitat candidate path above can admit it. Previous view
                // was toward negative Y; retain that heading if wet remains.
                Rank+=100.;
                for(double D:{2.,4.,6.,8.,12.}){const auto W=ArtSite(Run,X,Y-D);if(W.Valid&&W.Channel&&W.WaterDepthM>.1){LookYaw=-90.;break;}}
            }
            }
        }
        if(Kind==2){if(Q.Moisture>.60||Q.Slope<.05||Q.Slope>.60||Q.CanopyPotential<.35)continue;Rank=Q.CanopyPotential+.5*(1.-Q.Moisture)+.2*Q.Slope;}
        if(Kind==3){
            if(Q.Slope<.16||Q.Slope>(ShelfSite?.60:.65)||Q.Exposure<.5||Q.CanopyPotential>.52)continue;
            Rank=Q.Exposure+.5*Q.Slope-.35*Q.CanopyPotential;
            if(ShelfSite){double Raise=0.;std::size_t Face=0;if(Q.NormalZ<.87||Q.DrainageDistanceM<10.||!ShelfDelta(X,Y,Raise,Face))continue;Rank=ShelfTrial?100.*Raise+Rank:Rank;}
        }
        if(Kind==4){
            // Unbiased deterministic off-trail catalogue sample; do not rank
            // by attractive art or favorable lighting.
            Rank=double(WildwoodStudio::Mix64(StudioSeed^uint64(uint32(X))^(uint64(uint32(Y))<<32))>>11)*(1./9007199254740992.);
        }
        FStudioCoveragePoint Candidate;
        Candidate.LocalM=M;Candidate.World=GetActorTransform().TransformPosition(FVector(X*100.,Y*100.,Q.HeightM*100.+112.));
        Candidate.HeightM=Q.HeightM;Candidate.Canopy=Q.CanopyPotential;Candidate.Fern=Q.FernPotential;
        Candidate.Rock=Q.RockPotential;Candidate.Moisture=Q.Moisture;Candidate.Exposure=Q.Exposure;
        Candidate.Slope=Q.Slope;Candidate.WetDistanceM=Wet;Candidate.LookYaw=LookYaw;
        Candidate.PlannedArtM=M;Candidates.Add({Rank,Candidate});
    }
    Candidates.Sort([](const FScored& A,const FScored& B){return A.Rank>B.Rank;});
    const auto Sample=[&](double X,double Y){return PopulationSite(Run,X,Y);};
    const auto Clear=[&](const WildwoodStudio::ForestArt::Placement& P){
        return ClearStudioArt(Run,P);
    };
    // Same canonical mapped woodland camera in future rich and reference arms.
    auto WoodlandMetrics=Run.Crowns;WoodlandMetrics.HanamiLushGuild=false;WoodlandMetrics.HorizonCaptureHalo=false;
    TMap<FIntPoint,std::vector<WildwoodStudio::ForestArt::Placement>> WoodlandCanopies;
    for(int32 I=0;I<FMath::Min(48,Candidates.Num());++I){
        auto Candidate=Candidates[I].Point;
        if(ShrubAnchor&&Kind==1){
            FVector Seat;
            if(!StudioCoverageSeat(Candidate.LocalM,nullptr,Seat)){UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_ANCHOR rank=%d xy_m=%.3f,%.3f admitted=0 reason=walker_seat"),I,Candidate.LocalM.X,Candidate.LocalM.Y);continue;}
            const FVector LocalSeat=GetActorTransform().InverseTransformPosition(Seat)*.01;const auto H=ArtSite(Run,Candidate.LocalM.X,Candidate.LocalM.Y);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_ANCHOR rank=%d xy_m=%.3f,%.3f walker_m=%.3f,%.3f canopy=%.6f moisture=%.6f exposure=%.6f slope=%.6f rock=%.6f drainage=%.6f admitted=1 root_pending=1"),I,Candidate.LocalM.X,Candidate.LocalM.Y,LocalSeat.X,LocalSeat.Y,H.CanopyPotential,H.Moisture,H.Exposure,H.Slope,H.RockPotential,H.DrainageDistanceM);
        }
        if(Kind==0||Kind==2){
            using namespace WildwoodStudio::ForestArt;
            const FIntPoint Tile=TileAt(Candidate.LocalM);
            const auto Plan=PlanTile(Run.PopulationSeed,Tile.X,Tile.Y,Sample,Clear,MappedWoodland?&WoodlandMetrics:&Run.Crowns,true,true,false,Run.Biome.Active());
            const Placement* Match=nullptr;double Best=FMath::Square(6.);std::vector<Placement> CrownRows;
            unsigned PlannedCherry=0,PlannedSpruce=0,PlannedAspen=0;
            if(MappedWoodland){
                for(int Y=-2;Y<=2;++Y)for(int X=-2;X<=2;++X){const FIntPoint K=Tile+FIntPoint(X,Y);auto* Cached=WoodlandCanopies.Find(K);
                    if(!Cached){auto Far=PlanTile(Run.PopulationSeed,K.X,K.Y,Sample,Clear,&WoodlandMetrics,false,true,true,Run.Biome.Active());if(Far.Truncated)return false;std::erase_if(Far.Items,[](const Placement& P){return !Mature(P.Kind);});Cached=&WoodlandCanopies.Add(K,MoveTemp(Far.Items));}
                    for(const auto& P:*Cached)if(FVector2D::DistSquared(Candidate.LocalM,FVector2D(P.X,P.Y))<=FMath::Square(WildwoodStudio::HanamiMappedWoodland::RadiusM))CrownRows.push_back(P);
                }
                if(CrownRows.size()<WildwoodStudio::HanamiMappedWoodland::MinimumMature)continue;
                for(const auto& Crown:CrownRows){PlannedCherry+=unsigned(Crown.Kind==Role::Yoshino);PlannedSpruce+=unsigned(Crown.Kind==Role::Spruce);PlannedAspen+=unsigned(Crown.Kind==Role::Aspen);}
                if(WildwoodStudio::HanamiPreview02HumanLandforms()&&!WildwoodStudio::HanamiMappedWoodland::DistinctThreeFamilies(PlannedCherry,PlannedSpruce,PlannedAspen)){
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_MIXED_SITE_PLAN_REJECT xy_m=%.6f,%.6f planned_cherry=%u planned_spruce=%u planned_aspen=%u population_unchanged=1 release=0"),Candidate.LocalM.X,Candidate.LocalM.Y,PlannedCherry,PlannedSpruce,PlannedAspen);continue;
                }
            }
            for(const auto& P:Plan.Items){
                const bool RoleMatch=Kind==0?P.Kind==Role::Fern:(P.Kind==Role::Root||P.Kind==Role::Deadwood||P.Kind==Role::Stump);
                if(!RoleMatch)continue;
                const double D=FVector2D::DistSquared(Candidate.LocalM,FVector2D(P.X,P.Y));
                if(D>=1.&&D<Best){if(MappedWoodland){const FVector2D Direction=(FVector2D(P.X,P.Y)-Candidate.LocalM).GetSafeNormal();WildwoodStudio::HanamiMappedWoodland::Count Counts;for(const auto& C:CrownRows)Counts.Add(C.X-Candidate.LocalM.X,C.Y-Candidate.LocalM.Y,Direction.X,Direction.Y);if(!Counts.Suitable())continue;}Best=D;Match=&P;}
            }
            if(!Match)continue;
            Candidate.PlannedArtM=FVector2D(Match->X,Match->Y);Candidate.PlannedRole=int32(Match->Kind);Candidate.PlannedArtId=Match->Id;
            const FVector2D D=Candidate.PlannedArtM-Candidate.LocalM;Candidate.LookYaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
            if(MappedWoodland){const auto Raw=ArtSite(Run,Candidate.LocalM.X,Candidate.LocalM.Y),Mapped=PopulationSite(Run,Candidate.LocalM.X,Candidate.LocalM.Y);const auto Direction=D.GetSafeNormal();WildwoodStudio::HanamiMappedWoodland::Count Counts;for(const auto& C:CrownRows){Counts.Add(C.X-Candidate.LocalM.X,C.Y-Candidate.LocalM.Y,Direction.X,Direction.Y);UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WOODLAND_PLANNED_ROOT id=%016llx role=%u variant=%u xy_m=%.6f,%.6f"),static_cast<unsigned long long>(C.Id),unsigned(C.Kind),C.Variant,C.X,C.Y);}UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WOODLAND_SOURCE xy_m=%.6f,%.6f raw_canopy=%.6f mapped_canopy=%.6f mapped_density=%.6f mapped_closure=%.6f mapped_grass=%.6f bound=%.6f planned_mature=%u planned_forward=%u planned_cherry=%u planned_spruce=%u planned_aspen=%u actual_pending=1 diagnostic_only=1"),Candidate.LocalM.X,Candidate.LocalM.Y,Raw.CanopyPotential,Mapped.CanopyPotential,Mapped.Biome.Density,Mapped.Biome.Closure,Mapped.Biome.Grass,Mapped.Biome.Conifer+Mapped.Biome.Pioneer+Mapped.Biome.YoshinoShare,Counts.Mature,Counts.Forward,PlannedCherry,PlannedSpruce,PlannedAspen);}

        }
        // The exact shelf comparison uses an unbiased deterministic
        // off-trail candidate order. A point may satisfy the mathematical
        // habitat normal threshold yet have no physically valid pawn seat
        // within the existing corridor search. Never change the terrain,
        // collision, radius, or seat thresholds to rescue a diagnostic.
        if(Kind==4&&FParse::Param(FCommandLine::Get(),TEXT("StudioRockShelfSiteWitness"))){
            FVector Seat;
            if(!StudioCoverageSeat(Candidate.LocalM,nullptr,Seat)){
                UE_LOG(LogTemp,Display,TEXT("STUDIO_ROCK_SHELF_OFFTRAIL_SEAT rank=%d nominal_m=%.3f,%.3f admitted=0 reason=existing_actual_seat_rejected"),I,Candidate.LocalM.X,Candidate.LocalM.Y);
                continue;
            }
            const FVector LocalSeat=GetActorTransform().InverseTransformPosition(Seat)*.01;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_ROCK_SHELF_OFFTRAIL_SEAT rank=%d nominal_m=%.3f,%.3f admitted=1 actual_seat_m=%.3f,%.3f"),I,Candidate.LocalM.X,Candidate.LocalM.Y,LocalSeat.X,LocalSeat.Y);
        }
        if(ShelfSite){
            double Raise=0.;std::size_t Face=0;
            FVector Seat;if(!ShelfDelta(Candidate.LocalM.X,Candidate.LocalM.Y,Raise,Face)||!StudioCoverageSeat(Candidate.LocalM,nullptr,Seat))continue;
            const FVector LocalSeat=GetActorTransform().InverseTransformPosition(Seat)*.01;
            if(FVector2D::Distance(Candidate.LocalM,FVector2D(LocalSeat.X,LocalSeat.Y))>.05)continue;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_ROCK_SHELF_SITE trial=%d xy_m=%.3f,%.3f source_face=%llu physical_height_m=%.6f raise_m=%.6f seat_xy_m=%.3f,%.3f dry=1 exact_collision=1"),
                int32(ShelfTrial),Candidate.LocalM.X,Candidate.LocalM.Y,static_cast<uint64>(Face),Candidate.HeightM,Raise,LocalSeat.X,LocalSeat.Y);
        }
        Out=Candidate;return true;
    }
    return false;
}
bool AIsland::StudioCoverageResident(const FVector2D& LocalM,int32& Near,int32& Canopy,bool LogMissing) const
{
    if(!StudioRun||!Ready)return false;
    const auto& Run=*StudioRun;Near=Run.NearTiles.Num();Canopy=Run.CanopyTiles.Num();
    if(Run.ColdPlanning)return false; // full halo AND drained cold work before reveal/route
    const FIntPoint K=TileAt(LocalM);
    if(!Run.WildGrass.ReadyAt(K,true))return false;
    constexpr int32 Bound=int32(StudioExtent/16.);
    int32 Missing=0;
    // A meaningful wide capture must not be the first sparse streaming frame.
    // Require all foreground tiles in the playable region plus the actual
    // mature canopy out to at least 128m before sampling the scene.
    const int32 ReadyRadius=Run.StableStreamPacing?WildwoodStudio::StableStreaming::CanopyFull:8;
    for(int32 Y=-ReadyRadius;Y<=ReadyRadius;++Y)for(int32 X=-ReadyRadius;X<=ReadyRadius;++X){
        const auto N=K+FIntPoint(X,Y);if(N.X< -Bound||N.X>=Bound||N.Y< -Bound||N.Y>=Bound)continue;
        if(!Run.CanopyTiles.Contains(N)){
            if(!LogMissing)return false;
            ++Missing;UE_LOG(LogTemp,Warning,TEXT("STUDIO_COVERAGE_MISSING_TILE focus=%d,%d tile=%d,%d canopy=1 failed=%d"),K.X,K.Y,N.X,N.Y,int32(Run.FailedCanopy.Contains(N)));
        }
        if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))<=4&&!Run.NearTiles.Contains(N)){
            if(!LogMissing)return false;
            ++Missing;UE_LOG(LogTemp,Warning,TEXT("STUDIO_COVERAGE_MISSING_TILE focus=%d,%d tile=%d,%d canopy=0 failed=%d"),K.X,K.Y,N.X,N.Y,int32(Run.FailedNear.Contains(N)));
        }
    }
    if(WildwoodStudio::HanamiCloverPocketScope()){
        unsigned Clover=0;int32 Tiles=0;
        for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X){const auto N=K+FIntPoint(X,Y);if(N.X<=-Bound||N.X>=Bound-1||N.Y<=-Bound||N.Y>=Bound-1)continue;
            const auto* T=Run.NearTiles.Find(N);if(!T||!T->IsValid()||!(*T)->CloverPocketProcessed){if(!LogMissing)return false;++Missing;}else{++Tiles;Clover+=(*T)->CloverPocketCount;}}
        if(Missing==0){
            if(!Run.CloverLastResidentFocus.IsSet()||Run.CloverLastResidentFocus.GetValue()!=K||Run.CloverLastResidentCount!=Clover||LogMissing){
                Run.CloverLastResidentFocus=K;Run.CloverLastResidentCount=Clover;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_POCKET_RESIDENT tile=%d,%d processed=%d actual=%u static_only=1 canonical_unchanged=1 optical_pending=1"),K.X,K.Y,Tiles,Clover);
            }
        }else Run.CloverLastResidentFocus.Reset();
    }
    if(Run.ShrubPopulation.Active){
        int32 ShrubTiles=0,ShrubCount=0;
        for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X){
            const auto N=K+FIntPoint(X,Y);if(N.X< -Bound||N.X>=Bound||N.Y< -Bound||N.Y>=Bound)continue;
            if(const auto* T=Run.ShrubPopulation.Tiles.Find(N)){++ShrubTiles;ShrubCount+=T->Count;}
            else{if(!LogMissing)return false;++Missing;UE_LOG(LogTemp,Warning,TEXT("STUDIO_SHRUB_POPULATION_MISSING tile=%d,%d"),N.X,N.Y);}
        }
        if(Missing==0)UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_POPULATION_RESIDENT focus=%d,%d xy_m=%.6f,%.6f tiles=%d instances=%d"),K.X,K.Y,LocalM.X,LocalM.Y,ShrubTiles,ShrubCount);
    }
    return Missing==0;
}
bool AIsland::StudioGroundPhysicsGrassTarget(const FVector2D& Around,FStudioCoveragePoint& Out) const
{
    Out=FStudioCoveragePoint{};
    const TCHAR* Args=FCommandLine::Get();
    if(!StudioRun||!Surface||!Ready||!FApp::IsUnattended()||
       !FParse::Param(Args,TEXT("StudioGroundMaterialPhysicsWitness"))||!FParse::Param(Args,TEXT("StudioGroundTransmissionWitness"))||
       !FParse::Param(Args,TEXT("StudioSeatWitness")))return false;
    using namespace WildwoodStudio::ForestArt;
    const auto& Run=*StudioRun;const FIntPoint Focus=TileAt(Around);
    double Best=6.;uint64 BestId=0;FString SelectedSource;
    for(int32 X=-1;X<=1;++X)for(int32 Y=-1;Y<=1;++Y){
        const auto* Entry=Run.NearTiles.Find(Focus+FIntPoint(X,Y));if(!Entry||!Entry->Get())continue;
        const auto& Tile=**Entry;
        for(const auto& GrassItem:Tile.SeatedItems){
            // Actual ordinary large A/B/C grass, never the separate straw tuft or a generated diagnostic plant.
            if(GrassItem.Kind!=WildwoodStudio::ForestArt::Role::Grass||GrassItem.Variant>=3||!GrassItem.Id)continue;
            auto* Batch=Cast<UHierarchicalInstancedStaticMeshComponent>(GrassItem.Component.Get());
            if(!Batch||!Batch->IsRegistered()||!Batch->GetStaticMesh()||!Batch->ComponentHasTag(TEXT("GroundContactRooted"))||
                Batch->GetStaticMesh()->GetStaticMaterials().Num()!=1||GrassItem.StaticIndex<0)continue;
            const auto* Material=Batch->GetMaterial(0);
            if(!Material||Material->GetPathName()!=WildwoodStudio::SSSTrial::ObjectPath(WildwoodStudio::SSSTrial::Selection(GetWorld()),true))continue;
            FTransform Pose;if(!Batch->GetInstanceTransform(GrassItem.StaticIndex,Pose,true))continue;
            const FVector Heel=Pose.TransformPosition(GrassItem.SourceHeel);
            const FVector Local=GetActorTransform().InverseTransformPosition(Heel)*.01;const FVector2D XY(Local.X,Local.Y);
            const double Dist=FVector2D::Distance(XY,Around);
            if(Dist>Best||(FMath::IsNearlyEqual(Dist,Best,1.e-7)&&BestId&&GrassItem.Id>=BestId))continue;
            const auto Q=ArtSite(Run,XY.X,XY.Y);if(!Q.Valid||Q.Wet||Q.WaterDepthM>.001)continue;
            FSeatProof Actual;
            if(!ReadNearestSeat(Tile,*Surface,Heel,WildwoodStudio::ForestArt::Role::Grass,Actual,20.)||
                Actual.Id!=GrassItem.Id||!Actual.Seated||!Actual.RootedContact||!Actual.WPOEnabled)continue;
            Best=Dist;BestId=Actual.Id;Out.LocalM=XY;Out.PlannedArtM=XY;Out.PlannedArtId=Actual.Id;Out.PlannedRole=int32(WildwoodStudio::ForestArt::Role::Grass);
            SelectedSource=Actual.Source;
        }
    }
    if(!BestId)return false;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_PHYSICS_GRASS_TARGET target=ForestGrass id=%016llx source=%s role=5 xy_m=%.5f,%.5f actual_seated=1"),
        BestId,*SelectedSource,Out.PlannedArtM.X,Out.PlannedArtM.Y);
    return true;
}
namespace {
// Read-only candidate survey. Never call PveGapPilot::Admit from here: route
// clearance and physical compound collision remain unqualified.
bool SurveyPveGap(const AIsland& Owner,const FWildwoodStudioRun& Run,UPrimitiveComponent& Terrain,const FVector2D& AnchorM,int32 Station)
{
    using namespace WildwoodStudio;using namespace WildwoodStudio::ForestArt;
    if(!PveGapSurveyCommandScope()||!Owner.HasAuthority()||Station<0||Station>=4)return false;
    int32 N=0,F=0;if(!Owner.StudioCoverageResident(AnchorM,N,F))return false;
    const auto Frame=Owner.GetActorTransform();FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioPveGapSurvey),true);
    if(const auto* Walker=UGameplayStatics::GetPlayerPawn(&Owner,0))Params.AddIgnoredActor(Walker);
    int32 GeometricCandidates=0,Checked=0;
    // Per tile, actual registered components and all native instance transforms
    // are read back. Existing stable plan IDs are separately reconstructed and
    // verified against the native published tile digest/count; never infer a
    // per-instance gameplay ID from the GPU instance ordinal.
    struct FObserved {bool Complete=false; TArray<FBox> Crowns,Ground,Physical;TSet<uint64> CanonicalIds;int32 Rows=0;};
    TMap<FIntPoint,FObserved> NearCache,FarCache;
    const auto Observe=[&](FIntPoint Key,bool Far)->const FObserved&{
        auto& Cache=Far?FarCache:NearCache;if(const auto* Found=Cache.Find(Key))return *Found;
        FObserved Native;const auto& Tiles=Far?Run.CanopyTiles:Run.NearTiles;const auto* Entry=Tiles.Find(Key);
        if(!Entry||!Entry->IsValid())return Cache.Add(Key,MoveTemp(Native));const auto& Tile=**Entry;
        auto Plan=MakeStudioArtPlan(Run,Key,Far);std::erase_if(Plan.Items,[Far](const auto& P){return FarLayer(P)!=Far;});
        uint64 Digest=0;for(const auto& P:Plan.Items){if(!P.Id||Native.CanonicalIds.Contains(P.Id))return Cache.Add(Key,MoveTemp(Native));Native.CanonicalIds.Add(P.Id);Digest=Mix(Digest^P.Id);}
        if(Plan.Truncated||Digest!=Tile.IdDigest||Plan.Items.size()!=Tile.Instances)return Cache.Add(Key,MoveTemp(Native));
        for(const auto& Weak:Tile.Components){const auto* C=Weak.Get();if(!C||!C->IsRegistered())return Cache.Add(Key,MoveTemp(Native));
            if(const auto* Batch=Cast<UInstancedSkinnedMeshComponent>(C)){
                const auto* Asset=Cast<USkeletalMesh>(Batch->GetSkinnedAsset());if(!Asset||Batch->GetInstanceCountGPUOnly()!=0)return Cache.Add(Key,MoveTemp(Native));
                for(int32 I=0;I<Batch->GetInstanceCount();++I){const auto Handle=Batch->GetInstanceId(I);FTransform Pose;
                    if(!Handle.IsValid()||!Batch->GetInstanceTransform(Handle,Pose,true))return Cache.Add(Key,MoveTemp(Native));
                    const FBox B=Asset->GetBounds().GetBox().TransformBy(Pose);if(!B.IsValid)return Cache.Add(Key,MoveTemp(Native));Native.Crowns.Add(B);++Native.Rows;}
            }else if(const auto* StaticBatch=Cast<UHierarchicalInstancedStaticMeshComponent>(C)){
                if(!StaticBatch->GetStaticMesh())return Cache.Add(Key,MoveTemp(Native));
                for(int32 I=0;I<StaticBatch->GetInstanceCount();++I){FTransform Pose;if(!StaticBatch->GetInstanceTransform(I,Pose,true))return Cache.Add(Key,MoveTemp(Native));const FBox B=StaticBatch->GetStaticMesh()->GetBoundingBox().TransformBy(Pose);if(!B.IsValid)return Cache.Add(Key,MoveTemp(Native));Native.Ground.Add(B);++Native.Rows;}
            }else if(const auto* Proxy=Cast<UPrimitiveComponent>(C)){
                if(Proxy->GetCollisionEnabled()==ECollisionEnabled::NoCollision||!Proxy->Bounds.GetBox().IsValid)return Cache.Add(Key,MoveTemp(Native));Native.Physical.Add(Proxy->Bounds.GetBox());
            }else return Cache.Add(Key,MoveTemp(Native));
        }
        Native.Complete=unsigned(Native.Rows)==Tile.Instances;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_PVE_GAP_HALO station=%d tile=%d,%d far=%d native_rows=%d canonical_rows=%d ids=%016llx digest_match=1 complete=%d"),Station,Key.X,Key.Y,int32(Far),Native.Rows,Native.CanonicalIds.Num(),static_cast<unsigned long long>(Digest),int32(Native.Complete));
        return Cache.Add(Key,MoveTemp(Native));
    };
    // 25 exact signed metre-grid positions per actual resident station. The
    // nearest 5x5 tile halo includes all current actual native source bounds.
    const FIntPoint Base(FMath::RoundToInt(AnchorM.X),FMath::RoundToInt(AnchorM.Y));
    for(int32 Y=-2;Y<=2;++Y)for(int32 X=-2;X<=2;++X){
        const FIntPoint Cell=Base+FIntPoint(X*4,Y*4);const FVector2D M(Cell.X,Cell.Y);++Checked;
        const auto Q=ArtSite(Run,M.X,M.Y);const auto Id=Mix(Run.PopulationSeed^0x5056454741503031ull^Mix((uint64(uint32(Cell.X))<<32)|uint32(Cell.Y)));
        const double Arrival=FVector2D::Distance(M,Run.SpawnM);
        const FVector Center=Frame.TransformPosition(FVector(M.X*100.,M.Y*100.,Q.HeightM*100.));
        const auto Emit=[&](const TCHAR* Reason,double Crown,double Physical,int32 Rows){UE_LOG(LogTemp,Display,TEXT("STUDIO_PVE_GAP_CANDIDATE station=%d id=%016llx xy=%d,%d z_m=%.6f moisture=%.6f exposure=%.6f canopy=%.6f slope=%.6f arrival_m=%.6f crown_edge_m=%.6f physical_edge_m=%.6f live_rows=%d result=%s route_clearance_proven=0 collision_qualified=0 placement=0"),Station,static_cast<unsigned long long>(Id),Cell.X,Cell.Y,Q.HeightM,Q.Moisture,Q.Exposure,Q.CanopyPotential,Q.Slope,Arrival,Crown,Physical,Rows,Reason);};
        if(!Q.Valid||Q.Wet||Q.Channel||Q.WaterDepthM<0.||Q.WaterDepthM>.001||Q.Slope<0.||Q.Slope>.20||Q.Moisture<.30||Q.Moisture>.82||Q.Exposure<.25||Q.Exposure>.80||Q.CanopyPotential<.20||Q.CanopyPotential>.80||Q.DrainageDistanceM<3.||Arrival<36.){Emit(TEXT("habitat"),0.,0.,0);continue;}
        bool Ground=true;
        for(int32 I=-1;I<8;++I){const double A=I*PI/4.;const FVector2D P=I<0?M:M+FVector2D(FMath::Cos(A),FMath::Sin(A))*.5;const auto S=ArtSite(Run,P.X,P.Y);
            if(!S.Valid||S.Wet||S.Channel||S.WaterDepthM<0.||S.WaterDepthM>.001||S.Slope>.20){Ground=false;break;}
            const FVector W=Frame.TransformPosition(FVector(P.X*100.,P.Y*100.,S.HeightM*100.));FHitResult Hit;
            if(!Owner.GetWorld()->LineTraceSingleByChannel(Hit,W+FVector(0,0,50.),W-FVector(0,0,50.),ECC_Visibility,Params)||Hit.GetComponent()!=&Terrain||FMath::Abs(Hit.ImpactPoint.Z-W.Z)>1.){Ground=false;break;}}
        if(!Ground){Emit(TEXT("dry_root_ring"),0.,0.,0);continue;}
        const auto Key=TileAt(M);double Crown=100.,Physical=100.;int32 Rows=0;bool Complete=true;TSet<uint64> IDs;
        const auto BoxDistance=[&](const FBox& B){return .01*FMath::Sqrt(FMath::Square(FMath::Max3(B.Min.X-Center.X,Center.X-B.Max.X,0.))+FMath::Square(FMath::Max3(B.Min.Y-Center.Y,Center.Y-B.Max.Y,0.)));};
        for(bool Far:{false,true})for(int32 DY=-2;DY<=2&&Complete;++DY)for(int32 DX=-2;DX<=2&&Complete;++DX){
            const auto& Tile=Observe(Key+FIntPoint(DX,DY),Far);if(!Tile.Complete){Complete=false;break;}
            for(uint64 CanonicalId:Tile.CanonicalIds){if(CanonicalId==Id||IDs.Contains(CanonicalId)){Complete=false;break;}IDs.Add(CanonicalId);}
            if(!Complete)break;Rows+=Tile.Rows;
            for(const auto& B:Tile.Crowns)Crown=FMath::Min(Crown,BoxDistance(B));
            for(const auto& B:Tile.Ground)if(BoxDistance(B)<.5){Complete=false;break;}
            for(const auto& B:Tile.Physical)Physical=FMath::Min(Physical,BoxDistance(B));
        }
        if(!Complete){Emit(TEXT("halo_or_existing_art"),Crown,Physical,Rows);continue;}
        if(Crown<(.5*FMath::Sqrt(FMath::Square(9.49954224)+FMath::Square(8.94614136))+.50)||Physical<1.5){Emit(TEXT("native_clearance"),Crown,Physical,Rows);continue;}
        if(Owner.GetWorld()->OverlapBlockingTestByChannel(Center+FVector(0,0,100.),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(50.,90.),Params)){Emit(TEXT("physical_overlap"),Crown,Physical,Rows);continue;}
        ++GeometricCandidates;Emit(TEXT("geometric_candidate_pending_route_and_collider"),Crown,Physical,Rows);
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_PVE_GAP_STATION station=%d checked=%d geometric=%d actual_live=1 terrain_mutation=0 asset_loaded=0 route_clearance_proven=0 collision_qualified=0 placement=0"),Station,Checked,GeometricCandidates);return Checked==25;
}
}
bool AIsland::StudioCoverageArtWitness(const FStudioCoveragePoint& Point,const TCHAR* Scene,FBox* StaticBounds,bool Log) const
{
    if(!StudioRun||!Ready)return false;
    const auto& Run=*StudioRun;
    if(WildwoodStudio::PveGapSurveyRequested()){
        const FString Name(Scene);const FString Prefix(TEXT("PveGapStation"));
        int32 Station=-1;if(!WildwoodStudio::PveGapSurveyCommandScope()||!Surface||!Name.StartsWith(Prefix)||!LexTryParseString(Station,*Name.Mid(Prefix.Len()))||Station<0||Station>=4)return false;
        return SurveyPveGap(*this,Run,*Surface,Point.LocalM,Station);
    }
    if(Log&&WildwoodStudio::HanamiOuterCanopyNative::Requested()&&FString(Scene)==TEXT("Bank"))LogOuterCanopyBank(Run);
    if(Log&&WildwoodStudio::HanamiPreview02ArtSurfaceRiparianScope()&&Surface&&(FString(Scene)==TEXT("Forest")||FString(Scene)==TEXT("ForestReturn")||FString(Scene)==TEXT("Bank")||FString(Scene)==TEXT("Offtrail")))LogAstraUnderstoryScreen(*this,Run,*Surface,Point.LocalM,Scene,-1);
    const auto Q=ArtSite(Run,Point.PlannedArtM.X,Point.PlannedArtM.Y);
    const auto Raw=Run.Field.Sample(Point.PlannedArtM.X,Point.PlannedArtM.Y);
    const auto* Entry=Run.NearTiles.Find(TileAt(Point.PlannedArtM));if(!Q.Valid||!Raw.Valid||!Entry||!Entry->Get())return false;
    const auto& Tile=**Entry;
    // The source point is a planned stable ID. Native batch pose/ID and
    // maximum per-instance actual collision seating delta are exact tile-level
    // readbacks; these do not assert an individual rendered stem measurement.
    if(Log){UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_SEAT scene=%s planned_role=%d planned_id=%016llx xy_m=%.4f,%.4f actual_floor_m=%.4f macro_m=%.4f mesh_relief_m=%.4f actual_tile_rooted=%u solid_scans=%u fallback_scans=%u seat_max_cm=%.4f pose=%08x ids=%016llx"),
        Scene,Point.PlannedRole,Point.PlannedArtId,Point.PlannedArtM.X,Point.PlannedArtM.Y,Q.HeightM,Raw.MacroHeightM,Q.HeightM-Raw.MacroHeightM,
        Tile.RootedGroundInstances,Tile.PhysicalScanInstances,Tile.FallbackScanColliders,Tile.MaxSeatDeltaCm,Tile.PoseDigest,Tile.IdDigest);}
    if(Point.PlannedRole>=0){
        using namespace WildwoodStudio::ForestArt;
        const FVector Probe=GetActorTransform().TransformPosition(FVector(Point.PlannedArtM.X*100.,Point.PlannedArtM.Y*100.,Q.HeightM*100.));
        FSeatProof Actual;
        if(!Surface||!ReadNearestSeat(Tile,*Surface,Probe,WildwoodStudio::ForestArt::Role(Point.PlannedRole),Actual,20.)||Actual.Id!=Point.PlannedArtId||!Actual.SurfaceReadback||!Actual.Seated)return false;
        if(StaticBounds){if(!Actual.ActualStaticBounds.IsValid)return false;*StaticBounds=Actual.ActualStaticBounds;}
        if(Log&&(FParse::Param(FCommandLine::Get(),TEXT("StudioGroundTransmissionWitness"))||FParse::Param(FCommandLine::Get(),TEXT("StudioFernTransmissionMotion")))){
            const auto* Item=Tile.SeatedItems.FindByPredicate([&](const FSeatedItem& GroundItem){return GroundItem.Id==Actual.Id;});
            auto* Batch=Item?Cast<UHierarchicalInstancedStaticMeshComponent>(Item->Component.Get()):nullptr;
            if(!Batch||!Batch->IsRegistered()||!Batch->GetStaticMesh()||!Actual.RootedContact||!Actual.WPOEnabled||
                Item->StaticIndex<0||Batch->GetStaticMesh()->GetStaticMaterials().Num()!=1)return false;
            FTransform Pose;if(!Batch->GetInstanceTransform(Item->StaticIndex,Pose,true))return false;
            // Real registered primitive data, not an enabled-WPO tag or projected-root claim.
            const FBox WindBounds=Batch->GetStaticMesh()->GetBoundingBox();
            const FVector WindHeel(WindBounds.GetCenter().X,WindBounds.GetCenter().Y,WindBounds.Min.Z);
            const auto& WindCPD=Batch->GetCustomPrimitiveData().Data;
            if(!WindBounds.IsValid||WindBounds.GetSize().Z<1.||!WindCPD.IsValidIndex(23)||
                WindCPD[20]!=float(WindHeel.Z)||WindCPD[21]!=float(WindBounds.GetSize().Z)||
                WindCPD[22]!=float(WindHeel.X)||WindCPD[23]!=float(WindHeel.Y)||
                !WindHeel.Equals(Item->SourceHeel,.001)||!Pose.TransformPosition(WindHeel).Equals(Actual.ActualHeelWorld,.01))return false;
            auto* WindCollection=FindObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.MPC_LivingGroundWind"));
            auto* WindLive=WindCollection?GetWorld()->GetParameterCollectionInstance(WindCollection):nullptr;
            FLinearColor WindActual;const FVector2D WindOwner=WindAt(GetWorld()->GetTimeSeconds());
            if(!WindLive||!WindLive->GetVectorParameterValue(FName(TEXT("WindVelocity")),WindActual)||
                FVector2D::Distance(WindOwner,FVector2D(WindActual.R,WindActual.G))>.03)return false;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_ROOT_WIND scene=%s id=%016llx role=%d index=%d frame=%llu root_z=%.6f height=%.6f root_x=%.6f root_y=%.6f pose_scale=%.6f,%.6f,%.6f owner_mps=%.6f,%.6f mpc_mps=%.6f,%.6f cpd_match=1 registered=1 heel_match=1 optical_motion=0"),
                Scene,Actual.Id,int32(Actual.Kind),Item->StaticIndex,uint64(GFrameCounter),WindCPD[20],WindCPD[21],WindCPD[22],WindCPD[23],
                Pose.GetScale3D().X,Pose.GetScale3D().Y,Pose.GetScale3D().Z,WindOwner.X,WindOwner.Y,WindActual.R,WindActual.G);
            const auto* SourceMaterial=Batch->GetStaticMesh()->GetMaterial(0);const auto* EffectiveMaterial=Batch->GetMaterial(0);
            const auto* Master=EffectiveMaterial?EffectiveMaterial->GetMaterial():nullptr;
            if(!SourceMaterial||!EffectiveMaterial||!Master||!EffectiveMaterial->IsTwoSided()||
                !EffectiveMaterial->GetShadingModels().HasShadingModel(MSM_TwoSidedFoliage))return false;
            const auto SSSArm=WildwoodStudio::SSSTrial::Selection(GetWorld());
            if(SSSArm==WildwoodStudio::SSSTrial::Arm::Invalid)return false;
            if(SSSArm!=WildwoodStudio::SSSTrial::Arm::Ordinary){
                const bool SSSGrassRole=Point.PlannedRole==int32(WildwoodStudio::ForestArt::Role::Grass);
                const bool SSSFernRole=Point.PlannedRole==int32(WildwoodStudio::ForestArt::Role::Fern);
                if((SSSGrassRole||SSSFernRole)&&EffectiveMaterial->GetPathName()!=WildwoodStudio::SSSTrial::ObjectPath(SSSArm,SSSGrassRole))return false;
                const auto* Proxy=Batch->GetSceneProxy();if(!Proxy)return false;
                const auto ReadCVar=[](const TCHAR* Key){const auto* C=IConsoleManager::Get().FindConsoleVariable(Key);return C?C->GetInt():-1;};
                const int32 RT=ReadCVar(TEXT("r.RayTracing")),RTEnable=ReadCVar(TEXT("r.RayTracing.Enable")),HW=ReadCVar(TEXT("r.Lumen.HardwareRayTracing")),GI=ReadCVar(TEXT("r.DynamicGlobalIlluminationMethod")),VSM=ReadCVar(TEXT("r.Shadow.Virtual.Enable")),Vol=ReadCVar(TEXT("r.VolumetricFog")),Fog=ReadCVar(TEXT("r.Fog"));
                if(RT!=1||RTEnable!=1||HW!=1||GI!=1||VSM!=1||Vol!=1||Fog!=1)return false;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_SSS_CONTROL_RENDER target=%s id=%016llx arm=%s rt=%d rt_enable=%d lumen_hw=%d gi=%d vsm=%d volumetric=%d fog=%d asset_nanite=%d proxy_nanite=%d disallow_nanite=%d force_disable_nanite=%d effective_nanite_override=%s source_nanite_override=%s"),Scene,Actual.Id,WildwoodStudio::SSSTrial::Name(SSSArm),RT,RTEnable,HW,GI,VSM,Vol,Fog,
                    int32(Batch->GetStaticMesh()->GetNaniteSettings().bEnabled),int32(Proxy->IsNaniteMesh()),int32(Batch->IsDisallowNanite()),int32(Batch->IsForceDisableNanite()),*GetPathNameSafe(EffectiveMaterial->GetNaniteOverride()),*GetPathNameSafe(SourceMaterial->GetNaniteOverride()));
                if(SSSArm==WildwoodStudio::SSSTrial::Arm::CleanReference||SSSArm==WildwoodStudio::SSSTrial::Arm::CleanPositive||SSSArm==WildwoodStudio::SSSTrial::Arm::CleanNegative)
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_SSS_CLEAN_PBR target=%s id=%016llx arm=%s effective_clip=%.6f source_clip=%.6f standalone_master=%d"),
                        Scene,Actual.Id,WildwoodStudio::SSSTrial::Name(SSSArm),EffectiveMaterial->GetOpacityMaskClipValue(),SourceMaterial->GetOpacityMaskClipValue(),int32(EffectiveMaterial==Master));
            }
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_TRANSMISSION_SLOT scene=%s id=%016llx source=%s slot=0 source_material=%s effective=%s master=%s same_source=%d blend=%d two_sided=1 foliage=1 rooted=1 wpo=1 actual_index=%d"),
                Scene,Actual.Id,*Actual.Source,*SourceMaterial->GetPathName(),*EffectiveMaterial->GetPathName(),*Master->GetPathName(),
                int32(SourceMaterial==EffectiveMaterial),int32(EffectiveMaterial->GetBlendMode()),Item->StaticIndex);
        }
        if(Log){UE_LOG(LogTemp,Display,TEXT("STUDIO_COVERAGE_ITEM scene=%s role=%d variant=%u id=%016llx source=%s heel_cm=%s floor_cm=%s burial_cm=%.4f error_cm=%.4f mesh_collision=%d proxy_collision=%d rooted=%d wpo=%d native=1"),
            Scene,int32(Actual.Kind),Actual.Variant,Actual.Id,*Actual.Source,*Actual.ActualHeelWorld.ToCompactString(),*Actual.TerrainWorld.ToCompactString(),Actual.BurialCm,Actual.SeatErrorCm,
            int32(Actual.MeshQueryCollision),int32(Actual.ProxyQueryCollision),int32(Actual.RootedContact),int32(Actual.WPOEnabled));}
    }
    if(WildwoodStudio::HanamiPreview02MappedWoodlandScope()&&(FCString::Strcmp(Scene,TEXT("Forest"))==0||FCString::Strcmp(Scene,TEXT("ForestReturn"))==0)){
        using namespace WildwoodStudio::ForestArt;namespace Woodland=WildwoodStudio::HanamiMappedWoodland;
        const auto H=PopulationSite(Run,Point.LocalM.X,Point.LocalM.Y);if(!Woodland::Eligible(ArtSite(Run,Point.LocalM.X,Point.LocalM.Y),H))return false;
        const double Yaw=FMath::DegreesToRadians(Point.LookYaw);const FVector2D Direction(FMath::Cos(Yaw),FMath::Sin(Yaw));const FIntPoint Focus=TileAt(Point.LocalM);Woodland::Count Counts;TSet<uint64> Seen;unsigned ActualCherry=0,ActualSpruce=0,ActualAspen=0;
        for(int Y=-2;Y<=2;++Y)for(int X=-2;X<=2;++X){const FIntPoint Key=Focus+FIntPoint(X,Y);const auto* T=Run.CanopyTiles.Find(Key);if(!T||!T->Get())return false;
            for(const auto& Item:(**T).SeatedItems){if(!Mature(Item.Kind))continue;auto* Skin=Cast<UInstancedSkinnedMeshComponent>(Item.Component.Get());FTransform Pose;if(!Skin||!Skin->IsRegistered()||!Skin->GetSkinnedAsset()||!Item.SkinId.IsValid()||!Skin->GetInstanceTransform(Item.SkinId,Pose,true)||!Item.PhysicalCollider.IsValid()||!Item.PhysicalCollider->IsQueryCollisionEnabled())return false;
                const FVector Local=GetActorTransform().InverseTransformPosition(Pose.TransformPosition(Item.SourceHeel))*.01;const double DX=Local.X-Point.LocalM.X,DY=Local.Y-Point.LocalM.Y;if(std::hypot(DX,DY)>Woodland::RadiusM)continue;
                if(!Item.Id||Seen.Contains(Item.Id))return false;
                if(WildwoodStudio::HanamiPreview02HumanLandforms()){const TCHAR* Exact=SourcePackage(Item.Kind,Item.Variant);if(!Exact||Skin->GetSkinnedAsset()->GetOutermost()->GetName()!=Exact)return false;}
                Seen.Add(Item.Id);Counts.Add(DX,DY,Direction.X,Direction.Y);ActualCherry+=unsigned(Item.Kind==Role::Yoshino);ActualSpruce+=unsigned(Item.Kind==Role::Spruce);ActualAspen+=unsigned(Item.Kind==Role::Aspen);if(Log){UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WOODLAND_ACTUAL_ROOT scene=%s id=%016llx role=%u source=%s xy_m=%.6f,%.6f registered=1 actual_pose=1 query_collider=1"),Scene,static_cast<unsigned long long>(Item.Id),unsigned(Item.Kind),*Skin->GetSkinnedAsset()->GetPathName(),Local.X,Local.Y);}
            }
        }
        if(!Counts.Suitable())return false;
        if(WildwoodStudio::HanamiPreview02HumanLandforms()&&!Woodland::DistinctThreeFamilies(ActualCherry,ActualSpruce,ActualAspen)){if(Log)UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_MIXED_SITE_ACTUAL_HOLD scene=%s actual_cherry=%u actual_spruce=%u actual_aspen=%u population_unchanged=1 release=0"),Scene,ActualCherry,ActualSpruce,ActualAspen);return false;}
        if(Log){UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WOODLAND_ACTUAL scene=%s mapped_canopy=%.6f mapped_density=%.6f mapped_closure=%.6f actual_mature=%u actual_forward=%u actual_cherry=%u actual_spruce=%u actual_aspen=%u optical_cover=0 terrain_changed=0 diagnostic_only=1"),Scene,H.CanopyPotential,H.Biome.Density,H.Biome.Closure,Counts.Mature,Counts.Forward,ActualCherry,ActualSpruce,ActualAspen);}
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("StudioHydraulicWitness"))&&!StudioHydraulicWaterWitness(Point,Scene))return false;
    return true;
}
// Conservative sightline admission for the editor-only macro. Unlike collision
// queries this includes actual registered nonblocking near-plant geometry.
// An AABB can overestimate occlusion; it never establishes optical visibility.
bool AIsland::StudioMacroClearView(const FVector& Eye,const FVector& Upper,uint64 TargetId) const
{
    FString ShrubDir;const bool Shrub=WildwoodStudio::ShrubOptical::Scope(*const_cast<AIsland*>(this),ShrubDir);
    FString The8Dir;const bool The8=WildwoodStudio::HanamiThe8FloorNative::Scope(*const_cast<AIsland*>(this),The8Dir);
    FVector PopulationRoot;const bool Population=TargetId&&StudioShrubPopulationReadTarget(TargetId,PopulationRoot);
    if(!StudioRun||!Ready||(!TargetId&&!Shrub&&!The8)||Eye.ContainsNaN()||Upper.ContainsNaN()||
       !FApp::IsUnattended()||(!Shrub&&!The8&&!Population&&!FParse::Param(FCommandLine::Get(),TEXT("StudioGroundAccentMacro"))))return false;
    const auto Mid=GetActorTransform().InverseTransformPosition((Eye+Upper)*.5)*.01;
    const auto Key=TileAt(FVector2D(Mid.X,Mid.Y));
    const FVector D=Upper-Eye;
    const auto Intersects=[&](const FBox& B){
        double Enter=.05,Exit=.9;
        for(int32 Axis=0;Axis<3;++Axis){
            if(FMath::Abs(D[Axis])<1.e-6){if(Eye[Axis]<B.Min[Axis]||Eye[Axis]>B.Max[Axis])return false;continue;}
            double A=(B.Min[Axis]-Eye[Axis])/D[Axis],C=(B.Max[Axis]-Eye[Axis])/D[Axis];
            if(A>C)Swap(A,C);
            Enter=FMath::Max(Enter,A);Exit=FMath::Min(Exit,C);if(Enter>Exit)return false;
        }
        return true;
    };
    for(int32 X=-1;X<=1;++X)for(int32 Y=-1;Y<=1;++Y){
        const auto* Entry=StudioRun->NearTiles.Find(Key+FIntPoint(X,Y));
        if(!Entry||!Entry->Get())continue;
        for(const auto& Item:(**Entry).SeatedItems){
            if(Item.Id==TargetId||FVector::DistSquared2D(Item.InitialHeelWorld,(Eye+Upper)*.5)>FMath::Square(400.))continue;
            auto* Mesh=Cast<UHierarchicalInstancedStaticMeshComponent>(Item.Component.Get());
            if(!Mesh||!Mesh->IsRegistered()||Mesh->IsQueryCollisionEnabled()||!Mesh->GetStaticMesh())continue;
            FTransform Pose;if(Item.StaticIndex<0||!Mesh->GetInstanceTransform(Item.StaticIndex,Pose,true))continue;
            const FBox Actual=Mesh->GetStaticMesh()->GetBoundingBox().TransformBy(Pose);
            // Short surrounding leaf litter is not a foreground curtain.
            if(Actual.IsValid&&Actual.GetSize().Z>=45.&&Intersects(Actual))return false;
        }
    }
    return true;
}
bool AIsland::StudioMacroLighting(TArray<double>& Out) const
{
    Out.Reset();
    if(!StudioRun||!Ready||!FApp::IsUnattended()||!Sun.IsValid()||!Fill.IsValid()||!Mist.IsValid())return false;
    const TCHAR* Args=FCommandLine::Get();
    bool BermudaOptical=false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // This optical route cannot enable the separate ground/canopy probes.
    // Admit only the already active, private, exact Bermuda trial owner.
    if(FParse::Param(Args,TEXT("StudioBermudaOpticalWitness"))&&FParse::Param(Args,TEXT("StudioBermudaNearTrial"))&&
       FParse::Param(Args,TEXT("StudioLightingReadback"))&&StudioRun->BermudaTrial.Active&&!StudioRun->BermudaTrial.Failed&&
       HasAuthority()&&GetWorld()&&GetWorld()->GetNetMode()==NM_Standalone&&!WildwoodStudio::LocalPreviewRequested()){
        FString OpticalDir;
        if(FParse::Value(Args,TEXT("UserDir="),OpticalDir)){
            FPaths::NormalizeDirectoryName(OpticalDir);
            BermudaOptical=FPaths::IsSamePath(FPaths::GetPath(OpticalDir),TEXT("D:/UnwrittenLands/Tests"))&&
                FPaths::GetCleanFilename(OpticalDir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Bermuda-"));
        }
    }
#endif
    FString ShrubDir;const bool ShrubOptical=WildwoodStudio::ShrubOptical::Scope(*const_cast<AIsland*>(this),ShrubDir);
    if(!BermudaOptical&&!ShrubOptical&&!WildwoodStudio::HanamiYoshinoCommandScope()&&!FParse::Param(Args,TEXT("StudioGroundAccentMotion"))&&!FParse::Param(Args,TEXT("StudioCanopyTransect")))return false;
    const auto Ang=Sun->GetComponentRotation();const double Now=GetWorld()->GetTimeSeconds();
    Out={Ang.Pitch,Ang.Yaw,Ang.Roll,Sun->Intensity,Sun->Temperature,Fill->Intensity,Mist->FogDensity,Mist->StartDistance,
        DaylightWeight(),RainStrength(Now),GroundWetness(Now)};
    for(double Value:Out)if(!FMath::IsFinite(Value))return false;
    return true;
}
bool AIsland::StudioHydraulicWaterWitness(const FStudioCoveragePoint& Point,const TCHAR* Scene) const
{
    if(!StudioRun||!Surface||!Sea||!Ready||!FApp::IsUnattended()||
       !FParse::Param(FCommandLine::Get(),TEXT("StudioHydraulicWitness")))return false;
    const auto& Run=*StudioRun;
    const auto ReadContact=[&](const FVector& World,const WildwoodStudio::AdaptiveQuery& Q,double& MaxError){
        FCoastalWater Actual{};double TerrainCm=0.;
        if(!StudioGround(World,TerrainCm,&Actual,nullptr))return false;
        const double HeightError=FMath::Abs(TerrainCm-Q.HeightM*100.);MaxError=FMath::Max(MaxError,HeightError);
        if(HeightError>1.5)return false;
        if(Q.DepthM<=.025)return !Actual.Valid;
        const double Error=FMath::Max(FMath::Abs(Actual.SurfaceZ-World.Z),FMath::Abs(Actual.MeanDepth-Q.DepthM*100.));
        MaxError=FMath::Max(MaxError,Error);
        return Actual.Valid&&Actual.IsCreek&&!Actual.HasSwell&&Error<=1.5;
    };
    const auto Read=[&](const TCHAR* Label,const FVector2D& Center,bool Full){
        const auto Anchor=Run.Mesh.Query(Center.X,Center.Y);
        if(!Anchor.Valid)return false;
        WildwoodStudio::FHydraulicReadback Result;
        if(!WildwoodStudio::ReadHydraulicSection(*Sea,*Surface,GetActorTransform(),Run.Mesh,Run.Field,Center,Full,ReadContact,Result)){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_HYDRAULIC_WITNESS FAIL scene=%s actual_section_or_contact=0"),Label);return false;
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_REGION scene=%s xy_m=%.3f,%.3f dry=%d depth_m=%.6f faces=%d probes=%d wet_contacts=%d shallow=%d area_m2=%.6f steep_area_m2=%.6f wet_steep_m2=%.6f cross_steep_m2=%.6f max_grade=%.6f max_water_error_cm=%.6f max_ground_error_cm=%.6f max_contact_error_cm=%.6f material_abi=%d actual_section=1"),
            Label,Center.X,Center.Y,int32(!Anchor.Wet),Anchor.DepthM,Result.RegionFaces,Result.ProbeCount,Result.ContactWet,Result.Shallow,
            Result.LocalAreaM2,Result.LocalSteepM2,Result.LocalWetSteepM2,Result.LocalCrossSteepM2,Result.LocalGrade,Result.WaterErrorCm,Result.GroundErrorCm,Result.ContactErrorCm,int32(Result.FilmABI));
        if(Full){
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_SECTION vertices=%d faces=%d wet_area_m2=%.6f steep_area_m2=%.6f max_grade=%.6f max_water_error_cm=%.6f actual_section=1 material_abi=1 sections=%d source_indices=%d"),
                Result.Vertices,Result.Faces,Result.GlobalAreaM2,Result.GlobalSteepM2,Result.GlobalGrade,Result.WaterErrorCm,WildwoodStudio::HydraulicSectionCount,int32(Result.SourceVerified));
            for(int32 HydraulicRoleIndex=0;HydraulicRoleIndex<WildwoodStudio::HydraulicSectionCount;++HydraulicRoleIndex)UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_ACTUAL_ROLE section=%d role=%s vertices=%d faces=%d area_m2=%.6f probes=%d wet_contacts=%d shallow=%d exact_source=1 actual_section=1 material_abi=1 flow_solved=0"),
                HydraulicRoleIndex,WildwoodStudio::HydraulicSectionRole(HydraulicRoleIndex),Result.RoleVertices[HydraulicRoleIndex],Result.RoleFaces[HydraulicRoleIndex],Result.RoleAreaM2[HydraulicRoleIndex],Result.RoleProbes[HydraulicRoleIndex],Result.RoleWet[HydraulicRoleIndex],Result.RoleShallow[HydraulicRoleIndex]);
        }
        const bool RequiredWet=FCString::Strcmp(Label,TEXT("Bank"))==0||FCString::Strcmp(Label,TEXT("BankReference"))==0||FCString::Strcmp(Label,TEXT("Shore"))==0||FCString::Strcmp(Label,TEXT("PondOutlet"))==0;
        if(RequiredWet&&(Anchor.Wet||Result.RegionFaces<10||Result.ContactWet<4))return false;
        // The prior pathological Bank surface was not a genuine waterfall.
        // Keep an explicit physical cross-grade gate for the matched anchor.
        if(FCString::Strcmp(Label,TEXT("BankReference"))==0&&
           (Result.LocalWetSteepM2>.01||Result.LocalCrossSteepM2>.10||Result.LocalGrade>1.0))return false;
        return true;
    };
    const bool First=FCString::Strcmp(Scene,TEXT("Forest"))==0;
    const bool HanamiLake=WildwoodStudio::HanamiYoshinoCommandScope()&&FCString::Strcmp(Scene,TEXT("HanamiLakeCenter"))==0;
    if(!Read(Scene,Point.LocalM,First||HanamiLake))return false;
    if(WildwoodStudio::HanamiYoshinoCommandScope()&&(HanamiLake||FCString::Strcmp(Scene,TEXT("HanamiFallsTop"))==0||FCString::Strcmp(Scene,TEXT("HanamiFallsFoot"))==0||FCString::Strcmp(Scene,TEXT("HanamiOutlet"))==0)){
        const auto Q=Run.Mesh.Query(Point.LocalM.X,Point.LocalM.Y);if(!Q.Valid||!Q.Wet||Q.DepthM<=.025)return false;
    }
    if(FCString::Strcmp(Scene,TEXT("Shore"))==0){
        const bool MappedShore=WildwoodStudio::HanamiPreview02Scope();const auto& Layout=Run.Field.GetRosewaterLayout();
        bool ShoreWet=false;const FVector2D Dir(FMath::Cos(FMath::DegreesToRadians(Point.LookYaw)),FMath::Sin(FMath::DegreesToRadians(Point.LookYaw)));
        for(double D:{2.,4.,6.,8.}){
            const auto XY=Point.LocalM+Dir*D;const auto Q=Run.Mesh.Query(XY.X,XY.Y);
            if(MappedShore?!WildwoodStudio::MappedHydraulicAnchors::LakeShoreWet(Layout,XY.X,XY.Y,Q):(!Q.Valid||Q.DepthM<=.10||Q.WaterM>=.05))continue;
            const FVector World=GetActorTransform().TransformPosition(FVector(XY.X*100.,XY.Y*100.,Q.WaterM*100.));
            double Error=0.;if(!ReadContact(World,Q,Error))return false;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_SHORE_WET xy_m=%.3f,%.3f depth_m=%.6f surface_m=%.6f error_cm=%.6f actual_contact=1 shore_kind=%s"),XY.X,XY.Y,Q.DepthM,Q.WaterM,Error,MappedShore?TEXT("RosewaterLake"):TEXT("Sea"));
            ShoreWet=true;break;
        }
        if(!ShoreWet)return false;
    }
    if(First){
        if(WildwoodStudio::HanamiPreview02Scope()){
            const auto Sample=[&](double X,double Y){return Run.Mesh.Query(X,Y);};
            const auto Bank=WildwoodStudio::MappedHydraulicAnchors::Bank({Run.HanamiWalk.Bank.X,Run.HanamiWalk.Bank.Y,Run.HanamiWalk.Bank.Z},Sample,[](double,double){return true;});
            const auto Arrival=Run.HanamiWalk.Approach;const auto Q=Sample(Arrival.X,Arrival.Y);
            if(!Bank||!WildwoodStudio::MappedHydraulicAnchors::Dry(Q))return false;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_MAPPED_HYDRAULIC_REFERENCE bank_m=%.6f,%.6f arrival_m=%.6f,%.6f source_dry=1 old_wildwood_reference=0"),Bank->P.X,Bank->P.Y,Arrival.X,Arrival.Y);
            if(!Read(TEXT("BankReference"),FVector2D(Bank->P.X,Bank->P.Y),false)||!Read(TEXT("ArrivalReference"),FVector2D(Arrival.X,Arrival.Y),false))return false;
        }else{
            if(!Read(TEXT("BankReference"),FVector2D(32.,24.),false))return false;
            if(!Read(TEXT("ArrivalReference"),FVector2D(-36.,-92.),false))return false;
        }
    }
    return true;
}
bool AIsland::StudioHydraulicShoreProbe(FStudioCoveragePoint& Out) const
{
    if(!StudioRun||!Ready||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("StudioHydraulicWitness")))return false;
    const auto& Run=*StudioRun;
    if(WildwoodStudio::HanamiPreview02Scope()){
        const auto Sample=[&](double X,double Y){return Run.Mesh.Query(X,Y);};
        const auto& Layout=Run.Field.GetRosewaterLayout();
        const auto Shore=WildwoodStudio::MappedHydraulicAnchors::Shore(Layout,Sample);if(!Shore)return false;
        const auto Q=ArtSite(Run,Shore->P.X,Shore->P.Y);Out=FStudioCoveragePoint{};Out.LocalM=FVector2D(Shore->P.X,Shore->P.Y);
        Out.HeightM=Q.HeightM;Out.Slope=Q.Slope;Out.WetDistanceM=Shore->Distance;Out.LookYaw=Shore->YawDegrees;
        Out.World=GetActorTransform().TransformPosition(FVector(Shore->P.X*100.,Shore->P.Y*100.,Q.HeightM*100.+112.));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_MAPPED_HYDRAULIC_ANCHOR scene=Shore xy_m=%.6f,%.6f wet_m=%.6f,%.6f source_dry=1 source_wet=1 shore_kind=RosewaterLake stage_m=%.6f native_seat_pending=1"),Shore->P.X,Shore->P.Y,Shore->Wet.X,Shore->Wet.Y,Layout.Stage);
        return true;
    }
    double Best=-1.e9;
    for(int32 Y=-248;Y<=248;Y+=4)for(int32 X=-248;X<=248;X+=4){
        if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))<200)continue;
        const auto Q=ArtSite(Run,X,Y);
        if(!Q.Valid||Q.Wet||Q.HeightM<.25||Q.HeightM>6.||Q.NormalZ<.90)continue;
        double Wet=99.,Yaw=0.;
        for(double D:{2.,4.,6.,8.})for(const FVector2D V:{FVector2D(1,0),FVector2D(-1,0),FVector2D(0,1),FVector2D(0,-1),FVector2D(.707,.707),FVector2D(-.707,.707),FVector2D(.707,-.707),FVector2D(-.707,-.707)}){
            FStudioPlane W;if(Query(Run,X+V.X*D,Y+V.Y*D,W)&&W.W-W.H>.10&&W.W<.05&&D<Wet){Wet=D;Yaw=FMath::RadiansToDegrees(FMath::Atan2(V.Y,V.X));}
        }
        if(Wet>8.)continue;
        // Prefer a genuinely navigable shore tangent in the physical
        // terrain query before waiting for all authored art. The actual
        // walking capsule is independently checked after native residency.
        bool DryTangent=false;
        for(double Offset:{90.,-90.,135.,-135.}){
            const FVector2D Direction(FMath::Cos(FMath::DegreesToRadians(Yaw+Offset)),FMath::Sin(FMath::DegreesToRadians(Yaw+Offset)));
            const FVector2D Side(-Direction.Y,Direction.X);bool Safe=true;
            for(double D=0.;D<=8.&&Safe;D+=.5)for(double Edge:{-.5,0.,.5}){
                const FVector2D M=FVector2D(X,Y)+Direction*D+Side*Edge;const auto Probe=ArtSite(Run,M.X,M.Y);
                if(!Probe.Valid||Probe.Wet||Probe.NormalZ<.85){Safe=false;break;}
            }
            if(Safe){DryTangent=true;break;}
        }
        if(!DryTangent)continue;
        const double Score=Q.NormalZ-.05*Wet-.02*Q.HeightM;if(Score<=Best)continue;
        Best=Score;Out=FStudioCoveragePoint{};Out.LocalM=FVector2D(X,Y);Out.HeightM=Q.HeightM;Out.Slope=Q.Slope;Out.WetDistanceM=Wet;Out.LookYaw=Yaw;
        Out.World=GetActorTransform().TransformPosition(FVector(X*100.,Y*100.,Q.HeightM*100.+112.));
    }
    return Best>-1.e8;
}
bool AIsland::StudioHydraulicOutletProbe(FStudioHydraulicOutlet& Out) const
{
    if(!StudioRun||!Ready||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("StudioHydraulicCloseWitness")))return false;
    const auto& Run=*StudioRun;const auto& Nodes=Run.Field.Nodes();const auto& Spec=Run.Field.GetRecipe();
    if(WildwoodStudio::HanamiPreview02Scope()){
        const auto& Layout=Run.Field.GetRosewaterLayout();const auto Sample=[&](double X,double Y){return Run.Mesh.Query(X,Y);};
        const auto Outlet=WildwoodStudio::MappedHydraulicAnchors::Outlet(Layout,Sample);if(!Outlet)return false;
        bool BasinFound=false;for(const auto& Node:Nodes)if(Node.PondBasin==0&&Node.Pond&&Node.MeshPondStageM==Layout.Stage){BasinFound=true;break;}
        if(!BasinFound)return false;const auto Q=ArtSite(Run,Outlet->P.X,Outlet->P.Y);
        Out=FStudioHydraulicOutlet{};Out.Basin=0;Out.StageM=Outlet->Wet.Z;Out.OutletM=FVector2D(Outlet->Wet.X,Outlet->Wet.Y);
        Out.View.LocalM=FVector2D(Outlet->P.X,Outlet->P.Y);Out.View.HeightM=Q.HeightM;Out.View.Slope=Q.Slope;
        Out.View.WetDistanceM=Outlet->Distance;Out.View.LookYaw=Outlet->YawDegrees;
        Out.View.World=GetActorTransform().TransformPosition(FVector(Outlet->P.X*100.,Outlet->P.Y*100.,Q.HeightM*100.+112.));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_MAPPED_HYDRAULIC_ANCHOR scene=PondOutlet xy_m=%.6f,%.6f wet_m=%.6f,%.6f source_dry=1 source_wet=1 connected_source_path=1 native_seat_pending=1"),Outlet->P.X,Outlet->P.Y,Outlet->Wet.X,Outlet->Wet.Y);
        return true;
    }

    const auto N=Run.Field.Width();double Best=-1.e9;
    for(std::size_t Index=0;Index<Nodes.size();++Index){
        const auto& From=Nodes[Index];if(From.PondBasin==WildwoodStudio::NoReceiver||From.Receiver==WildwoodStudio::NoReceiver)continue;
        const auto& To=Nodes[From.Receiver];if(!To.Channel||To.PondBasin==From.PondBasin||To.MeshWaterStageM!=From.MeshPondStageM)continue;
        const auto XY=[&](std::size_t I){return FVector2D(double(I%N)*Spec.CellM-Spec.HalfExtentM,double(I/N)*Spec.CellM-Spec.HalfExtentM);};
        FVector2D Spill=XY(From.Receiver);auto Wet=ArtSite(Run,Spill.X,Spill.Y);
        if(!Wet.Valid||Wet.WaterDepthM<.10)continue;
        for(double Radius:{2.,3.,4.,5.,6.,8.})for(unsigned D=0;D<16;++D){
            const double Angle=double(D)*UE_PI/8.;const FVector2D M=Spill+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*Radius;
            const auto Q=ArtSite(Run,M.X,M.Y);if(!Q.Valid||Q.Wet||Q.NormalZ<.88||Q.HeightM<.25)continue;
            const FVector2D Tangent(-FMath::Sin(Angle),FMath::Cos(Angle));bool Clear=false;
            for(double Sign:{-1.,1.}){bool Dry=true;for(double S=0.;S<=3.5;S+=.5){const auto P=M+Tangent*(S*Sign);const auto T=ArtSite(Run,P.X,P.Y);if(!T.Valid||T.Wet||T.NormalZ<.85){Dry=false;break;}}Clear|=Dry;}
            if(!Clear)continue;
            const double Score=Q.NormalZ+.22*Q.FernPotential-.04*Radius-.08*Q.Moisture;if(Score<=Best)continue;
            Best=Score;Out=FStudioHydraulicOutlet{};Out.OutletM=Spill;Out.Basin=From.PondBasin;Out.StageM=From.MeshPondStageM;
            Out.View.LocalM=M;Out.View.HeightM=Q.HeightM;Out.View.Slope=Q.Slope;Out.View.WetDistanceM=Radius;
            Out.View.LookYaw=FMath::RadiansToDegrees(FMath::Atan2(Spill.Y-M.Y,Spill.X-M.X));
            Out.View.World=GetActorTransform().TransformPosition(FVector(M.X*100.,M.Y*100.,Q.HeightM*100.+112.));
        }
    }
    return Best>-1.e8;
}
bool AIsland::StudioHydraulicOutletContact(const FStudioHydraulicOutlet& Point) const
{
    if(!StudioRun||!Ready)return false;
    const auto Q=StudioRun->Mesh.Query(Point.OutletM.X,Point.OutletM.Y);
    if(!Q.Valid||Q.DepthM<.10)return false;
    const FVector Actual=GetActorTransform().TransformPosition(FVector(Point.OutletM.X*100.,Point.OutletM.Y*100.,Q.WaterM*100.));
    FCoastalWater Contact{};double Height=0.;
    if(!StudioGround(Actual,Height,&Contact,nullptr)||!Contact.Valid||!Contact.IsCreek||Contact.HasSwell)return false;
    const double Error=FMath::Max(FMath::Abs(Contact.SurfaceZ-Actual.Z),FMath::Abs(Contact.MeanDepth-Q.DepthM*100.));
    if(Error>1.5)return false;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_OUTLET basin=%llu shared_stage_m=%.6f xy_m=%.3f,%.3f actual_surface_m=%.6f actual_depth_m=%.6f contact_error_cm=%.6f connected_spill=1 flow_solved=0"),static_cast<unsigned long long>(Point.Basin),Point.StageM,Point.OutletM.X,Point.OutletM.Y,Q.WaterM,Q.DepthM,Error);
    // Signed transect from actual dry shore to the actual wet spill. No
    // visual depth inference and no fabricated current.
    for(unsigned I=0;I<=8;++I){
        const FVector2D P=FMath::Lerp(Point.View.LocalM,Point.OutletM,double(I)/8.);
        const auto V=StudioRun->Mesh.Query(P.X,P.Y);if(!V.Valid)return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_DEPTH_PROFILE index=%u xy_m=%.3f,%.3f terrain_m=%.6f stage_m=%.6f depth_m=%.6f wet=%d"),I,P.X,P.Y,V.HeightM,V.WaterM,V.DepthM,int32(V.Wet));
    }
    return StudioHydraulicWaterWitness(Point.View,TEXT("PondOutlet"));
}
bool AIsland::StudioHydraulicContactSettled() const
{
    return StudioRun&&StudioRun->GroundLife.Contact.Active.IsEmpty();
}
bool AIsland::StudioHydraulicContactOpportunity(const FVector& Start,const FVector& Direction,double Required,FStudioHydraulicOpportunity& Out) const
{
    Out=FStudioHydraulicOpportunity{};if(!StudioRun||!Ready||Required<=0.||Direction.IsNearlyZero())return false;
    const auto& Run=*StudioRun;const double Now=GetWorld()->GetTimeSeconds();Out.Wet=GroundWetness(Now);Out.Rain=RainAt(Start,Now);
    const FVector Flat=Direction.GetSafeNormal2D();
    const auto Inspect=[&](UHierarchicalInstancedStaticMeshComponent* Group,bool Rooted){
        if(!Group||!Group->IsRegistered()||!Group->GetStaticMesh())return;
        const FString MeshName=Group->GetStaticMesh()->GetName();
        const bool Leaf=MeshName==TEXT("SM_Litter_BirchTorn")||MeshName==TEXT("SM_Litter_NeedleCast");
        const bool Twig=MeshName==TEXT("SM_Litter_ForkedTwig")||MeshName==TEXT("SM_Litter_StormStick");
        if(!Rooted&&!Leaf&&!Twig)return;
        for(int32 I=0;I<Group->GetInstanceCount();++I){FTransform Actual;if(!Group->GetInstanceTransform(I,Actual,true))continue;
            const FVector Delta=Actual.GetLocation()-Start;const double Along=FVector::DotProduct(Delta,Flat);
            if(Along<0.||Along>Required||(Delta-Flat*Along).Size2D()>(Rooted?53.:27.))continue;
            const FVector Local=GetActorTransform().InverseTransformPosition(Actual.GetLocation());const auto Q=ArtSite(Run,Local.X*.01,Local.Y*.01);
            if(!Q.Valid||Q.Wet||Q.WaterDepthM>.001)continue;
            if(Rooted){++Out.Roots;continue;}
            const double Rain=RainAt(Actual.GetLocation(),Now),Damp=WildwoodStudio::GroundLife::LitterDamp(Q.Moisture,Out.Wet,Rain);
            if(Leaf){++Out.Leaves;if(Damp<.22&&Rain<.22)++Out.DryLeaves;}
            if(Twig){++Out.Twigs;if(Damp<.22&&Rain<.22)++Out.DryTwigs;}
        }
    };
    // Read only the exact registered local tile ownership, not spawned
    // substitute clutter or manipulated contact inputs.
    const FVector Local=GetActorTransform().InverseTransformPosition(Start);
    const FIntPoint Focus(FMath::FloorToInt(Local.X/1600.),FMath::FloorToInt(Local.Y/1600.));
    for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X){
        const FIntPoint Key=Focus+FIntPoint(X,Y);
        if(const auto* Loose=Run.GroundLife.LitterGroups.Find(Key))for(const auto& Entry:*Loose)Inspect(Entry.Get(),false);
        for(const auto* Map:{&Run.NearTiles,&Run.CanopyTiles})if(const auto* Tile=Map->Find(Key);Tile&&Tile->IsValid()){
            TArray<WildwoodStudio::FStudioGroundLife::Group*> Roots;WildwoodStudio::FStudioGroundLife::RootedGroups(**Tile,Roots);
            for(auto* Group:Roots)Inspect(Group,true);
        }
    }
    return true;
}
bool AIsland::StudioShrubPopulationHabitat(FVector2D& AnchorM,FVector& Seat,const AActor* Ignore) const
{
    if(!StudioRun||!Ready||!StudioRun->ShrubPopulation.Active)return false;
    // Real previously qualified A optical habitat, not a placed object or
    // fabricated terrain. Re-evaluate actual adaptive triangle fields.
    AnchorM=FVector2D(88.,-100.);const auto Q=ArtSite(*StudioRun,AnchorM.X,AnchorM.Y);
    if(!ShrubHabitat(Q)||FVector2D::Distance(AnchorM,StudioRun->SpawnM)<36.||!StudioCoverageSeat(AnchorM,Ignore,Seat))return false;
    const FVector Local=GetActorTransform().InverseTransformPosition(Seat)*.01;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_POPULATION_HABITAT_ANCHOR nominal_m=%.3f,%.3f actual_seat_m=%.6f,%.6f canopy=%.6f moisture=%.6f exposure=%.6f slope=%.6f rock=%.6f drainage=%.6f known_prior_habitat=1"),
        AnchorM.X,AnchorM.Y,Local.X,Local.Y,Q.CanopyPotential,Q.Moisture,Q.Exposure,Q.Slope,Q.RockPotential,Q.DrainageDistanceM);
    return true;
}
bool AIsland::StudioShrubPopulationReadTarget(uint64 Id,FVector& Root) const
{
    if(!StudioRun||!Ready||!StudioRun->ShrubPopulation.Active||!Id)return false;
    const auto& P=StudioRun->ShrubPopulation;const auto* Src=WildwoodStudio::ShrubOptical::Source(0);if(!Src)return false;
    for(const auto& Pair:P.Tiles){
        const auto* Seats=P.FrozenSeats.Find(Pair.Key);auto* Batch=Pair.Value.Batch.Get();
        if(!Seats||!Batch||!Batch->IsRegistered()||Batch->GetStaticMesh().Get()!=P.Mesh.Get()||Batch->GetMaterial(0)!=P.Material.Get()||
            Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||!Batch->bEvaluateWorldPositionOffset||Batch->CanEverAffectNavigation()||Batch->GetInstanceCount()!=Seats->Num())continue;
        for(int32 I=0;I<Seats->Num();++I)if((*Seats)[I].Accent.Id==Id){
            FTransform Actual;if(!Batch->GetInstanceTransform(I,Actual,true))return false;
            Root=Actual.TransformPosition(Src->ActualRoot);
            return FVector::Dist(Root,(*Seats)[I].Root)<=.01&&Actual.GetScale3D().Equals(FVector::OneVector,.00001)&&Actual.GetRotation().Equals(FQuat::Identity,.00001);
        }
    }
    return false;
}
bool AIsland::StudioShrubPopulationTarget(const FVector2D& AnchorM,const AActor* Ignore,FVector& Seat,FVector& Root,uint64& Id,TArrayView<const FVector> AvoidSeats) const
{
    if(!StudioRun||!Ready||!StudioRun->ShrubPopulation.Active)return false;
    const auto& P=StudioRun->ShrubPopulation;struct FChoice{uint64 Id;FVector2D M;double D;};TArray<FChoice> Candidates;
    for(const auto& Pair:P.Tiles){
        const auto* Seats=P.FrozenSeats.Find(Pair.Key);if(!Seats)continue;
        for(const auto& S:*Seats){const FVector2D M(S.Accent.RootX,S.Accent.RootY);const double D=FVector2D::Distance(M,AnchorM);
            if(D<=24.)Candidates.Add({S.Accent.Id,M,D});}
    }
    Candidates.Sort([Id](const FChoice& L,const FChoice& R){if((L.Id==Id)!=(R.Id==Id))return L.Id==Id;return L.D!=R.D?L.D<R.D:L.Id<R.Id;});
    for(const auto& Q:Candidates){
        FVector Actual;if(!StudioShrubPopulationReadTarget(Q.Id,Actual))continue;
        for(int32 I=0;I<16;++I){const double A=2.*PI*I/16.;const FVector2D Candidate=Q.M+FVector2D(FMath::Cos(A),FMath::Sin(A))*1.1;
            FVector S;if(!StudioCoverageSeat(Candidate,Ignore,S))continue;
            const FVector Local=GetActorTransform().InverseTransformPosition(S)*.01;const double D=FVector2D::Distance(FVector2D(Local.X,Local.Y),Q.M);
            if(D<.8||D>1.5)continue;
            bool PreviouslyTried=false;for(const auto& Old:AvoidSeats)if(FVector::Dist2D(Old,S)<35.){PreviouslyTried=true;break;}if(PreviouslyTried)continue;
            Seat=S;Root=Actual;Id=Q.Id;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_POPULATION_TARGET id=%016llx root_m=%.6f,%.6f seat_m=%.6f,%.6f actual_registered=1 dry=1 root_distance_m=%.6f bearing=%d"),static_cast<unsigned long long>(Id),Q.M.X,Q.M.Y,Local.X,Local.Y,D,I);
            return true;
        }
    }
    return false;
}
bool AIsland::StudioShrubRootSeat(const FVector2D& LocalM,int32 Variant,const AActor* Ignore,FVector& ActualRoot) const
{
    FString Dir;const auto* S=WildwoodStudio::ShrubOptical::Source(Variant);
    if(!StudioRun||!Surface||!Ready||!S||(!WildwoodStudio::ShrubOptical::Scope(*const_cast<AIsland*>(this),Dir)&&!(StudioRun->ShrubPopulation.Active&&WildwoodStudio::ShrubPopulation::Scope(*const_cast<AIsland*>(this),Dir)))||FVector2D::Distance(LocalM,StudioRun->SpawnM)<36.)return false;
    const auto& Run=*StudioRun;const auto Q=ArtSite(Run,LocalM.X,LocalM.Y);
    const auto Reject=[&](const TCHAR* Why){UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_ROOT_REJECT variant=%d xy_m=%.6f,%.6f reason=%s valid=%d wet=%d channel=%d depth_m=%.6f canopy=%.6f moisture=%.6f exposure=%.6f slope=%.6f rock=%.6f drainage=%.6f"),Variant,LocalM.X,LocalM.Y,Why,int32(Q.Valid),int32(Q.Wet),int32(Q.Channel),Q.WaterDepthM,Q.CanopyPotential,Q.Moisture,Q.Exposure,Q.Slope,Q.RockPotential,Q.DrainageDistanceM);return false;};
    if(!ShrubHabitat(Q))return Reject(TEXT("habitat"));
    FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioShrubExactSeat),true);if(Ignore)Params.AddIgnoredActor(Ignore);
    const auto Floor=[&](const FVector2D& M,FVector& P){
        const auto A=ArtSite(Run,M.X,M.Y);if(!ShrubDry(A))return false;
        const FVector Center=GetActorTransform().TransformPosition(FVector(M.X*100.,M.Y*100.,A.HeightM*100.));FHitResult Hit;
        if(!GetWorld()->LineTraceSingleByChannel(Hit,Center+FVector(0,0,50),Center-FVector(0,0,50),ECC_Visibility,Params)||Hit.GetComponent()!=Surface||FMath::Abs(Hit.ImpactPoint.Z-Center.Z)>1.5)return false;
        P=Hit.ImpactPoint;return true;
    };
    FVector FloorRoot;if(!Floor(LocalM,FloorRoot))return Reject(TEXT("exact_surface"));ActualRoot=FloorRoot-FVector(0,0,.3);
    for(int32 J=0;J<8;++J){const double A=J*PI/4.;FVector P;if(!Floor(LocalM+FVector2D(FMath::Cos(A),FMath::Sin(A))*.025,P)||FMath::Abs(P.Z-FloorRoot.Z)>1.8)return Reject(TEXT("ring_support"));}
    for(const auto& Basal:S->Basal){const FVector World=ActualRoot+Basal-S->ActualRoot;const FVector I=GetActorTransform().InverseTransformPosition(World)*.01;FVector FloorPoint;if(!Floor(FVector2D(I.X,I.Y),FloorPoint)||FMath::Abs(FloorPoint.Z-World.Z)>1.8)return Reject(TEXT("basal_support"));}
    // Conservative actual live halo. Inspect every native registered seat in
    // the signed neighboring near and canopy tiles; no planned assets removed.
    const FIntPoint Key=TileAt(LocalM);
    const FBox Envelope(ActualRoot-FVector(25,25,2),ActualRoot+FVector(25,25,S->HeightCm+16.));
    for(const auto* Map:{&Run.NearTiles,&Run.CanopyTiles})for(int32 DY=-1;DY<=1;++DY)for(int32 DX=-1;DX<=1;++DX){
        const auto* Entry=Map->Find(Key+FIntPoint(DX,DY));if(!Entry||!Entry->IsValid()||unsigned((**Entry).SeatedItems.Num())!=(**Entry).Instances)return Reject(TEXT("halo_incomplete"));
        for(const auto& Item:(**Entry).SeatedItems){
            auto* C=Item.Component.Get();if(!C||!C->IsRegistered())return Reject(TEXT("halo_primitive_unregistered"));
            if(auto* Static=Cast<UHierarchicalInstancedStaticMeshComponent>(C)){
                FTransform Pose;if(Item.StaticIndex<0||!Static->GetStaticMesh()||!Static->GetInstanceTransform(Item.StaticIndex,Pose,true))return Reject(TEXT("halo_static_readback"));
                if(Static->GetStaticMesh()->GetBoundingBox().TransformBy(Pose).Intersect(Envelope))return Reject(TEXT("visual_static_overlap"));
            }else if(auto* Skin=Cast<UInstancedSkinnedMeshComponent>(C)){
                FTransform Pose;if(!Item.SkinId.IsValid()||!Skin->GetInstanceTransform(Item.SkinId,Pose,true)||!Skin->GetSkinnedAsset())return Reject(TEXT("halo_skin_readback"));
                // Actual trunk and lowest branches: conservative root proximity
                // independent of canopy bounds that include all tree instances.
                if(FVector::Dist2D(Pose.TransformPosition(Item.SourceHeel),ActualRoot)<200.)return Reject(TEXT("native_tree_root_clearance"));
            }else return Reject(TEXT("halo_unknown_primitive"));
            if(auto* Proxy=Item.PhysicalCollider.Get();Proxy&&Proxy->IsRegistered()&&Proxy->Bounds.GetBox().Intersect(Envelope))return Reject(TEXT("physical_proxy_overlap"));
        }
    }
    // Collision query is independent of the material-only visual envelope.
    if(GetWorld()->OverlapBlockingTestByChannel(ActualRoot+FVector(0,0,S->HeightCm*.5+5.),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(12.),Params))return Reject(TEXT("physical_overlap"));
    return true;
}
bool AIsland::StudioHanamiThe8Anchor(int32 Variant,FVector2D& AnchorM) const
{
    using namespace WildwoodStudio::HanamiThe8FloorNative;
    FString Dir;if(!StudioRun||!Ready||!Source(Variant)||!Scope(*const_cast<AIsland*>(this),Dir))return false;
    const auto& Walk=StudioRun->HanamiWalk;
    if(!Walk.Found)return false;
    const auto& P=Variant<3&&Walk.MeadowFound?Walk.Meadow:Variant<5?Walk.Approach:Walk.Grove;
    AnchorM=FVector2D(P.X,P.Y);return true;
}
bool AIsland::StudioHanamiThe8Placement(int32 Variant,const FVector2D& AnchorM,const AActor* Ignore,WildwoodStudio::HanamiThe8FloorNative::FPlacement& Out) const
{
    using namespace WildwoodStudio::HanamiThe8FloorNative;
    FString Dir;const auto* S=Source(Variant);
    if(!StudioRun||!Surface||!Ready||!S||!Scope(*const_cast<AIsland*>(this),Dir))return false;
    const auto& Run=*StudioRun;const FTransform Frame=GetActorTransform();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioHanamiThe8ExactFloor),true);if(Ignore)Params.AddIgnoredActor(Ignore);
    const auto Dry=[](const WildwoodStudio::ForestArt::Site& Q){return Q.Valid&&!Q.Wet&&!Q.Channel&&Q.WaterDepthM>=0.&&Q.WaterDepthM<=.001&&Q.DrainageDistanceM>=1.8&&Q.Slope<=.35;};
    const auto Floor=[&](const FVector2D& M,FHitResult& Hit){
        const auto Q=ArtSite(Run,M.X,M.Y);if(!Dry(Q))return false;
        const FVector C=Frame.TransformPosition(FVector(M.X*100.,M.Y*100.,Q.HeightM*100.));
        return GetWorld()->LineTraceSingleByChannel(Hit,C+FVector(0,0,100),C-FVector(0,0,70),ECC_Visibility,Params)&&Hit.GetComponent()==Surface&&FMath::Abs(Hit.ImpactPoint.Z-C.Z)<=1.5;
    };
    int32 HabitatReject=0,PhysicalReject=0,SupportReject=0,ClearanceReject=0,HaloReject=0,CameraReject=0;
    // Bounded deterministic search of real mapped ground, not a fabricated
    // plane. At least 2.5% actual grade; source still must seat individual
    // known basal vertices on the canonical collision surface.
    for(double Radius:{1.6,2.4,3.2,4.0,4.8,5.6,6.4,7.2,8.0})
    for(int32 Bearing=0;Bearing<16;++Bearing){
        const double Angle=double(Bearing)*PI/8.;const FVector2D M=AnchorM+Radius*FVector2D(FMath::Cos(Angle),FMath::Sin(Angle));
        const auto H=PopulationSite(Run,M.X,M.Y);
        if(!Dry(H)||!H.Biome.Active||H.Biome.HanamiFloor<.25||H.RockPotential>.60||H.Slope<.025||H.Slope>.24||
           FVector2D::Distance(M,Run.SpawnM)<3.||(Variant<3&&H.Exposure<.30)){++HabitatReject;continue;}
        FHitResult Center;if(!Floor(M,Center)||Center.ImpactNormal.Z<.95){++PhysicalReject;continue;}
        const FVector Normal=Center.ImpactNormal.GetSafeNormal();
        const double ActualSlope=FMath::Sqrt(Normal.X*Normal.X+Normal.Y*Normal.Y)/FMath::Max(.001,Normal.Z);
        if(ActualSlope<.025||ActualSlope>.24){++PhysicalReject;continue;}
        const FQuat Rotation=FRotationMatrix::MakeFromZX(Normal,FVector(FMath::Cos(Angle),FMath::Sin(Angle),0)).ToQuat();
        const FVector Root=Center.ImpactPoint-Normal*.03;
        const FTransform Pose(Rotation,Root-Rotation.RotateVector(FVector(0,0,S->RootPlaneCm)*S->Scale),FVector(S->Scale));
        const FBox Envelope=FBox(S->Min,S->Max).TransformBy(Pose);
        if(!Envelope.IsValid){++PhysicalReject;continue;}
        double Gap=0.,Bury=0.;bool Supports=true;
        for(int32 I=0;I<S->SupportCount;++I){
            const FVector V=Pose.TransformPosition(S->Support[I]);const FVector L=Frame.InverseTransformPosition(V)*.01;FHitResult Actual;
            if(!Floor(FVector2D(L.X,L.Y),Actual)){Supports=false;break;}
            const double Delta=V.Z-Actual.ImpactPoint.Z;Gap=FMath::Max(Gap,Delta);Bury=FMath::Max(Bury,-Delta);
            if(Gap>S->GapCm||Bury>S->BuryCm){Supports=false;break;}
        }
        if(!Supports){++SupportReject;continue;}
        // Actual complete live near/canopy halo; no preexisting plant removed.
        const FIntPoint Key=TileAt(M);bool Blocked=false,Incomplete=false;
        for(const auto* Map:{&Run.NearTiles,&Run.CanopyTiles})for(int32 DY=-1;DY<=1;++DY)for(int32 DX=-1;DX<=1;++DX){
            const auto* Entry=Map->Find(Key+FIntPoint(DX,DY));if(!Entry||!Entry->IsValid()||unsigned((**Entry).SeatedItems.Num())!=(**Entry).Instances){Incomplete=true;continue;}
            for(const auto& Item:(**Entry).SeatedItems){
                auto* C=Item.Component.Get();if(!C||!C->IsRegistered()){Incomplete=true;continue;}
                if(auto* Static=Cast<UHierarchicalInstancedStaticMeshComponent>(C)){
                    FTransform T;if(Item.StaticIndex<0||!Static->GetStaticMesh()||!Static->GetInstanceTransform(Item.StaticIndex,T,true)){Incomplete=true;continue;}
                    if(Static->GetStaticMesh()->GetBoundingBox().TransformBy(T).Intersect(Envelope))Blocked=true;
                }else if(auto* Skin=Cast<UInstancedSkinnedMeshComponent>(C)){
                    FTransform T;if(!Item.SkinId.IsValid()||!Skin->GetInstanceTransform(Item.SkinId,T,true)||!Skin->GetSkinnedAsset()){Incomplete=true;continue;}
                    if(FVector::Dist2D(T.TransformPosition(Item.SourceHeel),Root)<180.)Blocked=true;
                }else Incomplete=true;
                if(auto* Proxy=Item.PhysicalCollider.Get();Proxy&&Proxy->IsRegistered()&&Proxy->Bounds.GetBox().Intersect(Envelope))Blocked=true;
            }
        }
        if(Incomplete){++HaloReject;continue;}if(Blocked){++ClearanceReject;continue;}
        // Diagnostic camera is physically above real dry terrain, not a UI
        // or synthetic render. Choose a clear true ray and preserve all art.
        const double Extent=FMath::Max3(Envelope.GetSize().X,Envelope.GetSize().Y,Envelope.GetSize().Z);
        const FVector Target=Envelope.GetCenter();TOptional<FVector> Eye;
        for(int32 View=0;View<8;++View){const double A=Angle+View*PI/4.;
            const double Distance=FMath::Clamp(Extent*2.8,22.,170.);
            const FVector Candidate=Target+FVector(FMath::Cos(A)*Distance,FMath::Sin(A)*Distance,FMath::Clamp(Extent*.85,10.,65.));
            const FVector Local=Frame.InverseTransformPosition(Candidate)*.01;FHitResult FloorHit;if(!Floor(FVector2D(Local.X,Local.Y),FloorHit)||Candidate.Z-FloorHit.ImpactPoint.Z<8.)continue;
            FHitResult Occlusion;if(GetWorld()->LineTraceSingleByChannel(Occlusion,Candidate,Target,ECC_Visibility,Params))continue;
            if(!StudioMacroClearView(Candidate,Target,0))continue;Eye=Candidate;break;
        }
        if(!Eye.IsSet()){++CameraReject;continue;}
        Out.Variant=Variant;Out.LocalM=M;Out.ActualPose=Pose;Out.Floor=Center.ImpactPoint;Out.Eye=Eye.GetValue();Out.LookAt=Target;Out.Slope=ActualSlope;Out.MaxGapCm=Gap;Out.MaxBurialCm=Bury;Out.ActualSupports=S->SupportCount;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_THE8_FLOOR_SEAT variant=%d xy_m=%.6f,%.6f slope=%.6f support_points=%d max_gap_cm=%.6f max_bury_cm=%.6f native_scale=%.6f dry=1 actual_surface=1 halo_complete=1 existing_art_removed=0 actual_model_root_plane_cm=%.6f"),Variant,M.X,M.Y,ActualSlope,S->SupportCount,Gap,Bury,S->Scale,S->RootPlaneCm);
        return true;
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_THE8_FLOOR_SEARCH variant=%d habitat_reject=%d physical_reject=%d support_reject=%d clearance_reject=%d halo_reject=%d camera_reject=%d found=0"),Variant,HabitatReject,PhysicalReject,SupportReject,ClearanceReject,HaloReject,CameraReject);return false;
}
bool AIsland::StudioCoverageSeat(const FVector2D& LocalM,const AActor* Ignore,FVector& Location) const
{
    if(!StudioRun||!Surface||!Ready)return false;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioCoverage),true);if(Ignore)Params.AddIgnoredActor(Ignore);
    for(double R:{0.,.8,1.6,2.4,3.2})for(const FVector2D V:{FVector2D(1,0),FVector2D(-1,0),FVector2D(0,1),FVector2D(0,-1),FVector2D(.707,.707),FVector2D(-.707,.707),FVector2D(.707,-.707),FVector2D(-.707,-.707)})
    {
        const FVector2D M=LocalM+V*R;const auto Q=ArtSite(*StudioRun,M.X,M.Y);
        if(!Q.Valid||Q.Wet||Q.NormalZ<.85)continue;
        const auto Center=GetActorTransform().TransformPosition(FVector(M.X*100.,M.Y*100.,Q.HeightM*100.));
        FHitResult Hit;
        if(!GetWorld()->LineTraceSingleByChannel(Hit,Center+FVector(0,0,400),Center-FVector(0,0,100),ECC_Visibility,Params)||
           Hit.GetComponent()!=Surface||FMath::Abs(Hit.ImpactPoint.Z-Center.Z)>3.)continue;
        const FVector Target=Hit.ImpactPoint+FVector(0,0,112);
        if(GetWorld()->OverlapBlockingTestByChannel(Target,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(44.f,100.f),Params))continue;
        Location=Target;return true;
    }
    return false;
}

namespace WildwoodStudio::ClearFilmNativeSightline
{
bool Scope(const AIsland& Owner)
{
    const TCHAR* Args=FCommandLine::Get();FString Dir,Value;
    if(!FParse::Param(Args,TEXT("StudioWaterClearFilmSightline"))||FParse::Value(Args,TEXT("StudioWaterClearFilmSightline="),Value)||
       !HanamiYoshinoCommandScope()||!HanamiMappedV7Requested()||!Owner.GetWorld()||!Owner.HasAuthority()||
       !FParse::Value(Args,TEXT("UserDir="),Dir)||!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-WaterClearFilm-"))||
       !FParse::Param(Args,TEXT("StudioReferenceVolume"))||!FParse::Param(Args,TEXT("StudioLightingReadback"))||
       !FParse::Param(Args,TEXT("WildwoodStudioGroundTrial")))return false;
    for(const TCHAR* Flag:{TEXT("StudioHanamiGeographySurvey"),TEXT("StudioHanamiPrimaryDepth"),TEXT("StudioHanamiThe8FloorWitness"),
        TEXT("StudioHanamiPetalGroundTrial"),TEXT("StudioHanamiSpringHabitatV8"),TEXT("StudioHanamiMeadowV9"),TEXT("StudioHanamiMeadowEcotone"),TEXT("StudioMaterialMatched"),
        TEXT("StudioHanamiIndyAdultTrial"),TEXT("StudioMicroclimateFogTrial")})
        if(FParse::Param(Args,Flag))return false;
    const auto Arm=WaterClearFilm::Requested(Owner.GetWorld(),Owner.HasAuthority());
    return Arm==WaterClearFilm::Arm::Original||Arm==WaterClearFilm::Arm::Clear;
}
bool Plan(const AIsland& Owner,TArray<FView>& Out)
{
    Out.Reset();if(!Scope(Owner)||!Owner.Ready||!Owner.StudioRun||!Owner.StudioRun->HanamiWalk.Found)return false;
    const auto& Run=*Owner.StudioRun;const auto& L=Run.Field.GetRosewaterLayout();
    const auto At=[&](double X,double Y){FStudioPlane P;return Query(Run,X,Y,P)?ClearFilmSightline::Sample{true,P.H,P.W,P.Normal.Z}:ClearFilmSightline::Sample{};};
    const auto Set=ClearFilmSightline::Find({L.Bank.X,L.Bank.Y,L.Bank.Z},{L.LakeCenter.X,L.LakeCenter.Y,L.LakeCenter.Z},At);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_CLEAR_FILM_SIGHTLINE_PLAN normal=%d grazing=%d deep=%d planner_only=1"),
        int32(Set.ShallowNormal.Found),int32(Set.ShallowGrazing.Found),int32(Set.DeepGrazing.Found));
    if(!Set.Complete())return false;
    const FTransform Frame=Owner.GetActorTransform();
    if(!Frame.GetScale3D().Equals(FVector::OneVector,1.e-6)||!Frame.TransformVectorNoScale(FVector::UpVector).Equals(FVector::UpVector,1.e-6))return false;
    const auto World=[&](const ClearFilmSightline::P& P){return Frame.TransformPosition(FVector(P.X,P.Y,P.Z)*100.);};
    for(const auto& V:{Set.ShallowNormal,Set.ShallowGrazing,Set.DeepGrazing}){
        FView& C=Out.AddDefaulted_GetRef();C.Source=V;C.Seat=World(V.Seat);C.Eye=World(V.Eye);C.Surface=World(V.Surface);C.Bed=World(V.Bed);
    }
    return true;
}
bool Validate(const AIsland& Owner,const AActor& Walker,const FView& C,int32 ViewIndex)
{
    if(!Scope(Owner)||!Owner.StudioRun||!Owner.Ready||ViewIndex<0||ViewIndex>2||!C.Source.Found)return false;
    // Locate the exact registered production components by their unique class/name,
    // not by a generic decorative water surface. No private AIsland header change.
    TInlineComponentArray<UGenesisTerrain*> Grounds(&Owner);
    TInlineComponentArray<UProceduralMeshComponent*> Meshes(&Owner);
    UProceduralMeshComponent* Water=nullptr;
    for(auto* M:Meshes)if(M&&M->GetFName()==FName(TEXT("Tide"))){if(Water)return false;Water=M;}
    if(Grounds.Num()!=1||!Grounds[0]||!Grounds[0]->IsPhysicsStateCreated()||!Water||!Water->IsRegistered()||
       Water->IsQueryCollisionEnabled()||!WaterClearFilm::Read(*Water,WaterClearFilm::Requested(Owner.GetWorld(),Owner.HasAuthority()),TEXT("Sightline"),false))return false;
    auto* Ground=Grounds[0];const auto& V=C.Source;
    FVector ActualSeat;
    const auto* Character=Cast<ACharacter>(&Walker);
    if(!Character||!Character->GetCharacterMovement()||!Character->GetCharacterMovement()->IsMovingOnGround()||!Character->GetCapsuleComponent()||
       !Owner.StudioCoverageSeat(FVector2D(V.Seat.X,V.Seat.Y),&Walker,ActualSeat)||
       FVector::Dist(ActualSeat,C.Seat+FVector(0,0,112))>1.5||FVector::Dist2D(Walker.GetActorLocation(),ActualSeat)>1.5)return false;
    const double FloorGap=Walker.GetActorLocation().Z-Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-C.Seat.Z;
    if(FloorGap< -1.5||FloorGap>4.5)return false;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioClearFilmSightline),true);Params.AddIgnoredActor(&Walker);
    FHitResult Hit;
    if(!Ground->LineTraceComponent(Hit,C.Seat+FVector(0,0,100),C.Seat-FVector(0,0,100),Params)||Hit.GetComponent()!=Ground||FVector::Dist(Hit.ImpactPoint,C.Seat)>1.5)return false;
    if(Owner.GetWorld()->OverlapBlockingTestByChannel(C.Eye,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(8.f),Params)||
       Owner.GetWorld()->LineTraceTestByChannel(C.Eye,C.Surface,ECC_Visibility,Params))return false;
    // Read actual registered ordinary water triangle and interpolated genuine UV2 depth.
    const auto* Section=Water->GetProcMeshSection(0);if(!Section||!Section->bSectionVisible||Section->bEnableCollision)return false;
    const FVector Target=Water->GetComponentTransform().InverseTransformPosition(C.Surface);
    double SurfaceError=0.,UVDepth=0.;int32 Triangle=INDEX_NONE;
    for(int32 K=0;K+2<Section->ProcIndexBuffer.Num();K+=3){
        const uint32 IA=Section->ProcIndexBuffer[K],IB=Section->ProcIndexBuffer[K+1],IC=Section->ProcIndexBuffer[K+2];
        const auto& Vertices=Section->ProcVertexBuffer;
        if(IA>=uint32(Vertices.Num())||IB>=uint32(Vertices.Num())||IC>=uint32(Vertices.Num()))return false;
        const auto& A=Vertices[IA];const auto& B=Vertices[IB];const auto& D=Vertices[IC];
        const FVector2D AB(B.Position.X-A.Position.X,B.Position.Y-A.Position.Y),AC(D.Position.X-A.Position.X,D.Position.Y-A.Position.Y),AP(Target.X-A.Position.X,Target.Y-A.Position.Y);
        const double Det=AB.X*AC.Y-AB.Y*AC.X;if(FMath::Abs(Det)<1.e-8)continue;
        const double U=(AP.X*AC.Y-AP.Y*AC.X)/Det,T=(AB.X*AP.Y-AB.Y*AP.X)/Det;
        if(U< -1.e-6||T< -1.e-6||U+T>1.+1.e-6)continue;
        const double Z=A.Position.Z+U*(B.Position.Z-A.Position.Z)+T*(D.Position.Z-A.Position.Z);
        SurfaceError=FMath::Abs(Target.Z-Z);UVDepth=A.UV2.X+U*(B.UV2.X-A.UV2.X)+T*(D.UV2.X-A.UV2.X);
        if(SurfaceError>1.5||FMath::Abs(UVDepth-V.SurfaceDepth)>.015)return false;
        Triangle=K/3;break;
    }
    if(Triangle==INDEX_NONE)return false;
    // Actual refracted geometric ray against live terrain collision. With air
    // n=1 and water n=1.333, tangential component is scaled by 1/1.333.
    // This is a geometric opportunity, never a claim UE SLW renders exact Snell.
    const FVector IntoWater=(C.Bed-C.Surface).GetSafeNormal();
    FHitResult BedHit;
    if(!Ground->LineTraceComponent(BedHit,C.Surface,C.Bed+IntoWater*3.,Params)||BedHit.GetComponent()!=Ground||FVector::Dist(BedHit.ImpactPoint,C.Bed)>1.5)return false;
    FHitResult FirstWetHit;
    if(!Owner.GetWorld()->LineTraceSingleByChannel(FirstWetHit,C.Surface,C.Bed+IntoWater*3.,ECC_Visibility,Params)||
       FirstWetHit.GetComponent()!=Ground||FVector::Dist(FirstWetHit.ImpactPoint,BedHit.ImpactPoint)>1.5)return false;
    const FVector Air=(C.Surface-C.Eye).GetSafeNormal();
    const double AirCos=-Air.Z,WaterCos=-IntoWater.Z,PathCm=FVector::Dist(C.Surface,BedHit.ImpactPoint);
    if(AirCos<=0.||WaterCos<=0.||FMath::Abs(FMath::Sqrt(FMath::Max(0.,1.-AirCos*AirCos))/1.333-FMath::Sqrt(FMath::Max(0.,1.-WaterCos*WaterCos)))>1.e-5)return false;
    const double ActualBedDepth=(C.Surface.Z-BedHit.ImpactPoint.Z)*.01;
    if(ViewIndex==0&&(AirCos<.66||ActualBedDepth<.08||ActualBedDepth>.40))return false;
    if(ViewIndex==1&&(AirCos<.10||AirCos>.40||ActualBedDepth<.08||ActualBedDepth>.40))return false;
    if(ViewIndex==2&&(AirCos<.08||AirCos>.40||ActualBedDepth<2.))return false;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_CLEAR_FILM_SIGHTLINE_GEOMETRY index=%d triangle=%d seat=%.6f,%.6f,%.6f eye=%.6f,%.6f,%.6f surface=%.6f,%.6f,%.6f bed=%.6f,%.6f,%.6f surface_depth_m=%.6f bed_depth_m=%.6f path_m=%.6f air_cos=%.8f water_cos=%.8f water_error_cm=%.6f bed_error_cm=%.6f capsule_floor_gap_cm=%.6f dry_capsule=1 actual_ground=1 actual_water=1 air_collision_clear=1 water_collision_clear=1 raster_visibility_pending=1"),
        ViewIndex,Triangle,ActualSeat.X,ActualSeat.Y,ActualSeat.Z,C.Eye.X,C.Eye.Y,C.Eye.Z,C.Surface.X,C.Surface.Y,C.Surface.Z,
        BedHit.ImpactPoint.X,BedHit.ImpactPoint.Y,BedHit.ImpactPoint.Z,UVDepth,ActualBedDepth,PathCm*.01,AirCos,WaterCos,SurfaceError,FVector::Dist(BedHit.ImpactPoint,C.Bed),FloorGap);
    return true;
}
}
#endif
