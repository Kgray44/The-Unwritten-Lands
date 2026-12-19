#pragma once
#include "CoveSurface.h"

namespace Terra::Valley::Cove
{
// A captured contact is in island-local coordinates. The mesh and floor
// use centimetres. X,Y label the signed, integer-metre sampling station.
enum class ContactKind : std::uint8_t { Unknown, Dry, Wet };
struct FloorContact
{
    int X=0,Y=0;
    double FloorCm=0.;
    ContactKind Kind=ContactKind::Unknown;
};

// BuildToken is never reused across unload, even with the same GUID.
// Bind FootprintRevision to the frozen stand AND all external coverage.
// The two publication flags may be granted after the survey is inspected.
struct SurveyStamp
{
    Permit Base{};
    std::uint64_t BuildToken=0,FootprintRevision=0,WaterRevision=0;
    bool OriginalSolo=false,WaterEnvelopeConfirmed=false,NoOtherWater=false;
    bool operator==(const SurveyStamp&) const=default;

    // Game-thread gate. ReadyValley checks the owner, recipe and lifetime,
    // IsVerdantCove excludes the earlier comparison and non-solo paths.
    // Never pass this borrowed address to a worker.
    template<class Island>
    const World* Ready(const Island& island) const
    {
        const auto* w=island.ReadyValley();
        if (!Matches(w,*this) || !island.IsVerdantCove() || island.AuthoredRevision!=1) return nullptr;
        const auto& id=island.WorldId;
        return Base.Key.WorldId==std::array<Coast::U32,4>{id.A,id.B,id.C,id.D}?w:nullptr;
    }

    bool Matches(const World* ready,const SurveyStamp& live) const
    {
        auto expected=*this;
        expected.Base.Approved=live.Base.Approved;
        expected.Base.SurveyComplete=live.Base.SurveyComplete;
        const auto& key=Base.Key;
        return expected==live && BuildToken && FootprintRevision && WaterRevision &&
            OriginalSolo && WaterEnvelopeConfirmed && NoOtherWater && ready && ready->Valid() &&
            ready->Producer==Trial.Producer && ready->Digest==Trial.Digest &&
            ready->Field.Seed==Trial.Seed && ready->Field.Radius==Half && ready->Field.Relief==84. &&
            key.Patch==Trial && key.WorldId!=std::array<Coast::U32,4>{} && key.Overlay && key.Exclusions &&
            key.Version==DetailRevision && key.WalkGrade>0. && std::isfinite(key.WalkGrade) &&
            Base.GeometryRevision && Base.Vertices==129673 && Base.Indices==257700*3;
    }
};

// Both masks must cover the closed 17 m support halo, including all
// intersecting footprints centred outside it. Nullopt means unknown.
// Keep the backing stores frozen through the synchronous read.
using Coverage=std::optional<std::span<const Exclusion>>;
template<class Position>
struct SurveyInput
{
    SurveyStamp Stamp;
    std::span<const int> Faces;
    std::span<const Position> Bed;
    std::span<const FloorContact> Contacts;
    Coverage Stand,External;
};

class BoundarySurvey
{
public:
    static constexpr int Left=West-Detail::Collar,Bottom=South-Detail::Collar;
    static constexpr int Side=Detail::Stride,Samples=Side*Side;
    static constexpr int Halo=17;
    static constexpr Exclusion Support{West-Halo,South-Halo,West+Span+Halo,South+Span+Halo};

private:
    SurveyStamp Stamp{};
    std::vector<Boundary> Nodes;
    std::vector<Exclusion> Boxes;

    // A complete coarse cell is a conservative cover of every clipped
    // wet triangle it contains. Include all bank stitches and the full
    // quarter-metre carve, plus one coarse cell for BedAt boundary keys.
    // Beyond 32 m no clearance threshold can change. Enlarge the search
    // window by the channel padding before truncating any distances.
    static constexpr int Cap=32,Pad=Step,Reach=Cap+Pad;
    static constexpr int MinX=Left-Reach,MinY=Bottom-Reach;
    static constexpr int Bins=(Side-1+2*Reach)/Step;
    static_assert(Bins*Step==Side-1+2*Reach && MinX%Step==0 && MinY%Step==0);
    struct Cell
    {
        double TwiceArea=0.;
        bool Shore=false,Channel=false;
    };
    using Grid=std::array<Cell,Bins*Bins>;

