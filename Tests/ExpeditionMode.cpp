#include "../Source/UnwrittenLands/ExpeditionMode.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Unwritten::Expedition;
    for (int bits=0;bits<128;++bits)
    {
        const bool windward=bits&1, authority=bits&2, host=bits&4;
        const bool regular=bits&8, fixture=bits&16, request=bits&32, off=bits&64;
        const bool enabled=WildlifeHost(windward,authority,host,regular,fixture,request,off);
        if (!windward || !authority || !host || off) assert(!enabled);
        else if (fixture || !regular) assert(enabled==request);
        else assert(enabled);
    }
    for (int version=-1;version<=6;++version) assert(!HasHabitat(version));
    assert(HasHabitat(7) && !HasHabitat(8));
    std::puts("PASS 128 host, client, map, normal, trial and rollback combinations plus recipe boundary");
}
