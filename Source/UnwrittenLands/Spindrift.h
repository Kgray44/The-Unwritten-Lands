#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Spindrift.generated.h"

// Local visual particles. One dynamic mesh and a fixed upper bound per view.
UCLASS(Transient)
class USpindrift : public UProceduralMeshComponent
{
    GENERATED_BODY()
public:
    USpindrift(const FObjectInitializer& Initializer);
    virtual void TickComponent(float Delta, ELevelTick Kind, FActorComponentTickFunction* Task) override;
private:
    struct FDrop
    {
        FVector P,V;
        float Age,Life,Size,Opacity;
        float Carry,Shear;
        bool Mist;
    };
    TArray<FDrop> Drops;
    TArray<FVector> Positions;
    TArray<FColor> Colors;
    FRandomStream Stream{47653};
    double NextEmit=-1., LastLog=-1.;
    bool Active=false;
    static constexpr int32 Budget=640;
    void Prepare();
    struct FRaindrop
    {
        FVector Location;
        float Terminal, Carry, Size, Opacity;
    };
    TArray<FRaindrop> Rain;
    TArray<FVector> RainVertices;
    TArray<FColor> RainColors;
    bool Raining=false;
    void Rainfall(const FVector& Eye,const FVector& Forward,const FVector& Wind,
                  float Density,float Gust,float Illumination,float Delta);
};
