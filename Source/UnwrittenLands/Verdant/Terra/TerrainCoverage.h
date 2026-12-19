#pragma once
#include "Terrain.h"
#include "Corries.h"
#include "Aretes.h"
#include "BoulderSupport.h"
#include "../../CoastShingle.h"
#include "../../Landscape/Scarp.h"
#include "../../Performance/Ground/BedLayout.h"
#include <bit>

namespace Terra::Valley::Terrain::Stock
{
// One fresh, unoccupied v8 trial. Capture the actual supported fit in
// BuildCreek before the tide extension, then consume the complete Bed
// and its final reach. No dependency on a retained component or viewer.
using Box=Cove::Exclusion;
struct Tile {int X,Y,SpacingM;};
// Score complete 48 m parcels before any stand or observer exists.
// Prefer sustained steep faces and exposed convex ridges. Break ties by
// signed grid order and keep the resulting physical plan for its lifetime.
inline std::vector<Tile> TorTiles(const World& w)
{
    if (!w.Valid() || (!Tors::Matches(w.Field,Recipe,w.Producer,w.Digest) &&
        !Aretes::Matches(w.Field,Recipe,w.Producer,w.Digest))) return {};
    struct Rank {int Points,X,Y,LocalRise;};
    const bool ice=w.Producer==Aretes::Producer;
    std::vector<Rank> order;
    for (int y=-9;y<10;++y)
    for (int x=-9;x<10;++x)
    {
        int sum=0,peak=0,rise=0;
        int low=Half*100,high=0;
        const int halo=ice?2:0;
        for (int j=-halo;j<Cove::Cells+halo;++j)
        for (int i=-halo;i<Cove::Cells+halo;++i)
        {
            const int k=Index(128+West(x,TorRevision)/Step+i,128+South(y)/Step+j);
            const auto& n=w.Nodes[k];
            if (n.Cm<1000 || n.ChannelM<=20.f || n.CoastM<=25.f || n.Bedrock<.35f) continue;
            low=std::min(low,n.Cm);
            high=std::max(high,n.Cm);
            if (ice && i>=0 && i<Cove::Cells && j>=0 && j<Cove::Cells)
                for (int edge:{1,-1,Width,-Width})
                    rise=std::max(rise,int(std::abs(n.Cm-w.HeightCm(k+edge))));
            const auto delta=[&](int d){return std::clamp(w.HeightCm(k+d)-w.HeightCm(k-d),-960.,960.);};
            const int dx=int(delta(1)),dy=int(delta(Width));
            const int steep=(dx*dx+dy*dy)/6400;
            const double crown=4.*n.Cm-w.HeightCm(k+1)-w.HeightCm(k-1)-
                               w.HeightCm(k+Width)-w.HeightCm(k-Width);
            peak=std::max(peak,steep);
            sum+=std::clamp(steep-18,0,132)+int(std::clamp(crown/4.,0.,104.));
        }
        // The two-cell halo carries a long escarpment across its
        // tile boundary. Include the entire vertical section, so a
        // polished wall can rank alongside short near-vertical breaks.
        if (sum>=420) order.push_back({ice?sum+6*(high-low)+18*peak:sum+48*peak,x,y,rise});
    }
    std::sort(order.begin(),order.end(),[](Rank a,Rank b){
        if (a.Points!=b.Points) return a.Points>b.Points;
        return a.Y!=b.Y?a.Y<b.Y:a.X<b.X;
    });
    std::vector<Tile> out;
    for (const auto& a:order)
    {
        if (out.size()==(ice?64u:48u)) break;
        // Use one-metre geometry where at least one exposed edge
        // inside the parcel rises faster than 1:1. The wide halo
        // can promote smoother approaches at two metres.
        const bool fine=ice?a.LocalRise>400:out.size()<40;
        out.push_back({a.X,a.Y,fine?1:2});
    }
    std::sort(out.begin(),out.end(),[](Tile a,Tile b){return a.Y!=b.Y?a.Y<b.Y:a.X<b.X;});
    return out;
}

// Cover the exposed faces and their immediate shoulders.
inline bool TorCell(const World& w,int k)
{
    for (int j=-1;j<=2;++j)
    for (int i=-1;i<=2;++i)
    {
        const auto& a=w.Nodes[k+i+Width*j];
        if (a.Cm>=1000 && a.Bedrock>.56f) return true;
    }
    return false;
}

struct Ticket
{
    Stamp Base{}; // Layout is assigned only after the support survey
    std::uint64_t Water=0,Footprints=0;
    int External=-1;
    bool operator==(const Ticket&) const=default;
};

struct Rights
{
    Grant Generation{};
    bool StockAssets=false,ConfirmedSwashLimit=false,NoOtherWater=false;
};

struct Totals
{
    int Boulders=0,Shingle=0,Scarps=0; // Scarps counts pre-thinning sites in the survey window
    int ProtectedWater=0,ProtectedStock=0,ProtectedOther=0,Eligible=0,Unselected=0;
};

namespace Cover
{
enum Reason:std::uint8_t { Water=1,Stone=2,Shingle=4,Scarp=8,External=16 };
inline bool Finite(double v)
{
    return (std::bit_cast<std::uint64_t>(v)>>52 & 2047u)!=2047u;
}

inline int First(double x){return std::max(0,127+int(std::ceil(std::max(-double(Half),x)/Step)));}
inline int Last(double x){return std::min(255,128+int(std::floor(std::min(double(Half),x)/Step)));}
inline bool Valid(Box a)
{
    return Finite(a.MinX) && Finite(a.MaxX) && Finite(a.MinY) && Finite(a.MaxY) &&
        a.MinX<=a.MaxX && a.MinY<=a.MaxY;
}

// Both the pre-placement survey and the final FacesOfRock gate use
// this envelope. Include the full Scarp probe and both V4 display LODs.
inline Box Rib(double x,double y,const Mosaic::Parting& b)
{
    if (!(b.Width>0. && b.Width<=1.361 && b.Height>0. && b.Height<=1.291)) return {1.,1.,0.,0.};
    const double reach=std::max(1.80,std::hypot(1.61*b.Width,.96*b.Height)+.17);
    return {x-reach,y-reach,x+reach,y+reach};
}

// Closed XY extents in island metres, including both owners at a grid
// line. Clip AFTER testing overlap, even for centres outside all tiles.
// The grid is deliberately global. A patch-local search misses supports
// approaching the queried edge from the opposite side.
class Grid
{
    std::vector<std::uint8_t> Bits=std::vector<std::uint8_t>(Count);
    int Remaining=4*1024*1024;
public:
    std::uint8_t Flags(int k) const {return Bits[k];}

