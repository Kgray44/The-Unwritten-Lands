#include "../../Source/UnwrittenLands/Landscape/Riffle.h"
#include "../../Source/UnwrittenLands/CoastRill.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>

int main(int argc,char** argv)
{
    using namespace Mosaic;
    const Station a{0,0,5.,4.67},b{4.,0.,3.,2.44},c{7.,3.,2.98,2.6};
    const auto run=Profile(a,b,c);
    assert(run.Valid && run.Cascade==1. && run.Pool==1. && run.Bend>.6);
    assert(BankSpecies(run,1,.31,Herb::Fern)==Herb::Reed);
    assert(BankSpecies(run,-1,.31,Herb::Fern)==Herb::Shale);
    assert(!Profile(b,a,c).Valid && !Profile(a,a,c).Valid);
    assert(!Profile(a,{4.,0.,3.,NAN},c).Valid && !Profile(a,{4.,0.,3.,3.},c).Valid);
    int surveyed=0;
    for (unsigned k=0;k<(argc==2?1u:8u);++k)
    {
        const Coast::Field field{argc==2 ? unsigned(std::strtoul(argv[1],nullptr,10)) : 31u+97u*k,512.,84.};
        std::vector<double> grid(257*257);
        for (int i=0;i<257*257;++i)
            grid[i]=Coast::TerrainHeight(field,7,(i%257-128)*4.,(i/257-128)*4.)*100.;
        auto height=[&](int i){return grid[i];};
        Coast::Rill channel;
        channel.Build(field,Coast::TraceCreek(field,7,true,height),height,true,true,true);
        auto station=[&](int i)
        {
            const auto p=channel.Path[i];
            const auto bed=channel.Vertex(field,p.X,p.Y,Coast::TerrainHeight(field,7,p.X,p.Y));
            return Station{p.X,p.Y,p.Z,bed.Bed};
        };
        Reach best;
        int eligible=0;
        for (int i=3;i+3<channel.Count;++i)
        {
            const auto r=Profile(station(i-3),station(i),station(i+3));
            if (!r.Valid) continue;
            ++eligible;
            if (r.Score>best.Score) best=r;
            assert(r.Score<=1. && r.Score>=0. && r.Cascade<=1. && r.Pool<=1.);
        }
        if (eligible) ++surveyed;
        std::printf("stations=%d viable=%d best_drop_m=%.3f nominal_cut_m=%.3f grade=%.3f score=%.3f\n",
                    channel.Count,eligible,best.Drop,best.Cut,best.Grade,best.Score);
    }
    assert(surveyed>0);
}
