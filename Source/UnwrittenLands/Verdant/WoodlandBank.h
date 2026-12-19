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
    int32 Offset=0,Nodes=0;
    Reader Plan;
    uint64 Ticket=0;

    static TSharedPtr<FWoodlandBank> Claim(AIsland& Island)
    {
        return MoveTemp(Island.BankDraft);
    }

    bool Current(const AIsland& Island,const Terra::Valley::World& W) const
    {
        return Id.IsValid() && Island.WorldId==Id && Field.Pin().Get()==&W &&
            Island.ReadyValley()==&W && Nodes==Island.CreekNodes.Num() && Ticket!=0 &&
            Offset==66049 && Nodes>0 && Island.CreekPitch==25. && IsValid(Island.Surface.Get());
    }

    // Build only for a live, fully loaded wetland pass. Read the same UV1
    // used by the terrain and never hold a section pointer across frames.
    bool IndexMore(const AIsland& Island)
    {
        const auto* Section=Island.Surface->GetProcMeshSection(0);
        if (!Section || Section->ProcVertexBuffer.Num()<Offset+Nodes) return false;
        if (!Masks.Num()) Masks.Reserve(Nodes);
        const int32 End=FMath::Min(Nodes,Masks.Num()+128);
        for (int32 I=Masks.Num();I<End;++I)
        {
            const auto& V=Section->ProcVertexBuffer[Offset+I];
            const FIntPoint Key(FMath::RoundToInt(V.Position.X/Island.CreekPitch),
                                FMath::RoundToInt(V.Position.Y/Island.CreekPitch));
            if (!Island.CreekNodes.Contains(Key) ||
                FMath::Abs(V.Position.X-Key.X*Island.CreekPitch)>.001 ||
                FMath::Abs(V.Position.Y-Key.Y*Island.CreekPitch)>.001) return false;
            Masks.Add(Key,V.UV1);
        }
        return Masks.Num()==End;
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