    bool Block(Box a,Reason why)
    {
        if (!Valid(a)) return false;
        if (a.MinX>Half || a.MinY>Half || a.MaxX< -Half || a.MaxY< -Half) return true;
        const int x0=First(a.MinX),x1=Last(a.MaxX),y0=First(a.MinY),y1=Last(a.MaxY);
        Remaining-=(x1-x0+1)*(y1-y0+1);
        if (Remaining<0) return false;
        for(int j=y0;j<=y1;++j)
        for(int i=x0;i<=x1;++i) Bits[Index(i,j)]|=why;
        return true;
    }

    bool Around(double x,double y,double r,Reason why)
    {
        return r>0. && Block({x-r,y-r,x+r,y+r},why);
    }

    // Creek.cpp includes tidal sections and both banks. Use the real
    // coarse-cell stencil and require its node and fan counts to match.
    bool Wet(const World& w,const Coast::Rill& r,size_t vertices,size_t indices)
    {
        std::vector<std::uint8_t> marks(Count);
        Unwritten::Ground::FBedLayout region(marks);
        for(int k=1;k<r.Count;++k)
        {
            const auto& a=r.Path[k-1];
            const auto& b=r.Path[k];
            const double pad=std::max(r.Width[k-1],r.Width[k])+.09+
                std::min(3.,1.54*std::max(r.Apron[k-1],r.Apron[k])+.11)+1.36+r.Pitch;
            const int x0=int(std::floor((std::min(a.X,b.X)-pad)/Step));
            const int y0=int(std::floor((std::min(a.Y,b.Y)-pad)/Step));
            const int x1=int(std::floor((std::max(a.X,b.X)+pad)/Step));
            const int y1=int(std::floor((std::max(a.Y,b.Y)+pad)/Step));
            for(int j=y0;j<=y1;++j)
            for(int i=x0;i<=x1;++i) region.Include(i,j);
        }
        if (!region.Finish(r.Divisions) || size_t(region.Indices)!=indices ||
            size_t(Count+region.Nodes+region.Fans)!=vertices) return false;
        for(int j=0;j<Width-1;++j)
        for(int i=0;i<Width-1;++i)
        {
            const int k=Index(i,j);
            bool low=false,wet=false;
            for (int t:{k,k+1,k+Width,k+Width+1})
            {
                const auto& p=w.Nodes[t];
                // On a planar triangle the minimum is at a vertex.
                low|=p.Cm<=120;
                wet|=p.Cm<=500 || p.CoastM<=24.f || p.ChannelM<=18.f;
            }
            if (wet) Bits[k]|=Water;
            if (!low && !region.IsPatch(k) && !region.NeedsFan(k)) continue;
            // A 4 m extension plus closed-edge ownership holds two full
            // neighbouring cells, covering the BedAt key and any Scarp
            // probe or support whose position depends on the fitted bed.
            const double x=X(k),y=Y(k);
            if (!Block({x-Step,y-Step,x+2*Step,y+2*Step},Water)) return false;
        }
        return true;
    }

