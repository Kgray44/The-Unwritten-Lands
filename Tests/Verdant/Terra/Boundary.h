#pragma once
#include "Survey.h"
#include "../../../Source/UnwrittenLands/CoastDischarge.h"
#include "../../../Source/UnwrittenLands/Verdant/Terra/Regions.h"

namespace TerraTest
{
// Fixture only. Trace the same route, joined channel and dry lattice.
// No velocity fit, channel obstacles, open sea extension or tidal stage.
// Coarse shoreline distance is a chamfer proxy to connected ocean cells.
struct Landscape : Survey
{
    Coast::Catchment Basin;
    std::vector<double> Sea;
    explicit Landscape(Coast::U32 seed):Survey(seed),Sea(257*257,1.e6)
    {
        const auto z=[&](int k){return Grid[k];};
        Basin.Gather(Coast::TraceCreek(Field,7,true,z),z);
        River.FocusRapids();
        std::vector<int> stack{0};
        Sea[0]=0.;
        for (size_t p=0;p<stack.size();++p)
        {
            const int k=stack[p];
            for (int n:{k+1,k-1,k-257,k+257})
            {
                if (n<0 || n>=257*257 || std::abs(n%257-k%257)>1 || Grid[n]>0. || !Sea[n]) continue;
                stack.push_back(n);
                Sea[n]=0.;
            }
        }
        for (int dir:{1,-1})
        for (int j=1;j<256;++j)
        for (int i=1;i<256;++i)
        {
            const int k=128*257+128+dir*((j-128)*257+i-128);
            Sea[k]=std::min({Sea[k],Sea[k-dir]+4.,Sea[k-257*dir]+4.,
                Sea[k-256*dir]+std::sqrt(32.),Sea[k-258*dir]+std::sqrt(32.)});
        }
    }
    Terra::Key Id(int x,int y) const
    {
        // Explicit synthetic fixture GUID, not the user's world identity.
        return {{{1,2,3,Field.Seed},Field,7,Digest,1,Digest},{},x,y,Terra::RegionalVersion};
    }
    Terra::Boundary operator()(int x,int y) const
    {
        Terra::Boundary b;
        b.Valid=true;
        const auto q=Coast::RillFace(x/4.,y/4.);
        const int k=(q.Y+128)*257+q.X+128;
        b.CoastM=q.At(Sea[k],Sea[k+q.Step],Sea[k+257*q.Step]);
        double z=Ground(x,y);
        if (River.Count)
        {
            b.ChannelM=ToCourse(x,y);
            // Integer metre samples coincide with 25 cm creek vertices.
            if (*b.ChannelM<Coast::Rill::Margin)
                z=River.Vertex(Field,x,y,z).Bed;
        }
        b.FloorM=z;
        // Unknown water distance stays missing outside the connected sea.
        if (*b.CoastM==0.) b.WaterM=0.;
        // Simulated authored support, scenic line and reserved T1 patch.
        b.Cleared=!(x>=-32 && x<=-17 && y>=42 && y<=55) &&
            !(x>=46 && x<=66 && y>=-94 && y<=-78) &&
            !(x>=-4 && std::abs(y)<14);
        return b;
    }
};
}
