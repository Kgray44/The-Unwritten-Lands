#pragma once
#include "RegionalPatch.h"
#include "RegionalContact.h"
#include "Retained.h"

namespace Verdant::Biosphere::Regional
{
// Bounded pilot only. The owner freezes StrandPass before DetailPass.
// One index covers both sides of the first three 48 m sections, including
// 17 m of dependencies and the maximum retained radius. All units metres.
inline constexpr int RoutePatches=6;
inline constexpr int RouteTiles=16*RoutePatches;
inline bool PilotTile(const Request& r) {return r.X>=0 && r.X<12 && r.Y>=-4 && r.Y<4;}
inline std::optional<Ticket> RouteTile(Ticket base,int index)
{
    if (index<0 || index>=RouteTiles) return {};
    const int section=index/16;
    const Terra::Valley::PatchKey key{base.Tile.Field.Seed,std::uint32_t(base.Terrain),
        base.TerrainRevision,8,section/2,section%2-1,4};
    base.Serial+=index;
    return PatchTile(base,key,index%16);
}

// A separate, opt-in western block shares the signed opening edge at
// x=0. Preserve all original tile serials and every 3 m candidate key.
enum class PilotArea { Opening, West };
inline constexpr int ExtensionColumns=2,ExtensionTiles=ExtensionColumns*32;
static_assert(ExtensionTiles<=RouteTiles);
inline bool ExtensionPoint(double x,double y)
{
    return x>=-ExtensionColumns*48. && x<0. && y>=-48. && y<48.;
}
inline std::optional<Ticket> ExtensionTile(Ticket base,int index)
{
    if (index<0 || index>=ExtensionTiles ||
        base.Serial>std::numeric_limits<Key>::max()-RouteTiles-index) return {};
    const int section=index/16;
    const Terra::Valley::PatchKey key{base.Tile.Field.Seed,std::uint32_t(base.Terrain),
        base.TerrainRevision,8,-1-section/2,section%2-1,4};
    base.Serial+=RouteTiles+index;
    return PatchTile(base,key,index%16);
}

// Only these original meshes have measured envelopes in RetainedRadius.
// The default palette path alone does not prove its entries are unchanged.
template<class Stand,class Matches>
bool StockFootprints(const Stand& s,const Matches& matches)
{
    static_assert(std::extent_v<decltype(s.Plants)> == 31 && SpeciesCount==16);
    constexpr const char* shore[]={"Wrack","Scarp","Crook","Splitwood","Brushwood",
                                   "SlateFans","Washstones","QuartzChips"};
    for (int k=5;k<31;++k)
    {
        if (k==21 || k==22 || !s.Plants[k].Num()) continue;
        const char* name=k<21 ? Library[k-5].Name : shore[k-23];
        if (!matches(k,name)) return false;
    }
    return true;
}

template<bool Full>
class RootIndex
{
    static constexpr int Width=Full ? 128 : 24,Rows=Full ? 128 : 18,Limit=Full ? 32768 : 8192;
    static constexpr int HalfHeight=Rows*4;
    struct Entry {RetainedRoot Disk;int Next;};
    std::array<int,Width*Rows> Heads{};
    std::vector<Entry> Data;
    std::array<int,31> Original{};
    int Group=5,Cursor=0;
    bool Started=false;
    PilotArea Area;
    int West=-24,East=168;
    static_assert(48*ExtensionColumns+48<=Width*8);
public:
    explicit RootIndex(PilotArea area=PilotArea::Opening):Area(area)
    {
        if constexpr (Full) {West=-512;East=512;}
        else if (area==PilotArea::West) {West=-48*ExtensionColumns-24;East=24;}
    }
    bool Owns(const Request& r) const
    {
        if constexpr (Full) return r.X>=-38 && r.X<38 && r.Y>=-38 && r.Y<38;
        else return Area==PilotArea::Opening ? PilotTile(r) : ExtensionPoint(r.X*TileM,r.Y*TileM);
    }
    int Count() const {return int(Data.size());}
    int Stock(int group) const {return Original[group];}
    std::size_t Bytes() const {return Data.capacity()*sizeof(Entry);}
    template<class Stand>
    bool Stable(const Stand& s) const
    {
        for (int k=0;k<31;++k) if (Original[k]!=s.Plants[k].Num()) return false;
        return true;
    }
    template<class Stand>
    Status Advance(const Stand& s)
    {
        static_assert(std::extent_v<decltype(s.Plants)> == 31);
        if (!Started)
        {
            for (int k=0;k<31;++k)
            {
                Original[k]=s.Plants[k].Num();
                if (Original[k]<0 || Original[k]>8192) return Status::Unsupported;
                if ((Full || Area==PilotArea::West) && Original[k] && (k<5 || k==21 || k==22))
                    return Status::Unsupported;
            }
            if constexpr (Full)
            {
                int count=0;
                for (const auto n:Original) count+=n;
                if (count>Limit) return Status::Unsupported;
                Data.reserve(count);
            }
            Started=true;
        }
        if (!Stable(s)) return Status::Cancelled;
        for (int budget=Full ? 256 : 1024;Group<31 && budget>0;)
        {
            // Stock trunks and rocks are already indexed by FWindwardStand.
            // Slots 21/22 are offshore landmarks, never roots.
            if (Group==21 || Group==22 || Cursor==Original[Group]) {++Group;Cursor=0;continue;}
            const auto& t=s.Plants[Group][Cursor++];
            --budget;
            if (t.ContainsNaN()) return Status::Incomplete;
            const auto p=t.GetLocation()*.01;
            if (p.X<West || p.X>=East || p.Y< -HalfHeight || p.Y>=HalfHeight)
            {
                if constexpr (Full) return Status::Incomplete;
                else continue;
            }
            const double radius=RetainedRadius(Group,t.GetScale3D().GetAbs());
            if (!(radius>0. && radius<=3.5) || Count()>=Limit) return Status::Incomplete;
            const int i=int((p.X-West)/8.),j=int((p.Y+HalfHeight)/8.);
            if (i>=Width || j>=Rows) return Status::Incomplete;
            int& head=Heads[i+Width*j];
            Data.push_back({{p.X,p.Y,radius},head});
            head=Count();
        }
        return Group==31 ? Status::Ready : Status::Pending;
    }
    bool Free(double x,double y,double radius) const
    {
        if (Group!=31 || !(x>=West+7 && x<=East-7 && y>=7-HalfHeight && y<=HalfHeight-7 && radius>0. && radius<=1.25)) return false;
        const int i=int((x-West)/8.),j=int((y+HalfHeight)/8.);
        for (int u=std::max(0,i-1);u<=std::min(Width-1,i+1);++u)
        for (int v=std::max(0,j-1);v<=std::min(Rows-1,j+1);++v)
        for (int k=Heads[u+v*Width];k;k=Data[k-1].Next)
        {
            const auto& q=Data[k-1].Disk;
            const double dx=x-q.X,dy=y-q.Y,r=radius+q.Radius;
            if (dx*dx+dy*dy<r*r) return false;
        }
        return true;
    }
};

using Occupancy=RootIndex<false>;

// A 4 m T3 triangle and each refined 25 cm creek triangle share the
// same diagonal. Bound relief on every intersected subcell. For small
// roots the infinite plane over the disk is tighter than the vertex
// envelope. Both bounds are conservative, including between samples.
template<class Stand>
std::optional<bool> Supported(const Stand& s,const Tree& p)
{
    const int x0=int(std::floor(4.*(p.X-p.Root))),y0=int(std::floor(4.*(p.Y-p.Root)));
    const int x1=int(std::ceil(4.*(p.X+p.Root))),y1=int(std::ceil(4.*(p.Y+p.Root)));
    if (x1-x0>11 || y1-y0>11) return {};
    double z[12][12];
    for (int j=y0;j<=y1;++j)
    for (int i=x0;i<=x1;++i)
    {
        const double h=s.Ground(i*.25,j*.25);
        if (!std::isfinite(h) || h<=-99.) return {};
        z[j-y0][i-x0]=h-p.Z;
    }
    for (int j=y0;j<y1;++j)
    for (int i=x0;i<x1;++i)
    {
        const double a=p.X-i*.25,b=p.Y-j*.25;
        const double u=a-std::clamp(a,0.,.25),v=b-std::clamp(b,0.,.25);
        if (u*u+v*v>p.Root*p.Root) continue;
        const int k=i-x0,l=j-y0;
        const double ne=z[l][k+1],nw=z[l+1][k];
        for (int q=0;q<=1;++q)
        {
            if ((!q && a+b>.25+1.414214*p.Root) || (q && a+b<.25-1.414214*p.Root)) continue;
            const double d=z[l+q][k+q];
            const double east=4.*(q ? d-nw : ne-d),north=4.*(q ? d-ne : nw-d);
            const double grade=std::hypot(east,north);
            const double center=d+east*(a-.25*q)+north*(b-.25*q);
            const double corners=std::max({std::abs(d),std::abs(ne),std::abs(nw)});
            if (grade>p.Grade || std::min(corners,std::abs(center)+p.Root*grade)>p.Relief) return false;
        }
    }
    return true;
}

// Clearance is one immutable Core snapshot containing authored structures,
// edits, explicit dry exclusions and ownership of the entire pilot + halo.
// Unavailable coverage or edits must propagate as unknown, never as clear.
template<class Stand,class Clearance,class Retained=Occupancy>
struct PilotMasks
{
    const Stand& Scene;
    const Retained& Existing;
    const Clearance& Grant;
    bool Current(const Ticket& t) const {return Grant.Current(t);}
    bool Covers(const Ticket& t,int halo) const
    {
        return Existing.Owns(t.Tile) && halo==RequiredHalo && Grant.Covers(t,halo);
    }
    double Ground(double x,double y) const
    {
        const double h=Scene.Ground(x,y);
        return h<=-99. ? std::numeric_limits<double>::quiet_NaN() : h;
    }
    double Shade(double x,double y) const
    {
        double gap=0.;
        return Scene.Cover(x,y,gap);
    }
    std::optional<bool> Removed(Key id) const {return Grant.Removed(id);}
    std::optional<bool> Clear(double x,double y,double r) const
    {
        const double z=Ground(x,y);
        if (!std::isfinite(z)) return {};
        if (z<=1.25+.32*r || !Existing.Free(x,y,r) || Scene.OnStone(x,y,r) || Scene.Floodplain(x,y,z)) return false;
        double gap=0.;
        Scene.Cover(x,y,gap);
        if (!std::isfinite(gap)) return {};
        if (gap<r+.5) return false;
        // Reject the entire fitted bank width, even on its raised side.
        auto a=Scene.Origin.InverseTransformPosition(Scene.Course[0])*.01;
        const double margin=4.35+r;
        for (int k=1;k<Scene.Course.Num();++k)
        {
            const auto b=Scene.Origin.InverseTransformPosition(Scene.Course[k])*.01;
            const double u=b.X-a.X,v=b.Y-a.Y;
            const double t=Sat(((x-a.X)*u+(y-a.Y)*v)/std::max(1.e-9,u*u+v*v));
            const double dx=x-a.X-t*u,dy=y-a.Y-t*v;
            if (!std::isfinite(dx+dy)) return {};
            if (dx*dx+dy*dy<=margin*margin) return false;
            a=b;
        }
        return Grant.Clear(x,y,r);
    }
    std::optional<bool> Support(const Tree& p) const
    {
        const auto clear=Clear(p.X,p.Y,p.Root);
        if (!clear || !*clear) return clear;
        double gap=0.;
        Scene.Cover(p.X,p.Y,gap);
        // Reserve the stock trunk and a competing crown around retained fir.
        if (p.Z<2. || gap<std::max(p.Root+2.26,.52*(p.Crown+3.86))) return false;
        return Supported(Scene,p);
    }
};
}
