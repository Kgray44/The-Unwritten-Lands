#pragma once
#include "ValleyDetail.h"
#include <span>

namespace Terra::Valley::Cove
{
// One disposable v8 producer and one dry section of its beach-facing wall.
constexpr PatchKey Trial{1166u,0x13780f7cu,CoveRevision,Recipe,1,0,1};
constexpr int West=Span*Trial.X,South=Span*Trial.Y,Cells=Span/Step,Size=Span+1;
constexpr int Parents=2*Cells*Cells;
struct Permit
{
    DetailKey Key{};
    Coast::U32 GeometryRevision=0; // identity of the complete post-carve input
    int Vertices=0,Indices=0;
    bool Approved=false,SurveyComplete=false;
    bool operator==(const Permit&) const=default;
};

// Closed island-metre boxes. Include the full projected support, swept
// road / installation width and authoring margin, even for sub-metre cuts.
struct Exclusion { double MinX,MinY,MaxX,MaxY; };

struct Point
{
    bool operator==(const Point&) const=default;
    int X,Y;        // signed island metres
    double Zcm;     // exact vertex used by the CPU floor and staged mesh
    int Index;      // original index or append at Index - Permit.Vertices
};
struct Range
{
    bool operator==(const Range&) const=default;
    int Slot=-1;    // first original index of the three to replace
    int First=0,Count=0; // local index range. Zero keeps the original face.
};
struct Change
{
    Permit Id{};
    std::array<Range,Parents> Map{};
    std::vector<Point> Points;
    std::vector<std::uint16_t> Indices;
    int Added=0;
    bool Current(const Permit& p) const {return !Indices.empty() && Id==p;}
    size_t Bytes() const
    {
        return sizeof(Change)+Points.capacity()*sizeof(Point)+Indices.capacity()*sizeof(std::uint16_t);
    }

