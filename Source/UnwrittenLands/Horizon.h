#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SaveGame.h"
#include "GameFramework/HUD.h"
#include "ProceduralMeshComponent.h"
#include "InstanceDataTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Scalability.h"
#include "CoastClimate.h"
#include "CoastPlume.h"
#include "StoneClearance.h"
#include "CoastFooting.h"
#include "CoastWake.h"
#include "Driftwood/ContactWake.h"
#include "CoastObstacle.h"
#include "CoastSteering.h"
#include "Equipment/ReelRecord.h"
#include "Radiance/Daylight.h"
#include "Radiance/GoldenCoast.h"
#include "Horizon.generated.h"

namespace ReelHost { struct FAccess; struct FSession; }
namespace Atmosphere { struct Result; }
namespace WildwoodStudio::HanamiThe8FloorNative { struct FPlacement; }
namespace WildwoodStudio { struct FStudioVendorInteractionPatch; }

class UProceduralMeshComponent;
class UInputMappingContext;
class UCameraComponent;
class UMaterialInterface;
class UEcoregionPalette;
namespace Verdant::Ecoregions { struct Profiles; }
namespace Verdant::Ecoregions::LivingCanopy { class Index; }
namespace Verdant::Wildwood { struct FUpperInputs; }
class USoundBase;
class UAudioComponent;
class UHierarchicalInstancedStaticMeshComponent;
class UInstancedSkinnedMeshComponent;
namespace Terra::Valley { struct World; }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
namespace Terra::Valley::Terrain { template<class> struct CorriesJob; }
#endif
namespace Verdant::Biosphere::Woodland { class Canopy; class BeltMix; }
namespace Verdant::Zephyr { struct FLocal; struct FGroundContact; }
namespace Verdant::Underwood { struct FLayer; }
namespace Verdant::Aesthetica::Litter { class FBinding; }

enum class ECoveRoute : uint8 { Cove, Birch, Bluff, Shelf, Sound, Gorge, Wildwood, Corrie, Ridge, Riverbank, WildwoodLantern };

struct FExplorerKey
{
    FKey Original;
    FString Label;
    FString Group;
};

// In UE 5.9 the body setup key delegates complex geometry identity to the provider.
UCLASS()
class UGenesisTerrain : public UProceduralMeshComponent
{
    GENERATED_BODY()
public:
    FString GeometryKey;
    virtual bool GetPhysicsTriMeshData(FTriMeshCollisionData* Data,bool All) override;
    virtual void GetMeshId(FString& OutMeshId) override { OutMeshId = GeometryKey; }
};

// The analytic long waves exclude cosmetic ripples. Values are in UE world
// centimetres, seconds and centimetres per second. No solid water collision.
USTRUCT(BlueprintType)
struct FCoastalWater
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Water")
    bool Valid = false;
    UPROPERTY(BlueprintReadOnly, Category="Water")
    bool HasSwell = false;
    UPROPERTY(BlueprintReadOnly, Category="Water")
    bool IsCreek = false;
    UPROPERTY(BlueprintReadOnly, Category="Water")
    double SurfaceZ = 0.;
    UPROPERTY(BlueprintReadOnly, Category="Water")
    double MeanDepth = 0.;
    UPROPERTY(BlueprintReadOnly, Category="Water")
    FVector Normal = FVector::UpVector;
    UPROPERTY(BlueprintReadOnly, Category="Water")
    FVector ParticleVelocity = FVector::ZeroVector;
};

USTRUCT(BlueprintType)
struct FIslandSample
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    bool bValid = false;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    double ServerSeconds = 0.;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    double FloorZ = 0.;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    FVector2D Wind = FVector2D::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    float Gust = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    float Rain = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    float Wetness = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    FCoastalWater Water;
    // SI horizontal velocity contributed by the outlet beneath the ocean
    // surface. Only available if the coast won the waterline test.
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    bool HasCoastalDrift=false;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    FVector2D CoastalDriftMps=FVector2D::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    FCoastClimate Climate;
};

USTRUCT(BlueprintType)
struct FLocalWalkState
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    bool bLocal = false;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    bool bReady = false;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    bool bSolo = false;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    bool bShowcase = false;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    bool bFirstPerson = false;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    bool bSprinting = false;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    bool bCleanView = false;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    bool bWaymarks = false;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    bool bCanSave = false;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    bool bJourneySucceeded = false;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    float CooldownSeconds = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    FString JourneyMessage;
};

USTRUCT(BlueprintType)
struct FWaymarkRow
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    FString SlotId;
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    FDateTime SavedUtc = FDateTime::MinValue();
    UPROPERTY(BlueprintReadOnly, Category="Explorer")
    int32 Number = 0;
};

USTRUCT(BlueprintType)
struct FIslandRecipe
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="World")
    int32 Seed = 31;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="World", meta=(ClampMin="256",ClampMax="1024",Units="m"))
    float Radius = 512;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="World", meta=(ClampMin="10",ClampMax="150",Units="m"))
    float Relief = 84;

    UPROPERTY(BlueprintReadOnly, Category="World")
    int32 Version = 1;

    // Independent of the terrain signature. Older waymarks deserialize as zero.
    UPROPERTY(BlueprintReadOnly, Category="World")
    int32 ForestVersion = 0;

    // Distinct occupancy even where the terrain and upland edition agree.
    UPROPERTY(BlueprintReadOnly, Category="World")
    int32 BankEdition = 0;

    int32 WaymarkSchema() const { return BankEdition==1 ? 4 : 1+ForestVersion; }

    // The valley supplies its own heights. Keep the joined channel,
    // swash, physical footing and bank rules that consume those heights.
    int32 SurfaceVersion() const { return Version==8 ? 7 : Version; }
};

UCLASS()
class UWaymark : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY()
    int32 Schema = 0;
    // Ephemeral art comparison, never part of the saved world schema.
    bool LanternComparison = false;
    UPROPERTY()
    FReelRecord Reel;
    UPROPERTY()
    TArray<uint8> HomeData;
    UPROPERTY()
    FGuid WorldId;
    UPROPERTY()
    FIslandRecipe Recipe;
    UPROPERTY()
    uint32 TerrainDigest = 0;
    UPROPERTY()
    FVector LocalPosition = FVector::ZeroVector;
    UPROPERTY()
    FRotator View = FRotator::ZeroRotator;
    UPROPERTY()
    FName Region;
    UPROPERTY()
    int32 AuthoredRevision = 0;
};

