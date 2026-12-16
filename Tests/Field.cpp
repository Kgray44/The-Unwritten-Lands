#include "../Source/UnwrittenLands/CoastField.h"
#include <cassert>
#include <cstdio>
#include <set>

int main()
{
    std::set<unsigned> unique;
    for (auto seed : {31u, 781u, 4294967295u, 31u})
    {
        Coast::Field f{seed, 512., 84.};
        unsigned hash = 0;
        int wet=0, dry=0;
        for (int x=-512; x<=512; x+=4)
        for (int y=-512; y<=512; y+=4)
        {
            double z=f.Height(x,y);
            assert(std::isfinite(z) && z==f.Height(x,y));
            if (std::abs(x)==512 || std::abs(y)==512) assert(z==-24.);
            if (x*x+y*y<=100) assert(z>8.);
            hash=Coast::Scramble(hash ^ unsigned(std::lround(100*z)));
            z > 0 ? ++dry : ++wet;
        }
        assert(dry>5000 && wet>5000);
        std::printf("samples=%d dry=%d wet=%d digest=%08x\n",dry+wet,dry,wet,hash);
        unique.insert(hash);
    }
    assert(unique.size()==3);
}
