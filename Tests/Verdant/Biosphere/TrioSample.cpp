// Portable C++20, d042a6d4 + Landscape paired frame outputs. No survey or assets.
// cl /std:c++20 /EHsc /W4 /fp:precise /ISource/UnwrittenLands Tests/Verdant/Biosphere/TrioSample.cpp
// Synthetic immutable owner, real V3 plans, Arbor meshes and LL reader.
// Never use this plane or any of its responses for gameplay admission.
#include "../../Landscape/MixedCells.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>

namespace
{
namespace F=Verdant::Biosphere::ForestTiles;
namespace A=F::MixedModels;
namespace L=Living::MixedFrame;
namespace Probe=Living::MixedTrial;
namespace R=F::Registered;
constexpr F::Ticket Stamp{232,0xface,0x101,0x202,0x203,0x63015556};
constexpr auto Trio=A::Palette::Trio;
constexpr auto Pair=A::Palette::Pair;
constexpr int TileX=-1,TileY=0;

#define TRIO_REQUIRE(expr) do { if (!(expr)) { \
    std::fprintf(stderr,"TRIO failed line %d: %s\n",__LINE__,#expr); \
    std::exit(1); } } while (false)

struct Plane
{
    static double Z(double x,double y){return 36.+x*.125+y*.0625;}
    std::optional<Terra::Province::Triangle> Face(double x,double y) const
    {
        const int i=int(std::floor(x)),j=int(std::floor(y));
        const bool low=(x-i)+(y-j)<=1.;
        const int a=low ? i:i+1,b=low ? j:j+1,d=low ? 1:-1;
        return Terra::Province::Triangle{a,b,d,Z(a,b),Z(a+d,b),Z(a,b+d)};
    }
};
struct FixtureSurface
{
    Plane Land;
    static double Grade(){return std::hypot(.125,.0625);}
    bool Current(const F::Ticket& k) const {return k==Stamp;}
    std::optional<F::Site> Sample(double x,double y) const
    {
        if (std::abs(x)>64. || std::abs(y)>64.) return {};
        const double edge=.5+x/160.-y/400.;
        return F::Site{Plane::Z(x,y),Grade(),150.,40.,.72,.16,.55,.32,.62,.28,
            .02,9.,112.,.81-.24*edge,.10+.25*edge,.38,.52,.50,.68,.12,.65};
    }
    std::optional<F::Disk> Footprint(double x,double y,double r) const
    {
        if (!Sample(x,y) || !(r>0. && r<=8.)) return {};
        const double rise=r*Grade();
        return F::Disk{Plane::Z(x,y),Grade(),rise,rise,.72,.16,40.-r,150.-r};
    }
    std::optional<bool> Clear(const F::Ticket& k,const F::Query& q) const
    {
        if (!Current(k)) return {};
        return q.HighWaterRadiusM<40. && q.Candidate.Solid;
    }
};

struct Input {int I,J;unsigned Form,Binding;double Scale,Yaw,Maturity;};
// One 16 m subcell of owner (-1,0). Same logical centre indices in
// ascending signed order. No terrain solve and no density comparison.
constexpr std::array<Input,4> Sites{{
    {-5,0,101,0,.900, 17.1,.33},
    {-1,0,202,1,1.02, 91.7,.70},
    {-5,4,203,1,.978,188.3,.48},
    {-1,4,302,2,1.06,359.9,.80}
}};
struct Fixture
{
    std::array<F::Row,Sites.size()> Rows{};
    std::array<A::Record,Sites.size()> Records{};
    A::Batch Read() const {return {Stamp,TileX,TileY,Rows,Records,Trio};}
    explicit Fixture(const FixtureSurface& src)
    {
        auto work=std::make_unique<A::Preflight::Storage>(TileX,TileY,Trio);
        for (unsigned i=0;i<Sites.size();++i)
        {
            const auto& q=Sites[i];
            const double x=F::Position(Stamp.Seed,q.I,q.J,false),y=F::Position(Stamp.Seed,q.I,q.J,true);
            const auto site=src.Sample(x,y);
            TRIO_REQUIRE(site && F::Detail::Valid(*site));
            TRIO_REQUIRE(std::floor(x/16.)==-1 && std::floor(y/16.)==0);
            auto& r=Rows[i];
            r.Tree={F::Id(Stamp.Seed,q.I,q.J),q.Form,x,y,site->Z,q.Scale,q.Yaw};
            r.Growth={site->Exposure,q.Maturity};
            TRIO_REQUIRE(work->Observe(src,*site,r,q.I,q.J));
            const auto shape=L::Species(q.Form,q.Binding);
            TRIO_REQUIRE(shape);
            r.Mount=q.Form==101 ? F::Seat::Canopy101 : F::Seat::Bankwood;
            if (q.Form==101)
                if (const auto* slot=F::Art::SpireFor(q.Form,r.Tree.Id,site->Exposure,q.Maturity)) r.Slot=slot->Slot;
            r.Solid=true;r.Grade=site->Grade;r.RootM=1.15*q.Scale;
            r.HeightM=shape->HeightM*q.Scale;
            r.CrownM=shape->CrownM*q.Scale;
            for (unsigned j=0;j<i;++j)
                TRIO_REQUIRE(!F::Conflict(r,Rows[j]) && Rows[j].Tree.Id<r.Tree.Id);
        }
        for (unsigned i=0;i<Sites.size();++i)
        {
            const auto& q=Sites[i];
            const unsigned cell=unsigned((q.J-TileY*F::Cells)*F::Cells+q.I-TileX*F::Cells);
            TRIO_REQUIRE(work->Keep(Rows[i],cell,i));
            Records[i]=work->Plans[i];
        }
    }
};

