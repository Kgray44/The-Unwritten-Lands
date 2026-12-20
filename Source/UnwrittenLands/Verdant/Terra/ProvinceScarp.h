#pragma once
#include "ProvinceGround.h"

// One dry, connected outcrop carved into a rib. No instance placement,
// collision registration or changes to Ground. Replace the listed parent
// faces only as one transaction with multihit queries and actual collision.
namespace Terra::Province::Scarp
{
struct Key
{
    std::uint64_t Layout,Terrain,Water,Occupancy,Edits,Surface;
    unsigned Revision=1;
    bool Valid() const {return Layout && Terrain && Water && Occupancy && Edits && Surface && Revision==1;}
    bool operator==(const Key&) const=default;
};

struct Strip
{
    int X,Y,DX,DY,Length; // low corner, unit step uphill, metres along strike
    bool operator==(const Strip&) const=default;
};
struct Point
{
    double X,Y,Z;
    bool operator==(const Point&) const=default;
};
struct Hit
{
    double Z;
    int Primitive;
    bool Ceiling;
};
struct Contact
{
    // Bottom to top. Reject a query exactly on a fold silhouette. A single
    // height or the first hit alone cannot prove pawn or root clearance.
    std::array<Hit,3> Layers{};
    int Count=0;
};

class Panel
{
    Key Stamp{};
    Strip Axis{};
    std::vector<Point> Points;
    std::vector<std::array<int,3>> Triangles;
    std::vector<Triangle> Parents;
    Panel()=default;
    void Stitch(int a,int b,bool first,bool last)
    {
        // Indices in Core's clockwise winding. At each end, fan onto the
        // original unsplit edge. Along every metre row Z strictly increases
        // from toe to head, even where the rock projects back over itself.
        if (first || last)
        {
            const int e=first?a:b,m=first?b:a;
            for (int i=0;i<5;++i)
            {
                const int tip=e+(i>=2);
                if (first) Triangles.push_back({tip,m+i,m+i+1});
                else Triangles.push_back({m+i,tip,m+i+1});
            }
            if (first) Triangles.push_back({e,m+2,e+1});
            else Triangles.push_back({m+2,e,e+1});
            return;
        }
        for (int i=0;i<5;++i)
        {
            Triangles.push_back({a+i,b+i,a+i+1});
            Triangles.push_back({a+i+1,b+i,b+i+1});
        }
    }
public:
    bool operator==(const Panel&) const=default;
    Key Identity() const {return Stamp;}
    Strip Frame() const {return Axis;}
    std::span<const Point> Vertices() const {return Points;}
    std::span<const std::array<int,3>> Faces() const {return Triangles;}
    std::span<const Triangle> Removed() const {return Parents;}

    std::optional<Contact> At(Key live,double x,double y) const
    {
        if (!live.Valid() || Stamp!=live || Points.empty()) return {};
        const double u=(x-Axis.X)*Axis.DX+(y-Axis.Y)*Axis.DY;
        const double v=(y-Axis.Y)*Axis.DX-(x-Axis.X)*Axis.DY;
        if (!(u>=0. && u<=1. && v>=0. && v<=Axis.Length)) return {};
        Contact out{};
        for (int i=0;i<int(Triangles.size());++i)
        {
            const auto [a,b,c]=Triangles[i];
            const auto& p=Points[a];const auto& q=Points[b];const auto& r=Points[c];
            const double dx=q.X-p.X,dy=q.Y-p.Y,ex=r.X-p.X,ey=r.Y-p.Y;
            const double det=dx*ey-dy*ex;
            if (std::abs(det)<1.e-6) return {};
            const double s=((x-p.X)*ey-(y-p.Y)*ex)/det,t=(dx*(y-p.Y)-dy*(x-p.X))/det;
            if (s< -1.e-10 || t< -1.e-10 || s+t>1.+1.e-10) continue;
            const double z=p.Z+s*(q.Z-p.Z)+t*(r.Z-p.Z);
            int j=0;
            while (j<out.Count && z>out.Layers[j].Z+1.e-8) ++j;
            if (j<out.Count && std::abs(z-out.Layers[j].Z)<=1.e-8)
            {
                if (out.Layers[j].Ceiling!=(det>0.)) return {};
                continue;
            }
            if (out.Count>=3) return {};
            for (int k=out.Count;k>j;--k) out.Layers[k]=out.Layers[k-1];
            out.Layers[j]={z,i,det>0.};++out.Count;
        }
        if (out.Count!=1 && out.Count!=3) return {};
        for (int i=0;i<out.Count;++i) if (out.Layers[i].Ceiling!=(i==1)) return {};
        return out;
    }

