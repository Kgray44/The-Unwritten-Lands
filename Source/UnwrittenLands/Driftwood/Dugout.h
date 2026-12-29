#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "DriftwoodPose.h"
#include "Hydrostatics.h"
#include "Outlet.h"
#include "Wake.h"
#include "StrokeBuffer.h"
#include "Dugout.generated.h"

class AIsland;
class AHorizonController;
class UProceduralMeshComponent;
class UBoxComponent;
class UMaterialInterface;

UENUM()
enum class EDriftwoodAction : uint8
{
    BoardOrLeave, Recover, Port, Starboard, BackPort, BackStarboard, Brace,
    Hoist, TrimLeft, TrimRight, HelmLeft, HelmRight, Centre
};

USTRUCT()
struct FDriftwoodSeat
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<ACharacter> Rider;
    UPROPERTY() double Start=-10.;
    UPROPERTY() FVector2D ShiftFrom=FVector2D::ZeroVector;
    UPROPERTY() FVector2D ShiftTarget=FVector2D::ZeroVector;
    UPROPERTY() double ShiftAt=-1.;
    FVector2D Weight(double Seconds) const
    {
        return FMath::Lerp(ShiftFrom,ShiftTarget,FMath::SmoothStep(0.,.30,Seconds-ShiftAt));
    }
    UPROPERTY() int32 Side=1;
    UPROPERTY() int32 PreviousSide=1;
    UPROPERTY() int32 Direction=1;
};

// Host readback for Journey, Wayfinder and future Core-owned persistence.
// Never persist pawn pointers or treat a previous seat as consent to reboard.
struct FDriftwoodState
{
    static constexpr uint32 Version=1;
    FName Type=TEXT("Driftwood.Cedar");
    FGuid World, Craft;
    uint32 Digest=0;
    int32 Revision=0;
    double Seconds=0.;
    Driftwood::State LocalMetres{};
    Driftwood::Rig Rig{};
    Driftwood::V TrueWindMps{}, SurfaceParticleMps{};
    double LoadedKg=0., DisplacedM3=0.;
    uint8 OccupiedMask=0, WetSamples=0;
};

UCLASS()
class ADugout : public AActor
{
    GENERATED_BODY()
public:
    ADugout();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UPROPERTY(EditAnywhere,Category="Driftwood",meta=(ClampMin="30",ClampMax="80"))
    double ShellKg=42.;
    UPROPERTY(EditAnywhere,Category="Driftwood",meta=(ClampMin="45",ClampMax="105"))
    double RiderKg=76.;
    UPROPERTY(EditAnywhere,Category="Driftwood")
    FLinearColor Cedar=FLinearColor(.39f,.139f,.042f);

    bool Launch(AIsland& Water);
    bool Arrive(ACharacter& Walker);
    int32 SeatOf(const ACharacter* Walker) const;
    uint64 CrewGeneration() const { return Roster; }
    bool SoloBow(const ACharacter& Walker,FVector& Socket)const;
    bool CanBoard(const ACharacter* Walker) const;
    bool ShoreExit(ACharacter& Walker,FVector& Safe) const;
    int32 Seating(const ACharacter* Walker) const
    {
        return (SeatOf(Walker)+1)*4+(Seats[0].Rider ? 1:0)+(Seats[1].Rider ? 2:0);
    }
    bool Act(ACharacter& Walker,EDriftwoodAction Action);
    void Balance(ACharacter& Walker,int32 Forward,int32 Right);
    bool Pose(const ACharacter& Walker,FDriftwoodPose& Out) const;
    int32 Crew() const { return int32(Seats[0].Rider!=nullptr)+int32(Seats[1].Rider!=nullptr); }
    double Clock() const;
    const Driftwood::State& Motion() const { return Sim; }
    const Driftwood::Readout& Forces() const { return Last; }
    FVector Berth() const { return Origin; }
    FVector MooringPoint() const { return LastLanding.Get(GetActorLocation()); }
    AIsland* Island() const;
    FGuid WorldIdentity() const { return Identity; }
    FGuid CraftIdentity() const { return CraftId; }
    bool Observe(FDriftwoodState& Out) const;
    bool UnderSail() const { return Raised; }
    int32 StrokeCount=0, Hits=0, Rescues=0;
#if WITH_EDITOR
    Driftwood::Outlet::Run OutletRun;
#endif
private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Shell;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Timber;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Oar[2];
    UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Sail;
    uint64 Roster=1;
    UPROPERTY(Replicated) FDriftwoodSeat Seats[2];
    UPROPERTY(Replicated) FVector2D Attitude=FVector2D::ZeroVector;
    UPROPERTY(Replicated) bool Raised=false;
    UPROPERTY(Replicated) double Sheet=.55;
    UPROPERTY(Replicated) double Helm=0.;
    UPROPERTY(Replicated) FGuid Identity;
    UPROPERTY(Replicated) FGuid CraftId;
    UPROPERTY(Replicated) uint8 Wash[12];
    double NextWash=0., LastStain=-1.;
    // Only the local seam needs the fresh, unquantized column heights.
    // This cache is never replicated. Stain and network cadence stay fixed.
    double RimCm[12]{};
    double LastRim=-1.,RimStamp=-1.;
    TArray<float> RimGain;
    TArray<FVector> Skin;
    TArray<FLinearColor> DryTone;
    TArray<FColor> Stain;
    TArray<float> Moisture;
    UPROPERTY(EditAnywhere,Category="Driftwood",meta=(ClampMin="0",ClampMax="1"))
    float WaterlineContrast=.8f;
    TArray<FVector> WaterEdge;
    TArray<FColor> WaterTone;
    bool ReportedWet=false;
    void RefreshCedar();
    UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Ripples;
    UPROPERTY(EditAnywhere,Category="Driftwood",meta=(ClampMin="0",ClampMax="1.5"))
    float WakeContrast=1.f;
    // Brightness of reflected sky on low wave faces. Airborne spray
    // retains its independently authored intensity on the island.
    UPROPERTY(EditDefaultsOnly,Category="Driftwood",meta=(ClampMin="0",ClampMax="1"))
    float ReflectionBrightness=.32f;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> ReflectedSpray;
    UMaterialInterface* SurfaceLight(UMaterialInterface* Spray);
    Driftwood::Wake::Footprint Foam;
    TWeakObjectPtr<ACharacter> WakeRider[2];
    double WakeBench[2]{};
    TArray<FVector> Crests;
    TArray<FColor> Reflections;
    double LastWake=-1.;
    int32 WakeFrames=0,PeakCrest=0,EdgeFrames=0;
    void RefreshWake();
    FDriftwoodState Reading{};
    TWeakObjectPtr<AIsland> Waterway;
    TWeakObjectPtr<AController> Drivers[2];
    TWeakObjectPtr<ACharacter> Attached[2];
    FVector Origin=FVector::ZeroVector, Beach=FVector::ZeroVector;
    TOptional<FVector> LastLanding;
    double LastBalance[2]={-1.,-1.};
    double InitialHeading=0., Previous=-1., NextReport=0.;
    double NextSpray=0.;
    bool bReport=false;
    int32 TimedCalls=0;
    double AccumulatedUs=0., SlowestUs=0.;
    Driftwood::State Sim{};
    Driftwood::Readout Last{};
    Driftwood::Hull Form{};
    Driftwood::Stroke Stroke(int32 Index,double Now) const;
    bool Integrate(float DeltaSeconds);
    void RigGeometry();
    void Animate();
    void FitCrew();
    void Recover();
    bool Disembark(int32 Index,bool Emergency);
    bool Footing(FVector Point,ACharacter* Walker,FVector& Out,bool RequireDry=false,double* DepthM=nullptr) const;
    void Unseat(ACharacter& Walker);
};

