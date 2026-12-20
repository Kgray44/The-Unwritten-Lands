#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/DataAsset.h"
#include "Subsystems/WorldSubsystem.h"
#include "WildShelter.h"
#include "LivingWilds.generated.h"

class AIsland;
class APlayerController;
class ALivingWilds;
struct FCollisionQueryParams;
class UInstancedStaticMeshComponent;
struct FWildShelterSet;
struct FWildWalk;
namespace Verdant::Relics::FirstGrowth { struct Candidates; }
namespace Verdant::Relics::Survivor { struct Pair; }
namespace Verdant::Relics::Bodies { struct Den; struct FHost; }

// Borrowed only during synchronous admission on the game thread.
struct FWildShelterBody
{
    const Verdant::Relics::Bodies::Den* Proof;
    UInstancedStaticMeshComponent* Component;
    int32 Instance;
};

class UProceduralMeshComponent;
class USoundBase;
class UAudioComponent;
class UMaterialInterface;
class UWildStagSet;
class USkeletalMesh;
struct FWildPresentation;

// Presentation only. Changing a feather tint or song cannot move the
// authority's habitat or give one observer a different animal identity.
USTRUCT(BlueprintType)
struct FWildMarkings
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Appearance")
    FLinearColor Tint=FLinearColor::White;
    UPROPERTY(EditAnywhere,Category="Appearance",meta=(ClampMin=".8",ClampMax="1.2"))
    float BeatRate=1.f;
    UPROPERTY(EditAnywhere,Category="Sound",meta=(ClampMin="0",ClampMax="1"))
    float CallGain=.5f;
    UPROPERTY(EditAnywhere,Category="Sound")
    TObjectPtr<USoundBase> Song=nullptr;
};

UCLASS(BlueprintType)
class UWildlifePalette : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Surface")
    TObjectPtr<UMaterialInterface> Surface;
    UPROPERTY(EditAnywhere,Category="Species")
    TMap<FName,FWildMarkings> Species;
    // Core may point the existing cooked palette at a reviewed native set.
    // Null retains the complete procedural herd with no new load.
    UPROPERTY(EditAnywhere,Category="Species")
    TSoftObjectPtr<UWildStagSet> CoastalLeader;
    // Original pine squirrel. Clear to use the procedural climber.
    UPROPERTY(EditAnywhere,Category="Species")
    TObjectPtr<USkeletalMesh> PineClimber;
    // Original rabbit for open-ground feeding and flight. Null keeps the procedural coat.
    UPROPERTY(EditAnywhere,Category="Species")
    TObjectPtr<USkeletalMesh> BrushRabbit;
};

// Internal authority view for Performance, independent of local photographs.
// All distances in cm. Clock is server seconds, not a promised contact horizon.
struct FWildRegion
{
    FGuid Id,World;
    uint32 Terrain=0,Serial=0;
    FVector Center=FVector::ZeroVector;
    double RadiusCm=0.,Clock=0.,HearingCm=0.;
    bool bCovered=false,bAlarm=false;
    int32 Members=0;
};

struct FWildSubject
{
    FGuid World;
    uint32 Id;
    FName Species;
    FVector Center;
    float RadiusCm;
};

// A short-lived local view, never a discovery list or a list of hidden populations.
UCLASS()
class UWildlifeWorld : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    bool ReadWarrens(const AIsland& Land,TArray<Wilds::Warren::Mouth>& Out) const;
    // Use directly from the host's synchronous post-plant Confirm callback.
    bool ConfirmWarrens(const AIsland& Land,const Verdant::Relics::FirstGrowth::Candidates& Sites,
                         const Verdant::Relics::Bodies::FHost& Stage,uint64 Ticket);
    bool AdmitWarrens(const AIsland& Land,const Verdant::Relics::FirstGrowth::Candidates& Sites,
                      uint64 Generation,TConstArrayView<FWildShelterBody> Bodies);
    void WithdrawWarrens(const AIsland& Land,uint64 Generation);
