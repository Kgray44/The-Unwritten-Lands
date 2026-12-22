#include "QuartermasterDeliveryComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"

UQuartermasterDeliveryComponent::UQuartermasterDeliveryComponent()
{
    PrimaryComponentTick.bCanEverTick=false;
    SetIsReplicatedByDefault(false);
}

bool UQuartermasterDeliveryComponent::CanRunFixture() const
{
    if (!IsInGameThread()) return false;
    const UWorld* World=GetWorld();
    const AActor* Owner=GetOwner();
    return World && World->IsGameWorld() && World->GetNetMode()==NM_Standalone &&
        IsValid(Owner) && Owner->HasAuthority();
}

Quartermaster::Result UQuartermasterDeliveryComponent::Submit(
    Quartermaster::Command Command, Quartermaster::Access Facts)
{
    return CanRunFixture() ? Quartermaster::Apply(Live,Command,Facts) : Quartermaster::Result::Denied;
}

bool UQuartermasterDeliveryComponent::ExportRecord(TArray<uint8>& Out) const
{
    if (!CanRunFixture() || !Quartermaster::Valid(Live)) return false;
    const auto Record=Quartermaster::Encode(Live);
    Out.Reset();
    Out.Append(Record.data(),static_cast<int32>(Record.size()));
    return true;
}

bool UQuartermasterDeliveryComponent::RestoreRecord(TConstArrayView<uint8> Record)
{
    if (!CanRunFixture()) return false;
    return Quartermaster::Decode({Record.GetData(),static_cast<std::size_t>(Record.Num())},Live)==
        Quartermaster::Result::Applied;
}
