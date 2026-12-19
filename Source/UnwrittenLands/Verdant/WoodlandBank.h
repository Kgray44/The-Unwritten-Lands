#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Horizon.h"
#include "Biosphere/BankRead.h"
#include "WoodlandDisplay.h"

// Temporary copy of the two missing bed channels. The water system remains
// authoritative. A job can only claim its own matching island's draft once.
struct FWoodlandBank
{
    using Reader=Verdant::Biosphere::Woodland::FreshBank::Reader;
    using Node=Verdant::Biosphere::Woodland::FreshBank::Node;
    FGuid Id;
    TWeakPtr<const Terra::Valley::World> Field;
    TMap<FIntPoint,FVector2D> Masks;
    Reader Plan;
    uint64 Ticket=0;

    static TSharedPtr<FWoodlandBank> Claim(AIsland& Island)
    {
        return MoveTemp(Island.BankDraft);
    }

    bool Current(const AIsland& Island,const Terra::Valley::World& W) const
    {
        return Id.IsValid() && Island.WorldId==Id && Field.Pin().Get()==&W &&
            Island.ReadyValley()==&W && Masks.Num()==Island.CreekNodes.Num() && Ticket!=0;
    }

    std::optional<Node> Read(const AIsland& Island,int I,int J) const
    {
        const FIntPoint Key(I,J);
        const auto* V=Island.CreekNodes.Find(Key);
        const auto* M=Masks.Find(Key);
        if (!M && !V) return Node{};
        if (!M || !V) return {};
        return Verdant::Biosphere::Woodland::FreshBank::Packed(
            V->W,V->X,M->X,M->Y,Island.MouthDepth.Contains(Key));
    }
};
#endif