#if WITH_EDITOR
    bool ReviewWarren(const FString& Name,const FString& Mode);
#if UE_BUILD_DEVELOPMENT
    bool WindfallCue(const AIsland& Land,uint64 Generation,FVector Body,
                     bool Wary,int32& CueCode,double& Range,double& Speed,double& Now) const;
#endif
    // Optional synchronous observation after a successful V10 binding.
    bool InspectWindfall(const AIsland& Land,const Verdant::Relics::FirstGrowth::Candidates& Sites,
                         const Verdant::Relics::Bodies::FHost& Stage,uint64 Ticket,
                         TFunctionRef<bool(double,double,double)> Ground,TFunctionRef<bool()> Rights,
                         TFunctionRef<void(const Verdant::Relics::Survivor::Pair&,int32,const FTransform&)> Observe) const;
#endif
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    // A local presentation lifetime, including frames with no visible subjects.
    // Zero means the view cannot retain a track on this island.
    uint64 PresentationFor(const FGuid& World) const;
    TConstArrayView<FWildSubject> Subjects() const;
    bool Observe(FVector Eye,FVector Direction,FWildSubject& Out) const;
    // Share the presenting camera's trace complexity and ignore list. Selection stays local.
    bool Observe(FVector Eye,FVector Direction,FWildSubject& Out,const FCollisionQueryParams& Query) const;
private:
    friend class ALivingWilds;
    Wilds::Warren::Lease ShelterLease;
    TWeakObjectPtr<ALivingWilds> Host;
    TWeakObjectPtr<AIsland> Source;
    uint64 PresentationSerial=1;
    TArray<FWildSubject> Presented;
};

// One current server-timed leg on a rabbit. The habitat remains fixed.
USTRUCT()
struct FWildBound
{
    GENERATED_BODY()
    UPROPERTY() FVector From=FVector::ZeroVector;
    UPROPERTY() FVector To=FVector::ZeroVector;
    UPROPERTY() double Start=0.;
    UPROPERTY() float Duration=.25f;
    UPROPERTY() float InitialLift=0.f;
    UPROPERTY() float StartYaw=0.f;
    UPROPERTY() bool bFeeding=false;
    UPROPERTY() bool bLow=false;
    UPROPERTY() bool bLeaving=false;
    UPROPERTY() float InitialDuck=0.f;
    double FoldLead() const
    {
        const bool MovingLeg=FVector::DistSquared2D(From,To)>=.001;
        return Wilds::Warren::FoldLead(bLow,bLeaving,MovingLeg && InitialLift<=.0001f,InitialDuck);
    }
    double PivotLead() const
    {
        if (!bLow || FVector::DistSquared2D(From,To)<.001) return 0.;
        return Wilds::Warren::Pivot(bLow,bLeaving,InitialLift<=.0001f,
            FMath::FindDeltaAngleDegrees(double(StartYaw),(To-From).Rotation().Yaw));
    }
    double Crouch(double Time) const
    {
        const double Lead=bLeaving ? 0. : FoldLead()+PivotLead();
        return Wilds::Warren::Duck(Time-Start+Lead,Duration,InitialDuck,bLow,bLeaving);
    }
};

// Server-clock, in the surveyed reach frame. Per-member transient
// response only. Never change the stream, population or save identity.
USTRUCT()
struct FWildDart
{
    GENERATED_BODY()
    UPROPERTY() uint8 Mode=0;
    UPROPERTY() double X=0.;
    UPROPERTY() double Y=0.;
    UPROPERTY() double ToX=0.;
    UPROPERTY() double ToY=0.;
    UPROPERTY() double Start=0.;
    UPROPERTY() double Duration=1.;
    UPROPERTY() double Turn=0.;
    UPROPERTY() double StartYaw=0.;
};

