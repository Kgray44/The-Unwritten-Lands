#pragma once
#include "Tile.h"

namespace Terra
{
// Indices into the fine sample array in Unreal winding order. Far tiles
// use two-metre interiors and retain every one-metre perimeter edge.
// No skirt or crack-hiding displacement. The coarse level is visual only.
template<class Triangle>
inline void Triangles(bool coarse,const Triangle& emit)
{
    const int step=coarse?2:1;
    for (int y=0;y<Extent;y+=step)
    for (int x=0;x<Extent;x+=step)
    {
        const int a=y*Side+x,b=a+step,c=a+step*Side,d=c+step;
        if (!coarse || (x && y && x+step<Extent && y+step<Extent))
        {
            emit(a,c,b); emit(b,c,d);
            continue;
        }
        const int middle=a+Side+1;
        auto edge=[&](int i,int j,bool split)
        {
            if (split)
            {
                emit(i,(i+j)/2,middle);
                emit((i+j)/2,j,middle);
            }
            else emit(i,j,middle);
        };
        edge(a,c,x==0); edge(c,d,y+step==Extent);
        edge(d,b,x+step==Extent); edge(b,a,y==0);
    }
}

// Headerless little-endian .r16 as expected by the native editor. Keep
// the tile key and digest in the caller's bake manifest. A mismatch
// falls back, never clipped, padded or partially published.
constexpr size_t RasterBytes=2*Side*Side;
struct Raster
{
    std::vector<unsigned char> Bytes;
    Coast::U32 Hash=0;
};
inline Coast::U32 RasterHash(const Key& id,const std::vector<unsigned char>& bytes)
{
    auto h=id.Hash();
    for (auto b:bytes) h=Coast::Scramble(h^b);
    return h;
}
inline Raster Pack(const Tile& tile)
{
    if (!tile.Valid()) return {};
    Raster r;
    r.Bytes.reserve(RasterBytes);
    for (const auto& v:tile.Sites)
    {
        const auto code=Encode(v.ElevationM);
        if (!code) return {};
        r.Bytes.push_back(static_cast<unsigned char>(*code&255));
        r.Bytes.push_back(static_cast<unsigned char>(*code>>8));
    }
    r.Hash=RasterHash(tile.Id,r.Bytes);
    return r;
}

// Compact the referenced vertices at load time. Local XY in metres
// recovered from the fine-grid index. This path is for visual imports.
struct Preview
{
    struct Vertex { std::uint16_t Index,Height; };
    std::vector<Vertex> Points;
    std::vector<std::uint16_t> Indices;
    size_t Bytes() const { return Points.capacity()*sizeof(Vertex)+Indices.capacity()*sizeof(std::uint16_t); }
};
inline Preview Unpack(const Key& id,const Raster& r,bool coarse)
{
    if (r.Bytes.size()!=RasterBytes || RasterHash(id,r.Bytes)!=r.Hash) return {};
    Preview p;
    std::array<std::uint16_t,Side*Side> index{};
    p.Points.reserve(coarse?4800:Side*Side);
    p.Indices.reserve(coarse?27000:6*Extent*Extent);
    Triangles(coarse,[&](int a,int b,int c)
    {
        for (int k:{a,b,c})
        {
            if (!index[k])
            {
                const auto value=std::uint16_t(r.Bytes[2*k]+256*r.Bytes[2*k+1]);
                p.Points.push_back({std::uint16_t(k),value});
                index[k]=std::uint16_t(p.Points.size());
            }
            p.Indices.push_back(std::uint16_t(index[k]-1));
        }
    });
    return p;
}
}
