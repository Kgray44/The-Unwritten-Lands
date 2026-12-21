#pragma once

#include "Camera/CameraModifier.h"
#include "WayfinderLens.generated.h"

class UWayfinderPreferences;

UCLASS()
class UWayfinderLens : public UCameraModifier
{
    GENERATED_BODY()
public:
    TWeakObjectPtr<UWayfinderPreferences> Profile;
    TWeakObjectPtr<class AIsland> OpeningIsland;
    TWeakObjectPtr<class AIsland> Coast;
    TOptional<FGuid> FramedWorld;
    TOptional<FVector> OpeningOffset;
    bool Photographing = false;
    float Pan = 0.f;
    float Tilt = 0.f;
    int32 Angle = 0;
    int32 FocusMetres = 0;
    float Iris = 4.f;
    float Compensation = 0.f;
    // Per local camera. Do not carry shelter adaptation between islands.
    TWeakObjectPtr<class AIsland> ShadeIsland;
    TWeakObjectPtr<class UDirectionalLightComponent> ShadeSun;
    uint64 ShadeFrame=0;
    float ShadeResponse=0.f;
    void ResetOptics();
    virtual bool ProcessViewRotation(AActor* Target, float Dt, FRotator& Rotation, FRotator& Delta) override;
    virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;
};
