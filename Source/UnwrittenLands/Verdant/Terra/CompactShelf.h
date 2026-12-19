#pragma once
#include "Outcrop.h"
#include <cstring>

namespace Terra::Outcrop
{
// Share the four hash samples while a row stays inside the same noise
// cell. Keep Coast::Field's division and interpolation order, including
// the sheared x coordinate of the finer chips.
class RowNoise
{
    struct Cell
    {
        int Column=-1,Row=0;
        double T=0.,A=0.,B=0.,C=0.,D=0.;
    };
    const Coast::Field& Source;
    mutable std::array<Cell,8> Cells{};
public:
    const Coast::U32 Seed;
    explicit RowNoise(const Coast::Field& field):Source(field),Seed(field.Seed) {}
    double Noise(double x,double y,double scale,Coast::U32 layer) const
    {
        if (layer<7101 || layer>7108) return Source.Noise(x,y,scale,layer);
        auto& c=Cells[layer-7101];
        x=x/scale+23.369;
        const int column=int(std::floor(x));
        if (column!=c.Column)
        {
            if (c.Column<0)
            {
                y=y/scale-8.147;
                c.Row=int(std::floor(y));
                c.T=Coast::Ramp(0.,1.,y-c.Row);
            }
            auto sample=[&](int i,int j){return Coast::Unit(Seed,i,j,layer)*2.-1.;};
            c.A=sample(column,c.Row); c.B=sample(column+1,c.Row);
            c.C=sample(column,c.Row+1); c.D=sample(column+1,c.Row+1);
            c.Column=column;
        }
        const double t=Coast::Ramp(0.,1.,x-column);
        return Coast::Mix(Coast::Mix(c.A,c.B,t),Coast::Mix(c.C,c.D,t),c.T);
    }
};

struct Vertex : Point
{
    // Differences of already scaled positions, as in the full UE path.
    double RiseXcm,RiseYcm;
    double SpanXcm() const {return Pitch*100.*(X>X0 && X<X0+(W-1)*Pitch?2.:1.);}
    double SpanYcm() const {return Pitch*100.*(Y>Y0 && Y<Y0+(H-1)*Pitch?2.:1.);}
};
struct CompactSkin
{
    std::vector<Vertex> Points;
    std::vector<int> Faces;
    size_t Bytes() const {return sizeof(Vertex)*Points.capacity()+sizeof(int)*Faces.capacity();}
};

template<class ReadDry>
CompactSkin Compact(const Coast::Field& field,int recipe,Coast::U32 digest,bool cleared,const ReadDry& readDry,
                    std::span<const Disk> exclusions,Support& ground)
{
    if (!LoadSupport(field,recipe,digest,cleared,readDry,exclusions,ground)) return {};
    CompactSkin skin;
    skin.Points.reserve(W*H/2);
    skin.Faces.reserve(3*W*H);
    // Retire a row only after seeing all six neighbours on the original
    // diagonal. Its neighbours may be absent from the final draw.
    std::array<Point,3*W> rows{};
    std::array<int,W> previous{},current{};
    std::array<Disk,MaxExclusions> nearby;
    for (int j=0;j<=H;++j)
    {
        if (j<H)
        {
            const double y=Y0+j*Pitch;
            size_t count=0;
            for (const auto& disk:exclusions)
                if (std::abs(y-disk.Y)<=disk.Radius+Margin+Taper) nearby[count++]=disk;
            RowNoise noise(field);
            for (int i=0;i<W;++i)
            {
                const double x=X0+i*Pitch;
                const auto frame=ground.At(x,y);
                const double rock=frame.Strength();
                const double gap=rock>0.?Nearest(x,y,{nearby.data(),count}):0.;
                // At zero wear or strength the height is exactly buried.
                // Feather restores the same ground tint before staging.
                rows[2*W+i]=gap>0.?Cut(noise,x,y,frame.Z,rock,gap):
                    Point{x,y,frame.Z-.032,-.032,.13f,.115f,.10f,0.f};
            }
        }
        else std::fill_n(rows.begin()+2*W,W,Point{});
        if (j)
        {
            Ground::Feather(rows,W);
            for (int i=0;i<W;++i)
            {
                const auto& p=rows[W+i];
                // A vertex is referenced exactly when it or one of its
                // edge neighbours lifts above the base triangle.
                if (p.Offset<=0. && rows[i].Offset<=0. && rows[2*W+i].Offset<=0. &&
                    (!i || (rows[W+i-1].Offset<=0. && rows[2*W+i-1].Offset<=0.)) &&
                    (i==W-1 || (rows[W+i+1].Offset<=0. && rows[i+1].Offset<=0.))) continue;
                current[i]=int(skin.Points.size());
                const double dx=rows[W+i+(i<W-1)].Z*100.-rows[W+i-(i>0)].Z*100.;
                const double dy=rows[W+i+(j<H)*W].Z*100.-rows[W+i-(j>1)*W].Z*100.;
                skin.Points.push_back({p,dx,dy});
            }
            for (int i=1;j>1 && i<W;++i)
            {
                const bool edge=rows[i].Offset>0. || rows[W+i-1].Offset>0.;
                if (edge || rows[i-1].Offset>0.)
                    skin.Faces.insert(skin.Faces.end(),{previous[i-1],current[i-1],previous[i]});
                if (edge || rows[W+i].Offset>0.)
                    skin.Faces.insert(skin.Faces.end(),{previous[i],current[i-1],current[i]});
            }
            previous=current;
        }
        std::memmove(rows.data(),rows.data()+W,2*W*sizeof(Point));
    }
    return skin;
}
}
