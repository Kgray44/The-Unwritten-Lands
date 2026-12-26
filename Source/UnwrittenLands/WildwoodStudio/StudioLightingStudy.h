#pragma once
#include "CoreMinimal.h"
class AActor;
class AIsland;
class APlayerController;
struct FMinimalViewInfo;
class FSceneViewFamily;
class FSceneView;
class UWorld;
class UDirectionalLightComponent;
class USkyLightComponent;
class UExponentialHeightFogComponent;
namespace WildwoodStudio
{
// Private walking-camera A/B: preserve the incoming lens rather than adding
// procedural AIsland daylight grade. No setting or shared camera is changed.
bool PreserveReferenceGrade(const APlayerController& PC,const FMinimalViewInfo& View,bool WalkingLens);
// Isolate only highlight base-luminance compression in an explicitly matched
// private SDR fixed-EV review. Keep the existing shadow and global eye owners.
void ReviewHighlightContrast(const APlayerController& PC,FMinimalViewInfo& View,bool WalkingLens);
// Dedicated private view-family perturbation, independent of grade/key/fog.
// Returns true only for an actually admitted single local game view.
struct FStudioTransportIdentity {uint32 Epoch=0;uint64 StartFrame=0;};
bool GIScreenTraceSequenceRequested();
// Render-thread safe actual active calibrated cached-lighting lease.
bool HanamiCalibratedCacheExposureActive();
// Actual attended owner05 smoke only; no exposure or renderer control.
bool HanamiOwner05LiveEyeEvidenceActive();
bool HanamiCalibratedForestEyeSource(UWorld& World,float& Ratio,FVector& SunDirection);
bool HanamiActualForestEyeCover(const AIsland& Island,const FVector& Eye,const FVector& Aim,float& Local,float& Ahead);
bool GIScreenShadedStudyEnabled(UWorld& World);
void ConfigureGIScreenTraceView(UWorld& World,FSceneViewFamily& Family,FSceneView& View);
bool ConfigureLightTransport(UWorld& World,FSceneViewFamily& Family,FStudioTransportIdentity* Identity=nullptr);
// Only explicitly admitted private native sequence; monotonically advances
// transient per-family arms. No persistent scene/user settings are touched.
bool SetTransportSequence(UWorld& World,int32 Arm,TOptional<float> FixedEV,uint32& Epoch);
void EndTransportSequence(UWorld& World);
// References to the existing Genesis light clock owner, not another clock.
struct FStudioLightBaseline
{
    FRotator& Angle;
    float& Kelvin;
    bool& UsesTemperature;
    float& Intensity;
    float& SkyIntensity;
};
class FStudioReferenceKey
{
public:
    // Default path is a no-op. The optional reference profile is admitted
    // exclusively in a D: unattended offscreen Studio review, never a player
    // profile. Keep this object with FWildwoodStudioRun.
    bool Begin(UWorld& World,UDirectionalLightComponent* Sun,USkyLightComponent* Sky,
        UExponentialHeightFogComponent* Fog,FStudioLightBaseline Baseline);
    void Read(const AActor& Owner,const FString& Stage)const;
    bool IsDiagnostic()const{return Diagnostic;}
    void End(FStudioLightBaseline Baseline);
private:
    TWeakObjectPtr<UWorld> WorldOwner;
    TWeakObjectPtr<UDirectionalLightComponent> SunOwner;
    TWeakObjectPtr<USkyLightComponent> SkyOwner;
    TWeakObjectPtr<UExponentialHeightFogComponent> FogOwner;
    FRotator OriginalAngle,OriginalActualAngle;
    float OriginalKelvin=0.,OriginalIntensity=0.,OriginalSky=0.;
    float OriginalActualKelvin=0.,OriginalActualIntensity=0.,OriginalActualSky=0.;
    bool OriginalUsesTemperature=false,OriginalActualUsesTemperature=false,OriginalRealtime=false;
    bool DirectKeyWitness=false,DirectKeyActive=false;
    float DirectKeyOriginalBase=0.f,DirectKeyOriginalActual=0.f;
    bool Active=false,Diagnostic=false,VolumeActive=false,LocalPlayable=false;
};
}
