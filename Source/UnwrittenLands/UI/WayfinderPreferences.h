#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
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
    static bool Decode(const FString& Text, FWayfinderOptions& Out);
    FString Encode() const;
};

// Read lazily from the opt-in HUD only, never when the stock game starts.
UCLASS()
class UWayfinderPreferences : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    void ReadProfile();
    bool Apply(const FWayfinderOptions& Draft);
    FString Directory() const;
    void ApplyAudio() const;
    FWayfinderOptions Options;
    bool CanWrite = true;
private:
    FString Path;
};