    // Return only replacement hits. Use the ready Core floor everywhere
    // else. Evaluate the final triangles, including collapsed edge fans.
    std::optional<double> FloorM(const Permit& p,double x,double y) const
    {
        if (!Current(p) || !(x>=West && x<=West+Span && y>=South && y<=South+Span)) return {};
        const int i=std::min(Cells-1,int(x-West)/Step),j=std::min(Cells-1,int(y-South)/Step);
        const int cell=i+j*Cells;
        for (int side:{0,1})
        {
            const auto& group=Map[2*cell+side];
            for (int n=group.First;n<group.First+group.Count;n+=3)
            {
                const auto& a=Points[Indices[n]];
                const auto& b=Points[Indices[n+1]];
                const auto& c=Points[Indices[n+2]];
                const int bx=b.X-a.X,by=b.Y-a.Y,cx=c.X-a.X,cy=c.Y-a.Y;
                const int area=cx*by-cy*bx;
                const double u=cx*(y-a.Y)-cy*(x-a.X);
                const double v=by*(x-a.X)-bx*(y-a.Y);
                if (u>=0. && v>=0. && u+v<=area)
                    return .01*(a.Zcm+(u*(b.Zcm-a.Zcm)+v*(c.Zcm-a.Zcm))/area);
            }
        }
        return {};
    }
};

namespace Adapter
{
constexpr int First=Index(West/Step+128,South/Step+128);
using Mask=std::array<bool,Cells*Cells>;

// Read the actual Bed / BedFaces after Creek has resolved all stitches.
// Any overlapping noncanonical triangle invalidates the entire patch,
// even if its endpoints are outside it. No mutation of the input buffers.
template<class Position>
bool Match(const World& world,Change& out,std::span<const int> faces,std::span<const Position> pos)
{
    if (pos.size()!=size_t(out.Id.Vertices)) return false;
    for (int j=0;j<=Cells;++j)
    for (int i=0;i<=Cells;++i)
    {
        const int k=First+i+Width*j;
        const auto& v=pos[k];
        if (v.X!=100*X(k) || v.Y!=100*Y(k) || v.Z!=world.HeightCm(k)) return false;
    }
    const auto valid=[&](int k){return k>=0 && k<out.Id.Vertices;};
    for (int n=0;n<out.Id.Indices;n+=3)
    {
        const int a=faces[n],b=faces[n+1],c=faces[n+2];
        if (!valid(a) || !valid(b) || !valid(c)) return false;
        const auto& p=pos[a];
        const auto& q=pos[b];
        const auto& r=pos[c];
        if (!std::isfinite(p.X+p.Y+q.X+q.Y+r.X+r.Y)) return false;
        if (std::max({p.X,q.X,r.X})<100*West || std::min({p.X,q.X,r.X})>100*(West+Span) ||
            std::max({p.Y,q.Y,r.Y})<100*South || std::min({p.Y,q.Y,r.Y})>100*(South+Span)) continue;
        const bool oppositeFace=b==a+Width-1 && c==a+Width;
        if ((!oppositeFace && !(b==a+Width && c==a+1)) || a>=Count || b>=Count || c>=Count) return false;
        const int k=a-int(oppositeFace);
        const int i=k%Width-First%Width,j=k/Width-First/Width;
        if (i<0 || i>=Cells || j<0 || j>=Cells)
        {
            // The unmodified exterior neighbour may share an entire edge.
            if (std::max({p.X,q.X,r.X})>100*West && std::min({p.X,q.X,r.X})<100*(West+Span) &&
                std::max({p.Y,q.Y,r.Y})>100*South && std::min({p.Y,q.Y,r.Y})<100*(South+Span)) return false;
            continue;
        }
        auto& slot=out.Map[2*(i+Cells*j)+int(oppositeFace)].Slot;
        if (slot!=-1) return false;
        slot=n;
    }
    for (const auto& r:out.Map) if (r.Slot<0) return false;
    return true;
}

inline bool Block(Mask& locked,std::span<const Exclusion> areas)
{
    if (areas.size()>2048) return false;
    for (const auto& a:areas)
    {
        if (!(a.MinX<=a.MaxX && a.MinY<=a.MaxY && std::isfinite(a.MinX+a.MinY+a.MaxX+a.MaxY))) return false;
        for (int j=0;j<Cells;++j)
        for (int i=0;i<Cells;++i)
        {
            const int x=West+i*Step,y=South+j*Step;
            if (a.MaxX>=x && a.MinX<=x+Step && a.MaxY>=y && a.MinY<=y+Step)
                locked[i+j*Cells]=true;
        }
    }
    return true;
}

// A 48 m patch keeps the original two endpoints on every long
// edge. Stitch the 1 m and 2 m interiors to those same endpoints.
inline bool Tessellate(const World& world,const Relief& r,const Mask& active,int blocks,
    int westM,int southM,int pitch,Change& out)
{
    if ((pitch!=1 && pitch!=2) || blocks<=0 || blocks>Cells*Cells) return false;
    const int first=Index(128+westM/Step,128+southM/Step);
    out.Indices.reserve((pitch==1?96:24)*blocks);
    out.Points.reserve(std::min(25*blocks,Size*Size));
    std::array<int,Size*Size> local{};
    auto point=[&](int x,int y)
    {
        int& id=local[x+y*Size];
        if (!id)
        {
            const int base=first+x/Step+Width*(y/Step);
            const bool original=x%Step==0 && y%Step==0;
            const int index=original?base:out.Id.Vertices+out.Added++;
            const double z=original?world.HeightCm(base):
                .25*std::round(400.*world.At(westM+x,southM+y)->ElevationM)+.1*r.At(x,y);
            out.Points.push_back({westM+x,southM+y,z,index});
            id=int(out.Points.size());
        }
        return std::uint16_t(id-1);
    };
    for (int j=0;j<Cells;++j)
    for (int i=0;i<Cells;++i)
    {
        const int id=i+Cells*j;
        if (!active[id]) continue;
        const bool west=!i || !active[id-1],east=i==Cells-1 || !active[id+1];
        const bool south=!j || !active[id-Cells],north=j==Cells-1 || !active[id+Cells];
        // Collapse only the three collinear intermediate boundary nodes
        // to their parent right angle. The next row remains on the parent
        // plane. Never collapse the diagonal between two original halves.
        auto corner=[&](int x,int y)
        {
            if ((x==0 && west && y<Step) || (y==0 && south && x<Step)) return 0;
            if ((x==Step && east && y>0) || (y==Step && north && x>0)) return 24;
            return x+5*y;
        };
        for (int side=0;side<2;++side)
        {
            auto& group=out.Map[2*id+side];
            group.First=int(out.Indices.size());
            int total=0;
            for (int v=0;v<Step;v+=pitch)
            for (int u=0;u<Step;u+=pitch)
            for (int oppositeFace=0;oppositeFace<2;++oppositeFace)
            {
                if (int(u+v+pitch*oppositeFace>=Step)!=side) continue;
                const int h=oppositeFace*pitch;
                const int a=corner(u+h,v+h),b=corner(u+h,v+pitch-h),c=corner(u+pitch-h,v+h);
                if (a==b || b==c || c==a) continue;
                const int area=(c%5-a%5)*(b/5-a/5)-(b%5-a%5)*(c/5-a/5);
                if (area<=0) return false;
                total+=area;
                for (int k:{a,b,c}) out.Indices.push_back(point(i*Step+k%5,j*Step+k/5));
            }
            if (total!=Step*Step) return false;
            group.Count=int(out.Indices.size())-group.First;
        }
    }
    return true;
}

inline bool Emit(const World& world,const Relief& r,const Mask& locked,Change& out)
{
    // A 1 m rim of zero offsets lets each active block retain a long
    // edge against the stock mesh. Include a neighbour only if that rim
    // would otherwise cut through a displaced triangle.
    Mask active{};
    int blocks=0;
    for (int j=0;j<Cells;++j)
    for (int i=0;i<Cells;++i)
    {
        const int id=i+Cells*j;
        for (int y=std::max(0,j*Step-1);y<=std::min(Span,j*Step+5);++y)
        for (int x=std::max(0,i*Step-1);x<=std::min(Span,i*Step+5);++x)
            if (r.At(x,y)) active[id]=true;
        if (active[id] && locked[id]) return false;
        blocks+=int(active[id]);
    }
    if (!blocks) return false;
    return Tessellate(world,r,active,blocks,West,South,1,out);
}
}

// Supply an immutable snapshot. The position span holds actual island-local
// XYZ centimetres. Read(x,y) returns Terra::Boundary in metres including
// the full fitted channel, water and shore margins. SurveyComplete requires
// all stock, pilot, retained, road, edit and installation envelopes.
template<class Position,class Read>
std::optional<Change> Prepare(const World& world,const Permit& permit,std::span<const int> faces,
    std::span<const Position> pos,std::span<const Exclusion> areas,const Read& read)
{
    if (!permit.Approved || !permit.SurveyComplete || !permit.GeometryRevision ||
        permit.Key.Patch!=Trial || !world.Valid() || world.Producer!=Trial.Producer ||
        world.Field.Seed!=Trial.Seed || world.Digest!=Trial.Digest ||
        permit.Vertices<Count || permit.Vertices>1200000 || faces.size()>8*1048576 ||
        permit.Indices!=int(faces.size()) || faces.size()%3) return {};
    Change out;
    out.Id=permit;
    Adapter::Mask locked{};
    if (!Adapter::Block(locked,areas) || !Adapter::Match(world,out,faces,pos)) return {};

    // One sample per node. If any part of a coarse cell is unavailable,
    // leave the original two faces and the entire shared contact edge.
    std::vector<Boundary> samples(Size*Size);
    for (int j=0;j<Size;++j)
    for (int i=0;i<Size;++i)
    {
        const int x=West+i,y=South+j;
        auto& b=samples[i+j*Size];
        b=read(x,y);
        const auto a=*world.At(x,y);
        if (b.Usable() && b.Cleared && b.CoastM && *b.CoastM>24. && b.WaterM && *b.WaterM>10. &&
            b.ChannelM && *b.ChannelM>16. && a.ElevationM>5. && a.CoastM>24. && a.ChannelM>16. &&
            y>12 && std::abs(a.ElevationM-b.FloorM)<=1.e-8) continue;
        for (int v=std::max(0,(j-1)/Step);v<=std::min(Cells-1,j/Step);++v)
        for (int u=std::max(0,(i-1)/Step);u<=std::min(Cells-1,i/Step);++u)
            locked[u+Cells*v]=true;
    }
    for (int k=0;k<Cells*Cells;++k)
    {
        if (!locked[k]) continue;
        for (int j=0;j<=Step;++j)
        for (int i=0;i<=Step;++i)
            samples[k%Cells*Step+i+Size*(k/Cells*Step+j)].Cleared=false;
    }
    const auto sample=[&](int x,int y)->Boundary
    {
        const int i=x-West,j=y-South;
        return i>=0 && i<Size && j>=0 && j<Size?samples[i+j*Size]:read(x,y);
    };
    const auto r=Refine(world,permit.Key,sample);
    if (!r.Valid() || !Adapter::Emit(world,r,locked,out)) return {};
    return out;
}
}