    // One signed 64 m owner. check(key,panel) must clear the entire closed
    // swept volume, all contacts, travel, current and high water, and edits.
    // Recheck the immutable stamp and rights immediately before publishing.
    template<class Land,class Confirm>
    static std::optional<Panel> Stage(const Land& g,const Verdant::Province::Chart& c,
        Key key,Strip q,const Confirm& check)
    {
        if (!key.Valid() || !g.Valid() || c.Signature()!=key.Layout || c.Seed!=g.Seed() ||
            g.ChartSignature()!=key.Layout || g.Digest()!=key.Terrain || q.Length<3 || q.Length>8 ||
            q.X< -Half || q.X>Half || q.Y< -Half || q.Y>Half ||
            q.DX< -1 || q.DX>1 || q.DY< -1 || q.DY>1 || std::abs(q.DX)+std::abs(q.DY)!=1) return {};
        Panel m;
        m.Stamp=key;m.Axis=q;
        int owner=-1,prior=-1;
        double horizon=0.;
        for (int j=0;j<=q.Length;++j)
        {
            const int x=q.X-j*q.DY,y=q.Y+j*q.DX;
            const auto a=g.At(x,y),b=g.At(x+q.DX,y+q.DY);
            if (!a || !b) return {};
            const double low=a->ElevationM,rise=b->ElevationM-low;
            if (!(rise>=1.20 && rise<=6. && low>=8. && a->Bedrock>=.50 && b->Bedrock>=.50 &&
                std::min(a->Hardness,b->Hardness)>=.22 && std::hypot(x-c.Start.X,y-c.Start.Y)>24.)) return {};
            if (j<q.Length)
            {
                const double cx=x+.5*(q.DX-q.DY),cy=y+.5*(q.DY+q.DX);
                const auto d=g.Footprint(cx,cy,.708);
                if (!d || !(d->MinBankM>12. && d->MinCoastM>14. && d->ElevationM-d->DropM>6.)) return {};
                const auto p=g.Face(cx-.25,cy-.25),r=g.Face(cx+.25,cy+.25);
                if (!p || !r || p->Step!=1 || r->Step!=-1) return {};
                const int id=(p->X+Half)/Span+Across*((p->Y+Half)/Span);
                if (owner!=-1 && id!=owner) return {};
                owner=id;
                m.Parents.push_back(*p);m.Parents.push_back(*r);
            }
            const int row=int(m.Points.size());
            const auto add=[&](double u,double t){
                m.Points.push_back({x+u*q.DX,y+u*q.DY,low+t*rise});};
            add(0.,0.);
            const double dip=.118*y-.09*x;
            if (!j)
            {
                const double pitch=(9.4+2.6*a->Hardness)/9.;
                horizon=pitch*std::round((low+.5*rise-dip)/pitch);
            }
            if (j && j<q.Length)
            {
                // Expose an inclined course along strike. Where the rib
                // rises past it, clip to the middle third of the local face.
                const double lip=std::clamp((horizon+dip-low)/rise,.40,.60);
                const double joint=(x+.32*y-.17*(low+lip*rise))/2.6;
                const double cut=1.-2.*std::abs(joint-std::round(joint));
                const double strength=.5*(a->Hardness+b->Hardness);
                add(.19+.09*cut,.12);
                add(.57+.11*strength+.04*cut,lip-.11);
                add(.39-.10*strength+.045*cut,lip+.045);
                add(.51+.11*cut,.82);
            }
            m.Points.push_back({double(x+q.DX),double(y+q.DY),b->ElevationM});
            if (j) m.Stitch(prior,row,j==1,j==q.Length);
            prior=row;
        }
        const std::optional<bool> pass=check(key,static_cast<const Panel&>(m));
        if (!pass.value_or(false)) return {};
        return m;
    }
};
}
