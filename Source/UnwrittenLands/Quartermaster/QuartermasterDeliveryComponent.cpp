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
    ClearOffer();
    return CanRunFixture() ? Quartermaster::Apply(Live,Command,Facts) : Quartermaster::Result::Denied;
}

Quartermaster::DeliveryOffer UQuartermasterDeliveryComponent::PaintOffer(
    const Quartermaster::DeliveryFocus& Focus, uint64 Frame)
{
    ClearOffer();
    if (CanRunFixture()) Painted=Quartermaster::PresentDelivery(Live,Focus,Frame);
    return Painted;
}

Quartermaster::Result UQuartermasterDeliveryComponent::UsePaintedOffer(
    const Quartermaster::DeliveryFocus& Focus, uint64 Frame, uint64 CommandId)
{
    const auto Offer=Painted;
    ClearOffer();
    if (!CanRunFixture()) return Quartermaster::Result::Denied;
    return Quartermaster::SubmitDelivery(Live,Offer,Focus,Frame,CommandId);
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
    ClearOffer();
    return Quartermaster::Decode({Record.GetData(),static_cast<std::size_t>(Record.Num())},Live)==
        Quartermaster::Result::Applied;
}
