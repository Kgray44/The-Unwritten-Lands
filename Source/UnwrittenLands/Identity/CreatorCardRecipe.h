#pragma once

#include "CreatorCardIds.h"
#include "ExplorerIdentity.h"
#include "Misc/Crc.h"

namespace Identity::Cards
{
// Bump the capture version when projection, lighting or neutral pose changes.
// CheckCreatorCards.py pins the reviewed input meshes, textures and shaders.
inline constexpr TCHAR Revision[]=TEXT("A_e0827b77615fe0a6");
inline constexpr TCHAR Directory[]=TEXT("/Game/UnwrittenLands/Characters/Portrait/Identity/Cards/");

struct FRecipe
{
    ESlot Slot;
    int Item;
    FLook Look;

    FRecipe(ESlot InSlot,int InItem):Slot(InSlot),Item(InItem)
    {
        if (Slot==Count) Look=FLook::Preset(Item);
        else Look.Id[Slot]=uint8(Item);
    }

    FString Package() const
    {
        // Include actual material inputs as well as the stable packed IDs.
        uint32 Colour=0;
        for (ESlot Field:{Skin,Eyes,Hair,Cut,Face,Brows,Hat,Footwear,Coat})
        {
            const auto& Option=Options(Field)[Look.Id[Field]];
            const float Inputs[]={Option.Tint.R,Option.Tint.G,Option.Tint.B,Option.Tint.A,Option.Fit,Option.Density};
            Colour=FCrc::MemCrc32(Inputs,sizeof(Inputs),Colour);
        }
        return FString::Printf(TEXT("%sT_Fit_%s_%03d_%08X_%08X"),
            Directory,Revision,Key(Slot,Item),Look.Pack(),Colour);
    }
};
}