UCLASS()
class AWaymarkHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    void Notify(const FString& Message);
    // Expire only the prompt being answered. Clearing Caption would replay the arrival guide.
    void DismissNotification(const FString& Expected)
    {
        if (!Expected.IsEmpty() && Caption.Equals(Expected,ESearchCase::CaseSensitive)) HideAt=0.;
    }
    bool CleanView = false;
    bool GuideOpen = false;
    UPROPERTY(BlueprintReadOnly, Category="Weather")
    bool ShowGusts = false;
    uint64 CaptureFrame = MAX_uint64;
private:
    void DrawGusts();
    TWeakObjectPtr<class AIsland> LocalWeather;
    FString Caption;
    double HideAt = 0.;
};

USTRUCT(BlueprintType)
struct FCoastView
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera")
    FName Label;
    // Local offsets from the island origin, in Unreal centimetres.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera")
    FVector Location = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera")
    FRotator Rotation = FRotator::ZeroRotator;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera", meta=(ClampMin="20",ClampMax="110"))
    float FieldOfView = 75;
};

UCLASS()
class AIsland : public AActor
{
    GENERATED_BODY()
public:
    AIsland();
    virtual void PostRegisterAllComponents() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing=OnRep_Recipe, Category="Island")
    FIslandRecipe Recipe;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Showcase")
    TArray<FCoastView> ReferenceViews;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Showcase")
    FCoastView CrosswindView;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Showcase")
    TArray<FCoastView> WindwardViews;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Showcase")
    FCoastView WindwardCrosswind;
    bool IsShowcase() const;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Showcase")
    TArray<FCoastClimate> Faces;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Showcase", meta=(ClampMin="1",ClampMax="180",Units="s"))
    float TransitionSeconds = 10.f;
    UFUNCTION(BlueprintPure, Category="Showcase")
    FCoastClimate ClimateAt(double ServerSeconds) const;
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Showcase")
    bool SelectFace(int32 Slot);
    bool HasFace() const { return Climate.Slot!=INDEX_NONE; }
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Showcase", meta=(ClampMin="0.25",ClampMax="30",Units="s"))
    float WindAdjustmentSeconds = 2.f;
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Showcase")
    bool SetFaceWind(float MetresPerSecond);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Weather")
    bool SetRainIntensity(float Amount);
    float DaylightWeight() const { return Daylight; }
    float RainTarget() const { return Climate.To.Rain; }
    float RainStrength(double Time) const;
    float FaceWindTarget() const;
    float DefaultFaceWind() const;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Island")
    TObjectPtr<UMaterialInterface> TerrainMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Island")
    TObjectPtr<UMaterialInterface> OceanMaterial;
    // Optional on versions 3 and 4. Clear to restore the original dry slope.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Island|Hydrology")
    TObjectPtr<UMaterialInterface> CreekMaterial;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Island|Hydrology")
    TObjectPtr<UMaterialInterface> BankMaterial;
    // Blend from the authored boulder surface to washed river shingle.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Island|Hydrology", meta=(ClampMin="0",ClampMax="1"))
    float ShingleWear = 1.f;
    // Multiply only the daytime water reflection. Moonlight uses the authored material.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water", meta=(ClampMin="0",ClampMax="1"))
    float SunGlintScale = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spindrift")
    TObjectPtr<UMaterialInterface> SprayMaterial;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spindrift", meta=(ClampMin="0",ClampMax="2"))
    float SprayDensity = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spindrift", meta=(ClampMin="2",ClampMax="18",Units="m/s"))
    float SprayOnset = 7.f;
    // Fraction of available mixing-edge bursts to keep inside the shared spray budget.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spindrift", meta=(ClampMin="0",ClampMax="1"))
    float MouthSpray = .72f;
    // River impacts share the view's spray budget, even on windless days.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spindrift", meta=(ClampMin="0",ClampMax="1"))
    float BoulderSpray = .85f;
    // Transient flecks carried by the existing creek current. Zero disables this layer.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Island|Hydrology", meta=(ClampMin="0",ClampMax="1"))
    float StreamFoam = .78f;
    // Attenuate overlapping fragments behind the leading bubble at each leg.
    // 1 restores the original opacity without changing the flow or coverage.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Island|Hydrology", meta=(ClampMin="0",ClampMax="1"))
    float BootTrailOpacity = .8f;
    // Local water-impact samples per second in full rain. Ground, body,
    // footfalls and breaking waves have independent emission schedules.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water|Spindrift", meta=(ClampMin="0",ClampMax="120"))
    float RainImpactRate = 108.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category="Water", meta=(ClampMin="0",ClampMax="2"))
    float SwellGain = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category="Water", meta=(ClampMin="0",ClampMax="1"))
    float Choppiness = .65f;
    // Split wave edges in water shallower than this depth. Zero restores the original mesh.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Water", meta=(ClampMin="0",ClampMax="12",Units="m"))
    float ShoreDetailDepth = 5.f;
    // Mean surface to capsule base. Storm crests alone never force a return.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category="Water", meta=(ClampMin="20",ClampMax="155",Units="cm"))
    float WadeLimit = 145.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Sound")
    TObjectPtr<USoundBase> Splash;
    UFUNCTION(BlueprintPure, Category="Water")
    FCoastalWater WaterAt(FVector WorldPosition, double ServerSeconds) const;
    Coast::Plume NearbyOutflow(const FVector& Eye,double ServerSeconds) const;
    bool FloorAt(const FVector& WorldPosition, double& Height) const;
    // Visual root screen in island centimetres. Refined cells retain the existing tree.
    bool SupportsRootCone(const FTransform& Pose,double RadiusCm,double MinimumDrop) const;
    UFUNCTION(BlueprintPure, Category="Explorer")
    FIslandSample SampleEnvironment(FVector WorldPosition) const;
    // Optional island-local support normal from the very same triangle.
    FIslandSample SampleContact(FVector WorldPosition,FVector* FloorNormal) const;
    // Shared authoritative atmosphere; preserve the existing horizontal sample API.
    Atmosphere::Result SampleAtmosphere(FVector WorldPosition) const;
    Atmosphere::Result SampleAtmosphere(FVector WorldPosition,const FIslandSample& Coherent) const;
    // Experimental drainage query only. An empty path means no viable outlet.
    UFUNCTION(BlueprintCallable, Category="Island|Hydrology")
    TArray<FVector> TraceCreekCourse() const;
    // Only enrich a winning Channel sample from the current island.
    TOptional<double> FittedSupply(const FVector& WorldCm,double Wetness,FVector2D* Direction=nullptr,int32* Segment=nullptr) const;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove")
    TObjectPtr<UStaticMesh> Spruce;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove")
    TObjectPtr<UStaticMesh> Boulder;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove")
    TObjectPtr<UMaterialInterface> BoulderOverride;

    // New islands only. Existing waymarks use their own generator version.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove", meta=(ClampMin="1",ClampMax="7"))
    int32 NewWorldVersion=1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove", meta=(ClampMin="20",ClampMax="62",Units="m"))
    float MeadowRange=48.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove")
    TObjectPtr<UStaticMesh> Grass;
    // Reserve the maximum lateral displacement of the grass wind shader.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove", meta=(ClampMin="0",ClampMax="150",Units="cm"))
    float GrassWindClearance=43.f;
    // Cosmetic ground cover only. One preserves the original patch distribution.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove", meta=(ClampMin="0",ClampMax="4"))
    float GrassCover = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove")
    bool FollowGrassSlope = false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove")
    TObjectPtr<UMaterialInterface> GrassOverride;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove")
    TObjectPtr<UMaterialInterface> SpruceOverride;
    // In metres. Leave zero for materials without a matching distance fade.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove", meta=(ClampMin="0",ClampMax="350",Units="m"))
    float CanopyMotionDistance=0.f;
    // Blend linear and soft wood response in the three Verdant forests.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove", meta=(ClampMin="0",ClampMax="1"))
    float CrownFlex=1.f;
    // Listener and drift response only. Captured at woodland creation.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove")
    TObjectPtr<UEcoregionPalette> WoodlandPalette;
    const Verdant::Ecoregions::Profiles& RegionalProfiles() const;
    // Local, cosmetic crown fall and creek drift. Zero turns off the pool.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove", meta=(ClampMin="0",ClampMax="24"))
    int32 WoodlandDriftBudget=24;