    bool Rocks(const World& w,const Coast::Rill& r,Totals& out)
    {
        const auto z=[&](int k){return w.HeightCm(k);};
        for (int j=-93;j<93;++j)
        for (int i=-93;i<93;++i)
        {
            Coast::StoneSite s;
            if (!Coast::BoulderAt(w.Field,i,j,true,z,s) || !BoulderSupported(Recipe,s,z)) continue;
            // Actual SM_BoulderFit local box, in metres. Bound the same
            // rotated broad-phase sphere as LivingLandscape::IndexRocks
            // and protect the stock seating tolerance. Sink is vertical.
            const double yaw=s.Yaw*std::numbers::pi/180.,roll=s.Roll*std::numbers::pi/180.;
            const double u=-.022149391174316406*s.Scale;
            const double v=-.07550971984863281*s.ScaleY*std::cos(roll)+
                .09458621978759766*s.ScaleZ*std::sin(roll);
            const double radius=.20+std::max({s.Scale,s.ScaleY,s.ScaleZ})*
                std::hypot(1.1020941162109375,.834791030883789,.8763725280761719);
            if (!Around(s.X+u*std::cos(yaw)-v*std::sin(yaw),
                        s.Y+u*std::sin(yaw)+v*std::cos(yaw),radius,Stone)) return false;
            ++out.Boulders;
        }
        bool valid=true;
        Coast::ScatterShingle(w.Field,r,[&](const Coast::Shingle& s)
        {
            // Positioned by the centre of the fitted, nonuniform box.
            valid&=Around(s.X,s.Y,.20+.5*std::hypot(s.Length,s.Width,s.Height),Shingle);
            ++out.Shingle;
        });
        return valid && out.Boulders==(w.Field.Seed==232?1537:w.Producer==Tors::Producer?1883:
            w.Producer==Aretes::Producer?1901:1839) &&
            out.Shingle==(w.Field.Seed==232?1453:956);
    }

