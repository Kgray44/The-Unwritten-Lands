#include "../../Source/UnwrittenLands/UI/ViewBlur.h"
#include <cstdio>

int main()
{
    using namespace WayfinderBlur;
    int Cases=0;
    for (int Saved=-1;Saved<=100;++Saved)
        for (int Reduced=0;Reduced<=1;++Reduced)
            for (int Trial=0;Trial<=1;++Trial)
            {
                const int Ordinary=(Reduced || Saved==-1) ? 0 : Saved;
                auto Check=[&](View V,int Expected)
                {
                    ++Cases;
                    return Resolve(V,Saved,Reduced!=0,Trial!=0)==Expected;
                };
                if (!Check(View::Walk,Trial ? Ordinary : Saved) ||
                    !Check(View::Workshop,Trial ? Ordinary : -1) ||
                    !Check(View::Other,-1) || !Check(View::OpticalPawn,Saved)) return 1;
            }
    std::printf("PASS %d blur policy cases\n",Cases);
}
