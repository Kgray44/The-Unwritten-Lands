#pragma once
#include "../../../Source/UnwrittenLands/CoastRill.h"
#include <vector>
#include <cassert>

namespace TerraTest
{
// Reuse the dry collision lattice, creek route, v5 drainage and v7 joined
// bed. Never substitute uncarved ground for the live Confluence adapter.
struct Survey
{
    Coast::Field Field;
    std::vector<double> Grid;
    Coast::Rill River;
    Coast::U32 Digest;

    explicit Survey(Coast::U32 seed,double radius=512.,double relief=84.)
        : Field{seed,radius,relief},Grid(257*257),Digest(Coast::Scramble(seed^7u))
    {
        for (int k=0;k<257*257;++k)
        {
            Grid[k]=100.*Coast::TerrainHeight(Field,7,(k%257-128)*radius/128.,(k/257-128)*radius/128.);
            Digest=Coast::Scramble(Digest^Coast::U32(std::lround(Grid[k])));
        }
        auto cm=[&](int k){ return Grid.at(k); };
        River.Build(Field,Coast::TraceCreek(Field,7,true,cm),cm,true,true,Coast::HasJoinedBed(7));
    }
    double Ground(double x,double y) const
    {
        auto t=Coast::RillFace(x*128./Field.Radius,y*128./Field.Radius);
        int k=(t.Y+128)*257+t.X+128;
        return .01*t.At(Grid.at(k),Grid.at(k+t.Step),Grid.at(k+257*t.Step));
    }
    double ToCourse(double x,double y) const
    {
        double best=1.e9;
        for (int k=1;k<River.Count;++k)
        {
            const auto& a=River.Path[k-1];
            const auto& b=River.Path[k];
            const double u=b.X-a.X,v=b.Y-a.Y;
            const double t=std::clamp(((x-a.X)*u+(y-a.Y)*v)/(u*u+v*v),0.,1.);
            const double dx=x-a.X-t*u,dy=y-a.Y-t*v;
            best=std::min(best,dx*dx+dy*dy);
        }
        return std::sqrt(best);
    }
};
}