    bool Ribs(const World& w,Totals& out,std::span<const Tile> tiles={})
    {
        // Reserve every possible stock rib BEFORE the 1200 cap, stone,
        // flood and forest rejection. No competing placement pass. A
        // fitted probe cannot affect a dry cell beyond Wet's collar.
        constexpr double pitch=double(Half)/144;
        const auto bed=[&](double x,double y)
        {
            if (!(x>=-Half && x<Half && y>=-Half && y<Half)) return -100.;
            const auto p=Coast::RillFace(x/Step,y/Step);
            const int k=Index(p.X+128,p.Y+128);
            return .01*p.At(w.HeightCm(k),w.HeightCm(k+p.Step),w.HeightCm(k+Width*p.Step));
        };
        auto reserve=[&](int i,int j)
        {
            const double x=(i+Coast::Unit(w.Field.Seed,i,j,985))*pitch;
            const double y=(j+Coast::Unit(w.Field.Seed,i,j,986))*pitch;
            const auto b=Mosaic::Bedding(w.Field,i,j,x,y,bed);
            if (!b.Width) return true;
            if (!Block(Rib(x,y,b),Scarp)) return false;
            ++out.Scarps;
            return true;
        };
        if (tiles.empty())
        {
            // Full reference walk for checking maps without any pruning.
            for (int j=-144;j<144;++j)
            for (int i=-144;i<144;++i) if (!reserve(i,j)) return false;
            return true;
        }

        // Any eligible support fits within 3 m of its site, including
        // both display LODs. Round the enlarged interval out to entire
        // jitter cells before evaluating the original immutable sites.
        // A site spanning patches is evaluated once and blocks globally.
        constexpr double reach=3.;
        static_assert((1.61*1.361)*(1.61*1.361)+(.96*1.291)*(.96*1.291)<(reach-.17)*(reach-.17));
        std::vector<std::uint64_t> visited(288*288/64);
        for (auto tile:tiles)
        {
            if (tile.X< -10 || tile.X>=10 || tile.Y< -9 || tile.Y>=10) return false;
            const int x=West(tile.X,(w.Producer==Tors::Producer || w.Producer==Aretes::Producer)?TorRevision:Revision),y=South(tile.Y);
            auto first=[&](int a){return std::max(-144,int(std::floor((a-reach)/pitch))-1);};
            auto last=[&](int a){return std::min(143,int(std::floor((a+Span+reach)/pitch))+1);};
            const int x0=first(x),x1=last(x),y0=first(y),y1=last(y);
            for(int j=y0;j<=y1;++j)
            for(int i=x0;i<=x1;++i)
            {
                const int k=(j+144)*288+i+144;
                auto& word=visited[k/64];
                const auto bit=std::uint64_t(1)<<(k%64);
                if (word&bit) continue;
                word|=bit;
                if (!reserve(i,j)) return false;
            }
        }
        return true;
    }
};
}

template<class Position>
struct Candidate
{
    Ticket Source{};
    Stamp Identity{};
    Totals Counts{};
    Surface<Position> Floor;
    // A single signed fit can stage several alternatives. Core must
    // supply its selected final stamp independently of the candidate.
    bool Current(const Ticket& live,const Stamp& selected) const
    {
        return Source==live && Identity==selected && Floor.Current(selected);
    }

    // A second gate for consumers qualified on stock geometry only.
    // Test the entire support, never just the transform's containing face.
    // Preserved does not assert a canonical 4 m floor on a creek or fan.
    bool Preserved(const Ticket& live,const Stamp& selected,Box a) const
    {
        if (!Current(live,selected) || !Cover::Valid(a) || a.MinX< -Half || a.MinY< -Half ||
            a.MaxX>Half || a.MaxY>Half) return false;
        const auto index=Floor.CellOffsets();
        for(int j=Cover::First(a.MinY);j<=Cover::Last(a.MaxY);++j)
        for(int i=Cover::First(a.MinX);i<=Cover::Last(a.MaxX);++i)
        {
            const auto first=Floor.Parent(index[j*(Width-1)+i]);
            if (!first || first->Count!=3) return false;
        }
        return true;
    }
};

class Survey
{
    struct Section {double X,Y,Z,Along,Width,Apron,Stone,Turn,Focus,Tangent;};
    Ticket Source{};
    std::vector<Section> Signed;
    std::vector<Coast::ChannelRock> Obstacles;

