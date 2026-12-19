#if defined(IW_CHECK_CARDS)
#include "../CreatorCardIds.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace Identity;
    using namespace Identity::Cards;
    bool Seen[512]={};
    int Presets=0, Gear=0, Extra=0;
    const int Total=Visit([&](int Id,ESlot Slot,int Item)
    {
        assert(Id>=0 && Id<512 && !Seen[Id]);
        assert(Key(Slot,Item)==Id);
        Seen[Id]=true;
        if (Slot==Count) ++Presets;
        else
        {
            assert(Creator::ValidOption(Slot,Item));
            assert(!Creator::Removes(Slot,Item));
            if (Slot==Coat || Slot==Footwear || Slot==Hat || Slot==TrailPack) ++Gear;
            if ((Slot==Cut || Slot==Face) && Item>=3) ++Extra;
        }
    });
    assert(Presets==Creator::PresetCount && Gear==8 && Extra==3);
    assert(Total==30 && Total<=Limit);
    for (int Slot=-1; Slot<=Count+1; ++Slot)
    {
        for (int Item=-1; Item<256; ++Item)
        {
            const auto Id=Key(Slot,Item);
            assert(Id==-1 || (Id>=0 && Id<512 && Seen[Id]));
        }
        for (int Invalid:{std::numeric_limits<int>::min(),std::numeric_limits<int>::max()})
        {
            assert(Key(Slot,Invalid)==-1);
            assert(Key(Invalid,Slot)==-1);
        }
    }
    for (int Field:{Skin,Eyes,Hair,Mantle}) assert(Key(Field,0)==-1);
    assert(Key(TrailPack,0)==-1 && Key(Hat,0)==-1 && Key(Coat,1)==-1 && Key(Footwear,1)==-1);
    std::printf("PASS %d unique keys, %d presets, %d gear, %d sculpt, %d byte uncompressed RGBA8 level 0\n",
        Total,Presets,Gear,Extra,Total*Pixels*Pixels*4);
}
#endif