UCLASS()
class UDriftwoodInput : public UActorComponent
{
    GENERATED_BODY()
public:
    UDriftwoodInput();
    // Offers are drawn and pressed only through the existing field dispatch.
    FString Offer();
    void PressOffer();
    void TryAction(EDriftwoodAction Key);
    bool TryTarget(ADugout* Target,EDriftwoodAction Key);
    virtual void TickComponent(float Delta,ELevelTick Kind,FActorComponentTickFunction* Tick) override;
private:
    struct FOffer
    {
        TWeakObjectPtr<ADugout> Boat;
        TWeakObjectPtr<ACharacter> Rider;
        FGuid World,Craft;
        int32 Seats=-1;
        uint64 Frame=0;
        bool Held=false;
        FVector Landing=FVector::ZeroVector;
    };
    FOffer Offered;
    bool CurrentOffer(bool CheckFooting) const;
    bool FinishOffer(bool JustChecked=false);
    UFUNCTION(Server,Reliable) void ServerAct(EDriftwoodAction Key,ADugout* Boat,FGuid World,FGuid Craft,ACharacter* Walker,int32 ExpectedSeats,uint32 Serial);
    UFUNCTION(Server,Unreliable) void ServerBalance(ADugout* Boat,FGuid Craft,ACharacter* Walker,int32 Forward,int32 Right);
    Driftwood::StrokeBuffer<EDriftwoodAction> EarlyTap;
    TWeakObjectPtr<ADugout> TapBoat;
    TWeakObjectPtr<ACharacter> TapRider;
    FGuid TapWorld,TapCraft;
    int32 TapSeat=INDEX_NONE;
    double TapOffset=0.;
    void Pull(ADugout* Boat,ACharacter* Rider,EDriftwoodAction Action);
    void ResumePull(ADugout* Boat,ACharacter* Rider);
    double NextBalance=0.;
    int32 LastForward=0, LastRight=0;
    uint8 ToolKeys=0;
    bool Yielded=false;
    UFUNCTION(Client,Reliable) void ClientFeedback(bool Success,EDriftwoodAction Key);
    Driftwood::OrderWindow Orders;
    double NextPrompt=0.,NextReview=0.;
    uint32 Outgoing=0, LastReceived=0;
};

UCLASS()
class UDriftwoodTrial : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Tick(float Delta) override;
    ADugout* Moored() const;
    bool Guide(ADugout* Target,bool Show);
    bool Guiding() const { return Marked.IsValid() && Marked==Boat; }
    virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDriftwoodTrial,STATGROUP_Tickables); }
private:
    TWeakObjectPtr<ADugout> Boat;
    TWeakObjectPtr<ADugout> Marked;
    FGuid Tried;
    double NextScan=0.;
};
