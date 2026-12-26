#pragma once
#include "Camera/CameraModifier.h"
#include "../Radiance/ForestEye.h"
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
    Radiance::ForestEye::FResponse ForestResponse;
    TWeakObjectPtr<class APawn> ForestPawn;
    FVector ForestPosition=FVector::ZeroVector;
    uint64 ForestFrame=0,ForestStart=0;
    // Private experimental stock camera view state; never moves pawn/arm.
    TWeakObjectPtr<class APawn> StockShoulderPawn;
    FVector StockShoulderOffset=FVector::ZeroVector,StockShoulderLastWorld=FVector::ZeroVector;
    unsigned StockShoulderIndex=0,StockShoulderProbe=0;
    float StockShoulderClearSeconds=0.f;
    bool StockShoulderActive=false,StockShoulderLastVerified=false;

    void ResetOptics();
    virtual bool ProcessViewRotation(AActor* Target, float Dt, FRotator& Rotation, FRotator& Delta) override;
    virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;
};
