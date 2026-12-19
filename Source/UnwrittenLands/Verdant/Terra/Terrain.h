#pragma once
#include "CoveSurface.h"
#include "GroundFrame.h"

namespace Terra::Valley::Terrain
{
// A frozen physical layout for a fresh, unoccupied island. Core owns
// the post-carve survey and publication. No view enters this identity.
inline constexpr Coast::U32 Revision=0x54530111u;
inline constexpr Coast::U32 HeadwallRevision=0x54530113u;
inline constexpr Coast::U32 TorRevision=0x54530115u;
inline constexpr Coast::U32 AreteRevision=0x54530117u;
inline constexpr int MaxPatches=64;
inline constexpr bool RockPlan(Coast::U32 version)
{
    return version==TorRevision || version==AreteRevision;
}
// The half-open layout keeps the landing trail inside the tiles.
// Origin phase is one 12 m habitat cell south, still a 4 m anchor.
// Tors centres each parcel on X multiples of 48 m. Both grid phases
// use integral 12 m habitat blocks.
constexpr int West(int x,Coast::U32 version=Revision){return x*Span-(RockPlan(version)?24:0);}
constexpr int South(int y){return y*Span-12;}
using Guid=std::array<Coast::U32,4>;
struct Stamp
{
    Guid WorldId{};
    Coast::U32 Seed=0,Digest=0,Producer=0,Version=0;
    Coast::U32 Authored=0,Geometry=0,Exclusions=0,Layout=0;
    std::uint64_t Lifetime=0;
    int RecipeVersion=0;
    double WalkGrade=0.;
    bool operator==(const Stamp&) const=default;
};

// Hold the CLOSED cell for any fitted reach, shore, flood, occupancy,
// authored, road, installation or support footprint. Missing is never
// permission. X,Y are signed 48 m patch coordinates. Default is 4 m.
enum class Cell : unsigned char { Missing,Hold,Clear };
struct Request
{
    int X,Y,SpacingM;
    std::array<Cell,Cove::Cells*Cove::Cells> Coverage{};
};
struct Grant
{
    bool FreshUnedited=false,BeforePlacement=false,AllExclusions=false;
};
struct Counts
{
    int Near=0,Medium=0,Cells=0,Changed=0,Added=0,Triangles=0;
    double MaxOffsetM=0.;
    size_t WorkBytes=0;
    Coast::U32 Shape=0;
};

inline Coast::U32 Layout(std::span<const Request> plan,Coast::U32 version=Revision)
{
    if (plan.empty() || plan.size()>MaxPatches) return 0;
    if (version!=Revision && version!=HeadwallRevision && !RockPlan(version)) return 0;
    Coast::U32 hash=version;
    int last=-1;
    for (const auto& p:plan)
    {
        if (p.X<(RockPlan(version)?-9:-10) || p.X>=10 || p.Y< -9 || p.Y>=10 ||
            (p.SpacingM!=1 && p.SpacingM!=2)) return 0;
        const int id=p.X+10+20*(p.Y+10);
        if (id<=last) return 0;
        last=id;
        hash=Coast::Scramble(hash^Coast::U32(id*4+p.SpacingM));
        for (const auto c:p.Coverage)
        {
            if (c!=Cell::Clear && c!=Cell::Hold) return 0;
            hash=Coast::Scramble(hash^Coast::U32(c));
        }
    }
    return hash;
}

struct Blend
{
    int A,B,C;
    double WA,WB,WC;
    template<class T> auto Mix(const T& a,const T& b,const T& c) const
    {
        return a*WA+b*WB+c*WC;
    }
};

namespace Build
{
using Mask=Cove::Adapter::Mask;
constexpr int Size=Cove::Size,Cells=Cove::Cells;
struct Batch
{
    Cove::Permit Id{};
    std::vector<Cove::Range> Map;
    std::vector<Cove::Point> Points;
    std::vector<int> Indices;
    int Added=0;
};

inline Blend Weights(int x,int y)
{
    const int i=(x+Half)/Step,j=(y+Half)/Step;
    const double a=double((x+Half)%Step)/Step,b=double((y+Half)%Step)/Step;
    const int k=Index(i,j);
    return {a+b>1.?k+Width+1:k,k+1,k+Width,std::abs(1.-a-b),std::min(a,1.-b),std::min(b,1.-a)};
}

// Reuse the T2 hydraulic and thermal transfers at 1 m. The patch edge
// and every fixed support form a zero-flux boundary. Long-wave curvature
// relaxes the triangular facets. Joint recesses follow real bed position.
inline Relief Sculpt(const World& w,int west,int south,const Mask& active)
{
    using Coast::Ramp;
    Relief r;
    r.X0=west;r.Y0=south;r.Columns=Size;r.Rows=Size;
    r.Millimetres.resize(Size*Size);
    Erosion::Grid grid(Size*Size);
    for (int y=0;y<Size;++y)
    for (int x=0;x<Size;++x)
    {
        const auto b=Weights(west+x,south+y);
        const auto& a=w.Nodes[b.A];const auto& u=w.Nodes[b.B];const auto& v=w.Nodes[b.C];
        auto& c=grid[y*Size+x];
        c.Z=c.Base.FloorM=.01*b.Mix(a.Cm,u.Cm,v.Cm);
        if (!x || !y || x==Span || y==Span || (x%Step==0 && y%Step==0)) continue;
        bool clear=true;
        for (int j=(y-1)/Step;j<=y/Step;++j)
        for (int i=(x-1)/Step;i<=x/Step;++i) clear&=active[i+Cells*j];
        if (!clear) continue;
        c.Pass=1.;
        c.Mobile=b.Mix(a.SedimentM,u.SedimentM,v.SedimentM);
        c.Talus=b.Mix(a.TalusM,u.TalusM,v.TalusM);
        c.Shape.Hardness=b.Mix(a.Hardness,u.Hardness,v.Hardness);
        c.Scour=b.Mix(a.ScourM,u.ScourM,v.ScourM);
    }
    Erosion::Interior<Size>([&](int k)
    {
        auto& c=grid[k];
        if (!c.Pass) return;
        const int x=west+k%Size,y=south+k/Size;
        const auto floor=[&](int d){return grid[k+d].Base.FloorM;};
        const double gx=.5*(floor(1)-floor(-1)),gy=.5*(floor(Size)-floor(-Size));
        const double steep=Ramp(.16,1.1,std::hypot(gx,gy));
        const double curve=.25*(floor(1)+floor(-1)+floor(Size)+floor(-Size))-floor(0);
        Site site;
        site.ElevationM=c.Z;site.TalusM=c.Talus;site.Hardness=c.Shape.Hardness;
        site.ScourM=c.Scour;
        const auto b=Weights(x,y);
        site.Bedrock=b.Mix(w.Nodes[b.A].Bedrock,w.Nodes[b.B].Bedrock,w.Nodes[b.C].Bedrock);
        Detail::Fine joint;
        Detail::Fracture(joint,w.Field,x,y,site);
        const double hummock=.046*w.Field.Noise(x,y,2.7,18110)+.018*w.Field.Noise(x,y,1.4,18111);
        const double ledge=(.11+2.35*steep)*joint.Amplitude*joint.Band;
        const double smooth=.67*curve/std::hypot(1.,curve/.62);
        c.Z+=smooth+ledge+(1.-steep)*hummock;
    });
    BakeCost flux;
    Erosion::Drain<Size>(grid);
    const Profile profile{1.,.90,.78,.62};
    for(int i=0;i<2;++i) Erosion::Move<Size>(grid,profile,false,flux);
    Erosion::Move<Size>(grid,profile,true,flux);
    for (int k=0;k<Size*Size;++k)
    {
        const auto& c=grid[k];
        if (c.Pass) r.Millimetres[k]=std::int16_t(std::round(1000.*std::clamp(c.Z-c.Base.FloorM,-.68,.68)));
    }
    return r;
}

// Work on the actual triangles, including elongated fan sectors.
// Keep at least one strictly descending edge per draining vertex and
// never cross the owner's walkable threshold. Recheck after each cut
// since endpoints can also belong to a neighbouring limiting face.
inline bool Limit(const World& w,Cove::Change& change,double walk,Counts& cost)
{
    struct State {double Base;int Mm,Down;};
    const auto& points=change.Points;
    const auto& ids=change.Indices;
    std::vector<State> state;
    state.reserve(points.size());
    for (auto& p:points)
    {
        const auto b=Weights(p.X,p.Y);
        const double z=b.Mix(w.HeightCm(b.A),w.HeightCm(b.B),w.HeightCm(b.C));
        state.push_back({z,int(std::round(10.*(p.Zcm-z))),int(state.size())});
    }
    for (int i=0;i<int(ids.size());i+=3)
    for (int side=0;side<3;++side)
    {
        auto& a=state[ids[i+side]];
        for (int j=0;j<3;++j)
            if (state[ids[i+j]].Base<state[a.Down].Base) a.Down=ids[i+j];
    }
    for (auto& a:state)
    {
        auto& b=state[a.Down];
        const int limit=int(4.*(a.Base-b.Base));
        a.Mm=std::max(a.Mm,-limit);
        b.Mm=std::min(b.Mm,limit);
    }
    bool stable=false;
    for(int pass=0;pass<14 && !stable;++pass)
    {
        stable=true;
        for (int i=0;i<int(ids.size());i+=3)
        {
            const auto a=ids[i],b=ids[i+1],c=ids[i+2];
            auto& p=state[a];auto& q=state[b];auto& t=state[c];
            if (!p.Mm && !q.Mm && !t.Mm) continue;
            const int u=points[b].X-points[a].X,v=points[b].Y-points[a].Y;
            const int x=points[c].X-points[a].X,y=points[c].Y-points[a].Y;
            const int area=x*v-u*y;
            if (area<=0) return false;
            const double gx=.01*((t.Base-p.Base)*v-(q.Base-p.Base)*y)/area;
            const double gy=.01*((q.Base-p.Base)*x-(t.Base-p.Base)*u)/area;
            const double dx=.001*((t.Mm-p.Mm)*v-(q.Mm-p.Mm)*y)/area;
            const double dy=.001*((q.Mm-p.Mm)*x-(t.Mm-p.Mm)*u)/area;
            const double grade=std::hypot(gx,gy),candidate=std::hypot(gx+dx,gy+dy);
            const bool arrival=points[a].X>=-12 && points[a].X<=64 && std::abs(points[a].Y)<=8;
            const double cap=arrival?.065:(grade<=walk?.13:.76);
            if ((grade<=walk)==(candidate<=walk) && std::hypot(dx,dy)<=cap &&
                std::abs(candidate-walk)>.0001) continue;
            p.Mm/=2;q.Mm/=2;t.Mm/=2;
            stable=false;
        }
    }
    if (!stable) return false;
    for (int i=0;i<int(state.size());++i)
    {
        const auto& a=state[i];
        auto& p=change.Points[i];
        p.Zcm=a.Base+.1*a.Mm;
        if (!a.Mm) continue;
        if (p.Index<change.Id.Vertices) return false;
        ++cost.Changed;
        cost.MaxOffsetM=std::max(cost.MaxOffsetM,.001*std::abs(a.Mm));
        cost.Shape=Coast::Scramble(cost.Shape^Coast::U32((p.X+512)*1024+p.Y+512));
        cost.Shape=Coast::Scramble(cost.Shape^Coast::U32(a.Mm));
    }
    return true;
}

#include "Headwall.inl"

inline bool Patch(const World& w,const Request& p,const std::vector<int>& slots,
    Batch& batch,Counts& cost,Coast::U32 version)
{
    const int west=West(p.X,version),south=South(p.Y);
    Mask active{};
    int count=0;
    Cove::Change change;
    change.Id=batch.Id;
    change.Id.Vertices+=batch.Added;
    for (int j=0;j<Cells;++j)
    for (int i=0;i<Cells;++i)
    {
        const int cell=j*Cells+i;
        if (p.Coverage[cell]!=Cell::Clear) continue;
        const int k=Index(west/Step+128+i,south/Step+128+j);
        if (slots[k]<0) continue;
        bool clear=true;
        for (int id:{k,k+1,k+Width,k+Width+1})
        {
            const auto& a=w.Nodes[id];
            if (a.Cm<=500 || a.CoastM<=24.f || a.ChannelM<=18.f) clear=false;
        }
        if (!clear) continue;
        active[cell]=true;
        ++count;
        change.Map[2*cell].Slot=slots[k];
        change.Map[2*cell+1].Slot=slots[k]+3;
    }
    if (!count) return true;
    const auto r=Sculpt(w,west,south,active);
    const double priorMax=cost.MaxOffsetM;
    if (!Cove::Adapter::Tessellate(w,r,active,count,west,south,p.SpacingM,change)) return false;
    if (RockPlan(version))
    {
        // Begin the final repose solve from the certified original
        // plane on all incident sectors of a loose deposit.
        for (int k=0;k<int(change.Indices.size());k+=3)
        {
            bool loose=false;
            for (int i=0;i<3;++i)
            {
                const int n=change.Points[change.Indices[k+i]].Index;
                loose|=n<Count && w.Nodes[n].TalusM>0.f;
            }
            if (!loose) continue;
            for (int i=0;i<3;++i)
            {
                auto& a=change.Points[change.Indices[k+i]];
                const auto b=Weights(a.X,a.Y);
                a.Zcm=b.Mix(w.HeightCm(b.A),w.HeightCm(b.B),w.HeightCm(b.C));
            }
        }
    }
    if (!Limit(w,change,batch.Id.Key.WalkGrade,cost)) return false;
    if (version==HeadwallRevision || RockPlan(version))
    {
        if (!Beds::Carve(w,west,south,active,change,batch.Id.Key.WalkGrade,cost,RockPlan(version))) return false;
        // A bench can erase the largest offset from the first pass.
        cost.MaxOffsetM=priorMax;
        for (const auto& point:change.Points)
        {
            const auto b=Weights(point.X,point.Y);
            const double base=b.Mix(w.HeightCm(b.A),w.HeightCm(b.B),w.HeightCm(b.C));
            cost.MaxOffsetM=std::max(cost.MaxOffsetM,.01*std::abs(point.Zcm-base));
        }
    }
    for (auto range:change.Map)
    {
        if (!range.Count) continue;
        range.First+=int(batch.Indices.size());
        batch.Map.push_back(range);
    }
    for (auto i:change.Indices) batch.Indices.push_back(int(i)+int(batch.Points.size()));
    batch.Points.insert(batch.Points.end(),change.Points.begin(),change.Points.end());
    batch.Added+=change.Added;
    cost.Cells+=count;
    if (p.SpacingM==1) ++cost.Near;
    else ++cost.Medium;
    return true;
}
}

template<class Position>
class Surface
{
    Stamp Id{};
    Counts Statistics{};
    Cove::Surface<Position> Data;

public:
    // Compile before population from a frozen post-carve island in cm.
    // Requests are unique in row order. Held cells retain their exact
    // original triangles. Keep the prior ready surface until Core has
    // staged the same buffers for collision, queries and rendering.
    static std::optional<Surface> Stage(const World& w,const Stamp& id,Grant grant,
        std::span<const Request> plan,std::span<const int> faces,std::span<const Position> pos)
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (w.TrialFloor) return {};
#endif
        if (!grant.FreshUnedited || !grant.BeforePlacement || !grant.AllExclusions ||
            !w.Valid() || id.Authored!=1 || !id.Geometry || !id.Exclusions || !id.Lifetime ||
            !id.Layout || id.Layout!=Layout(plan,id.Version) || id.WorldId==Guid{} ||
            (id.Producer==0x54530114u && id.Version!=TorRevision) ||
            (id.Producer==0x54530116u && id.Version!=AreteRevision) ||
            (id.Version!=Revision && !(id.Version==HeadwallRevision && id.Seed==232 &&
                id.Producer==0x54530110u && id.Digest==0x996ef6ceu) &&
              !(id.Version==TorRevision && id.Seed==204 && id.Producer==0x54530114u && id.Digest==0x04c24188u) &&
              !(id.Version==AreteRevision && id.Seed==204 && id.Producer==0x54530116u && id.Digest==0xcdc194a5u)) ||
            id.Seed!=w.Field.Seed || id.RecipeVersion!=Recipe ||
            id.Producer!=w.Producer || id.Digest!=w.Digest || w.Field.Radius!=Half ||
            w.Field.Relief!=84. || !(id.WalkGrade>0. && id.WalkGrade<10.) ||
            pos.size()<Count || pos.size()>1200000 || faces.size()%3 ||
            faces.size()<6*(Width-1)*(Width-1) || faces.size()>8*1048576) return {};