    template<class Position>
    static bool Cover(const World& world,const SurveyInput<Position>& src,Grid& grid)
    {
        const auto pos=src.Bed;
        const auto faces=src.Faces;
        if (pos.size()!=size_t(src.Stamp.Base.Vertices) || faces.size()!=size_t(src.Stamp.Base.Indices))
            return false;
        for (int k=0;k<int(pos.size());++k)
        {
            const auto& p=pos[k];
            if (k<Count)
            {
                if (p.X!=100.*X(k) || p.Y!=100.*Y(k) || p.Z!=world.HeightCm(k)) return false;
            }
            else if (!(std::abs(p.X)<=Half*100 && std::abs(p.Y)<=Half*100 && std::abs(p.Z)<=Half*100))
                return false;
        }
        for (int n=0;n<int(faces.size());n+=3)
        {
            const int a=faces[n],b=faces[n+1],c=faces[n+2];
            if (std::min({a,b,c})<0 || std::max({a,b,c})>=int(pos.size())) return false;
            const auto& u=pos[a];
            const auto& v=pos[b];
            const auto& w=pos[c];
            const int i=int((u.X+v.X+w.X)/(300.*Step)+128.)-128-MinX/Step;
            const int j=int((u.Y+v.Y+w.Y)/(300.*Step)+128.)-128-MinY/Step;
            const double x=100.*(MinX+i*Step),y=100.*(MinY+j*Step);
            const auto inside=[&](const Position& p)
            {
                return p.X>=x && p.X<=x+100*Step && p.Y>=y && p.Y<=y+100*Step;
            };
            if (!inside(u) || !inside(v) || !inside(w)) return false;
            if (i<0 || i>=Bins || j<0 || j>=Bins) continue;
            const double area=(w.X-u.X)*(v.Y-u.Y)-(v.X-u.X)*(w.Y-u.Y);
            if (!(area>0.)) return false;
            auto& cell=grid[i+j*Bins];
            cell.TwiceArea+=area;
            const bool carved=std::max({a,b,c})>=Count;
            cell.Channel|=carved;
            // SampleGround can evaluate ShorePoint below 120 cm. A carved
            // cell also covers float creek nodes and any tidal overlap.
            cell.Shore|=carved || std::min({u.Z,v.Z,w.Z})<=120.;
        }
        for (const auto& cell:grid)
            if (std::abs(cell.TwiceArea-2.*Step*Step*10000.)>1.e-5) return false;
        return true;
    }

    static constexpr int Gap(int q,int lo,int pad)
    {
        return std::max({lo-pad-q,q-lo-Step-pad,0});
    }

    // Separable squared Euclidean distance to the union of closed
    // envelopes. The nearest Y interval in each column is shared by
    // every sample on this row. No per-point search of the island.
    bool Row(int j,const Grid& grid,std::span<const FloorContact> floor,const auto& pos)
    {
        const int y=Bottom+j;
        constexpr int limit=Cap*Cap;
        std::array<int,Bins> shore,channel;
        shore.fill(limit);
        channel.fill(limit);
        for (int v=0;v<Bins;++v)
        {
            const int sy=Gap(y,MinY+v*Step,0),cy=Gap(y,MinY+v*Step,Pad);
            for (int u=0;u<Bins;++u)
            {
                const auto& cell=grid[u+v*Bins];
                if (cell.Shore) shore[u]=std::min(shore[u],sy*sy);
                if (cell.Channel) channel[u]=std::min(channel[u],cy*cy);
            }
        }
        for (int i=0;i<Side;++i)
        {
            const int x=Left+i,k=i+j*Side;
            const auto& f=floor[k];
            if (f.X!=x || f.Y!=y || !std::isfinite(f.FloorCm) ||
                (f.Kind!=ContactKind::Dry && f.Kind!=ContactKind::Wet)) return false;
            // This approved window, including the collar, has no carve.
            // Require the same original triangle under the entire capture.
            const int a=Index((x+Half)/Step,(y+Half)/Step);
            const double u=double((x+Half)%Step)/Step,v=double((y+Half)%Step)/Step;
            const double z=u+v<=1.?pos[a].Z*(1.-u-v)+pos[a+1].Z*u+pos[a+Width].Z*v:
                pos[a+Width+1].Z*(u+v-1.)+pos[a+1].Z*(1.-v)+pos[a+Width].Z*(1.-u);
            if (std::abs(f.FloorCm-z)>1.e-6) return false;
            int sea=limit,creek=limit;
            for (int h=0;h<Bins;++h)
            {
                const int sx=Gap(x,MinX+h*Step,0),cx=Gap(x,MinX+h*Step,Pad);
                sea=std::min(sea,shore[h]+sx*sx);
                creek=std::min(creek,channel[h]+cx*cx);
            }
            // A low triangle protects the whole cell, including high dry
            // corners. It cannot justify a live wet report above the
            // SampleGround cutoff. Check both sides of the floor tolerance.
            if (!creek || (f.Kind==ContactKind::Wet && (sea || z>=120. || f.FloorCm>=120.))) return false;
            auto& p=Nodes[k];
            p={.01*f.FloorCm,true,f.Kind==ContactKind::Dry,
               std::sqrt(double(sea)),std::sqrt(double(creek)),std::sqrt(double(std::min(sea,creek)))};
        }
        return true;
    }

