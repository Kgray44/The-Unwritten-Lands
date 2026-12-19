#pragma once
#include "../../../Source/UnwrittenLands/Verdant/Biosphere/Landscape.h"
#include "../../../Source/UnwrittenLands/CoastRill.h"
#include <cassert>
#include <map>
#include <vector>

namespace B = Verdant::Biosphere;

// Real v7 heights, course, widths and triangular bed samples. Fixed fixture
// root/stone/structure masks stand in for the editor's loaded HISM arrays.
// This is NOT the Confluence clock, native collision or a network test.
struct Fixture
{
    Coast::Field Field;
    std::vector<double> Grid;
    Coast::Rill River;
    mutable std::map<std::pair<int,int>,double> Nodes;
    struct Point { double X,Y; };
    static constexpr Point Trees[]={{10,5},{12,7},{16,5.5},{17,10},{19,6.5},{22,4.8},
                                    {11,-4},{15,-5},{16,-9},{20,-7},{23,-4.5},{24,-9}};
    B::Key Deleted=0;
    bool Missing=false,HideAll=false;
    mutable int Remaining=-1;

    template<class World>
    explicit Fixture(const World& world,int):Field(world.Field),Grid(257*257)
    {
        assert(world.Valid());
        for (int k=0;k<257*257;++k) Grid[k]=world.HeightCm(k);
        River.Build(Field,world.Course,[&](int k){return Grid.at(k);},true,true,true);
    }
    explicit Fixture(unsigned seed): Field{seed,512.,84.},Grid(257*257)
    {
        for (int i=0;i<257*257;++i)
            Grid[i]=100.*Coast::TerrainHeight(Field,7,(i%257-128)*4.,(i/257-128)*4.);
        const auto cm=[&](int k){return Grid.at(k);};
        River.Build(Field,Coast::TraceCreek(Field,7,true,cm),cm,true,true,true);
    }
    double Base(double x,double y) const
    {
        const auto f=Coast::RillFace(x*.25,y*.25);
        const int i=(f.Y+128)*257+128+f.X;
        return .01*f.At(Grid.at(i),Grid.at(i+f.Step),Grid.at(i+257*f.Step));
    }
    double Ground(double x,double y) const
    {
        if (River.Count<2) return Base(x,y);
        const auto f=Coast::RillFace(x/River.Pitch,y/River.Pitch);
        auto node=[&](int i,int j){
            auto [it,added]=Nodes.try_emplace({i,j},0.);
            if (added)
            {
                const double a=i*River.Pitch,b=j*River.Pitch;
                it->second=River.Vertex(Field,a,b,Base(a,b)).Bed;
            }
            return it->second;
        };
        return f.At(node(f.X,f.Y),node(f.X+f.Step,f.Y),node(f.X,f.Y+f.Step));
    }
    // Nominal nearest fitted bank. Guard band also covers width noise.
    std::optional<B::Distances> DistancesAt(double x,double y) const
    {
        if (Missing) return {};
        double nearest=64.;
        for (int k=1;k<River.Count;++k)
        {
            const auto& a=River.Path[k-1];
            const auto& b=River.Path[k];
            const double u=b.X-a.X,v=b.Y-a.Y;
            const double t=Mosaic::Sat(((x-a.X)*u+(y-a.Y)*v)/(u*u+v*v));
            const double width=std::max(River.Width[k-1],River.Width[k]);
            nearest=std::min(nearest,std::hypot(x-a.X-t*u,y-a.Y-t*v)-width);
        }
        return B::Distances{nearest,{}};
    }
    double Cover(double x,double y,double& gap) const
    {
        gap=1000.;
        double shade=0.;
        for (const Point p:Trees)
        {
            const double d=std::hypot(x-p.X,y-p.Y);
            shade+=.56*(1.-Coast::Ramp(1.,6.6,d));
            gap=std::min(gap,d);
        }
        return Mosaic::Sat(shade);
    }
    bool OnStone(double x,double y,double pad) const
    {
        return std::hypot(x-17.,y+4.)<1.9+pad;
    }
    bool Floodplain(double,double,double z) const { return z<.45; }
    bool Covers(const B::Request& r) const { return r.Uses(Field); }
    bool Current() const { return Remaining<0 || Remaining-->0; }
    std::optional<bool> Clear(double x,double y,double pad) const
    {
        const auto d=DistancesAt(x,y);
        if (!d) return {};
        return !HideAll && d->Channel>=pad+.40 &&
            std::hypot(x+5.84,y+16.98)>=pad+4.5 && // upstream ford window
            std::hypot(x-62.145,y-1.773)>=pad+.65 && // photographed bloom
            std::hypot(x-32.,y-6.)>=pad+2.; // authored structure
    }
    std::optional<bool> Removed(B::Key id) const { return id==Deleted; }
};
