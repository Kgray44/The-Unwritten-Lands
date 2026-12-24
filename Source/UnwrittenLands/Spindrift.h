#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "FoamRibbon.h"
#include "Verdant/Zephyr/WashNative.h"
#include "Verdant/Zephyr/Plunge.h"
#include "Spindrift.generated.h"

struct FCoastalWater;

// Local visual particles. One dynamic mesh and a fixed upper bound per view.
UCLASS(Transient)
class USpindrift : public UProceduralMeshComponent
{
    GENERATED_BODY()
public:
    Verdant::Zephyr::FWash Wash;
    // Before a fall is replaced or hidden. Only discard the clock on world teardown.
    void RetirePlunge(bool bWorldChanged);
    int32 PlungeSpray(FGuid World,uint64 Terrain,int32 Reach,double Now,FVector Eye,FVector Lip,
                      FVector Impact,FVector Incoming,double RateM3s,double Humidity,const FCoastalWater& Pool);
    USpindrift(const FObjectInitializer& Initializer);
    virtual void TickComponent(float Delta, ELevelTick Kind, FActorComponentTickFunction* Task) override;
    void CancelFootfall(const AActor& Walker);
    void Footfall(AActor& Walker,FVector Contact,FVector Velocity,const FCoastalWater& Water,double Immersion);
    void ConfigureStudioFootOnly(){StudioFootOnly=true;}
    int32 StudioDust(const FVector& Point,const FVector& Travel,double Dust);
    void ScatterFoot(const FVector& Point,const FVector& Travel,double Dust,double Droplets,bool Waterline=false);
private:
    Verdant::Zephyr::Plunge::Source FallSource;
    FGuid FallWorld;
    uint64 FallTerrain=0;
    int32 FallReach=INDEX_NONE;
    struct FDrop
    {
        FVector P,V;
        float Age,Life,Size,Opacity;
        float Carry,Shear;
        bool Mist;
        bool CreekStrike=false;
        bool MouthStrike=false;
        uint8 BowSlot=0;
        bool Dust=false;
        bool FallStrike=false;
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
#if WITH_EDITOR
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    int32 BowQueued=0,BowReleased=0,BowCancelled=0;
#endif
    TArray<FDrop> Drops;
    TArray<FVector> Positions;
    TArray<FColor> Colors;
    FRandomStream Stream{47653};
    FRandomStream MouthStream{91381};
    FRandomStream RockStream{57179};
    FRandomStream FootStream{15373};
    // A separate, bounded surface batch. No change to rain or spray RNG or capacity.
    struct FFleck
    {
        FVector P,Velocity,Normal;
        float Age,Life,Size,Skew;
        uint32 Id;
        bool FromLeg=false;
        float Riffle=0.f;
        Coast::FoamRibbon<FVector> Ribbon{};
    };
    static constexpr int32 FleckLimit=48;
    TArray<FFleck,TInlineAllocator<FleckLimit>> Flecks;
    TArray<int32,TInlineAllocator<32>> Sources;
    TArray<FVector> FoamVertices;
    TArray<FColor> FoamColors;
    FRandomStream FoamStream{90137};
    FRandomStream LegStream{67303};
    uint32 NextLegFleck=0;
    int32 FirstLeg=0;
    float SourceAge=1.f, SpawnCredit=0.f;
    uint32 NextFleck=0;
    bool FoamVisible=false;
    void CarryFoam(class AIsland& Island,const FVector& Eye,const FVector& Forward,float Delta,double Now,float Light);
    double NextRock=-1.;
    void BreakOnRock(class AIsland& Island,const FVector& Eye,const FVector& Forward,double Now);
    double NextEmit=-1., LastLog=-1.;
    bool Active=false,StudioFootOnly=false;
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
