#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "../Camera/GazeOptions.h"
#include "../CompassNative/Measurements.h"
#include "WayfinderPreferences.generated.h"

enum class EWayfinderMode : uint8 { Immersive, Explorer, Expedition };

struct FWayfinderOptions
{
    EWayfinderMode Mode = EWayfinderMode::Immersive;
    int32 Scale = 100;
    bool HighContrast = false;
    bool ReducedMotion = false;
    bool Grid = false;
    int32 Master = -1;
    int32 FieldOfView = 0;
    int32 Blur = -1;
    static constexpr int32 DefaultDaylight = -5;
    int32 DaylightTenths = DefaultDaylight;
    int32 Wind = 100;
    int32 Surf = 100;
    int32 Rain = 100;
    int32 Steps = 100;
    int32 Mouse = 100;
    int32 Stick = 100;
    int32 DeadZone = 0;
    bool InvertMouse = false;
    bool InvertStick = false;
    int32 Distance = 100;
    FreeGaze::FCameraOptions Gaze;
    static bool GazeTrial();
    static bool Decode(const FString& Text, FWayfinderOptions& Out);
    FString Encode() const;
};

// Read on local HUD activation. Waymarks never contain device preferences.
UCLASS()
class UWayfinderPreferences : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    void ReadProfile();
    bool Apply(const FWayfinderOptions& Draft);
    FString Directory() const;
    void ApplyAudio();
    void ReleaseAudio();
    TSet<FName> Trimmed;
    FWayfinderOptions Options;
    uint64 CameraRevision = 0;
    bool CanWrite = true;
    bool ShowFPS = false;
    bool GliderMouseSteering = false;
    bool GliderAutoCenter = false;
    bool ShowGliderVario = false;
    bool ToggleGliderVario();
    int32 GliderVarioAudio=0;
    bool SetGliderVarioAudio(int32 Strength);
    int32 GliderSmoothing = 65;
    bool SetGliderHandling(bool AutoCenter,int32 Smoothing);
    bool SetGliderMouseSteering(bool Enabled);
    bool ToggleFPS();
    // Read-only owner protection status for alternate native settings routes.
    bool CanStoreGliderSteering() const { return CanWriteGlider; }
    bool CanStoreGliderHandling() const { return CanWriteGliderHandling; }
    bool CanStoreGliderVario() const { return CanWriteGliderVario; }
    bool CanStoreGliderVarioAudio() const { return CanWriteGliderVarioAudio; }
    bool CanStoreFPS() const { return CanWriteFPS; }
    const CompassNative::Measurement::Profile& Measurements() const { return MeasurementOptions; }
    bool CanStoreMeasurements() const { return CanWriteMeasurements; }
    bool SetMeasurements(const CompassNative::Measurement::Profile& Draft);
private:
    bool CanWriteFPS = false;
    bool CanWriteGlider = false;
    bool CanWriteGliderHandling = false;
    bool CanWriteGliderVario = false;
    bool CanWriteGliderVarioAudio = false;
    FString Path;
    // A versioned, isolated presentation profile: no waymark or physics fields.
    CompassNative::Measurement::Profile MeasurementOptions;
    bool CanWriteMeasurements=false;
    FString MeasurementPath,MeasurementOriginal;
};