    bool SameFit(const Coast::Rill& r) const
    {
        const int mouth=int(Signed.size())-1;
        if (mouth<3 || r.Count!=mouth+1+(Source.Base.Seed==232?11:10) ||
            r.Count>Coast::BendCapacity || r.Rocks.size()!=Obstacles.size() ||
            r.Cell!=Step || r.Divisions!=16 || r.Pitch!=.25 || !r.SmoothBed || !r.Shelves) return false;
        for (size_t i=0;i<Obstacles.size();++i)
        {
            const auto& a=Obstacles[i];const auto& b=r.Rocks[i];
            if (a.X!=b.X || a.Y!=b.Y || a.U!=b.U || a.V!=b.V || a.A!=b.A ||
                a.B!=b.B || a.Top!=b.Top) return false;
        }
        for(int k=0;k<=mouth;++k)
        {
            const auto& a=Signed[k];
            const auto& b=r.Path[k];
            if (a.X!=b.X || a.Y!=b.Y || a.Z!=b.Z || a.Along!=b.Along ||
                a.Width!=r.Width[k] || a.Apron!=r.Apron[k] || a.Turn!=r.Turn[k] ||
                a.Stone!=r.Stone[k] || a.Focus!=r.FlowFocus[k] || a.Tangent!=r.HalfTurnTangent[k]) return false;
        }
        const auto& a=Signed[mouth];const auto& b=Signed[mouth-3];
        const double d=std::hypot(a.X-b.X,a.Y-b.Y);
        if (!(d>0.)) return false;
        for(int k=mouth+1;k<r.Count;++k)
        {
            const double run=1.25*(k-mouth);
            const auto& t=r.Path[k];
            if (!(std::abs(t.X-a.X-run*(a.X-b.X)/d)<1.e-7 &&
                std::abs(t.Y-a.Y-run*(a.Y-b.Y)/d)<1.e-7 && std::abs(t.Z+.012*run)<1.e-7 &&
                std::abs(t.Along-a.Along-run)<1.e-7 && r.Apron[k]==a.Apron &&
                r.Stone[k]==a.Stone && r.Turn[k]==0. && r.FlowFocus[k]==0. && r.HalfTurnTangent[k]==0. &&
                std::abs(r.Width[k]-std::min(Coast::Rill::MaxWidth-.09,a.Width+.042*run))<1.e-7))
                return false;
        }
        return true;
    }

public:
    // Call at the existing signed fit check. Layout must still be zero.
    // No spans or object pointers escape this call.
    static std::optional<Survey> Capture(const World& w,const Ticket& key,
        const Coast::Rill& r,const Coast::Discharge& q,Uplands::Survey* report=nullptr)
    {
        const auto& id=key.Base;
        if (!w.Valid() || !key.Water || !key.Footprints || key.External<0 || key.External>32768 ||
            !id.Lifetime || !id.Geometry || !id.Exclusions || id.Authored!=1 || id.Layout ||
            id.RecipeVersion!=Recipe || (id.Version!=Revision && !(id.Version==HeadwallRevision &&
            Corries::Matches(w.Field,Recipe,w.Producer,w.Digest)) && !(id.Version==TorRevision &&
            Tors::Matches(w.Field,Recipe,w.Producer,w.Digest)) && !(id.Version==AreteRevision &&
            Aretes::Matches(w.Field,Recipe,w.Producer,w.Digest))) || id.WorldId==Guid{} ||
            id.Seed!=w.Field.Seed || id.Producer!=w.Producer || id.Digest!=w.Digest ||
            !(id.WalkGrade>0. && id.WalkGrade<10.) || w.Course.Count>Coast::CreekRoute::Capacity ||
            r.Count<4 || r.Count>Coast::BendCapacity || !Cover::Finite(q.Rate)) return {};
        for (int k=0;k<w.Course.Count;++k)
            if (w.Course.Points[k].Index<0 || w.Course.Points[k].Index>=Count) return {};
        const auto signedFit=id.Version==AreteRevision?Aretes::Inspect(w.Field,Recipe,w,r,q):
            id.Version==TorRevision?Tors::Inspect(w.Field,Recipe,w,r,q):
            id.Seed==232?Corries::Inspect(w.Field,Recipe,w,r,q):Till::Inspect(w.Field,Recipe,w,r,q);
        if (!signedFit) return {};
        for (size_t i=0;i<q.Supply.size();++i)
            if (!Cover::Finite(q.Supply[i]) || !Cover::Finite(q.Gains[i])) return {};
        Survey out;
        out.Source=key;
        out.Obstacles.assign(r.Rocks.begin(),r.Rocks.end());
        out.Signed.reserve(r.Count);
        for (int i=0;i<r.Count;++i)
        {
            const auto& p=r.Path[i];
            out.Signed.push_back({p.X,p.Y,p.Z,p.Along,r.Width[i],r.Apron[i],r.Stone[i],r.Turn[i],
                                  r.FlowFocus[i],r.HalfTurnTangent[i]});
        }
        // Creek.cpp raises the last few fitted levels before building
        // the bed. Match this adjustment only, never permit an XY refit.
        for(int i=r.Count-2;i>=0 && out.Signed[i].Z<.69;--i)
            out.Signed[i].Z=std::max(out.Signed[i].Z,out.Signed[i+1].Z+.002);
        if (report) *report=*signedFit;
        return out;
    }

