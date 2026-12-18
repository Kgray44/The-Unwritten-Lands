#include "ArrivalGrid.h"
#include <cassert>
#include <cstdio>
#include <vector>

// The late pass still needs all four rock probes in each cell, including
// the central patch. Planting must not repeat any of the early cells.
int main()
{
    int checked=0;
    for (int half=1;half<=72;++half)
    {
        const Mosaic::ArrivalGrid g{half};
        std::vector<int> flora(g.All()),rock(g.All());
        const auto index=[&](Mosaic::ArrivalGrid::Cell p)
        {
            assert(p.X>=-half && p.X<half && p.Y>=-half && p.Y<half);
            return p.X+half+(p.Y+half)*2*half;
        };
        for (int i=0;i<g.Nearby();++i)
        {
            const auto p=g.Early(i);
            assert(g.IsEarly(p));
            ++flora[index(p)];
        }
        assert(g.Nearby()<=256 && g.Turf()<=384 && g.Turf()<=g.All());
        for (int i=0;i<g.All();++i)
        {
            const auto p=g.Island(i);
            ++rock[index(p)];
            if (!g.IsEarly(p)) ++flora[index(p)];
        }
        for (int i=0;i<g.All();++i)
            assert(rock[i]==1 && flora[i]==1);
        checked+=g.All();
    }
    std::printf("72 island sizes, %d cells per pass, one colony and one rock pass per cell\n",checked);
}
