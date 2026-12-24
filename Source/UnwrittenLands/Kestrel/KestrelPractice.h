#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Assembly.h"
#include "MovementBoundary.h"
#include "MechanicalWing.h"
#include "PresentationCadence.h"
#include "FlightReadout.h"
#include "FlightReliability.h"
#include "../Atmosphere/AirEnergy.h"
#include "Variometer.h"
#include "PracticeLaunch.h"
#include "PracticeSurface.h"
#include "PilotCarrier.h"
#include "NaturalFlight.h"
#include "KestrelPractice.generated.h"

class AIsland;
class ACharacter;
class UCharacterMovementComponent;
class APhysicsVolume;
class USceneComponent;
class UPrimitiveComponent;
class UProceduralMeshComponent;
class UMaterialInterface;
class UAudioComponent;
class USoundWaveProcedural;

// First playable, opt-in, solo flight practice. No item grant, shared save
// or network prediction change. Native movement and collision remain owner.
UCLASS()
class UKestrelPractice : public UActorComponent
{
    GENERATED_BODY()
public:
    UKestrelPractice();
    bool Start(AIsland* Land);
    static bool ToggleEquipment(ACharacter& Player,AIsland* Land=nullptr);
    bool ToggleWing();
    bool ToggleWingFromPointer();
    bool Armed() const { return bArmed; }
    double OpenFraction() const { return State.Equipment.Open; }
    double VisualFraction() const { return VisualOpen; }
    double LastLiftNewtons() const { return LastLift; }
    double AlphaDegrees() const {return LastAlphaDegrees;}
    double StallRecoverySeconds() const {return State.RecoveryRemaining;}
    Kestrel::Readout FieldReadout() const;
    void Stop();
    // Release before ExplorerPresence saves its ordinary ground response.
    void ReleaseFlightMovement();
    // Camera/perspective retains ownership of its ordinary rotation settings.
    void ReleasePilotOrientation();
    double PilotHeadingErrorDegrees() const;
    double PilotNormalErrorDegrees() const;
    double PilotAnchorGapCm() const;
    double RearLinkGapCm() const;
    double SpinePitchDegrees() const;
    double FlapDegrees() const { return LastFlapDegrees; }
    double HeightAboveTerrainM() const { return LastHeightM; }
    const Kestrel::Landing& LastLandingResult() const {return LandingContact;}
    bool Flaring() const { return SurfaceControl.Flaring; }
    double WingPitchDegrees() const { return State.Wing.Pitch*180./Kestrel::Pi; }
    double FlightHeadingDegrees() const {return State.Wing.Yaw*180./Kestrel::Pi;}
    bool ReadRenderedFlightHeadingDegrees(double& Out) const;
    bool CourseTransportBlocked() const{return bCourseTransportBlocked;}
    double LaunchHeadingErrorDegrees() const {return std::abs(Kestrel::Wrap(State.Wing.Yaw-LaunchYaw))*180./Kestrel::Pi;}
    double WingBankDegrees() const { return State.Wing.Bank*180./Kestrel::Pi; }
    Kestrel::SuspendedLimbs SuspendedPose() const {return Kestrel::FlightLimbs(State.Wing.Bank,SurfaceControl.Deflection(),VisualLoad.Gust,VisualLoad.Seconds);}
#if UE_BUILD_DEVELOPMENT
    bool ProbeAirComparison(int32 Arm,double WeatherEpoch);
    bool ProbeThinObstaclePlacement(FVector& Point,FQuat& Rotation) const;
#endif
    bool ProbeWornMount(FTransform& Out) const;
    bool ProbeStrapVertices(TArray<FVector>& Out) const;
    virtual void TickComponent(float Delta,ELevelTick Tick,FActorComponentTickFunction* Function) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    bool Ready() const;
    bool ClearWing(const Kestrel::Attitude* Proposed=nullptr,double TargetOpen=1.,double TravelSeconds=0.) const;
    UFUNCTION() void OnGliderLanded(const FHitResult& Hit);
    UFUNCTION() void OnGliderMovementUpdated(float DeltaSeconds,FVector OldLocation,FVector OldVelocity);
    UFUNCTION() void OnGliderBodyHit(UPrimitiveComponent* HitComponent,AActor* OtherActor,UPrimitiveComponent* OtherComponent,FVector NormalImpulse,const FHitResult& Hit);
    void BeginFlightVolume();
    void EndFlightVolume();
    void Fold(float Dt=0.f);
    void UpdateVarioAudio(double Dt,int32 Strength);
    void StopVarioAudio();
    void ShowWing(float Dt=0.f);
    bool AcquirePilotOrientation();
    void PosePilot(const Kestrel::PilotCarrier& Carrier);
    TWeakObjectPtr<AIsland> Island;
    TWeakObjectPtr<ACharacter> Walker;
    TWeakObjectPtr<UCharacterMovementComponent> Movement;
    TWeakObjectPtr<USceneComponent> ScopedVolumeComponent;
    TWeakObjectPtr<APhysicsVolume> PriorVolume;
    UPROPERTY(Transient) TObjectPtr<APhysicsVolume> FlightVolume;
    bool bPriorVolumeUpdates=true,bVolumeWitness=false;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> WingMesh;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> HarnessMesh;
    UPROPERTY() TObjectPtr<UMaterialInterface> FinishMaterial;
    UPROPERTY() TObjectPtr<UMaterialInterface> CanvasMaterial;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> VarioAudio;
    UPROPERTY(Transient) TObjectPtr<USoundWaveProcedural> VarioWave;
    double CueWait=0.,CueLeft=0.;
    Kestrel::Mechanical::VisualLoad VisualLoad{};
    Kestrel::Mechanical::PresentationCadence WingCadence{},HarnessCadence{};
    double VisualOpen=0,LastRenderedOpen=-1,LastHarnessOpen=-1;
    double LastPressure=0,LastLift=0,LastSpeed=0,LastAlphaDegrees=0,LastDensity=1.2,VisualWetness=0;
    bool LastStalled=false,bGliderBodyHit=false,bCourseTransportBlocked=false;
    TWeakObjectPtr<AActor> GliderBodyHitActor;
    FVector GliderBodyHitNormal=FVector::ZeroVector;
    FVector PreviousWind=FVector::ZeroVector,LastRearAnchor=FVector::ZeroVector;
    Kestrel::MovementState State{};
    Kestrel::Rig Rig{};
    Kestrel::LaunchLatch LaunchIntent{};
    Kestrel::PracticeSurface SurfaceControl{};
    Kestrel::NaturalBank BankResponse{};
    Kestrel::PilotHold HoldInput{};
    Kestrel::Variometer Vario{};
    Kestrel::VarioReading LastVario{};
    bool LastAirVerticalAvailable=false;
    double LastAirVerticalMs=0.;
    uint64 LastThermalId=0;
    double LastThermalContributionMs=0.,LastThermalRadiusM=0.;
    Kestrel::Vec LastThermalCenterM{};
    double LastFlapDegrees=0,LastHeightM=0,LastClosingMs=0;
    Kestrel::Landing LandingContact{};
    Atmosphere::AirEnergyLedger FlightWork{};
    double FlightAge=0.,LaunchYaw=0.;
    bool bArmed=false,bAirOverride=false,bPilotOverride=false;
    bool PriorOrient=false,PriorDesired=false,PriorYaw=false,PriorPitch=false,PriorRoll=false;
    FTransform PriorPilotMesh=FTransform::Identity;
    float PriorAirControl=0.f,PriorFallingFriction=0.f,PriorFallingBrake=0.f,PriorBrakingFactor=0.f;
    int32 PriorSimulationIterations=0;
#if UE_BUILD_DEVELOPMENT
    int32 AirComparisonArm=-1;
    double AirComparisonEpoch=0.,AirComparisonStart=0.;
#endif
    uint64 Frame=0,Sequence=0;
};
