// Portable overview of pre-carve landforms. No runtime or save selection.
#include "../../Source/UnwrittenLands/Verdant/Terra/Uplands.h"
#include <cstdio>

int main()
{
    namespace V=Terra::Valley;
    enum Series { Windward, Cove, Uplands };
    struct Test{unsigned Seed; Series Kind; unsigned Expected;};
    const Test tests[]={{1166,Windward,0x84a44bd3u},{1166,Cove,0x13780f7cu},{31,Cove,0xd18624afu},
                        {109,Cove,0x0aeba0a3u},{205,Uplands,0x1d843395u},{207,Uplands,0xbf9257bau},{222,Uplands,0x88e632a1u}};
    for (const auto& t:tests)
    {
        const Coast::Field field{t.Seed,512.,84.};
        const V::World world=t.Kind==Windward?V::World{}:t.Kind==Cove?V::GenerateCove(field):V::Uplands::Generate(field);
        if (t.Kind!=Windward && (!world.Valid() || world.Digest!=t.Expected)) return 1;
        std::vector<int> cm(V::Count);
        auto digest=Coast::Scramble(field.Seed^(t.Kind==Windward?7u:8u));
        for (int k=0;k<V::Count;++k)
        {
            cm[k]=t.Kind==Windward?int(std::floor(Coast::TerrainHeight(field,7,V::X(k),V::Y(k))*100.+.5)):world.Nodes[k].Cm;
            digest=Coast::Scramble(digest^Coast::U32(cm[k]));
        }
        if (digest!=t.Expected) return 2;
        std::printf("%08x",digest);
        for (int h:cm) std::printf(" %d",h);
        std::puts("");
    }
}
