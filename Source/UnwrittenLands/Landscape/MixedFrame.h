#pragma once
#include "SpruceFrame.h"
#include "../Verdant/Biosphere/ProvinceModelMesh.h"

// Optional new ecology only. No change to the A55-only control. A single
// immobile roster owns the complete sealed ticket and both spans. Keep it
// alive through active, in-flight and retired cells and their fences.
namespace Living::MixedFrame
{
namespace S=SpruceFrame;
namespace F=S::F;
namespace A=F::MixedModels;
namespace M=S::M;
namespace R=F::Registered;
using Key=F::Ticket;
using Palette=A::Palette;
using U64=S::U64;

class Roster
{
    std::array<F::Row,F::MaxRows> Rows{};
    std::array<A::Record,F::MaxRows> Models{};
    std::optional<A::Certified> Grant;
    Key Ticket{};
    Palette Set=Palette::Pair;
    int X{},Y{};
    unsigned Size{};
public:
    Roster()=default;
    Roster(const Roster&)=delete;
    Roster& operator=(const Roster&)=delete;
    A::Batch Read() const
    {
        if (!Grant) return {};
        return {Ticket,X,Y,{Rows.data(),Size},{Models.data(),Size},Set};
    }
    const A::Certified* Reader() const {return Grant ? &*Grant : nullptr;}
    template<class Source>
    bool Capture(const Key& k,const Source& source,const A::Batch& b,Palette expected=Palette::Pair)
    {
        if ((expected!=Palette::Pair && expected!=Palette::Trio) || b.Set!=expected ||
            Ticket.Valid() || !k.Valid() || b.Key!=k || !source.Current(k) ||
            !F::Inside(b.X,b.Y) || b.Rows.size()!=b.Models.size() || b.Rows.size()>F::MaxRows) return false;
        Ticket=k; Set=expected; X=b.X; Y=b.Y; Size=unsigned(b.Rows.size());
        std::copy(b.Rows.begin(),b.Rows.end(),Rows.begin());
        std::copy(b.Models.begin(),b.Models.end(),Models.begin());
        const A::Batch owned{Ticket,X,Y,{Rows.data(),Size},{Models.data(),Size},Set};
        Grant=A::Certified::Bind(k,source,owned,expected);
        return Grant.has_value();
    }
};

// Exact 5x5 subset of the existing 20x20 owned cells, including vetoes.
// No thinning, camera-selected eligibility or copying the whole tile per cell.
static_assert(F::Cells==20 && F::TileM==64.);
inline constexpr unsigned Capacity=25;

// Presentation only. The host supplies real current views in the same
// island frame after the final upload fence. Use committed hysteresis.
// A finer, already paid-for mesh is safe if the observer moved away.
enum class Readiness { Invalid,UnpricedView,TooCoarse,Usable };
inline Readiness ViewCharge(unsigned batches,U64 charged,std::size_t eyes)
{
    if (!eyes || !batches || charged<batches) return Readiness::Invalid;
    return eyes<=charged/batches ? Readiness::Usable : Readiness::UnpricedView;
}
inline Readiness Adequate(const F::Row& row,U64 key,std::span<const S::View> views,
                          S::Quality quality,unsigned proposed,std::optional<unsigned> visible)
{
    const auto required=S::Detail(row,key,views,quality,visible);
    if (!required || proposed>3) return Readiness::Invalid;
    return proposed>*required ? Readiness::TooCoarse : Readiness::Usable;
}
// Exact authored bounds, never a fallback based on a nonzero binding.
struct Shape {double CrownM,DepthM,HeightM;};
inline std::optional<Shape> Species(unsigned form,unsigned binding)
{
    if (binding==0 && form==101)
        return Shape{M::Plan::CrownM,M::Plan::DepthM,M::Plan::HeightM};
    if (binding==1)
        if (const auto* p=A::Maple::Find(form)) return Shape{p->CrownM,p->DepthM,p->HeightM};
    if (binding==2)
        if (const auto* p=A::Birch::Find(form)) return Shape{p->CrownM,p->DepthM,p->HeightM};
    return {};
}
struct Item
{
    unsigned Index,Lod,Binding;
    bool operator==(const Item&) const=default;
};
class Choice
{
    const Roster* Owner=nullptr;
    std::array<Item,Capacity> Items{};
    unsigned Size{};
    int X{},Y{};
public:
    int CellX() const {return X;}
    int CellY() const {return Y;}
    const Roster* Tile() const {return Owner;}
    std::span<const Item> Orders() const {return {Items.data(),Size};}