#if WITH_EDITOR
    // Private paired cost runs only. Count submissions between two ReadEye commands.
    bool MeasuringAir=false;
    int32 AirTicks=0,AirDrawTicks=0;
    int64 AirTriangles=0;
#endif
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grove")
    TObjectPtr<UMaterialInterface> WoodlandDriftMaterial;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing=OnRep_Recipe, Category="Grove", meta=(ClampMin="0.0",ClampMax="1.0"))
    float TreeCover = .64f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Island")
    bool AutoPreview = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category="Weather", meta=(Units="m/s"))
    FVector2D WindVelocity = FVector2D(6.,2.);
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category="Weather|Front", meta=(ClampMin="1",ClampMax="3"))
    float WindMultiplier = 2.1f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category="Weather|Front", meta=(ClampMin="1",ClampMax="2"))
    float SwellMultiplier = 1.65f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category="Weather|Front", meta=(ClampMin="3",ClampMax="120",Units="s"))
    float WindRiseSeconds = 7.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category="Weather|Front", meta=(ClampMin="3",ClampMax="180",Units="s"))
    float SwellRiseSeconds = 18.f;
    // Multiplier for the authored volumetric cloud material's wind vector.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category="Weather|Front", meta=(ClampMin="0",ClampMax="5"))
    float CloudDrift = 1.f;
    UFUNCTION(BlueprintPure, Category="Weather")
    FVector2D WindAt(double ServerSeconds) const;
    UFUNCTION(BlueprintPure, Category="Weather")
    float SwellAt(double ServerSeconds) const;
    bool TurnWind();
    void ApplyLocalWindEdit(TFunctionRef<void()> Edit);
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Sound")
    TObjectPtr<USoundBase> Boughs;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Sound")
    TObjectPtr<USoundBase> Swash;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Sound")
    TObjectPtr<USoundBase> Showers;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Sound")
    TObjectPtr<USoundBase> Runnel;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Sound")
    TObjectPtr<USoundBase> Riffle;
    bool ListenToCreek(const FVector& Ear, double Time, FVector& Source, FVector& Whitewater,
                       float& Current, float& Breakup) const;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Sound")
    TArray<TObjectPtr<USoundBase>> Treads;
    // Optional close contact layers in leaf curl, fold, needles, twig order.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Sound")
    TArray<TObjectPtr<USoundBase>> WoodlandSteps;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Sound", meta=(ClampMin="0",ClampMax="1"))
    float Ambience = .54f;
    // Direct sunlight only. Zero preserves the map's lighting.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Sun", meta=(ClampMin="0",ClampMax="1"))
    float WoodlandWarmth = .86f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Sun", meta=(ClampMin="3",ClampMax="30",Units="deg"))
    float EveningElevation = 9.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Sun", meta=(Units="deg"))
    float EveningTurn = 25.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Sun", meta=(ClampMin="1",ClampMax="90",Units="s"))
    float EveningSeconds = 10.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Night")
    TObjectPtr<UMaterialInterface> NightSkyMaterial;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Night", meta=(ClampMin="1",ClampMax="85",Units="deg"))
    float MoonElevation = 11.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Night", meta=(ClampMin="-180",ClampMax="180",Units="deg"))
    float MoonBearing = -15.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Night", meta=(ClampMin="0",ClampMax="2"))
    float MoonLux = .17f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Night", meta=(ClampMin="-6",ClampMax="6"))
    float NightExposureEV = -1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Night", meta=(ClampMin="0.5",ClampMax="1.5"))
    float NightShadowGamma = 1.14f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Night", meta=(ClampMin="0",ClampMax="1"))
    float MoonSpecular = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather|Night", meta=(ClampMin="0.25",ClampMax="1"))
    float MoonCloudResolution = 1.f;
    bool ReverseDaylight();
    UFUNCTION(BlueprintPure, Category="Weather")
    float GustAt(FVector WorldPosition, double ServerSeconds, float LagSeconds = 0.f) const;
    UFUNCTION(BlueprintPure, Category="Weather")
    float RainAt(FVector WorldPosition, double ServerSeconds) const;
    // Integrated rainfall for the island. Local ground materials determine
    // how it appears on soil, turf and rock.
    UFUNCTION(BlueprintPure, Category="Weather")
    float GroundWetness(double ServerSeconds) const;

    UFUNCTION(CallInEditor, Category="Island")
    void Preview();

    UFUNCTION(CallInEditor, Category="Island")
    void ClearPreview();