    bool Include(std::span<const Exclusion> areas)
    {
        for (const auto& b:areas)
        {
            if (!(b.MinX<=b.MaxX && b.MinY<=b.MaxY && std::isfinite(b.MinX+b.MinY+b.MaxX+b.MaxY)))
                return false;
            Boxes.push_back(b);
            if (b.MaxX<Left || b.MinX>Left+Side-1 || b.MaxY<Bottom || b.MinY>Bottom+Side-1) continue;
            const int i0=int(std::ceil(std::max(0.,b.MinX-Left)));
            const int j0=int(std::ceil(std::max(0.,b.MinY-Bottom)));
            const int i1=int(std::min(Side-1.,b.MaxX-Left));
            const int j1=int(std::min(Side-1.,b.MaxY-Bottom));
            for (int j=j0;j<=j1;++j)
            for (int i=i0;i<=i1;++i) Nodes[i+j*Side].Cleared=false;
        }
        return true;
    }

public:
    // Pass the admitted ReadyValley pointer on the game thread, or its
    // owner-pinned immutable value on a worker. No references are retained.
    template<class Position>
    static std::optional<BoundarySurvey> Evaluate(const World* ready,const SurveyStamp& live,
                                                 const SurveyInput<Position>& src)
    {
        if (!src.Stamp.Matches(ready,live) || !src.Stand || !src.External ||
            src.Stand->size()>2048 || src.External->size()>2048-src.Stand->size() ||
            src.Contacts.size()!=Samples) return {};
        Grid grid{};
        if (!Cover(*ready,src,grid)) return {};
        BoundarySurvey out;
        out.Stamp=src.Stamp;
        out.Nodes.resize(Samples);
        for (int j=0;j<Side;++j)
            if (!out.Row(j,grid,src.Contacts,src.Bed)) return {};
        out.Boxes.reserve(src.Stand->size()+src.External->size());
        if (!out.Include(*src.Stand) || !out.Include(*src.External)) return {};
        return out;
    }
    bool Current(const World* ready,const SurveyStamp& live) const
    {
        return Nodes.size()==Samples && Stamp.Matches(ready,live);
    }
    Boundary Read(int x,int y) const
    {
        if (Nodes.size()!=Samples || x<Left || x>=Left+Side || y<Bottom || y>=Bottom+Side) return {};
        return Nodes[(y-Bottom)*Side+x-Left];
    }
    size_t Bytes() const
    {
        return sizeof(BoundarySurvey)+Nodes.capacity()*sizeof(Boundary)+Boxes.capacity()*sizeof(Exclusion);
    }

    // Enforce the original frozen input revision and both fresh grants.
    // Closed boxes also go to Prepare to protect sub-metre intersections.
    template<class Position>
    std::optional<Surface<Position>> Stage(const World* ready,const SurveyStamp& live,
        std::span<const int> faces,std::span<const Position> pos) const
    {
        if (!Current(ready,live)) return {};
        return Surface<Position>::Stage(*ready,live.Base,faces,pos,Boxes,
            [this](int x,int y){return Read(x,y);});
    }
};
}
