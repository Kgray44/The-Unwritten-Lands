#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BasketWeave.h"
#include "ArtisanBasketPreview.generated.h"
class ACharacter;
class AIsland;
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
private:
    bool Build(const Artisan::BasketWeave& Weave);
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Mesh;
    UPROPERTY() TObjectPtr<UMaterialInterface> Canvas;
    TWeakObjectPtr<ACharacter> Walker;
};