        auto digest=Coast::Scramble(w.Field.Seed^Recipe);
        for (int k=0;k<Count;++k)
        {
            const auto& n=w.Nodes[k];
            // Bed starts with the entire immutable original lattice,
            // including the anchors bypassed by the fitted triangles.
            if (pos[k].X!=100*X(k) || pos[k].Y!=100*Y(k) || pos[k].Z!=n.Cm ||
                n.Cm< -Half*100 || n.Cm>Half*100 ||
                !(n.Hardness>=0.f && n.Hardness<=1.f && n.Bedrock>=0.f && n.Bedrock<=1.f &&
                n.TalusM>=0.f && n.SedimentM>=n.TalusM && n.ScourM>=0.f &&
                std::isfinite(n.SedimentM+n.ScourM+n.ChannelM+n.CoastM))) return {};
            digest=Coast::Scramble(digest^Coast::U32(n.Cm));
        }
        if (digest!=id.Digest) return {};
        Build::Batch batch;
        batch.Id.Vertices=int(pos.size());batch.Id.Indices=int(faces.size());
        batch.Id.Key.WalkGrade=id.WalkGrade;
        std::vector<int> slots(Count,-1);
        for (int n=0;n<int(faces.size());n+=3)
        {
            for (int j=0;j<3;++j) if (faces[n+j]<0 || faces[n+j]>=int(pos.size())) return {};
            const int a=faces[n];
            if (a>=Count || n+5>=int(faces.size()) || a%Width>=Width-1 || a/Width>=Width-1) continue;
            if (faces[n+1]==a+Width && faces[n+2]==a+1 && faces[n+3]==a+1 &&
                faces[n+4]==a+Width && faces[n+5]==a+Width+1)
            {
                if (slots[a]!=-1) return {};
                slots[a]=n;
            }
        }
        Surface out;
        out.Id=id;
        auto& cost=out.Statistics;
        cost.Shape=Coast::Scramble(id.Layout^id.Digest);
        for (const auto& p:plan) if (!Build::Patch(w,p,slots,batch,cost,id.Version)) return {};
        if (!cost.Changed) return {};
        std::sort(batch.Map.begin(),batch.Map.end(),[](const auto& a,const auto& b){return a.Slot<b.Slot;});
        cost.Added=batch.Added;
        cost.Triangles=int(batch.Indices.size()/3);
        cost.WorkBytes=slots.capacity()*sizeof(int)+batch.Map.capacity()*sizeof(Cove::Range)+
            batch.Points.capacity()*sizeof(Cove::Point)+batch.Indices.capacity()*sizeof(int)+
            Cove::Size*Cove::Size*(sizeof(Erosion::Cell)+sizeof(std::int16_t));
        if (!out.Data.Assemble(batch,faces,pos)) return {};
        return out;
    }