void Capture(const FixtureSurface& src,L::Roster& owner)
{
    const Fixture original(src);
    const auto b=original.Read();
    TRIO_REQUIRE(!owner.Capture(Stamp,src,b,Pair) && !owner.Reader());
    auto stale=Stamp;
    ++stale.Ecology;
    TRIO_REQUIRE(!A::Certified::Bind(stale,src,b,Trio));
    auto shortList=b;
    shortList.Models=b.Models.first(3);
    TRIO_REQUIRE(!A::Certified::Bind(Stamp,src,shortList,Trio));
    TRIO_REQUIRE(!A::Certified::Bind(Stamp,src,b,Pair));
    auto incomplete=original;
    incomplete.Records[3]=A::Record{};
    TRIO_REQUIRE(!A::Certified::Bind(Stamp,src,incomplete.Read(),Trio));
    incomplete.Records[3]=original.Records[1];
    TRIO_REQUIRE(!A::Certified::Bind(Stamp,src,incomplete.Read(),Trio));
    TRIO_REQUIRE(Probe::Inspect(owner,Stamp,src,b,Trio) && owner.Reader());
    TRIO_REQUIRE(!owner.Capture(Stamp,src,b,Trio));
} // The source arrays are now gone. Only the immobile LL copy remains.

// Independent margins after the signed 24 mm reserve. The closing
// boundary is the guarded tip of a crown, not its origin or a trunk.
struct Edge : FixtureSurface
{
    enum Case {ClearBoth,Closed,Unknown,MissingCrown,ChangedWorld};
    Case Mode;
    double Boundary;
    mutable unsigned Surveys{},Masks{};
    mutable bool Live=true;
    Edge(Case mode,const F::Row& row):Mode(mode),Boundary(row.Tree.X+row.SweepM()+.00025){}
    bool Current(const F::Ticket& k) const {return Live && FixtureSurface::Current(k);}
    std::optional<F::Disk> Footprint(double x,double y,double radius) const
    {
        ++Surveys;
        if (Mode==MissingCrown && x+radius+(F::GuardM-.002)>=Boundary) return {};
        return FixtureSurface::Footprint(x,y,radius);
    }
    std::optional<bool> Clear(const F::Ticket& k,const F::Query& q) const
    {
        ++Masks;
        if (q.Candidate.Tree.X+q.Candidate.SweepM()>=Boundary)
        {
            if (Mode==Closed) return false;
            if (Mode==Unknown) return {};
            if (Mode==ChangedWorld) Live=false;
        }
        return FixtureSurface::Clear(k,q);
    }
};

void ProbeEdge(const A::Certified& owner,unsigned i,std::uint64_t key,
               const F::Row& row,const R::Measurement& actual)
{
    auto packed=actual.Visual;
    packed.Pivot.X+=.0005;
    packed.Pivot.Z=Plane::Z(packed.Pivot.X,packed.Pivot.Y);
    TRIO_REQUIRE(R::Fits(row.Tree,packed,row.CrownM,row.HeightM));
    const Edge clear(Edge::ClearBoth,row);
    TRIO_REQUIRE(owner.RegisteredBoth(Stamp,clear,i,key,actual,packed));
    TRIO_REQUIRE(clear.Surveys==4 && clear.Masks==2);
    for (auto mode:{Edge::Closed,Edge::Unknown,Edge::MissingCrown,Edge::ChangedWorld})
    {
        const Edge single(mode,row);
        TRIO_REQUIRE(owner.RegisteredAt(Stamp,single,i,key,actual));
        const Edge pair(mode,row);
        TRIO_REQUIRE(!owner.RegisteredBoth(Stamp,pair,i,key,actual,packed));
        TRIO_REQUIRE(pair.Surveys==4 && pair.Masks==(mode==Edge::MissingCrown ? 1u : 2u));
        auto reverse=actual;
        reverse.Visual=packed;
        const Edge first(mode,row);
        TRIO_REQUIRE(!owner.RegisteredBoth(Stamp,first,i,key,reverse,actual.Visual));
        TRIO_REQUIRE(first.Surveys==2);
    }
    auto unsound=actual;
    unsound.Body->Axis.Z=.9998;
    TRIO_REQUIRE(!owner.RegisteredBoth(Stamp,clear,i,key,unsound,packed));
    auto raised=packed;
    raised.Pivot.Z+=.0002;
    TRIO_REQUIRE(R::Fits(row.Tree,raised,row.CrownM,row.HeightM));
    TRIO_REQUIRE(!owner.RegisteredBoth(Stamp,clear,i,key,actual,raised));
}

