#pragma once
#include "ForestSurface.h"

// Read-only, pre-contest light opportunity. Chart and District describe
// canopy potential. Actual shadows, transient weather and winning stems
// never feed back into the structural plan.
namespace Verdant::Biosphere::ForestTiles::GrowthLight
{
inline constexpr unsigned Revision=1;
inline constexpr int Spacing=8,Stride=8,Pad=3,Size=Stride+2*Pad+1;
inline constexpr unsigned Limit=Size*Size;
static_assert(Stride*Spacing==TileM && (Pad-1)*Spacing>=Halo*Pitch && Limit==225);

struct Cue {double X,Y;};
struct Node {double Z,Light;};
inline Node Blend(Node a,Node b,double t)
{
    return {a.Z+t*(b.Z-a.Z),a.Light+t*(b.Light-a.Light)};
}
inline Cue Direction(double z,Node west,Node east,Node south,Node north)
{
    const auto usable=[&](Node n)
    {
        const double bank=Coast::Ramp(.10,.88,(n.Z-z)/Spacing);
        return n.Light*(1.-.86*bank);
    };
    const double x=usable(east)-usable(west),y=usable(north)-usable(south);
    const double length=std::max(1.,std::hypot(x,y));
    return {x/length,y/length};
}

class Context
{
    int OriginX,OriginY;
    struct Entry {Node Value{};bool Ready=false;};
    std::array<Entry,Limit> Nodes{};
    unsigned Reads{};

    template<class Source>
    const Node* Fetch(const Source& src,int i,int j)
    {
        const int u=i-OriginX,v=j-OriginY;
        if (u<0 || v<0 || u>=Size || v>=Size) return nullptr;
        auto& n=Nodes[v*Size+u];
        if (n.Ready) return &n.Value;
        const int x=Spacing*i,y=Spacing*j;
        const auto s=src.Sample(x,y);
        if (!s || !Detail::Valid(*s)) return nullptr;
        double z=s->Z;
        if (s->Z==0. && s->Open==1.)
        {
            // The forest source marks sea and high river margins with a
            // blank site. Use the actual cut face for their horizon.
            const auto face=src.Land.Face(x,y);
            if (!face) return nullptr;
            z=face->Height(x,y);
            if (!std::isfinite(z)) return nullptr;
        }
        const double canopy=(.76*s->Enclosure+.24*s->Density)*(1.-s->Open);
        n.Value={z,1.-canopy};
        n.Ready=true;
        ++Reads;
        return &n.Value;
    }

    template<class Source>
    std::optional<Node> Sample(const Source& src,double x,double y)
    {
        // Clamp only to the boundary of the finite chart. Never clamp
        // to an active tile. A missing in-world cell invalidates the plan.
        const double u=std::clamp(x,-1024.,1024.)/Spacing;
        const double v=std::clamp(y,-1024.,1024.)/Spacing;
        const int i=std::min(127,int(std::floor(u))),j=std::min(127,int(std::floor(v)));
        const auto* a=Fetch(src,i,j);
        const auto* b=Fetch(src,i+1,j);
        const auto* c=Fetch(src,i,j+1);
        const auto* d=Fetch(src,i+1,j+1);
        if (!a || !b || !c || !d) return {};
        return Blend(Blend(*a,*b,u-i),Blend(*c,*d,u-i),v-j);
    }
public:
    explicit Context(int x,int y):OriginX(Stride*x-Pad),OriginY(Stride*y-Pad){}
    unsigned Samples() const {return Reads;}

    template<class Source>
    std::optional<Cue> At(const Source& src,double x,double y,double z)
    {
        if (!(std::abs(x)<=1024. && std::abs(y)<=1024. && std::isfinite(z))) return {};
        const auto w=Sample(src,x-Spacing,y),e=Sample(src,x+Spacing,y);
        const auto s=Sample(src,x,y-Spacing),n=Sample(src,x,y+Spacing);
        if (!w || !e || !s || !n) return {};
        return Direction(z,*w,*e,*s,*n);
    }
};
static_assert(sizeof(Context)<=6*1024);
}