#if WITH_EDITOR
    UFUNCTION(BlueprintCallable, Category="Grove")
    bool AddMissingGroveCollision();
#endif

    UFUNCTION(BlueprintPure, Category="Island")
    float ElevationMetres(FVector2D Metres) const;
    // Standalone First Valley has separate terrain and no island save slot.
    TSharedPtr<struct FFirstValleyRun> FirstValley;
    FString ValleyStatus;
    void BeginFirstValley();
    void AdvanceFirstValley(float Delta);
    void EndFirstValley();
    bool LanternComparison = false;
    bool LanternVisualFailed = false;
    // Studio is a separate procedural visit. No legacy forest or journey is mutated.
    bool StudioWorld=false;
    TSharedPtr<struct FWildwoodStudioRun> StudioRun;
    bool BuildStudio();
    void AdvanceStudio(float Delta);
    void EndStudio();
    bool StudioLanding(FVector& Location,int32 Offset) const;
    double StudioArrivalYaw() const;
    bool StudioArrivalResident(int32& Near,int32& Canopy) const;
    bool StudioGroundTextureReadback(const FString& Stage,bool Log) const;
    bool StudioGround(const FVector& WorldPosition,double& Height,FCoastalWater* Water,FVector* Normal) const;
    float StudioElevation(FVector2D Metres) const;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    struct FStudioCoveragePoint
    {
        FVector World=FVector::ZeroVector;
        FVector2D LocalM=FVector2D::ZeroVector;
        double HeightM=0.,Canopy=0.,Fern=0.,Rock=0.,Moisture=0.,Exposure=0.,Slope=0.,WetDistanceM=0.,LookYaw=0.;
        FVector2D PlannedArtM=FVector2D::ZeroVector;uint64 PlannedArtId=0;int32 PlannedRole=-1;
    };
    struct FStudioCanopyTransectCandidate{FVector2D Start,Direction;TArray<double> Light;int32 Intermediate=0,Boundaries=0;};
    bool StudioCanopyTransectPlans(TArray<FStudioCanopyTransectCandidate>& Out) const;
    bool StudioCanopyTransectWitness(const FVector2D& LocalM,int32 Sample) const;
    struct FStudioMixedWalkRoute{TArray<FVector2D> Points;double Length=0.;int32 OakStations=0;};
    bool StudioMixedWalkPlans(TArray<FStudioMixedWalkRoute>& Out) const;
    bool StudioMixedWalkWitness(const FVector2D& LocalM,int32 Sample) const;
    bool StudioCoverageProbe(int32 Kind,TArrayView<const FVector2D> Avoid,FStudioCoveragePoint& Out) const;
    bool StudioCoverageResident(const FVector2D& LocalM,int32& Near,int32& Canopy,bool LogMissing=false) const;
    struct FStudioCloverTarget{FIntPoint Tile;int32 Index=INDEX_NONE;FVector Heel;uint64 Digest=0;};
    bool StudioCloverSurveySeed() const;
    bool StudioCloverSurveyTarget(const FVector2D& LocalM,FStudioCloverTarget& Out) const;
    bool StudioCloverSurveyRead(const FStudioCloverTarget& Target,FVector& Heel) const;

    bool StudioVendorInteractionPatch(const FVector2D& NearM,uint64 Wanted,WildwoodStudio::FStudioVendorInteractionPatch& Out) const;
    bool StudioCoverageSeat(const FVector2D& LocalM,const AActor* Ignore,FVector& Location) const;
    bool StudioShrubRootSeat(const FVector2D& LocalM,int32 Variant,const AActor* Ignore,FVector& ActualRoot) const;
    bool StudioHanamiThe8Anchor(int32 Variant,FVector2D& AnchorM) const;
    bool StudioHanamiThe8Placement(int32 Variant,const FVector2D& AnchorM,const AActor* Ignore,WildwoodStudio::HanamiThe8FloorNative::FPlacement& Out) const;
    bool StudioShrubPopulationHabitat(FVector2D& AnchorM,FVector& Seat,const AActor* Ignore) const;
    bool StudioShrubPopulationTarget(const FVector2D& AnchorM,const AActor* Ignore,FVector& Seat,FVector& Root,uint64& Id,TArrayView<const FVector> AvoidSeats={}) const;
    bool StudioShrubPopulationReadTarget(uint64 Id,FVector& Root) const;
    bool StudioCoverageArtWitness(const FStudioCoveragePoint& Point,const TCHAR* Scene,FBox* StaticBounds=nullptr,bool Log=true) const;
    bool StudioGroundPhysicsGrassTarget(const FVector2D& Around,FStudioCoveragePoint& Out) const;
    bool StudioMacroClearView(const FVector& Eye,const FVector& Upper,uint64 TargetId) const;
    bool StudioMacroLighting(TArray<double>& Out) const;
    bool StudioHydraulicWaterWitness(const FStudioCoveragePoint& Point,const TCHAR* Scene) const;
    struct FStudioNamedWaterView {FVector2D StartM=FVector2D::ZeroVector,ApproachM=FVector2D::ZeroVector,WaterM=FVector2D::ZeroVector;FVector TargetWorld=FVector::ZeroVector;};
    bool StudioNamedWaterPlans(int32 SiteIndex,TArray<FStudioNamedWaterView>& Out) const;
    bool StudioNamedWaterValidate(const FStudioNamedWaterView& View,const AActor& Walker,FVector& EyeWorld) const;

    bool StudioHydraulicShoreProbe(FStudioCoveragePoint& Out) const;
    struct FStudioHydraulicOutlet {FStudioCoveragePoint View;FVector2D OutletM=FVector2D::ZeroVector;uint64 Basin=0;double StageM=0.;};
    struct FStudioHydraulicOpportunity {int32 Leaves=0,Twigs=0,Roots=0,DryLeaves=0,DryTwigs=0;double Wet=0.,Rain=0.;};
    bool StudioHydraulicOutletProbe(FStudioHydraulicOutlet& Out) const;
    bool StudioHydraulicOutletContact(const FStudioHydraulicOutlet& Point) const;
    bool StudioHydraulicContactOpportunity(const FVector& Start,const FVector& Direction,double Required,FStudioHydraulicOpportunity& Out) const;
    bool StudioHydraulicContactSettled() const;
