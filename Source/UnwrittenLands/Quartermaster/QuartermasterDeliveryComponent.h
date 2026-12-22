#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DeliveryRecord.h"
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
    const Quartermaster::State& Snapshot() const { return Live; }

    bool ExportRecord(TArray<uint8>& Out) const;
    bool RestoreRecord(TConstArrayView<uint8> Record);

private:
    bool CanRunFixture() const;
    Quartermaster::State Live{};
};
