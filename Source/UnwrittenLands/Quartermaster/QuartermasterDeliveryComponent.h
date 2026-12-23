#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DeliveryRecord.h"
#include "DeliveryOffer.h"
#include "QuartermasterDeliveryComponent.generated.h"

// Opt-in bank fixture owned by a future Core-admitted scene actor. This is not a
// client RPC or a grant of equipment. Core owns focal actions and world saves.
UCLASS(ClassGroup=(UnwrittenLands), meta=(BlueprintSpawnableComponent))
class UQuartermasterDeliveryComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UQuartermasterDeliveryComponent();

    // Call from the authoritative interaction path only, after resolving the
    // focused support, reach, owner consent and actual placement clearance.
    Quartermaster::Result Submit(Quartermaster::Command Command, Quartermaster::Access Facts);
    // Core calls only for the focused prompt it actually draws. No input binding.
    Quartermaster::DeliveryOffer PaintOffer(const Quartermaster::DeliveryFocus& Focus, uint64 Frame);
    Quartermaster::Result UsePaintedOffer(const Quartermaster::DeliveryFocus& Focus, uint64 Frame, uint64 CommandId);
    void ClearOffer() { Painted = {}; }
    Quartermaster::DeliveryVisual Visual() const { return Quartermaster::DeliveryDisplay(Live); }
    const Quartermaster::State& Snapshot() const { return Live; }

    bool ExportRecord(TArray<uint8>& Out) const;
    bool RestoreRecord(TConstArrayView<uint8> Record);

private:
    bool CanRunFixture() const;
    Quartermaster::State Live{};
    Quartermaster::DeliveryOffer Painted{};
};
