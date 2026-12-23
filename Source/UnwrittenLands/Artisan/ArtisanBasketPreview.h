#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BasketWeave.h"
#include "ArtisanBasketPreview.generated.h"
class ACharacter;
class AIsland;
class AQuartermasterPracticeBank;
class UProceduralMeshComponent;
class UMaterialInterface;
// One transient visual study per player. Does not represent inventory custody.
UCLASS()
class AArtisanBasketPreview : public AActor
{
    GENERATED_BODY()
public:
    AArtisanBasketPreview();
    static bool Show(ACharacter& Player,AIsland& Island,const Quartermaster::ItemHistory& Basket,std::span<const Quartermaster::ItemHistory> History);
    static void ClearForPlayer(ACharacter& Player);
    static bool ShowOnBench(ACharacter& Player,AQuartermasterPracticeBank& Bank,const Quartermaster::ItemHistory& Basket,std::span<const Quartermaster::ItemHistory> History);
#if UE_BUILD_DEVELOPMENT
    uint64 ProbeItem()const{return StudyItem;}
    uint64 ProbeTwig()const{return StudyTwig;}
    uint64 ProbeSource()const{return StudySource;}
#endif
private:
    bool Build(const Artisan::BasketWeave& Weave);
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Mesh;
    UPROPERTY() TObjectPtr<UMaterialInterface> Canvas;
    TWeakObjectPtr<ACharacter> Walker;
    uint64 StudyItem=0,StudyTwig=0,StudySource=0;
};