    // First visit uses a null visible. A subsequent pass must refer to
    // the very same immutable owner and committed, not requested, tiers.
    bool Select(const Roster& tile,int x,int y,std::span<const S::View> views,
                S::Quality quality,const Choice* visible)
    {
        const auto b=tile.Read();
        if (Owner || !b.Key.Valid() || views.empty() ||
            x<4*b.X || x>=4*b.X+4 || y<4*b.Y || y>=4*b.Y+4 ||
            (visible && (visible->Owner!=&tile || visible->X!=x || visible->Y!=y))) return false;
        unsigned n=0;
        for (unsigned i=0;i<b.Rows.size();++i)
        {
            const auto& r=b.Rows[i];
            if (!A::Required(r,b.Set)) continue;
            const auto& t=r.Tree;
            if (std::floor(t.X/16.)!=x || std::floor(t.Y/16.)!=y) continue;
            if (n>=Capacity || (visible && (n>=visible->Size || visible->Items[n].Index!=i))) return false;
            const auto serial=A::Serial(b.Models[i]);
            if (!b.Matches(b.Key,i,t.Id,serial)) return false;
            std::optional<unsigned> previous;
            if (visible) previous=visible->Items[n].Lod;
            const auto lod=S::Detail(r,serial,views,quality,previous);
            const auto binding=b.Binding(i);
            if (!lod || !binding || !Species(t.Form,*binding) ||
                (*binding==2 && b.Set!=Palette::Trio) || !A::FullDisc(r,b.Set)) return false;
            Items[n++]={i,*lod,*binding};
        }
        if (visible && visible->Size!=n) return false;
        X=x; Y=y; Size=n; Owner=&tile;
        return true;
    }
    Readiness Review(std::span<const S::View> views,S::Quality quality,const Choice* visible) const
    {
        if (!Owner || !Size ||
            (visible && (visible->Owner!=Owner || visible->X!=X || visible->Y!=Y || visible->Size!=Size)))
            return Readiness::Invalid;
        const auto b=Owner->Read();
        for (unsigned i=0;i<Size;++i)
        {
            const auto& item=Items[i];
            std::optional<unsigned> prior;
            if (visible)
            {
                const auto& committed=visible->Items[i];
                if (committed.Index!=item.Index || committed.Binding!=item.Binding) return Readiness::Invalid;
                prior=committed.Lod;
            }
            const auto state=Adequate(b.Rows[item.Index],A::Serial(b.Models[item.Index]),views,
                                      quality,item.Lod,prior);
            if (state!=Readiness::Usable) return state;
        }
        return Readiness::Usable;
    }
    bool Same(const Choice& other) const
    {
        return Owner && Owner==other.Owner && X==other.X && Y==other.Y && Size==other.Size &&
            std::equal(Items.begin(),Items.begin()+Size,other.Items.begin());
    }
};

// V3 supplies the phase for each material. Do not add it to
// Basis::Phase or use the incoming order as a new random seed.
inline bool Channel(unsigned binding,const A::Output& offer,const S::Basis& basis)
{
    return offer.Phase==basis.Phase &&
        ((binding==0 && offer.Material==A::Tissue::Spruce) ||
         (binding==1 && offer.Material==A::Tissue::SugarMaple) ||
         (binding==2 && offer.Material==A::Tissue::Birch));
}

// Read the known grip stations from the actual section, never from the
// proposed row or wind's half precision world-centre estimate. Get returns
// uncompressed UV1.xy, UV2.x and a measured island-space position, all cm.
struct Sample { R::Vector Local,Island; };
inline R::Vector Difference(R::Vector a,R::Vector b)
{
    return {a.X-b.X,a.Y-b.Y,a.Z-b.Z};
}
inline R::Vector Times(R::Vector v,double k){return {v.X*k,v.Y*k,v.Z*k};}

inline constexpr unsigned GripSides[]={20,10,7,4};
template<class Read>
std::optional<R::Frame> Observe(unsigned lod,unsigned length,const Read& get)
{
    if (lod>=4) return {};
    const unsigned n=GripSides[lod],stride=n+1;
    if (length<8*stride) return {};
    const unsigned a=n/3,b=(2*n)/3;
    const Sample o=get(4*stride),p=get(4*stride+a),q=get(4*stride+b),h=get(7*stride);
    const auto grip=[&](const Sample& s,unsigned j,double z)
    {
        const double angle=6.283185307179586*j/n;
        return R::Distance(s.Local,{4.+16.*std::cos(angle),-2.+16.*std::sin(angle),z})<.0001 &&
            std::isfinite(s.Island.X+s.Island.Y+s.Island.Z);
    };
    if (!grip(o,0,56.) || !grip(p,a,56.) || !grip(q,b,56.) || !grip(h,0,128.)) return {};
    const auto u=Difference(p.Local,o.Local),v=Difference(q.Local,o.Local);
    const auto m=Difference(p.Island,o.Island),w=Difference(q.Island,o.Island);
    const double det=u.X*v.Y-u.Y*v.X;
    if (!(std::abs(det)>400.)) return {};
    const auto x=Times(Difference(Times(m,v.Y),Times(w,u.Y)),1./det);
    const auto y=Times(Difference(Times(w,u.X),Times(m,v.X)),1./det);
    const auto z=Times(Difference(h.Island,o.Island),1./72.);
    const auto base=Difference(Difference(Difference(o.Island,Times(x,20.)),Times(y,-2.)),Times(z,56.));
    return R::Frame{Times(base,.01),x,y,z};
}

// The four forms share a lower shaft. Keep two additional local points
// from the actual certified mesh so a valid grip alone cannot stand in
// for a different crown. This is a bounded sample, not a full mesh digest.
struct Witness
{
    U64 Id{},Serial{};
    unsigned Form{},Lod{},Length{};
    R::Vector Middle{},Last{};
};
inline Witness Remember(const M::Mesh& mesh,unsigned form)
{
    const auto n=mesh.Vertices.size();
    if (mesh.Lod>=4 || n> M::MaxVertices[mesh.Lod] || n<8*(GripSides[mesh.Lod]+1)) return {};
    const auto at=[&](std::size_t i){
        const auto& v=mesh.Vertices[i];
        return R::Vector{v.X,v.Y,v.Z};
    };
    return {mesh.Id,mesh.Key,form,mesh.Lod,unsigned(n),at(n/2),at(n-1)};
}
template<class Read>
std::optional<R::Frame> ReadSpecies(const F::Row& row,U64 key,unsigned binding,unsigned lod,
                                    unsigned length,const Witness& stamp,const Read& get)
{
    const auto& t=row.Tree;
    const auto profile=Species(t.Form,binding);
    if (!profile || !key || !t.Id || lod>=4 || stamp.Id!=t.Id || stamp.Serial!=key ||
        stamp.Form!=t.Form || stamp.Lod!=lod || stamp.Length!=length ||
        length>M::MaxVertices[lod] || !(t.Scale>=.90 && t.Scale<=1.06) ||
        row.Mount!=(binding==0 ? F::Seat::Canopy101 : F::Seat::Bankwood) ||
        !(std::abs(row.CrownM-profile->CrownM*t.Scale)<1.e-8 &&
          std::abs(row.HeightM-profile->HeightM*t.Scale)<1.e-8)) return {};
    const auto frame=Observe(lod,length,get);
    if (!frame || !R::Fits(t,*frame,row.CrownM,row.HeightM)) return {};
    const S::Basis pose(row,key,0,0);
    const auto matches=[&](unsigned i,R::Vector local)
    {
        const auto v=get(i);
        const auto p=pose.Point(local.X,local.Y,local.Z);
        return R::Distance(v.Local,local)<.0001 &&
               R::Distance(v.Island,{p[0],p[1],p[2]})<=.2;
    };
    const unsigned stride=GripSides[lod]+1;
    if (!matches(5*stride,{20.,-2.,80.}) || !matches(6*stride,{20.,-2.,104.}) ||
        !matches(length/2,stamp.Middle) || !matches(length-1,stamp.Last)) return {};
    return frame;
}
}