// Host-selected support and one timestamped climbing segment. Local
// coordinates are bark angle in radians and height in tree centimetres.
USTRUCT()
struct FWildClimb
{
    GENERATED_BODY()
    UPROPERTY() FTransform Tree=FTransform::Identity;
    UPROPERTY() bool bSharedTrunk=false;
    UPROPERTY() FVector2D From=FVector2D::ZeroVector;
    UPROPERTY() FVector2D To=FVector2D::ZeroVector;
    UPROPERTY() double Start=0.;
    UPROPERTY() float Duration=.5f;
    UPROPERTY() float Facing=0.f;
    UPROPERTY() float TravelCm=0.f;
    UPROPERTY() float Heading=0.f;
};

// Only the active stride travels. Resting paws are measured on the host
// and remain fixed in world space until push-off.
USTRUCT()
struct FWildFoothold
{
    GENERATED_BODY()
    UPROPERTY() FVector Body=FVector::ZeroVector;
    UPROPERTY() FQuat Facing=FQuat::Identity;
    UPROPERTY() TArray<FVector> Paws;
};

USTRUCT()
struct FWildExcursion
{
    GENERATED_BODY()
    UPROPERTY() FWildFoothold From;
    UPROPERTY() FWildFoothold To;
    UPROPERTY() double Start=0.;
    UPROPERTY() float Duration=.24f;
    UPROPERTY() float Height=0.f;
    UPROPERTY() uint8 Phase=0;
};

// Chosen from the definitive collision carrier. Indices are hints for
// the current survey only and are always checked against full transforms.
struct FWildCrossing
{
    FTransform Other=FTransform::Identity;
    FVector2D OtherGrip=FVector2D::ZeroVector;
    FVector First=FVector::ZeroVector,Last=FVector::ZeroVector;
    int32 Source=INDEX_NONE,Target=INDEX_NONE;
    uint32 Bounds=0;
    double RetryAfter=0.;
    uint32 BlockedOptions=0;
    bool bReturn=false;
    // Host-only escape intent. Peers use the same timed grips and bounds.
    FVector EscapeAxis=FVector::ZeroVector;
    FVector2D ExitGrip=FVector2D::ZeroVector;
    bool bBend=false;
};

USTRUCT()
struct FWildDeer
{
    GENERATED_BODY()
    UPROPERTY() FVector From=FVector::ZeroVector;
    UPROPERTY() FVector To=FVector::ZeroVector;
    UPROPERTY() float Yaw=0.f;
    UPROPERTY() FVector4 Reach=FVector4(0.,0.,0.,0.);
    UPROPERTY() FVector4 Lift=FVector4(0.,0.,0.,0.);
    UPROPERTY() float Bob=0.f;
};

USTRUCT()
struct FWildSite
{
    GENERATED_BODY()
    UPROPERTY() uint32 Key=0;
    UPROPERTY() uint32 Serial=1;
    UPROPERTY() uint8 Kind=0;
    UPROPERTY() FVector Origin=FVector::ZeroVector;
    UPROPERTY() FVector Forward=FVector::ForwardVector;
    UPROPERTY() float Shelter=0;
    UPROPERTY() double AlarmEpoch=-60.;
    UPROPERTY() float Initial=0.f;
    UPROPERTY() float Turn=0.f;
    UPROPERTY() float Refuge=0.f;
    UPROPERTY() int16 UpstreamCm=25;
    UPROPERTY() int16 DownstreamCm=25;
    // Flight endpoints come from the host's terrain and collision scene.
    UPROPERTY() FVector Landing=FVector::ZeroVector;
    UPROPERTY() double Takeoff=-1.;
    UPROPERTY() float FlightTime=0.f;
    double NextForage=0.,RetryFlight=0.;
    UPROPERTY() bool bAlarm=false;
    UPROPERTY() bool bHold=false;
    UPROPERTY() TArray<FWildBound> RabbitLeg;
    UPROPERTY() TArray<FWildClimb> Climb;
    uint32 ClimbAttempt=0;
    UPROPERTY() TArray<FWildExcursion> Excursion;
    FWildCrossing Crossing;
    FVector PreviousTree=FVector::ZeroVector;
    double NextCrossing=0.,NextEscape=0.;
    UPROPERTY() TArray<FWildDeer> Herd;
    UPROPERTY() double HerdStart=0.;
    UPROPERTY() double GatherAt=-1.;
    UPROPERTY() float HerdDuration=0.f;
    UPROPERTY() bool bRunning=false;
    uint32 HerdDecision=0;
    UPROPERTY() TArray<FWildDart> TroutLeg;
    // Signed, surveyed feeding patch. Neither proof of a physical den
    // nor permission to enter one. Reconstructed with the host census.
    uint64 FeedingSite=0;
    // Host-only browsing context. Origin remains the immutable habitat.
    Wilds::Warren::Resident Den;
    uint64 ShelterGeneration=0;
    FVector FeedingCenter=FVector::ZeroVector;
    double FeedAt=-1.;
    uint32 BrowseAttempt=0;
    double RetryAt=0.;
    FVector RabbitPoint(double Time,double* Lift=nullptr, double* Phase=nullptr) const;
    double RabbitYaw(double Time) const;
    double Alarm(double Time) const;
};

