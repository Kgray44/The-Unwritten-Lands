#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Profiles.h"
#include "EcoregionPalette.generated.h"

UENUM()
enum class EForestCommunity : uint8
{
    OldGrowth, Hardwood, Mixed, Young, Mossy, Meadow, Clearing, Riparian,
    Marsh, Mountain, Subalpine, Alpine, Dune, RockyCoast, CoastalWood, Storm
};

// Species percentages must sum to 100 even in a treeless profile.
USTRUCT()
struct FEcoregionTargets
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere,Category="Species",meta=(ClampMin="0",ClampMax="100"))
    uint8 Conifer=25;
    UPROPERTY(EditAnywhere,Category="Species",meta=(ClampMin="0",ClampMax="100"))
    uint8 Hardwood=25;
    UPROPERTY(EditAnywhere,Category="Species",meta=(ClampMin="0",ClampMax="100"))
    uint8 Pioneer=25;
    UPROPERTY(EditAnywhere,Category="Species",meta=(ClampMin="0",ClampMax="100"))
    uint8 Wetwood=25;
    UPROPERTY(EditAnywhere,Category="Stand",meta=(ClampMin="0",ClampMax="100"))
    uint8 Age=0;
    UPROPERTY(EditAnywhere,Category="Stand",meta=(ClampMin="0",ClampMax="100"))
    uint8 Density=0;
    UPROPERTY(EditAnywhere,Category="Stand",meta=(ClampMin="0",ClampMax="100"))
    uint8 Closure=0;
    UPROPERTY(EditAnywhere,Category="Floor",meta=(ClampMin="0",ClampMax="100"))
    uint8 Shrub=0;
    UPROPERTY(EditAnywhere,Category="Floor",meta=(ClampMin="0",ClampMax="100"))
    uint8 Grass=0;
    UPROPERTY(EditAnywhere,Category="Floor",meta=(ClampMin="0",ClampMax="100"))
    uint8 TuftHeight=0;
    UPROPERTY(EditAnywhere,Category="Floor",meta=(ClampMin="0",ClampMax="100"))
    uint8 Litter=0;
    UPROPERTY(EditAnywhere,Category="Floor",meta=(ClampMin="0",ClampMax="100"))
    uint8 Deadwood=0;
    UPROPERTY(EditAnywhere,Category="Floor",meta=(ClampMin="0",ClampMax="100"))
    uint8 Moss=0;

    FEcoregionTargets()=default;
    explicit FEcoregionTargets(const Verdant::Ecoregions::Profile& P)
        : Conifer(P.Conifer),Hardwood(P.Hardwood),Pioneer(P.Pioneer),Wetwood(P.Wetwood),
          Age(P.Age),Density(P.Density),Closure(P.Closure),Shrub(P.Shrub),Grass(P.Grass),
          TuftHeight(P.TuftHeight),Litter(P.Litter),Deadwood(P.Deadwood),Moss(P.Moss) {}

    Verdant::Ecoregions::Profile Read() const
    {
        return {Conifer,Hardwood,Pioneer,Wetwood,Age,Density,Closure,Shrub,Grass,TuftHeight,Litter,Deadwood,Moss};
    }
};

USTRUCT()
struct FEcoregionClimate
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere,Category="Climate",meta=(ClampMin="-15",ClampMax="15"))
    float OffsetC=0.f;
    UPROPERTY(EditAnywhere,Category="Climate",meta=(ClampMin="0",ClampMax="1"))
    float Rainfall=.5f;
    // Unit vector in island coordinates, pointing downwind.
    UPROPERTY(EditAnywhere,Category="Climate")
    FVector2D PrevailingWind=FVector2D(1.,0.);
    UPROPERTY(EditAnywhere,Category="Climate",meta=(ClampMin="0",ClampMax="1"))
    float Storminess=.5f;
    UPROPERTY(EditAnywhere,Category="Climate",meta=(ClampMin="25",ClampMax="160"))
    float TreelineM=80.f;

    FEcoregionClimate()=default;
    explicit FEcoregionClimate(const Verdant::Ecoregions::Climate& C)
        : OffsetC(C.OffsetC),Rainfall(C.Rainfall),PrevailingWind(C.WindX,C.WindY),
          Storminess(C.Storminess),TreelineM(C.TreelineM) {}

    Verdant::Ecoregions::Climate Read() const
    {
        return {OffsetC,Rainfall,float(PrevailingWind.X),float(PrevailingWind.Y),Storminess,TreelineM};
    }
};

// Optional native overrides. Resolve once on the game thread before
// dispatching pure work. A rejected edit leaves the previous snapshot intact.
UCLASS(BlueprintType)
class UEcoregionPalette : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Regions")
    FEcoregionClimate Wildwood;
    UPROPERTY(EditAnywhere,Category="Regions")
    FEcoregionClimate Corrie;
    UPROPERTY(EditAnywhere,Category="Regions")
    FEcoregionClimate Ridge;
    UPROPERTY(EditAnywhere,EditFixedSize,Category="Communities")
    TMap<EForestCommunity,FEcoregionTargets> Communities;

    UEcoregionPalette()
    {
        using namespace Verdant::Ecoregions;
        static_assert(unsigned(EForestCommunity::Storm)+1==FamilyCount);
        Wildwood=FEcoregionClimate(Defaults.Wildwood);
        Corrie=FEcoregionClimate(Defaults.Corrie);
        Ridge=FEcoregionClimate(Defaults.Ridge);
        for (unsigned I=0;I<FamilyCount;++I)
            Communities.Add(EForestCommunity(I),FEcoregionTargets(Defaults.Rows[I]));
    }

    bool TrySnapshot(Verdant::Ecoregions::Profiles& Out) const
    {
        using namespace Verdant::Ecoregions;
        if (Communities.Num()!=int32(FamilyCount)) return false;
        Profiles Next;
        Next.Wildwood=Wildwood.Read();
        Next.Corrie=Corrie.Read();
        Next.Ridge=Ridge.Read();
        for (unsigned I=0;I<FamilyCount;++I)
        {
            const FEcoregionTargets* Row=Communities.Find(EForestCommunity(I));
            if (!Row) return false;
            Next.Rows[I]=Row->Read();
        }
        if (!Next.Valid()) return false;
        Out=Next;
        return true;
    }
};