#endif
    // Presentation witness only: no authority to grant a physically calibrated clamp.
    struct FLanternStemVisual
    {
        TWeakObjectPtr<UPrimitiveComponent> Component;
        TWeakObjectPtr<UObject> Asset;
        FPrimitiveInstanceId Slot;
        FTransform Canonical,Shown;
        FGuid World;
        unsigned Form=0;
        bool Skinned=false;
    };
    TMap<uint64,FLanternStemVisual> LanternStemVisuals;
    // Canonical and Shown are island-local; caller must supply authoritative parent pose.
    bool ReadLanternStemVisual(uint64 StemId,unsigned Form,const FTransform& Canonical,FLanternStemVisual& Out) const;
    bool ReplaceLanternBatch(UHierarchicalInstancedStaticMeshComponent& Stock,unsigned TreeForm=0,TArrayView<const double> HeightsCm={},TArrayView<const uint64> StemIds={});
    UPrimitiveComponent* LanternYoungBatch(UHierarchicalInstancedStaticMeshComponent& Stock,uint64 Key,bool Conifer=true);
    bool Ready = false;
    uint32 Digest = 0;
    static uint32 RecipeDigest(const FIslandRecipe& Data);
    // Game-thread borrow only. Recheck WorldId, digest and producer at commit.
    const Terra::Valley::World* ReadyValley() const;
    // Game-thread borrow valid only until the current population is released.
    const Verdant::Biosphere::Woodland::Canopy* ReadyCanopy() const;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    TSharedPtr<const Verdant::Ecoregions::LivingCanopy::Index> CanopyRegions;
    TSharedPtr<const Verdant::Wildwood::FUpperInputs> UpperInputs;
#endif
    TSharedPtr<const Verdant::Biosphere::Woodland::BeltMix> MidstoryStand;
    TWeakObjectPtr<UMaterialInterface> MidstoryNeedles;
    void TrackYoungWind(UMaterialInstanceDynamic* Mat) { WoodlandWind.Add(Mat); }
    bool IsVerdantCove() const;
    bool IsVerdantUplands() const;
    bool IsVerdantJourney() const;
    bool IsWildwood() const;
    int32 WildwoodBodies() const { return StandingTrunks; }
    UHierarchicalInstancedStaticMeshComponent* WildwoodCarrier() const;
    void BrowseMeadow(const FTransform& Rabbit,struct FMarramBite& Result) const;
    bool Landing(FVector& Location, int32 Offset = 0) const;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Island", meta=(ClampMin="1"))
    int32 AuthoredRevision = 1;
    UPROPERTY(ReplicatedUsing=OnRep_Recipe, BlueprintReadOnly, Category="Island")
    FGuid WorldId;
    bool Visit(const UWaymark& Destination,ACharacter* Walker,bool& Fallback,struct FWoodlandReturn* Pending=nullptr);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    FDelegateHandle ExplorerStarted;
    FDelegateHandle WoodlandFrame;
    void AdvanceWoodland(UWorld* World,ELevelTick TickMode,float DeltaSeconds);
    friend struct Verdant::Zephyr::FLocal;
    friend struct Verdant::Zephyr::FGroundContact;
    friend struct Verdant::Underwood::FLayer;
    void AttachExplorer(APawn* Pawn);
    UPROPERTY(VisibleAnywhere, Category="Island")
    TObjectPtr<UProceduralMeshComponent> Land;

    UPROPERTY(VisibleAnywhere, Category="Island")
    TObjectPtr<UProceduralMeshComponent> Sea;

    UPROPERTY(Transient, DuplicateTransient)
    TObjectPtr<UGenesisTerrain> Surface;
    TSharedPtr<const Terra::Valley::World> ValleyWorld;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    TSharedPtr<Terra::Valley::Terrain::CorriesJob<FVector>> ReliefJob;
#endif
    TSharedPtr<struct FWoodlandBank> BankDraft;
    friend struct FWoodlandBank;
    friend struct FGrappleGround;
    friend class AHorizonController;
    FGuid ValleyOwnerId;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> Water;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> StreamWater;
    // Depth, horizontal velocity components and surface elevation in centimetres.
    TMap<FIntPoint,FVector4f> CreekNodes;
    struct FRockLip
    {
        FVector Local=FVector::ZeroVector;
        FVector Normal=FVector::ZeroVector;
        double Energy=0.,Top=0.;
    };
    TArray<FRockLip> RockLips;
    TArray<Coast::ChannelRock> FlowRocks;
    FBox2D CreekBounds{ForceInit};
    TMap<FIntPoint,float> MouthDepth;
    Coast::Plume Outflow;
    bool SampleGround(const FVector& WorldPosition,double& Height,double Time,FCoastalWater* Contact,
                      FVector2D* CoastalDriftMps=nullptr,FVector* FloorNormal=nullptr) const;
    double CreekPitch=0.;
    TArray<FVector> ChannelPath;
    TArray<double> ChannelSupply; // dry fitted section targets, never a reservoir
    void BuildCreek(const TArray<FVector>& Terrain,TArray<FVector>& Bed,TArray<int32>& Faces,
        TArray<FVector>& Normals,TArray<FVector2D>& UV,TArray<FVector2D>& Banks,
        TArray<FLinearColor>& Colours,TArray<FProcMeshTangent>& Tangents);
    // Stack lifetime only. One game-thread batch, island, timestamp and wetness.
    struct FCreekFace
    {
        int32 X=0,Y=0,Step=0;
        FVector4f A{},B{},C{};
        double RA=0.,RB=0.,RC=0.;
        int32 Hits=0;
    };
    enum class ECreekCurrent { AtWaterline, InterpolatedGrid };
    bool BedAt(const FVector& Local,double& Height,double Time=0.,FCoastalWater* Stream=nullptr,
               FVector* FloorNormal=nullptr,const float* BatchWetness=nullptr,FCreekFace* Previous=nullptr,
               ECreekCurrent Current=ECreekCurrent::AtWaterline) const;
    FCoastalWater CreekAt(const FVector& WorldPosition,double ServerSeconds) const;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> Soil;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> MeadowWind;
