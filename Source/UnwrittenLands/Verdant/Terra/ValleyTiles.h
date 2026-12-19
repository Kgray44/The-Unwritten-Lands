#pragma once
#include "Valley.h"

namespace Terra::Valley
{
// Half-open ownership in signed island metres. The terminal +512 border
// has no placement owner, but is included in the last mesh on each axis.
constexpr int Span=48,Limit=(Half+Span-1)/Span;
inline std::optional<int> Owner(double metre)
{
    if (!(metre>=-Half && metre<Half)) return {};
    return int(std::floor(metre/Span));
}

struct PatchKey
{
    Coast::U32 Seed,Digest,Producer;
    int Version,X,Y,SpacingM;
    bool operator==(const PatchKey&) const=default;
};
struct Vertex
{
    int Xcm,Ycm;
    double Zcm;
    Site Fields;
    bool operator==(const Vertex&) const=default;
};
struct Patch
{
    PatchKey Key{};
    std::vector<Vertex> Vertices;
    std::vector<int> Faces;
    size_t Bytes() const {return Vertices.capacity()*sizeof(Vertex)+Faces.capacity()*sizeof(int);}
    bool Valid() const {return !Faces.empty();}
};

// Native section buffers before Core applies the channel or any authored
// overlays. Keep this world immutable and scope caches to its world GUID.
// Refinement preserves the exact base planes, including across mixed LOD.
// Fields.Normal is the canonical face sample, not a smoothed render normal.
inline Patch Section(const World& world,PatchKey key)
{
    if (!world.Valid() || key.Producer!=world.Producer || key.Version!=Recipe ||
        key.Seed!=world.Field.Seed || key.Digest!=world.Digest ||
        key.X< -Limit || key.X>=Limit || key.Y< -Limit || key.Y>=Limit ||
        (key.SpacingM!=1 && key.SpacingM!=Step)) return {};
    const int x0=std::max(-Half,key.X*Span),x1=std::min(Half,(key.X+1)*Span);
    const int y0=std::max(-Half,key.Y*Span),y1=std::min(Half,(key.Y+1)*Span);
    const int step=key.SpacingM;
    Patch m;
    m.Key=key;
    const int capacity=step==1?(Span+1)*(Span+1):400;
    m.Vertices.reserve(capacity); m.Faces.reserve(6*capacity);
    std::array<int,(Span+1)*(Span+1)> ids{};
    const auto point=[&](int x,int y)
    {
        int& id=ids[x-x0+(Span+1)*(y-y0)];
        if (!id)
        {
            const auto p=world.At(x,y);
            // Centimetre parent heights at quarters of a 4 m edge.
            m.Vertices.push_back({x*100,y*100,.25*std::round(400.*p->ElevationM),*p});
            id=int(m.Vertices.size());
        }
        return id-1;
    };
    const auto triangle=[&](int a,int b,int c)
    {
        m.Faces.insert(m.Faces.end(),{a,b,c});
    };
    for (int y=y0;y<y1;y+=step)
    for (int x=x0;x<x1;x+=step)
    {
        // Treat each half independently. Even a corner cell with two
        // refined edges cannot bridge the parent collision diagonal.
        auto half=[&](int i,int j,int d)
        {
            const int a=point(i,j),b=point(i,j+d),c=point(i+d,j);
            const bool vertical=i==x0 || i==x1;
            const bool horizontal=j==y0 || j==y1;
            if (step==1 || (!vertical && !horizontal))
            {
                triangle(a,b,c);
                return;
            }
            const int sign=d>0?1:-1;
            const int middle=point(i+sign,j+sign);
            if (vertical)
                for (int k=0;k<step;++k)
                    triangle(point(i,j+k*sign),point(i,j+(k+1)*sign),middle);
            else triangle(a,b,middle);
            triangle(b,c,middle);
            if (horizontal)
                for (int k=0;k<step;++k)
                    triangle(point(i+(k+1)*sign,j),point(i+k*sign,j),middle);
            else triangle(c,a,middle);
        };
        half(x,y,step);
        half(x+step,y+step,-step);
    }
    return m;
}
}
