// Offline only. Compare signed UV3.y to Terra's two underlying depths.
// Emit Aretes then Cuesta as float32 triplets on the original coarse split.
#include <Verdant/Terra/Cuesta.h>
#include "../../../Source/UnwrittenLands/Verdant/Aesthetica/Watershed.h"
#include <cstdio>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

namespace V=Terra::Valley;

static bool Survey(const V::World& world,unsigned producer,unsigned digest)
{
    if (!world.Valid() || world.Producer!=producer || world.Digest!=digest) return false;
    for (int k=0;k<V::Count;++k)
    {
        const auto site=world.MaterialAt(V::X(k),V::Y(k));
        if (!site || !std::isfinite(site->TalusM) || !std::isfinite(site->SedimentM) ||
            site->TalusM<0. || site->SedimentM<0.) return false;
        const float point[]={Verdant::Aesthetica::Watershed(*site).Deposit,
                             float(site->TalusM),float(site->SedimentM)};
        if (std::fwrite(point,sizeof(point),1,stdout)!=1) return false;
    }
    return true;
}

int main()
{
#ifdef _WIN32
    if (_setmode(_fileno(stdout),_O_BINARY)==-1) return 1;
#endif
    if (!Survey(V::Aretes::Generate({204,512.,84.}),0x54530116u,0xcdc194a5u)) return 2;
    if (!Survey(V::Cuesta::Generate({204,512.,84.}),0x54530119u,0x974c7610u)) return 3;
    return std::fflush(stdout)==0 ? 0 : 4;
}
