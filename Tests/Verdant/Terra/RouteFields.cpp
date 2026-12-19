#include "Verdant/Terra/SpursStudy.h"
#include <cassert>
#include <chrono>
#include <cstdio>

namespace Valley=Terra::Valley;
using Timer=std::chrono::steady_clock;
int main()
{
    const Coast::Field field{204,512.,84.};
    const auto base=Valley::Drumlins::Generate(field);
    const auto w=Valley::Spurs::Generate(field);
    assert(w.Digest==Valley::Spurs::Signature && base.Digest==0x845b1ddbu);
    auto a=w,b=w;
    Terra::Erosion::Grid grid(Valley::Count);
    for(int k=0;k<Valley::Count;++k)
    {
        auto& g=grid[k];
        const auto& n=w.Nodes[k];
        assert(n.ChannelM==base.Nodes[k].ChannelM);
        g.Shape={0.,n.Hardness,n.Geology};
        g.Mobile=n.SedimentM;g.Talus=n.TalusM;g.Scour=n.ScourM;
        a.Nodes[k].ChannelM=b.Nodes[k].ChannelM=-1.f;
    }
    double full[7]{},cached[7]{};
    for(int i=0;i<7;++i)
    {
        for(bool reuse:{bool(i&1),!bool(i&1)})
        {
            const auto start=Timer::now();
            if(reuse) Valley::Detail::FieldsForRoute(b,grid,[&](int k){return base.Nodes[k].ChannelM;});
            else Valley::Detail::Fields(a,grid);
            (reuse?cached:full)[i]=std::chrono::duration<double,std::milli>(Timer::now()-start).count();
        }
        assert(a.Nodes==b.Nodes);
    }
    std::sort(full,full+7);std::sort(cached,cached+7);
    std::printf("digest %08x common fields=%d complete p50/max %.3f/%.3f reused %.3f/%.3f ms\n",
        w.Digest,Valley::Count,full[3],full[6],cached[3],cached[6]);
}
