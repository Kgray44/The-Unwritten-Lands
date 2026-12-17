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
    bool Photographing = false;
    int32 Angle = 0;
    int32 FocusMetres = 0;
    float Iris = 4.f;
    float Compensation = 0.f;
    void ResetOptics();
    virtual bool ProcessViewRotation(AActor* Target, float Dt, FRotator& Rotation, FRotator& Delta) override;
    virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;
};
