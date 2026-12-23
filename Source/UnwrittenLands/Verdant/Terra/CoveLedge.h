#pragma once
#include "Valley.h"
#include "Outcrop.h"

namespace Terra::Valley::Ledge
{
// Dry presentation only, east of the held 48 m trial. No ownership of
// the rock, patch, collision, water, material or placement identities.
using Vec=Ground::Direction;
using Disk=Outcrop::Disk;
constexpr int West=96,East=128,South=16,North=24,Rate=8;
constexpr int W=(East-West)*Rate+1,H=(North-South)*Rate+1;
constexpr int Cols=(East-West)/Step+1,Rows=(North-South)/Step+1;
constexpr double Pitch=1./Rate,Margin=.24,Sink=-.017,Cap=.086;
static_assert(Margin*Margin>2.*Pitch*Pitch);

// BuildCreek emits untouched rows in canonical order. Reject a fan,
// removed half-cell or other physical change under either exposure.
inline bool OriginalFaces(std::span<const Coast::U32> faces)
{
    if (faces.size()!=257700*3) return false;
    size_t slot=0;
    for (int j=0;j<Rows-1;++j)
    {
        const unsigned start=Index(128+West/Step,128+South/Step+j);
        // The preceding cell also starts its far triangle at start.
        while (slot<faces.size() && (faces[slot]!=start || faces[slot+1]!=start+Width)) slot+=3;
        if (slot+6*(Cols-1)>faces.size()) return false;
        for (unsigned i=0;i<Cols-1;++i)
        {
            const unsigned k=start+i;
            for (auto v:{k,k+Width,k+1,k+1,k+Width,k+Width+1})
                if (faces[slot++]!=v) return false;
        }
    }
    return true;
}

struct Grant
{
    std::array<Coast::U32,4> WorldId{};
    std::uint64_t BuildToken=0,GeometryRevision=0,Exclusions=0;
    bool OriginalSolo=false,Complete=false,Approved=false;
    bool KeepSurveyHalo=true; // required, including for a replay of an earlier grant
    bool operator==(const Grant&) const=default;
};
struct Anchor
{
    Vec Position,Normal,Tangent; // position in local metres
    std::array<double,12> Field; // linear packed RGBA bytes then UV0..3
    bool Dry;
};
struct Vertex
{
    Vec Position,Normal,Tangent;
    std::array<double,12> Field;
    double Lift;
    bool Talus;
};
struct Skin
{
    Grant Id{};
    std::vector<Vertex> Points;
    std::vector<int> Faces;
    bool Current(const Grant& g) const {return g.KeepSurveyHalo && !Faces.empty() && g==Id;}
    size_t Bytes() const {return sizeof(Skin)+Points.capacity()*sizeof(Vertex)+Faces.capacity()*sizeof(int);}
};

namespace Detail
{
using Frames=std::array<Anchor,Cols*Rows>;
struct Node
{
    double Z=0.,Lift=Sink;
    int Remap=-1;
    bool Talus=false;
};
struct Triangle
{
    int A,B,C;
    double U,V;
    double Blend(double a,double b,double c) const {return a*(1.-U-V)+b*U+c*V;}
};
inline Triangle At(int i,int j)
{
    constexpr int stride=Step*Rate;
    const int x=std::min(Cols-2,i/stride),y=std::min(Rows-2,j/stride);
    const int k=x+Cols*y;
    const double u=double(i-x*stride)/stride,v=double(j-y*stride)/stride;
    return u+v<=1.?Triangle{k,k+1,k+Cols,u,v}:Triangle{k+Cols+1,k+1,k+Cols,1.-v,1.-u};
}
inline bool FrameValid(Vec a)
{
    const double dot=a.X*a.X+a.Y*a.Y+a.Z*a.Z;
    return std::abs(dot-1.)<.001;
}
template<class Read>
bool Load(Frames& base,const World& w,const Read& read)
{
    for (int j=0;j<Rows;++j)
    for (int i=0;i<Cols;++i)
    {
        const int x=West+i*Step,y=South+j*Step,k=Index(128+x/Step,128+y/Step);
        const auto a=read(k);
        if (!a || a->Position.X!=x || a->Position.Y!=y ||
            !(std::abs(a->Position.Z*100.-w.HeightCm(k))<1.e-6) ||
            !FrameValid(a->Normal) || !FrameValid(a->Tangent) || !(a->Normal.Z>0.)) return false;
        for (double t:a->Field) if (!std::isfinite(t)) return false;
        for (int m=0;m<4;++m)
            if (a->Field[m]<0. || a->Field[m]>255. || a->Field[m+8]<0. || a->Field[m+8]>1.) return false;
        if (a->Field[4]!=x*.25 || a->Field[5]!=y*.25 || a->Field[6]!=0. || a->Field[7]!=0. ||
            !(a->Field[8]>0. && a->Field[8]<=1.)) return false;
        base[i+Cols*j]=*a;
    }
    return true;
}

// Reserve V4's original support triangles, even if the caller's disks
// would leave a sliver in the same coarse cell. Edges have a buried rim.
inline double Gap(double x,double y,std::span<const Disk> masks)
{
    double gap=std::min({x-100.,East-x,y-South,North-y});
    if (x<106.) gap=std::min({gap,104.-x,y-20.});
    else gap=std::min(gap,x-108.);
    for (const auto& m:masks)
    {
        const double dx=x-m.X,dy=y-m.Y;
        const double r=m.Radius+.96;
        if (dx*dx+dy*dy<r*r) gap=std::min(gap,std::sqrt(dx*dx+dy*dy)-m.Radius);
    }
    return gap-Margin;
}

// Jointed courses share Fracture's dip. A narrow nearer shoulder has
// shorter broken runs. Broader courses reach the coast in the far strip.
// The foot grades into shallow angular wedges, all on one rooted skin.
inline void Shape(Node& p,double x,double y,const Coast::Field& f,double gap,
                  double hard,double deposit,double bedrock)
{
    using Coast::Ramp;
    if (gap<=0. || p.Z<3.1) return;
    const bool nearBand=x<104.;
    const double noise=f.Noise(x,y,2.72,8471),breaks=f.Noise(x,y,.71,8472);
    const double plane=p.Z-.118*y+.09*x;
    const double level=(plane+.30*noise+.08*breaks)/(nearBand?1.29:1.67);
    const int course=int(std::floor(level));
    const double t=level-course;
    const double joint=(x+.32*y-.17*p.Z+.27*noise)/(nearBand?2.75:5.92)+.23*course;
    const double u=joint-std::floor(joint);
    const double wear=Coast::Unit(f.Seed,int(std::floor(joint)),course,8473);
    const double edge=Ramp(.0,.095,std::min(u,1.-u));
    // Resistant lower lip, oblique spall on the upper face. Subordinate
    // fractures die into the next bed and leave broad tilted facets.
    const double face=Ramp(.00,.24,t)*(1.-Ramp(.27,.92,t));
    const double notch=std::abs(u+.21*t-.48-.14*noise);
    const double lip=(.29+.71*face)*(.94+.10*breaks);
    const double rib=lip*(1.-.62*(1.-Ramp(.01,.13,notch))*wear)*(.12+.88*edge)*
        Ramp(.01,.26,wear+.31*noise)*(1.-Ramp(.92,1.,t));
    const double toe=nearBand?0.:1.-Ramp(4.6,8.6,p.Z+.80*noise);
    const double talusLine=(plane+.24*noise)*.98;
    const int row=int(std::floor(talusLine));
    const double along=(x+.32*y+.27*breaks)/2.46+.47*row;
    const double a=std::abs(along-std::floor(along)-.5);
    const double b=std::abs(talusLine-row-.5);
    const double wedge=1.-Ramp(.18,.49,std::max(a+.28*b,b+.13*a));
    const double clast=(.23+.77*wedge)*(.70+.30*Coast::Unit(f.Seed,int(std::floor(along)),row,8474));
    const double envelope=Ramp(0.,.70,gap)*Ramp(3.1,4.6,p.Z);
    const double strength=(.66+.20*hard+.14*bedrock)*rib;
    const double lift=Coast::Mix(strength,clast*(.65+.35*deposit),toe);
    p.Lift=Coast::Mix(Sink,Cap,envelope*std::clamp(1.27*lift,0.,1.));
    p.Talus=toe>.5;
}

inline Vertex Shade(const Frames& base,const std::vector<Node>& grid,int k)
{
    const int i=k%W,j=k/W;
    const auto& p=grid[k];
    const auto t=At(i,j);
    const auto& a=base[t.A];
    const auto& b=base[t.B];
    const auto& c=base[t.C];
    auto mix=[&](Vec u,Vec v,Vec w)
    {
        return Vec{t.Blend(u.X,v.X,w.X),t.Blend(u.Y,v.Y,w.Y),t.Blend(u.Z,v.Z,w.Z)}.Unit();
    };
    const auto n=mix(a.Normal,b.Normal,c.Normal);
    const auto tangent=mix(a.Tangent,b.Tangent,c.Tangent);
    Vertex out{{West+i*Pitch,South+j*Pitch,p.Z+p.Lift},n,tangent,{},p.Lift,p.Talus};
    for (size_t m=0;m<out.Field.size();++m) out.Field[m]=t.Blend(a.Field[m],b.Field[m],c.Field[m]);

    // Every terminal triangle shares the parent normal and tangent.
    // Differentiate only the relief over the smooth original frame.
    if (p.Lift<=0. || !i || !j || i==W-1 || j==H-1) return out;
    double depth=p.Lift;
    for (int d:{-1,1,-W,W,1-W,W-1}) depth=std::min(depth,grid[k+d].Lift);
    if (depth<=0.) return out;
    const double gain=Coast::Ramp(0.,.012,depth)*.5/Pitch;
    const double dx=gain*(grid[k+1].Lift-grid[k-1].Lift);
    const double dy=gain*(grid[k+W].Lift-grid[k-W].Lift);
    out.Normal=Vec{n.X-n.Z*dx,n.Y-n.Z*dy,n.Z}.Unit();
    out.Tangent=Vec{tangent.X,tangent.Y,tangent.Z+tangent.X*dx+tangent.Y*dy}.Unit();
    return out;
}
}

// Read(k) provides the actual post-stitch vertex at the canonical grid
// index with its Confluence dry flag. Caller freezes all occupied supports,
// including the final stand, rocks, Scarps, edits, roads and installations.
class Snapshot
{
    Detail::Frames Base{};
    std::vector<Disk> Nearby;
    Coast::Field Field{};
    Grant Id{};
public:
    bool Current(const Grant& g) const {return Id.Approved && Id==g;}
    size_t Bytes() const {return sizeof(Snapshot)+Nearby.capacity()*sizeof(Disk);}
    Skin Build() const;