    // Complete external survey: all original support, road, installation,
    // authored and other reserved footprints, already expanded by the
    // owning system. An engaged empty span explicitly means none.
    // Frozen post-carve buffers are in cm. Reject the WHOLE candidate
    // on failure. Never reuse a stand across a surface identity change.
    template<class Position>
    std::optional<Candidate<Position>> Stage(const World& w,const Ticket& live,Rights rights,
        std::span<const Tile> tiles,std::optional<std::span<const Box>> external,
        const Coast::Rill& r,std::span<const int> faces,std::span<const Position> pos) const
    {
        if (live!=Source || !rights.StockAssets || !rights.ConfirmedSwashLimit || !rights.NoOtherWater ||
            !rights.Generation.FreshUnedited || !rights.Generation.BeforePlacement ||
            !rights.Generation.AllExclusions || !external || external->size()!=size_t(live.External) ||
            tiles.empty() || tiles.size()>MaxPatches || !w.Valid() || w.Field.Radius!=Half ||
            w.Field.Relief!=84. || w.Field.Seed!=live.Base.Seed || w.Digest!=live.Base.Digest ||
            w.Producer!=live.Base.Producer || !SameFit(r)) return {};
        if (RockPlan(live.Base.Version))
        {
            const auto frozen=TorTiles(w);
            if (tiles.size()!=frozen.size()) return {};
            for(size_t i=0;i<tiles.size();++i)
                if (tiles[i].X!=frozen[i].X || tiles[i].Y!=frozen[i].Y ||
                    tiles[i].SpacingM!=frozen[i].SpacingM) return {};
        }
        std::vector<Request> plan;
        plan.reserve(tiles.size());
        Totals stats;
        {
            Cover::Grid grid;
            if (!grid.Wet(w,r,pos.size(),faces.size())) return {};
            for (const auto& a:*external) if (!grid.Block(a,Cover::External)) return {};
            if (!grid.Rocks(w,r,stats) || !grid.Ribs(w,stats,tiles)) return {};
            for (const auto& tile:tiles)
            {
                if (tile.X<(RockPlan(live.Base.Version)?-9:-10) || tile.X>=10 || tile.Y< -9 || tile.Y>=10) return {};
                Request p{tile.X,tile.Y,tile.SpacingM};
                for(int j=0;j<Cove::Cells;++j)
                for(int i=0;i<Cove::Cells;++i)
                {
                    const int k=Index(128+West(tile.X,live.Base.Version)/Step+i,128+South(tile.Y)/Step+j);
                    const auto flags=grid.Flags(k);
                    const bool keep=RockPlan(live.Base.Version) && !TorCell(w,k);
                    p.Coverage[j*Cove::Cells+i]=flags || keep?Cell::Hold:Cell::Clear;
                    if (flags&Cover::Water) ++stats.ProtectedWater;
                    else if (flags&Cover::External) ++stats.ProtectedOther;
                    else if (flags) ++stats.ProtectedStock;
                    else if (keep) ++stats.Unselected;
                    else ++stats.Eligible;
                }
                plan.push_back(p);
            }
        }
        Stamp id=live.Base;
        id.Layout=Layout(plan,id.Version);
        if (!stats.Eligible || !id.Layout) return {};
        auto result=Surface<Position>::Stage(w,id,rights.Generation,plan,faces,pos);
        if (!result || result->Stats().Cells!=stats.Eligible) return {};
        return Candidate<Position>{live,id,stats,std::move(*result)};
    }
};
}
