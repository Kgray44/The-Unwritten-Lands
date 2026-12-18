// Independent CPU replay of the paired survey's creek thresholds.
// Creek.cpp exposes ChannelPath only through the fitted mouth. Tidal
// extension vertices are omitted and its last height fixes affect Z < .69.
#include "../../../Source/UnwrittenLands/CoastRill.h"
#include "../../../Source/UnwrittenLands/Performance/Perception/WindwardIdentity.h"
#include <vector>
#include <cstdio>

int main()
{
    const Coast::Field Field{1166,512.,84.};
    for (int Version:{5,7})
    {
        std::vector<double> Grid(257*257);
        Coast::U32 Digest=Coast::Scramble(Field.Seed^Coast::U32(Version));
        for (int K=0;K<257*257;++K)
        {
            const double X=(K%257-128)*4., Y=(K/257-128)*4.;
            Grid[K]=100.*Coast::TerrainHeight(Field,Version,X,Y);
            Digest=Coast::Scramble(Digest^Coast::U32(std::lround(Grid[K])));
        }
        Unwritten::Perception::FWindwardIdentity Identity;
        if (!Identity.Observe(Version,1166,512.,84.,Digest)) return 1;
        const auto Z=[&](int K){return Grid.at(K);};
        const auto Drainage=Coast::TraceCreek(Field,Version,true,Z);
        Coast::Rill Course;
        Course.Build(Field,Drainage,Z,true,true,Coast::HasJoinedBed(Version));
        unsigned Midpoints{};
        for (int I=1; I<Course.Count; ++I)
            if (Course.Path[I].Z*100.>=130.) ++Midpoints;
        std::printf("recipe %d nodes %d midpoints %u\n",Version,Course.Count,Midpoints);
        if (Course.Count!=151 || Midpoints!=132) return 2;
    }
}
