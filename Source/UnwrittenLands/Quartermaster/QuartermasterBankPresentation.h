#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DeliveryOffer.h"
#include "QuartermasterBankPresentation.generated.h"

class USceneComponent;
class UQuartermasterDeliveryComponent;
class APawn;

// All visual components are scene-authored fixture objects (never shared
// equipment or minted stock). Their anchors are explicit asset-author inputs.
// Native interaction and save routing remain Core-owned.
struct FQuartermasterBankBindings
{
    USceneComponent* Pad=nullptr;
    USceneComponent* Cradle=nullptr;
    USceneComponent* WallBay=nullptr;
    USceneComponent* Drawer=nullptr;
    USceneComponent* CrateVisual=nullptr;
    USceneComponent* LidVisual=nullptr;
    USceneComponent* BoardAndPegsVisual=nullptr;
    USceneComponent* SpareVisual=nullptr;
    USceneComponent* CrateSpareAnchor=nullptr;
    USceneComponent* DrawerSpareAnchor=nullptr;
    USceneComponent* RailVisual=nullptr;
    USceneComponent* RailLineAnchor=nullptr;
    USceneComponent* LineVisual=nullptr;
};

UCLASS(ClassGroup=(UnwrittenLands), meta=(BlueprintSpawnableComponent))
class UQuartermasterBankPresentation : public UActorComponent
{
    GENERATED_BODY()
public:
    UQuartermasterBankPresentation();

    // Only the caller's already authorized player hand/belt anchors may be
    // supplied. This projects committed state, never changes the inventory.
    bool Synchronize(const UQuartermasterDeliveryComponent& Delivery,
        const FQuartermasterBankBindings& B, APawn& Player,
        USceneComponent& Hands, USceneComponent& Belt);

    // The authoritative interaction router still traces, checks distance,
    // permissions, and resolves the destination clearance on both draw/use.
    Quartermaster::DeliveryTarget FocusTarget(const UQuartermasterDeliveryComponent& Delivery, const FQuartermasterBankBindings& B,
        const USceneComponent* Hit) const;
};
