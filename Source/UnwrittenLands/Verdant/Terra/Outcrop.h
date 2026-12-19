#pragma once
#include "GroundFrame.h"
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
using Support=Ground::Grid<X0,Y0,CellsX,CellsY>;
constexpr double Taper=.56;
// Exceed a full mesh diagonal by >3 mm, including at a tile corner.
constexpr double Margin=.18;
struct Point
{
    double X,Y,Z,Offset;
    float R,G,B,Coverage;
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
template<class Samples>
inline Point Weather(const Samples& field,double x,double y,double z)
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
    const double dx=(x-56.)/7.85,dy=(y+86.72-.54*dx)/6.14;
    const double boundary=std::min({x-X0,X0+4*CellsX-x,y-Y0,Y0+4*CellsY-y});
    // A wash follows the long joints through the middle block. It runs
    // out beyond both ends of the exposure, opening the boulder cut.
    const double wash=std::abs(cut-26.25+.22*seam);
    const double chip=field.Noise(x+.34*y,y,.28,7107);
    const double fragments=.30*grit+.21*chip+.17*(block-.5);
    // A short, higher course replaces the apron over soft ground.
    // Its outer edge follows the dip instead of the rectangular grid.
    const double ledgeX=(x-59.8)/4.55,ledgeY=(y+89.38+.73*ledgeX)/3.10;
    const double rim=std::max(1.-dx*dx-dy*dy,.98-ledgeX*ledgeX-ledgeY*ledgeY)
        -.42*seam+fragments;
    const double banks=Ramp(.16,.95,wash+fragments);
    const double contact=Ramp(0.,1.18,boundary)*Ramp(-.22,.58,rim)*banks;
    const double exposed=contact*(.68+.32*intact);
    const double lift=Coast::Mix(-.032,.004+.053*bed*intact*shelf,exposed);
    const double quartz=Ramp(.87,.98,band)*Ramp(.12,.22,part)*(1.-Ramp(.22,.38,part));
    const double light=(.51+.49*intact*bed)*(.82+.26*block+.08*grit+.10*chip);
    const double iron=Ramp(.32,.84,band+.24*seam);
    const double dust=.125+.022*grit+.015*chip;
    const double alpha=Ramp(0.,.014,lift)*Ramp(.30,.93,contact);
    return {x,y,z+lift,lift,float(Coast::Mix(dust,light*(.132+.059*iron)+.095*quartz,alpha)),
        float(Coast::Mix(dust*.97,light*(.129+.030*iron)+.090*quartz,alpha)),
        float(Coast::Mix(dust*.90,light*(.118-.011*iron)+.081*quartz,alpha)),float(alpha)};
}

// readDry rejects missing/contact samples. The caller must grant the
// entire footprint, including authored overlays and engineering supports.
// Refuse any unrecognised bed or mismatched sampled height, even if dry.
template<class ReadDry>
bool LoadSupport(const Coast::Field& field,int recipe,Coast::U32 digest,bool cleared,const ReadDry& readDry,
                 std::span<const Disk> exclusions,Support& ground)
{
    if (!cleared || recipe!=7 || field.Seed!=1166 || field.Radius!=512. ||
        field.Relief!=84. || digest!=Windward) return false;
    if (exclusions.size()>MaxExclusions) return false;
    for (const auto& disk:exclusions)
        if (!std::isfinite(disk.X) || !std::isfinite(disk.Y) ||
            !std::isfinite(disk.Radius) || !(disk.Radius>0.)) return false;
    return ground.Load(field,readDry,4.);
}

inline double Nearest(double x,double y,std::span<const Disk> exclusions)
{
    double nearest=Taper;
    for (const auto& disk:exclusions)
    {
        const double dx=x-disk.X,dy=y-disk.Y;
        const double limit=disk.Radius+Margin+nearest;
        if (std::abs(dx)>limit || std::abs(dy)>limit) continue;
        // The whole disk is strictly inside the zero-wear collar. Only
        // the collar and taper need the original rounded radial distance.
        if (dx*dx+dy*dy<disk.Radius*disk.Radius) return 0.;
        nearest=std::min(nearest,std::hypot(dx,dy)-disk.Radius-Margin);
        if (nearest<=0.) break;
    }
    return nearest;
}

template<class Samples>
inline Point Cut(const Samples& field,double x,double y,double z,double rock,double nearest)
{
    auto point=rock>0.?Weather(field,x,y,z):Point{x,y,z-.032,-.032,.13f,.115f,.10f,0.f};
    point.Offset=Coast::Mix(-.032,point.Offset,rock);
    point.Coverage*=float(rock);
    point.Z=z+point.Offset;
    // Every face touching a disk has all three vertices within one
    // diagonal of it. Bury all three and omit that face completely.
    if (nearest<Taper)
    {
        // Keep the full safety collar. Break the outer runout into
        // individual scree tips instead of drawing a circular rim.
        const double chips=field.Noise(point.X,point.Y,.31,7108);
        const double t=Coast::Ramp(0.,Taper,nearest);
        const double wear=t*(1.-(1.-t)*std::clamp(.76-1.4*chips,0.,1.));
        point.Offset=Coast::Mix(-.032,point.Offset,wear);
        const float edge=float(Coast::Ramp(0.,.014,point.Offset)*wear);
        const double tone=.119+.032*chips;
        point.R=float(Coast::Mix(tone,point.R,edge));
        point.G=float(Coast::Mix(tone*.97,point.G,edge));
        point.B=float(Coast::Mix(tone*.90,point.B,edge));
        point.Coverage*=edge;
        point.Z=z+point.Offset;
    }
    return point;
}

template<class ReadDry>
Skin Build(const Coast::Field& field,int recipe,Coast::U32 digest,bool cleared,const ReadDry& readDry,
           std::span<const Disk> exclusions={},Support* sampled=nullptr)
{
    Support ground;
    if (!LoadSupport(field,recipe,digest,cleared,readDry,exclusions,ground)) return {};
    if (sampled) *sampled=ground;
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
        const double x=X0+i*Pitch,y=Y0+j*Pitch;
        const auto frame=ground.At(x,y);
        result.Points.push_back(Cut(field,x,y,frame.Z,frame.Strength(),Nearest(x,y,exclusions)));
        if (!i || !j) continue;
        const int n=j*W+i;
        face(n-W-1,n-1,n-W);
        face(n-W,n-1,n);
    }
    Ground::Feather(result.Points,W);
    return result;
}
}
}