#if WITH_EDITORONLY_DATA
    UPROPERTY(Transient, DuplicateTransient)
    TObjectPtr<UStaticMesh> MeadowStudyGrass;
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    void SelectMeadowStudy();
#endif
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> WetStone;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> WetShingle;
    TMap<FIntPoint,TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>> MeadowTiles;
    // Decorative, independently streamed scan plants never join canonical
    // MeadowTiles, which is also consumed by wildlife forage.
    TMap<FIntPoint,TArray<TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>>> LanternCoverTiles;
    void AddLanternCoverTile(FIntPoint Key,const TArray<FTransform>& CanonicalPlants);
    void RetireLanternCoverTile(FIntPoint Key);
    void ClearLanternCoverTiles();
    TSharedPtr<struct FMeadowResidency> MeadowResidency;
    TMap<FIntPoint,TArray<Coast::StoneOutline>> StoneTiles;
    double StoneRadius=0.;
    FBox GrassFitBox{ForceInit};
    void CacheGrassBounds();
    void IndexStones(const TArray<FTransform>& Instances);
    void IndexBank(FVector2D StartCm,FVector2D EndCm,double RadiusCm);
    bool FitGrass(FTransform& Plant,bool Fringe=false) const;
    FVector LastMeadowEye=FVector::ZeroVector;
    FVector LastMeadowLook=FVector::ZeroVector;
    bool MeadowSettled=false;
    double NextMeadowLog=0.;
    void UpdateMeadow(const FProcMeshSection& Grid,FVector Eye,FVector Look,bool PreviewOnly);
    void AddMeadowTile(const FProcMeshSection& Grid,FIntPoint Key);
    void PlaceMeadow(const FProcMeshSection& Grid,FIntPoint Key,TArray<FTransform>& Plants);
    bool HasRainRipples=false;
    bool HasSpectrum=false;
    float LastWetness=-1.f, LastRain=-1.f;
    float SwashReach=0.f, HighWater=-1.f;
    bool HasSwell = false;
    void ApplyWeather(double Time, double Now, float Elapsed);
    bool WeatherApplied = false;
    FLinearColor AppliedWind = FLinearColor::Black;
    float AppliedTimeOffset = 0.f, AppliedSwell = 0.f, AppliedChop = 0.f;
    float BaseWaterSpecular=-1.f, LastGlint=-1.f;
    struct FFootContact
    {
        Coast::BootState Sole;
        Coast::WakePhase Phase;
        FVector Point=FVector::ZeroVector, Slip=FVector::ZeroVector, Previous=FVector::ZeroVector;
        FVector Brush=FVector::ZeroVector, Heading=FVector::ForwardVector;
        double Radius=0., Weight=0., Pressure=0., NextBead=0.;
        bool Creek=false;
    };
    struct FShoreTrack
    {
        FFootContact Feet[2];
        Driftwood::Contact::Impacts Impacts;
        Driftwood::Contact::Streak Trail;
        Coast::WakePhase TrailPhase;
        bool SocketSole[2]{};
        FVector PreviousSole[2]{FVector::ZeroVector,FVector::ZeroVector};
        FVector PreviousChest=FVector::ZeroVector;
        int32 ChestSide=INDEX_NONE;
        bool HadChest=false;
        double Sampled=-10., LastStamp=-10., PhaseTime=-1.;
        FVector LastSample=FVector::ZeroVector, LastStep=FVector::ZeroVector;
        int32 LastSide=1;
        bool Grounded=false;
        FVector DryPosition = FVector::ZeroVector;
        FVector LastRing = FVector::ZeroVector;
        double RingTime = -10.;
        int32 LastFoot = INDEX_NONE;
        int32 ObservedPlants = 0;
        double LastFallSpeed = 0.;
        bool HasLanding = false;
    };
    TMap<TWeakObjectPtr<ACharacter>, FShoreTrack> ShoreTracks;
    struct FBootMark
    {
        FVector Position, Heading;
        double Start, Duration, Strength, Bend;
    };
    TArray<FBootMark,TInlineAllocator<8>> BootMarks;
    struct FContactBuffer
    {
        TWeakObjectPtr<UMaterialInstanceDynamic> Material;
        int32 Count=-1;
        FLinearColor Points[8]{}, Directions[8]{}, Area{};
    };
    FContactBuffer CreekLegs, SeaLegs, GrassLegs, PressedGrass, BootPrints;
    struct FHerbContact { FContactBuffer Legs,Prints; };
    FHerbContact Herbs[3];
    void UpdateFooting(double Time, class USpindrift* Spray);
    friend class USpindrift;
    TWeakObjectPtr<class USpindrift> ShoreSpray;
    void UpdateWakes(double Time, USpindrift* Spray);
    int32 NextRing = 0;
    bool HasRings = false;
    void UpdateShore(double Time);
    UPROPERTY(Replicated)
    FCoastTransition Climate;
    void SetFaceDefaults();
    void ApplyFace(double Time);
    void ApplyNight(float Amount);
    float Daylight = 1.f;
    TWeakObjectPtr<class UDirectionalLightComponent> Moonlight;
    TWeakObjectPtr<class UPostProcessComponent> Eyes;
    TWeakObjectPtr<UProceduralMeshComponent> NightSky;
    TWeakObjectPtr<UMaterialInstanceDynamic> StarSurface;
    double CloudTravelAt(double Time) const;
    double LastFaceEpoch=-1.;
    bool FaceSettled=false;

    UPROPERTY(Transient, DuplicateTransient)
    TArray<TObjectPtr<UActorComponent>> Generated;
    UPROPERTY(Transient, DuplicateTransient)
    TArray<TObjectPtr<UMaterialInstanceDynamic>> WindSurfaces;
    TBitArray<> LegacyGust;
    bool PreviewQueued = false;
    Radiance::FDaylight LightResponse;
    Radiance::FGoldenCoast ForestGold;
    TWeakObjectPtr<class UDirectionalLightComponent> Sun;
    FRotator DayAngle;
    TWeakObjectPtr<class USkyLightComponent> Fill;
    TWeakObjectPtr<class UExponentialHeightFogComponent> Mist;
    float DayFill = 0, DayTemperature = 0, LastLight = 0;
    float AppliedWarmth = 0.f;
    bool DayUsesTemperature = false;
    float DayIntensity=0.f, LastShower=0.f, ClearCoverage=0.f, ClearDensity=0.f;
    bool HasCloudBaseline=false;
    float Density = 0, Falloff = 0, FogStart = 0;
    UPROPERTY(Replicated)
    double SunStart = 0.;
    UPROPERTY(Replicated)
    bool Evening = false;
    // X is the server timestamp. Y and Z are the two linear ramps at reversal.
    UPROPERTY(Replicated)
    FVector4 WindFront = FVector4(0.,0.,0.,0.);
    UPROPERTY(Replicated)
    double WindHistory = 0.;
    double ExposureAt(double Time) const;
    TWeakObjectPtr<class UVolumetricCloudComponent> WindLayer;
    void FindCloudLayer();
    void UpdateClouds(double Time,double Now);
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> CloudSurface;
    FName CloudWindKey;
    FLinearColor CloudDefault;
    FLinearColor LastCloudVector = FLinearColor::Transparent;
    FVector2D CloudTravelOffset = FVector2D::ZeroVector;
    float FrontProgress(double Time, bool SeaResponse) const;
    void FindSun();
    void UpdateSun(double Time);
    TSharedPtr<const Verdant::Biosphere::Woodland::Canopy> WoodlandParents;
    TSharedPtr<Verdant::Zephyr::FLocal> ZephyrLocal;
    TArray<uint8> WoodlandSeats;
    TSharedPtr<const Verdant::Ecoregions::Profiles> RegionalSnapshot;
    TSharedPtr<Verdant::Aesthetica::Litter::FBinding> LitterGround;
    bool BuildingLitter=false;
    double LitterPeakMs=0.,LitterTotalMs=0.;
    int32 LitterFrames=0;
    bool PlantWildwood();
    int32 StandingTrunks=0;
    TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> WildwoodTrunks;
    TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> WoodlandWind;
    void Populate(const TArray<FVector>& Points);
    void ClearGenerated();
    // The experimental skeletal-wind driver remains private to this
    // comparison visit. Restore the pre-existing global renderer on exit.
    TOptional<int32> LanternTrialPriorWindMode;
    void UpdateLanternTrialWindMode(bool Enabled);

    UFUNCTION()
    void OnRep_Recipe();
    void Build(bool FirstSurvey=false,TSharedPtr<Terra::Valley::World> DryValley={},uint32 ExpectedTerrain=0);
};