    template<class Read>
    static Snapshot Capture(const World& w,const Grant& g,std::span<const Disk> masks,const Read& read)
    {
        if (!w.Valid() || w.Field.Seed!=1166 || w.Field.Radius!=512. || w.Field.Relief!=84. ||
            w.Digest!=0x13780f7cu || w.Producer!=CoveRevision ||
            !g.KeepSurveyHalo || !g.OriginalSolo || !g.Complete || !g.Approved || !g.BuildToken || !g.GeometryRevision ||
            !g.Exclusions || g.WorldId==std::array<Coast::U32,4>{} || masks.empty() || masks.size()>2048)
            return {};
        Snapshot data;
        auto& nearby=data.Nearby;
        for (const auto& m:masks)
        {
            if (!(m.Radius>0.) || !std::isfinite(m.X+m.Y+m.Radius)) return {};
            const double d=m.Radius+1.;
            if (m.X<West-d || m.X>East+d || m.Y<South-d || m.Y>North+d) continue;
            if (nearby.size()>=128) return {};
            nearby.push_back(m);
        }
        if (nearby.empty()) return {};
        if (!Detail::Load(data.Base,w,read)) return {};
        data.Id=g;
        data.Field=w.Field;
        return data;
    }
};

// No borrowed game data, UObject or world lifetime on the worker.
inline Skin Snapshot::Build() const
{
    if (!Current(Id)) return {};
    const auto& base=Base;
    const auto& nearby=Nearby;
    const auto& g=Id;
    std::vector<Detail::Node> grid(W*H);
    for (int j=0;j<H;++j)
    for (int i=0;i<W;++i)
    {
        const int k=i+j*W;
        const auto t=Detail::At(i,j);
        const auto& a=base[t.A];
        const auto& b=base[t.B];
        const auto& c=base[t.C];
        auto& p=grid[k];
        p.Z=t.Blend(a.Position.Z,b.Position.Z,c.Position.Z);
        const double x=West+i*Pitch,y=South+j*Pitch;
        const double gap=Detail::Gap(x,y,nearby);
        if (gap<=0.) continue;
        const auto field=[&](int m){return t.Blend(a.Field[m],b.Field[m],c.Field[m]);};
        Detail::Shape(p,x,y,Field,gap,field(8),field(11),field(9));
    }

    // A displaced node touches six small triangles. Bury all three
    // corners of every ineligible triangle before computing the normals.
    constexpr int stride=Rate*Step;
    for (int cy=0;cy<Rows-1;++cy)
    for (int cx=0;cx<Cols-1;++cx)
    for (int side=0;side<2;++side)
    {
        const int cell=cx+cy*Cols;
        const auto& p=base[cell+(side?Cols+1:0)];
        const auto& q=base[cell+1];
        const auto& r=base[cell+Cols];
        if (p.Dry && q.Dry && r.Dry && std::min({p.Position.Z,q.Position.Z,r.Position.Z})>1.2 &&
            std::hypot(p.Position.Z-q.Position.Z,p.Position.Z-r.Position.Z)>1.08*Step) continue;
        for (int j=0;j<=stride;++j)
        for (int i=0;i<=stride-j;++i)
        {
            const int x=cx*stride+(side?stride-i:i);
            const int y=cy*stride+(side?stride-j:j);
            grid[x+y*W].Lift=Sink;
        }
    }
    Skin out;
    out.Id=g;
    // First count the retained faces and unique points. Avoid repeated
    // reallocations and stage only compact referenced vertices.
    auto visit=[&](const auto& emit)
    {
        for (int j=0;j<H-1;++j)
        for (int i=0;i<W-1;++i)
        {
            const int k=i+j*W;
            if (grid[k+W].Lift>0. || grid[k+1].Lift>0.)
            {
                emit(k,k+W,k+1);
                emit(k+1,k+W,k+W+1);
                continue;
            }
            if (grid[k].Lift>0.) emit(k,k+W,k+1);
            if (grid[k+W+1].Lift>0.) emit(k+1,k+W,k+W+1);
        }
    };
    int count=0,faces=0;
    visit([&](int a,int b,int c)
    {
        for (int k:{a,b,c}) if (grid[k].Remap<0) grid[k].Remap=count++;
        ++faces;
    });
    out.Points.resize(count);
    out.Faces.reserve(3*faces);
    for (int k=0;k<W*H;++k)
        if (grid[k].Remap>=0) out.Points[grid[k].Remap]=Detail::Shade(base,grid,k);
    visit([&](int a,int b,int c)
    {
        for (int k:{a,b,c}) out.Faces.push_back(grid[k].Remap);
    });
    return out;
}
}
