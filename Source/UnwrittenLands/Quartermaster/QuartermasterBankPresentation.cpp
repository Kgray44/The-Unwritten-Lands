#include "QuartermasterBankPresentation.h"
#include "QuartermasterDeliveryComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

UQuartermasterBankPresentation::UQuartermasterBankPresentation()
{
    PrimaryComponentTick.bCanEverTick=false;
    SetIsReplicatedByDefault(false);
}

namespace
{
bool OwnedComponent(const USceneComponent* C,const AActor* Owner)
{
    return IsValid(C)&&C->GetOwner()==Owner&&C->IsRegistered();
}
bool Within(const USceneComponent* Hit,const USceneComponent* Root)
{
    return IsValid(Hit)&&IsValid(Root)&&(Hit==Root||Hit->IsAttachedTo(Root));
}
bool SafeAttach(const USceneComponent* Child,const USceneComponent* Parent)
{
    return IsValid(Child)&&IsValid(Parent)&&Child!=Parent&&!Parent->IsAttachedTo(Child);
}
bool MoveVisual(USceneComponent* Child,USceneComponent* Anchor)
{
    if (Child->GetAttachParent()==Anchor) return true;
    return Child->AttachToComponent(Anchor,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
}
}

bool UQuartermasterBankPresentation::Synchronize(const UQuartermasterDeliveryComponent& Delivery,
    const FQuartermasterBankBindings& B, APawn& Player, USceneComponent& Hands, USceneComponent& Belt)
{
    const auto* World=GetWorld();
    const auto* Owner=GetOwner();
    if (!IsInGameThread()||!World||!World->IsGameWorld()||World->GetNetMode()!=NM_Standalone||
        !IsValid(Owner)||!Owner->HasAuthority()||Delivery.GetOwner()!=Owner||
        !IsValid(&Player)||Player.GetWorld()!=World||!Player.IsLocallyControlled()||
        !OwnedComponent(&Hands,&Player)||!OwnedComponent(&Belt,&Player)||&Hands==&Belt||
        !Quartermaster::Valid(Delivery.Snapshot()))return false;

    const USceneComponent* All[]={B.Pad,B.Cradle,B.WallBay,B.Drawer,B.CrateVisual,B.LidVisual,
        B.BoardAndPegsVisual,B.SpareVisual,B.CrateSpareAnchor,B.DrawerSpareAnchor,
        B.RailVisual,B.RailLineAnchor,B.LineVisual};
    for (std::size_t I=0;I<UE_ARRAY_COUNT(All);++I) {
        if (!OwnedComponent(All[I],Owner)) return false;
        for(std::size_t J=0;J<I;++J)if(All[I]==All[J])return false;
    }
    // Required hierarchy is authored, so moving a crate carries its visible
    // lid, contents, and internal anchor without extra materialization.
    if(!Within(B.LidVisual,B.CrateVisual)||!Within(B.BoardAndPegsVisual,B.CrateVisual)||
        !Within(B.CrateSpareAnchor,B.CrateVisual)||!Within(B.DrawerSpareAnchor,B.Drawer)||
        !Within(B.RailLineAnchor,B.RailVisual)||!Within(B.RailVisual,B.WallBay))return false;

    const auto V=Delivery.Visual();
    using Quartermaster::Support;
    USceneComponent* CrateAnchor=V.Crate==Support::Pad?B.Pad:V.Crate==Support::Hands?&Hands:B.Cradle;
    USceneComponent* LineAnchor=V.Line==Support::Belt?&Belt:B.RailLineAnchor;
    USceneComponent* SpareAnchor=V.Spare==Support::Crate?B.CrateSpareAnchor:B.DrawerSpareAnchor;
    if(!SafeAttach(B.CrateVisual,CrateAnchor)||!SafeAttach(B.LineVisual,LineAnchor)||
        !SafeAttach(B.SpareVisual,SpareAnchor))return false;

    // This is only presentation. A failed attachment does not roll back or
    // clone physical custody. Re-project from the same committed receipt.
    if(!MoveVisual(B.CrateVisual,CrateAnchor)||!MoveVisual(B.LineVisual,LineAnchor)||
        !MoveVisual(B.SpareVisual,SpareAnchor))return false;
    B.LidVisual->SetVisibility(V.Sealed,true);
    B.BoardAndPegsVisual->SetVisibility(Delivery.Snapshot().Inputs,true);
    B.RailVisual->SetVisibility(V.RailInstalled,true);
    B.SpareVisual->SetVisibility(true,true);
    B.LineVisual->SetVisibility(true,true);
    return true;
}

Quartermaster::DeliveryTarget UQuartermasterBankPresentation::FocusTarget(
    const UQuartermasterDeliveryComponent& Delivery,const FQuartermasterBankBindings& B,const USceneComponent* Hit)const
{
    using Quartermaster::DeliveryTarget;
    if(!IsInGameThread()||!IsValid(Hit)||Hit->GetOwner()!=GetOwner()||Delivery.GetOwner()!=GetOwner()||!Quartermaster::Valid(Delivery.Snapshot()))return DeliveryTarget::None;
    if(Within(Hit,B.CrateVisual))return DeliveryTarget::Crate;
    if(Delivery.Snapshot().Rail&&Within(Hit,B.RailVisual))return DeliveryTarget::Rail;
    if(Within(Hit,B.Drawer))return DeliveryTarget::Drawer;
    if(Within(Hit,B.WallBay))return DeliveryTarget::WallBay;
    if(Within(Hit,B.Cradle))return DeliveryTarget::Cradle;
    return DeliveryTarget::None;
}