UCLASS()
class AHorizonController : public APlayerController
{
    GENERATED_BODY()
public:
    AHorizonController();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Properties) const override;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    virtual void PostProcessInput(const float DeltaTime, const bool bGamePaused) override;
    static const TArray<FExplorerKey>& Bindings();
    static bool FieldTrial();
    static bool GrappleTrial();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    bool InspectPier(AIsland& Island,const FString& Command);
    // Diagnostics only. The local scene view owns the temporary hidden set.
    TWeakObjectPtr<AIsland> CanopyReviewLand;
    uint64 CanopyReviewFrame=MAX_uint64;
    virtual void UpdateHiddenComponents(const FVector& ViewLocation,TSet<FPrimitiveComponentId>& Hidden) override;
#endif
    bool GrappleGrip(FVector& Left,FVector& Right,TOptional<FQuat>& Retained) const;
    bool GrappleSight(bool& Seated) const;
    bool ReadGrappleHint(struct FGrappleHint& Out) const;
    bool GrappleInHand() const { return Grapple.IsValid(); }
    bool IsRefittingReel() const { return Refit.IsValid(); }
    virtual void UpdateCameraManager(float DeltaSeconds) override;
    virtual void FlushPressedKeys() override;
    TWeakObjectPtr<ACharacter> ProvinceWalker;
    TWeakObjectPtr<AActor> ProvinceHost;
    bool ProvinceFirstPerson() const { return FirstPerson; }
    bool IsProvinceVisit(const ACharacter* Pawn) const;
    bool FirstPersonWalk() const { return FirstPerson && GetViewTarget()==GetPawn(); }
    void PlayPlant(AIsland& Island,const FVector& LocalM,const Coast::FootSurface& Site,const Coast::FootResponse& Response,
                   double Film,double DepthCm,double VelocityCmS,double FallCmS,double Time,int32 Side,bool ContactSnap=false);
    FKey BoundKey(FKey Original) const;
    FString KeyLabel(FKey Original) const;
    bool BindLocalKey(FKey Original, FKey Physical, FString& Reason);
    bool ResetLocalKeys(FString& Reason);
    virtual void SetupInputComponent() override;
    virtual void OnUnPossess() override;
    void ToggleStance();
    virtual void BeginPlay() override;
    virtual void PlayerTick(float Delta) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(EditDefaultsOnly, Category="Movement", meta=(ClampMin="100", ClampMax="900"))
    float WalkSpeed = 430;
    UPROPERTY(EditDefaultsOnly, Category="Movement", meta=(ClampMin="100", ClampMax="1200"))
    float SprintSpeed = 760;
    UPROPERTY(EditDefaultsOnly, Category="Camera", meta=(ClampMin="150", ClampMax="600"))
    float FollowDistance = 325;
    UPROPERTY(EditDefaultsOnly, Category="Camera", meta=(ClampMin="30",ClampMax="85",Units="deg"))
    float InspectFov = 45.f;
    UPROPERTY(EditDefaultsOnly, Category="Camera", meta=(ClampMin="0",ClampMax="1"))
    float MotionBlur = .12f;
    UPROPERTY(EditDefaultsOnly, Category="Controls")
    TArray<TObjectPtr<UInputMappingContext>> Mappings;
    UFUNCTION(Server,Reliable)
    void ServerReady(FGuid Identity, int32 Revision, uint32 RecipeDigest);
    UFUNCTION(Server,Reliable)
    void ServerSprint(bool bSprint);
    UFUNCTION(Client,Reliable)
    void ClientReturnToShore(bool Nearby);
    uint32 ShoreRecoverySerial=0;
    UFUNCTION(BlueprintCallable, Category="Camera")
    void ToggleView();
    UFUNCTION(BlueprintCallable, Category="Camera")
    void ToggleCleanView();
    UFUNCTION(BlueprintCallable, Category="Camera")
    void Photograph();
    void RequestPhotograph(bool bFieldCamera);
    UFUNCTION(BlueprintCallable, Category="Camera")
    void NextReferenceView();
    UFUNCTION(BlueprintCallable, Category="Discovery")
    void NewIsland();
    bool CanExploreCove() const;
    bool AwaitingMeadowView(const FGuid& Id) const;
    void ExploreCove(ECoveRoute Route,FWoodlandReturn* Draft=nullptr);
    TSharedPtr<FWoodlandReturn> PrepareWoodland(ECoveRoute Route);
    bool PreparingWoodland(const FWoodlandReturn& Draft) const;
    UFUNCTION(BlueprintCallable, Category="Discovery")
    void SaveWaymark();
    UFUNCTION(BlueprintCallable, Category="Discovery")
    void ContinueWalk();
    UFUNCTION(BlueprintCallable, Category="Discovery")
    void EarlierWalk();
    UFUNCTION(BlueprintPure, Category="Explorer")
    FLocalWalkState LocalWalkState() const;
    UFUNCTION(BlueprintCallable, Category="Discovery")
    TArray<FWaymarkRow> WaymarkPage(int32 Offset, int32 Count) const;
    UFUNCTION(BlueprintCallable, Category="Discovery")
    void OpenWaymark(const FString& SlotId);
    UFUNCTION(BlueprintCallable, Category="Explorer")
    void ReleaseMenuSprint();
    // A transient overlay can release sprint without taking modal camera ownership.
    void ReleaseOverlaySprint();
    bool ClientReady = false;