    bool Current(const Stamp& id) const {return id==Id && Data.Current(Data.Id);}
    const Counts& Stats() const {return Statistics;}
    size_t Bytes() const {return sizeof(*this)-sizeof(Data)+Data.Bytes();}
    std::span<const Position> Positions() const {return Data.Positions();}
    std::span<const int> Indices() const {return Data.Indices();}
    std::span<const int> CellOffsets() const {return Data.CellOffsets();}
    std::span<const Cove::Range> Replacements() const {return Data.Replacements();}
    auto Final(int originalSlot) const {return Data.Final(originalSlot);}
    auto Parent(int finalSlot) const {return Data.Parent(finalSlot);}

    // Keep every original UV, packed linear RGBA, normal and tangent.
    // Evaluate each added point once on the unchanged parent triangle.
    // Apply the same weights to UV0..3 and packed *linear* colour, not
    // the nonlinear material function. Shared outer edges have only
    // the two original endpoints, hence exactly the old shading frame.
    std::optional<Blend> Material(int vertex) const
    {
        if (vertex<0 || vertex>=int(Positions().size())) return {};
        if (vertex<Data.Id.Vertices) return Blend{vertex,vertex,vertex,1.,0.,0.};
        const auto& p=Positions()[vertex];
        return Build::Weights(int(p.X/100.),int(p.Y/100.));
    }

