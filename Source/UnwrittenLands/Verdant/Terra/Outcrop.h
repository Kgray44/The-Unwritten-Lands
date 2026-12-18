#pragma once
#include "../../CoastLandform.h"
#include <array>
#include <vector>
#include <span>

namespace Terra
{
// A review window in island metres on the dry Windward shoulder. Every
// small triangle lies in ONE original face, including the reversed half.
// Split on the same diagonal as Island and Water. No displaced collider.
namespace Outcrop
{
constexpr int X0=48,Y0=-92,CellsX=4,CellsY=3,Steps=32;
constexpr int W=CellsX*Steps+1,H=CellsY*Steps+1;
constexpr double Pitch=4./Steps;
constexpr Coast::U32 Windward=0x84a44bd3u;
struct Disk { double X,Y,Radius; };
constexpr int MaxExclusions=64;
constexpr double Taper=.56;
// Exceed a full mesh diagonal by >3 mm, including at a tile corner.
constexpr double Margin=.18;
struct Point
{
    double X,Y,Z,Offset;
    float R,G,B;
};
struct Skin
{
    std::vector<Point> Points;
    std::vector<int> Faces;
    size_t Bytes() const { return sizeof(Point)*Points.capacity()+sizeof(int)*Faces.capacity(); }
};

// Two oblique joint families. The first crosses multiple beds. The
// shorter fractures terminate at the bedding planes. A warped dip field
// runs continuously across the original four-metre diagonal edges.
inline Point Weather(const Coast::Field& field,double x,double y,double z)
{
    using Coast::Unit;
    using Coast::Ramp;
    const double seam=field.Noise(x,y,3.4,7101);
    const double grit=field.Noise(x,y,.43,7102);
    const double plane=z-.118*y+.08*seam+.023*grit+.16*field.Noise(x,y,7.,7103);
    const double cycle=plane+.29*std::sin(1.16*plane)+.09*std::sin(2.6*plane);
    const int layer=int(std::floor(cycle));
    const double part=cycle-layer;
    const double band=Unit(field.Seed,layer,0,7104);
    const double cut=x+.32*y-.17*z+.24*seam+.065*grit;
    const double joint=cut/3.74+.12*std::sin(.58*cut);
    const double breakAt=(x-.42*y+.26*z+.13*grit)/(1.1+1.7*band)+Unit(field.Seed,layer,0,7105);
    const double across=std::abs(joint-std::round(joint));
    const double ends=std::abs(breakAt-std::round(breakAt));
    const double intact=Ramp(.009,.055,across)*(.36+.64*Ramp(.013,.10,ends));
    const double bed=Ramp(.018,.20,part)*(1.-Ramp(.83,1.,part));
    const double block=Unit(field.Seed,layer,int(std::floor(breakAt)),7106);
    const double shelf=(.52+.25*band+.16*block+.07*grit)*(1.-.38*part);
    const double dx=(x-56.)/7.8,dy=(y+86.-1.04*dx)/5.8;
    const double boundary=std::min({x-X0,X0+4*CellsX-x,y-Y0,Y0+4*CellsY-y});
    const double cover=Ramp(0.,.60,boundary)*(1.-Ramp(.56,1.08,dx*dx+dy*dy+.36*seam+.13*grit));
    const double lift=Coast::Mix(-.032,.005+.053*bed*intact*shelf,cover);
    const double quartz=Ramp(.87,.98,band)*Ramp(.12,.22,part)*(1.-Ramp(.22,.38,part));
    const double light=(.46+.54*intact*bed)*(.84+.26*block+.09*grit);
    const double iron=Ramp(.32,.84,band+.24*seam);
    return {x,y,z+lift,lift,float(light*(.11+.10*iron)+.13*quartz),
        float(light*(.134+.033*iron)+.125*quartz),float(light*(.153-.044*iron)+.115*quartz)};
}

// readDry rejects missing/contact samples. The caller must grant the
// entire footprint, including authored overlays and engineering supports.
// Refuse any unrecognised bed or mismatched sampled height, even if dry.
template<class ReadDry>
Skin Build(const Coast::Field& field,int recipe,Coast::U32 digest,bool cleared,const ReadDry& readDry,
           std::span<const Disk> exclusions={})
{
    if (!cleared || recipe!=7 || field.Seed!=1166 || field.Radius!=512. ||
        field.Relief!=84. || digest!=Windward) return {};
    if (exclusions.size()>MaxExclusions) return {};
    for (const auto& disk:exclusions)
        if (!std::isfinite(disk.X) || !std::isfinite(disk.Y) ||
            !std::isfinite(disk.Radius) || !(disk.Radius>0.)) return {};
    constexpr int stride=CellsX+1;
    std::array<double,stride*(CellsY+1)> levels{};
    for (int j=0;j<=CellsY;++j)
    for (int i=0;i<=CellsX;++i)
    {
        double& z=levels[i+j*stride];
        const double x=X0+4*i,y=Y0+4*j;
        if (!readDry(x,y,z) || !(z>4.) ||
            std::abs(z-Coast::TerrainHeight(field,recipe,x,y))>.0001) return {};
    }
    Skin result;
    result.Points.reserve(W*H);
    result.Faces.reserve(6*(W-1)*(H-1));
    auto face=[&](int a,int b,int c)
    {
        if (std::max({result.Points[a].Offset,result.Points[b].Offset,result.Points[c].Offset})>0.)
            result.Faces.insert(result.Faces.end(),{a,b,c});
    };
    for (int j=0;j<H;++j)
    for (int i=0;i<W;++i)
    {
        const int col=std::min(i/Steps,CellsX-1),row=std::min(j/Steps,CellsY-1);
        const int k=col+row*stride;
        const double u=double(i)/Steps-col,v=double(j)/Steps-row;
        const double z=u+v<=1.
            ? levels[k]*(1.-u-v)+levels[k+1]*u+levels[k+stride]*v
            : levels[k+stride+1]*(u+v-1.)+levels[k+1]*(1.-v)+levels[k+stride]*(1.-u);
        auto point=Weather(field,X0+i*Pitch,Y0+j*Pitch,z);
        double nearest=Taper;
        for (const auto& disk:exclusions)
        {
            const double dx=point.X-disk.X,dy=point.Y-disk.Y;
            const double limit=disk.Radius+Margin+nearest;
            if (std::abs(dx)>limit || std::abs(dy)>limit) continue;
            nearest=std::min(nearest,std::hypot(dx,dy)-disk.Radius-Margin);
            if (nearest<=0.) break;
        }
        // Every face touching a disk has all three vertices within one
        // diagonal of it. Bury all three and omit that face completely.
        if (nearest<Taper)
        {
            point.Offset=Coast::Mix(-.032,point.Offset,Coast::Ramp(0.,Taper,nearest));
            point.Z=z+point.Offset;
        }
        result.Points.push_back(point);
        if (!i || !j) continue;
        const int n=j*W+i;
        face(n-W-1,n-1,n-W);
        face(n-W,n-1,n);
    }
    return result;
}
}
}
