// Numeric comparison of two separate worlds, before Core water carving.
// Stdout supplies the sole data block of Tools/Verdant/Terra/Valley.html.
#include "Survey.h"
#include "../../../Source/UnwrittenLands/Verdant/Terra/Valley.h"
#include <cstdio>

int main()
{
    using namespace Terra::Valley;
    for (unsigned seed:{1166u,31u,109u})
    {
        const TerraTest::Survey control(seed);
        const auto world=Generate(control.Field);
        if (!world.Valid()) return 1;
        std::printf("{\"v7\":\"%08x\",\"v8\":\"%08x\",\"data\":[",control.Digest,world.Digest);
        for (int k=0;k<Count;++k)
        {
            const auto& n=world.Nodes[k];
            std::printf("%s%d,%d,%d,%d,%d,%d",k?",":"",int(std::round(control.Grid[k])),
                n.Cm,n.AreaM2,int(n.Substrate),int(std::round(n.SedimentM*1000.)),n.Receiver);
        }
        std::printf("],\"course\":[");
        for (int i=0;i<world.Course.Count;++i)
            std::printf("%s%d",i?",":"",world.Course.Points[i].Index);
        std::puts("]}");
    }
}
