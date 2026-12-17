#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Spindrift.generated.h"

struct FCoastalWater;

// Local visual particles. One dynamic mesh and a fixed upper bound per view.
UCLASS(Transient)
class USpindrift : public UProceduralMeshComponent
{
    GENERATED_BODY()
public:
    USpindrift(const FObjectInitializer& Initializer);
    virtual void TickComponent(float Delta, ELevelTick Kind, FActorComponentTickFunction* Task) override;
    void Footfall(AActor& Walker,FVector Contact,FVector Velocity,const FCoastalWater& Water,double Immersion);
private:
    struct FDrop
    {
        FVector P,V;
        float Age,Life,Size,Opacity;
        float Carry,Shear;
        bool Mist;
        bool CreekStrike=false;
        bool MouthStrike=false;
        uint8 BowSlot=0;
    };
    // One pending sheet per local or remote walker. Only unreleased drops
    // use a slot. Airborne drops are independent of their source.
    struct FBow
    {
        TWeakObjectPtr<AActor> Walker;
        FVector Start,Flow,Normal;
        FVector Previous,Offset;
        int32 Pending=0;
        float Age=0.f;
        bool Fresh=false;
    };
    FBow Bows[4];
    TArray<FDrop> Drops;
    TArray<FVector> Positions;
    TArray<FColor> Colors;
    FRandomStream Stream{47653};
    FRandomStream MouthStream{91381};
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
    struct FSplash
    {
        FVector P,V;
        float Age,Life,Size;
        bool bBody=false;
    };
    TArray<FSplash> Splashes;
    TArray<FSplash,TInlineAllocator<32>> WaterBeads;
    FRandomStream RainWaterStream{73129};
    float WaterCredit=0.f;
    FRandomStream ImpactStream{57511};
    FRandomStream BootStream{18317};
    float NextShoulder=0.f;
    TArray<FVector> RainVertices;
    TArray<FColor> RainColors;
    bool Raining=false;
    struct FRainStats
    {
        int32 Samples=0, PeakQuads=0, SoilHits=0, PlayerHits=0;
        int32 WetQueries=0, RiverHits=0, SeaHits=0, PeakBeads=0;
        int32 WaterRequests=0, BlockedRequests=0, RecoverableRequests=0;
        int32 RejectedBeforeProbe=0, SavedProbes=0;
        double TotalMs=0., SubmitMs=0., PeakMs=0., PeakSubmitMs=0.;
    };
    FRainStats RainStats;
    void Rainfall(const FVector& Eye,const FVector& Forward,const FVector& Wind,
                  float Density,float Gust,float Illumination,float Delta,double Now);
};