void Exercise(const FixtureSurface& src,const L::Roster& owner)
{
    const auto b=owner.Read();
    const auto* bound=owner.Reader();
    TRIO_REQUIRE(bound && b.Set==Trio && b.Rows.size()==Sites.size() && b.Models.size()==Sites.size());
    A::Spruce::Mesh mesh;
    unsigned emitted[3]{};
    for (unsigned i=0;i<Sites.size();++i)
    {
        const auto& row=b.Rows[i];
        const auto& t=row.Tree;
        const auto key=A::Serial(b.Models[i]);
        const auto material=Sites[i].Binding;
        TRIO_REQUIRE(t.Form==Sites[i].Form && key && b.Binding(i)==material);
        TRIO_REQUIRE(A::FullDisc(row,Trio) && b.Matches(Stamp,i,t.Id,key));
        TRIO_REQUIRE(bool(b.BirchAt(i))==(material==2));
        // Synthetic physical body matched to the nominal pose. Both
        // visual measurements below come from the actual emitted rings.
        const auto frame=R::Basis(t);
        R::Measurement m{t.Id,t.Form,row.Mount,row.Slot,frame,
            R::Capsule{{t.X+.04*frame.X.X-.02*frame.Y.X,t.Y+.04*frame.X.Y-.02*frame.Y.Y,
                t.Z+1.99*t.Scale},{0.,0.,1.},.16*t.Scale,4.67*t.Scale}};
        ProbeEdge(*bound,i,key,row,m);
        for (unsigned lod=0;lod<4;++lod)
        {
            const auto out=bound->Emit(Stamp,src,i,lod,mesh);
            TRIO_REQUIRE(out && unsigned(out->Material)==material && mesh.Lod==lod);
            TRIO_REQUIRE(mesh.Id==t.Id && mesh.Key==key && out->Phase==double((key>>32)&1023ull)/1024.);
            for (auto index:mesh.Indices) TRIO_REQUIRE(index<mesh.Vertices.size());
            R::Frame native{},packed{};
            TRIO_REQUIRE(Probe::Emitted(b,i,*out,mesh,&native,&packed));
            auto measured=m;
            measured.Visual=native;
            TRIO_REQUIRE(bound->RegisteredBoth(Stamp,src,i,key,measured,packed));
            auto wrong=*out;
            wrong.Material=static_cast<A::Tissue>((material+1)%3);
            TRIO_REQUIRE(!Probe::Emitted(b,i,wrong,mesh));
            wrong=*out;wrong.Phase=out->Phase<.5 ? out->Phase+.5 : out->Phase-.5;
            TRIO_REQUIRE(!Probe::Emitted(b,i,wrong,mesh));
            TRIO_REQUIRE(!Probe::Emitted(b,(i+1)%Sites.size(),*out,mesh));
            ++emitted[material];
        }
        TRIO_REQUIRE(bound->RegisteredAt(Stamp,src,i,key,m));
        m.Visual.Pivot.X+=.003;
        TRIO_REQUIRE(!bound->RegisteredAt(Stamp,src,i,key,m));
        m.Visual=frame;m.Body->Centre.Y+=.003;
        TRIO_REQUIRE(!bound->RegisteredAt(Stamp,src,i,key,m));
        auto stale=Stamp;
        ++stale.Water;
        TRIO_REQUIRE(!bound->Emit(stale,src,i,0,mesh));
        TRIO_REQUIRE(!mesh.Id && !mesh.Key && mesh.Vertices.empty() && mesh.Indices.empty());
    }
    TRIO_REQUIRE(emitted[0]==4 && emitted[1]==8 && emitted[2]==4);
    std::puts("TRIO sample PASS synthetic=1 spruce=4 maple=8 birch=4 tiers=4 paired=16 native=0");
}
}

int main()
{
    const FixtureSurface src{};
    auto owner=std::make_unique<L::Roster>();
    Capture(src,*owner);
    Exercise(src,*owner);
    return 0;
}
