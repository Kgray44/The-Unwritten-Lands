#pragma once

#include "CoastField.h"
#include <array>

namespace Coast
{
// Vertex indices refer to the original terrain, before ocean subdivision.
// For each edge A -> B draw A + (B-A)*Fraction. Only the final point may
// be clipped, so the mouth meets mean sea level on the actual triangle.
struct CreekPoint
{
    int Index;
    double Fraction;
    double DistanceM;
};

struct CreekRoute
{
    static constexpr int Capacity=64;
    static constexpr int Sources=8;
    static constexpr int DrainageSources=40;
    int Count=0;
    std::array<CreekPoint,Capacity> Points{};
};

// A submerged hollow is not necessarily a mouth. Require an uninterrupted
// wet row into the eastern ocean. This deliberately rejects winding inlets.
template<class HeightCm>
inline bool CreekOutlet(int mouth, const HeightCm& height)
{
    for (int i=mouth%257+1; i<257; ++i)
    {
        const double z=height(++mouth);
        if (!std::isfinite(z) || z>=0.) return false;
    }
    return true;
}

// HeightCm reads local Z from the existing 257 x 257 mesh. At most
// 40*(1+63*12+256) lookups, no allocation or writes.
template<class HeightCm>
inline CreekRoute TraceCreek(const Field& field, int version, bool enabled, const HeightCm& height)
{
    if (!enabled || !HasCoves(version) || !(field.Radius>=256. && field.Radius<=1024.)) return {};
    constexpr int width=257;
    const double step=field.Radius/128.;
    const int sources=version>=5 ? CreekRoute::DrainageSources : CreekRoute::Sources;
    for (int attempt=0; attempt<sources; ++attempt)
    {
        // Start on the upper cove shoulder. Then probe both banks, with
        // offsets keyed to the world and independent of any random stream.
        // If the high shoulders drain into sinks or cliffs, look for
        // shorter tributary valleys closer to the open cove.
        const bool lower=attempt>=CreekRoute::Sources;
        const int x=attempt==0 ? -20 : (lower ? -9 : -38)+int((lower ? 29. : 55.)*Unit(field.Seed,attempt,0,163));
        const int y=attempt==0 ? -12 : (attempt%2 ? 1 : -1)*(9+int((lower ? 16. : 34.)*Unit(field.Seed,attempt,1,163)));
        int at=(128+y)*width+128+x;
        double z=height(at);
        if (!std::isfinite(z) || z<(lower ? 400. : 800.)) continue;
        CreekRoute route;
        route.Points[route.Count++]={at,1.,0.};
        double distance=0.;
        while (route.Count<CreekRoute::Capacity)
        {
            // Island.cpp splits the quad between (i+1,j) and (i,j+1).
            // The first six directions follow the mesh edges.
            // Keep the first equal grade for deterministic ties.
            int next=at;
            double best=0., nextZ=z, length=0.;
            for (int edge : {-1,1,-width,width,1-width,width-1,width+1,-width-1})
            {
                const bool crosses=std::abs(edge)==width+1;
                if (crosses && version<5) continue;
                const double h=height(at+edge);
                if (!std::isfinite(h)) return {};
                if (crosses)
                {
                    // The other diagonal crosses a real triangle edge.
                    // Both halves must descend. Keep the coastal clip
                    // on a single mesh edge for the exact tidal join.
                    const int side=edge>0 ? 1 : -1;
                    const double mid=.5*(height(at+side)+height(at+side*width));
                    if (!(h>0. && h<mid && mid<z)) continue;
                }
                const double run=std::abs(edge)==width-1 || crosses ? step*std::sqrt(2.) : step;
                const double grade=(z-h)/100./run;
                if (grade>best)
                {
                    best=grade;
                    next=at+edge;
                    nextZ=h;
                    length=run;
                }
            }
            // Never climb out of sinks, force a waterfall, or leave FloorAt's domain.
            if (best<=0. || best>.47 || next%width<8 || next%width>=248 ||
                next/width<8 || next/width>=248) break;
            const double fraction=nextZ<=0. ? z/(z-nextZ) : 1.;
            distance+=fraction*length;
            route.Points[route.Count++]={next,fraction,distance};
            if (nextZ<=0.)
            {
                if (distance>=24. && CreekOutlet(next,height)) return route;
                break;
            }
            at=next;
            z=nextZ;
        }
    }
    return {};
}
}