    // Supply exactly Stats().Added entries. Accumulate only the
    // appended normals from the final positions, across parent
    // diagonals. Preserve stock endpoint frames on every transition.
    // Tangent X is Right x N, as in Creek.cpp. Collision and grass
    // still use SampleCm's geometric face normal.
    struct Frame { Ground::Direction Normal,Tangent; };
    bool Frames(const Stamp& id,std::span<Frame> added) const
    {
        if (!Current(id) || int(added.size())!=Statistics.Added) return false;
        std::fill(added.begin(),added.end(),Frame{});
        const auto p=Positions();
        const auto f=Indices();
        for (const auto& r:Replacements())
        for (int k=r.First;k<r.First+r.Count;k+=3)
        {
            const auto& a=p[f[k]];
            const auto& b=p[f[k+1]];
            const auto& c=p[f[k+2]];
            const double x=(c.Y-a.Y)*(b.Z-a.Z)-(c.Z-a.Z)*(b.Y-a.Y);
            const double y=(c.Z-a.Z)*(b.X-a.X)-(c.X-a.X)*(b.Z-a.Z);
            const double z=(c.X-a.X)*(b.Y-a.Y)-(c.Y-a.Y)*(b.X-a.X);
            for (int i=0;i<3;++i)
            {
                const int j=f[k+i]-Data.Id.Vertices;
                if (j<0) continue;
                auto& n=added[j].Normal;
                n.X+=x;n.Y+=y;n.Z+=z;
            }
        }
        for (auto& a:added)
        {
            if (!(a.Normal.Z>0.)) return false;
            a.Normal=a.Normal.Unit();
            a.Tangent=Ground::Direction{a.Normal.Z,0.,-a.Normal.X}.Unit();
        }
        return true;
    }

    // Island-local cm. GroundHit::Slot owns the three final indices,
    // (1-U-V,U,V) is the grass and contact interpolation. Use the same
    // index order and winding in the collision mesh. No water estimate.
    std::optional<Cove::GroundHit> SampleCm(const Stamp& id,double x,double y) const
    {
        if (!Current(id)) return {};
        return Data.SampleCm(Data.Id,x,y);
    }
};
}