USTRUCT()
struct FWildCensus
{
    GENERATED_BODY()
    UPROPERTY() FGuid World;
    UPROPERTY() uint32 Terrain=0;
    UPROPERTY() int32 Revision=0;
    UPROPERTY() int32 Recipe=0;
    UPROPERTY() TArray<FWildSite> Sites;
};

// Temporary host-only movement history. Neither a saved sighting nor
// replicated state. A new pawn or island starts a fresh observation.
struct FWildVisitor
{
    TWeakObjectPtr<APawn> Pawn;
    FVector Anchor;
    double Since;
};

// One island-scoped host census. Only habitat and disturbance transitions
// replicate. Loading a different world invalidates every view and audio cache.
UCLASS(NotPlaceable,Transient)
class ALivingWilds : public AActor
{
    GENERATED_BODY()
public:
    ALivingWilds();
    bool ReadWarrens(const AIsland& Land,TArray<Wilds::Warren::Mouth>& Out) const;
    bool ReadRegions(TArray<FWildRegion>& Out) const;
#if WITH_EDITOR
    // Private unattended review only. Shipping observations use the local view.
    UFUNCTION(BlueprintCallable,Category="Wildlife|Review")
    TArray<FVector> ReviewSites(int32 Kind) const;
    UFUNCTION(BlueprintCallable,Category="Wildlife|Review")
    int64 ReviewCensus() const;
#endif
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(EditDefaultsOnly,Category="Wildlife")
    TObjectPtr<UWildlifePalette> Palette;
private:
    friend class UWildlifeWorld;
#if WITH_EDITOR
    TSharedPtr<FWildWalk> WalkCase;
    int32 BrushIndex=INDEX_NONE;
    bool BrushFloor(int32 Index) const;
    void WalkShelter(double Now,int32& CheckSite,const TCHAR*& CheckView);
    void InspectWalkSubject(double Now,int32 SiteIndex,const TCHAR* Label) const;
    void RemoveWalkBlock();
    void ClearFeeding(uint64 Generation);
    bool InspectFeeding(int32 Index,const APlayerController& PC,const FVector& Eye);
    bool InspectShelter(int32 SiteIndex,double Now,FVector Eye,const TCHAR* Label) const;
#endif
    TSharedPtr<FWildShelterSet> Shelters;
    void DropShelters();
    bool SheltersCurrent() const;
    void ValidateShelters(double Now);
    UPROPERTY(Replicated) FWildCensus Census;
    UPROPERTY(Transient) TObjectPtr<AIsland> Island;
    FGuid DisplayWorld;
    TSharedPtr<FWildPresentation> Presentation;
    TArray<FWildVisitor,TInlineAllocator<4>> Visitors;
    // Owner-only. While the fresh Cove waits for physical batches there
    // is no census to sense. Reuse that deadline for bounded retries.
    FGuid PendingCove;
    int32 SurveyForestVersion=0;
    bool bUnderstory=false;
    double NextSense=0.;
    void Survey(double Now);
    void Sense(double Now);
    void Draw(double Now);
    void Release();
};