private:
    bool SentReady = false;
    TMap<FKey,FKey> PhysicalToOriginal;
    Coast::KeyboardSteering Steering;
    TWeakObjectPtr<APawn> SteeringPawn;
    void LoadLocalKeys();
    FString BindingFile() const;
    bool StoreKeys(const TMap<FKey,FKey>& Keys, FString& Reason);
    bool FirstPerson = false;
    TWeakObjectPtr<class ACameraActor> ReferenceCamera;
    int32 ReferenceIndex = INDEX_NONE;
    void ToggleCrosswind();
    void SetReferenceView(bool Crosswind);
    bool Sprinting = false;
    void StartSprint();
    void StopSprint();
    void ApplySpeed(bool bSprint);
    void ShowControls();
    void ChangeLight();
    void ChooseFace(int32 Slot);
    void CycleQuality();
    void ApplyQuality(int32 Level, bool CapOnly);
    void RestoreQuality();
    int32 Preset = -1;
    TOptional<Scalability::FQualityLevels> OriginalQuality;
    void Notify(const FString& Message);
    void ReadWaymark(bool Earlier, const FString* Selected = nullptr);
    void JourneyResult(const FString& Message, bool Success = false);
    FString LastJourneyMessage;
    bool JourneySucceeded = false;
    FString LastSlot;
    double NextVisit = 0.;
    UPROPERTY(Transient)
    TObjectPtr<UWaymark> CoveDestination;
    TWeakObjectPtr<ACharacter> CoveWalker;
    // Keep the departure island live while reading a Wildwood waymark.
    TSharedPtr<struct FWoodlandReturn> ReturningForest;
    TWeakObjectPtr<AIsland> DepartureIsland;
    FGuid DepartureId;
    void CompleteWaymark(AIsland* Island, UWaymark* Mark, bool Entering, int32 Index, int32 Count,FWoodlandReturn* Pending=nullptr);
    double LandingStarted = 0.;
    uint64 MeadowLandingFrame = 0;
    FGuid MeadowLandingId;
    // Wall time includes saved-world prefetch and the menu. Never holds input.
    double WoodlandRequestTime=0.;
    FGuid WoodlandInputTarget;
    bool WoodlandRestoring=false;
    void AwaitCove(UWaymark* Mark);
    void FinishCove();
    friend class UWindwardWorkshop;
    friend struct ReelHost::FAccess;
    friend struct ReelHost::FSession;
    friend struct FGrappleHost;
    UPROPERTY(Replicated)
    FReelRecord ReelEquipment;
    TSharedPtr<ReelHost::FSession> Refit;
    bool EnsureReel();
    bool BookmarkReel(UWaymark& Mark);
    bool CheckReelReturn(UWaymark& Mark);
    TSharedPtr<struct FGrappleHost> Grapple;
#if UE_BUILD_DEVELOPMENT
    friend struct FGrappleGround;
    TSharedPtr<struct FGrapplePier> TrainingPier;
#endif
    UFUNCTION()
    void AdvanceReel(float Seconds,FVector Before,FVector VelocityBefore);
    uint64 HandGeneration=0;
    bool HandDrawHeld=false;
    bool StanceHeld=false;
    bool RisePress=false;
    bool EarlierHeld=false;
    TWeakObjectPtr<ACharacter> Current;
    TWeakObjectPtr<UCameraComponent> Camera;
    TWeakObjectPtr<class USpringArmComponent> Boom;
    FVector CameraOffset = FVector::ZeroVector;
    float OriginalFov = 90.f;
    uint64 LastDaylightInput = MAX_uint64;
    uint64 LastFaceInput = MAX_uint64;
    int32 LastFaceSlot = INDEX_NONE;
    uint64 LastWindInput = MAX_uint64;
    void ChangeWind();
    void CycleRain();
    void ToggleGusts();
    void AdjustFaceWind(float Step);
    uint64 LastQualityInput = MAX_uint64;
    uint64 LastViewInput = MAX_uint64;
    TWeakObjectPtr<AIsland> Soundscape;
    TWeakObjectPtr<UAudioComponent> WindLoop, SurfLoop, RainLoop;
    TWeakObjectPtr<UAudioComponent> RunnelLoop, RiffleLoop;
    bool bEnvironmentMuted=false;
    void ReleaseEnvironmentAudio();
    float RunnelLevel=0.f, RiffleLevel=0.f;
    float WoodTone=0.f, GrassTone=0.f, PoolTone=0.f, BreakerLevel=0.f;
    float BroadleafTone=0.f, UplandTone=0.f, SoftTread=0.f, DryLeafTread=0.f;
    double NextCreekReport=0.;
    void MixCreek(AIsland* Island, const FVector& Ear, double Time, float Dt);
    float RainLevel=0.f;
    double NextRainReport=0.;
    float AudioElapsed = 0.f, Stride = 0.f, WindLevel = 0.f, SurfLevel = 0.f;
    int32 Footfall = 0;
    double LastTreadTime=-1., LastPlantTime=-1.;
    void Listen(ACharacter* Walker, float Delta);
};

UCLASS()
class AHorizonMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AHorizonMode();
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* Player) override;
    virtual void StartPlay() override;
    void Admit(AHorizonController* Player);
};
