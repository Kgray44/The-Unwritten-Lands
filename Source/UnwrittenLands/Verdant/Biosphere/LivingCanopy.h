#pragma once
#include "BeltMix.h"
#include <type_traits>
#include "../Arbor/SpireCrown.h"
#include "../Arbor/Broadleaf.h"

// Temporary read-only view of a frozen Wildwood roster. Island metres.
// Direction 0 = +X, 2 = +Y. Both scores rise towards openings. A score
// is a growth cue, never a new clearance, light measurement or grant.
namespace Verdant::Biosphere::Woodland::LivingCanopy
{
inline constexpr unsigned Revision=1, Count=8922;
inline constexpr std::uint64_t DisplayId=0x2f28620e5b94821dull;
struct Signal
{
    std::uint64_t Id{},Snapshot{};
    std::array<double,8> Light{},Free{};
};
struct Entry
{
    Signal Site;
    Stem Tree;
    unsigned Slot,Ordinal,Index,Display;
    bool Slope;
    double Exposure,Maturity;
};

namespace Sector
{
inline constexpr unsigned Side=2*Wildwood::Limit;
inline constexpr double Radius=4.40*1.06, Beyond=2.80;
static_assert(Side==308 && Count<65536);
// Offsets of 5 or more cells cannot reach either the outer light
// sample or the space probe, including the two Scatter tolerances.
static_assert(3.08*(5.-.92)-.00002>2.*Radius+Beyond &&
              3.08*(5.-.92)-.00002>2.25*Radius+1.50);
inline unsigned Col(std::uint64_t id){return unsigned(id&65535u)-1u;}
inline unsigned Row(std::uint64_t id){return unsigned((id>>16)&65535u)-1u;}
inline bool Same(const Stem& a,const Stem& b)
{
    const auto exact=[](double u,double v){
        return std::bit_cast<std::uint64_t>(u)==std::bit_cast<std::uint64_t>(v);
    };
    return a.Id==b.Id && a.Form==b.Form && exact(a.X,b.X) && exact(a.Y,b.Y) &&
           exact(a.Z,b.Z) && exact(a.Scale,b.Scale) && exact(a.Yaw,b.Yaw);
}
inline Signal Start(const Stem& p,std::uint64_t snapshot)
{
    Signal s{p.Id,snapshot};
    s.Light.fill(1.);s.Free.fill(1.);
    return s;
}
inline double Height(const Stem& t)
{
    return .01*TreeArt::MeshFor(t.Form)->MaxCm[2]*t.Scale;
}
inline double Sweep(const Stem& t){return TreeArt::Find(t.Form)->CrownM*t.Scale;}

// The existing woodland optical profile is sampled at two distances
// along each bearing. Low neighbours beneath the developing crown exert
// less pressure. Reference heights are growth proxies, not art bounds.
inline void Add(Signal& s,const Stem& p,const Stem& q)
{
    if (p.Id==q.Id) return;
    const double dx=q.X-p.X,dy=q.Y-p.Y,d2=dx*dx+dy*dy;
    const double r=Sweep(p),b=Sweep(q),limit=r+Beyond+b;
    if (d2>limit*limit) return; // .25*b+1.50 < Beyond
    const double h=Height(p);
    const double overlap=Coast::Ramp(.30*h,.78*h,q.Z-p.Z+Height(q));
    if (!(overlap>0.)) return;
    const auto age=TreeArt::Find(q.Form)->Class;
    const double factor=age==TreeArt::Age::Sapling ? .19 : age==TreeArt::Age::Young ? .73 : 1.;
    const double weight=overlap*factor*(q.Form==103 ? .49 : q.Form/100==1 ? .89 : q.Form==302 ? .69 : .81);
    constexpr double d=.7071067811865475244;
    constexpr double axis[8]={1.,d,0.,-d,-1.,-d,0.,d};
    for (unsigned j=0;j<8;++j)
    {
        const double projection=dx*axis[j]+dy*axis[(j+6)%8];
        const auto occlusion=[&](double at){
            return 1.-Coast::Ramp(.04*b*b,1.56*b*b,d2+at*(at-2.*projection));
        };
        s.Light[j]*=1.-weight*(.5*occlusion(r)+.5*occlusion(r+1.50));
        const double chord=b*b-(d2-projection*projection);
        if (chord<0.) continue;
        const double half=std::sqrt(chord);
        if (projection+half<=0.) continue;
        const double space=Unit((projection-half-.4*r)/(.6*r+Beyond));
        s.Free[j]=std::min(s.Free[j],1.-overlap*(1.-space));
    }
}
}

class Key
{
    const World* Land=nullptr;
    const Canopy* Trees=nullptr;
    std::uint64_t Stamp=0;
    std::array<std::uint16_t,Sector::Side+1> Begin{};
    Key()=default;
    friend std::optional<Key> Bind(const World&,const Canopy&,unsigned,std::uint64_t);
    friend std::optional<Signal> Read(const World&,const Canopy&,const Key&,std::uint64_t);
public:
    bool Current(const World& w,const Canopy& c) const
    {
        return &w==Land && &c==Trees && c.Current(w) && c.Count()==Count && c.Snapshot()==Stamp;
    }
};

// Bind only after the host accepts ForestVersion, art, masks and identity.
// Do not persist the borrowed key or exchange snapshots between targets.
inline std::optional<Key> Bind(const World& w,const Canopy& c,unsigned version,std::uint64_t display)
{
    if ((c.Snapshot()!=0x7a44f0a524e30890ull && c.Snapshot()!=0x37f8dcdcd38c090eull) ||
        version!=2 || display!=DisplayId || w.Field.Seed!=204 || w.Producer!=0x54530107u ||
        w.Digest!=0x845b1ddbu || !c.Current(w) || c.Count()!=Count) return {};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (w.TrialFloor) return {};
#endif
    Key k;
    k.Land=&w;k.Trees=&c;k.Stamp=c.Snapshot();
    unsigned next=0;
    std::uint64_t last=0;
    for (unsigned i=0;i<Count;++i)
    {
        const auto a=c.Parent(i);
        if (!a || a->Id<=last || (a->Id>>32)!=204 || Sector::Col(a->Id)>=Sector::Side ||
            Sector::Row(a->Id)>=Sector::Side || !TreeArt::MeshFor(a->Form) ||
            !(Sector::Sweep(*a)<=Sector::Radius && Sector::Height(*a)>0.)) return {};
        last=a->Id;
        while (next<=Sector::Row(last)) k.Begin[next++]=std::uint16_t(i);
    }
    while (next<=Sector::Side) k.Begin[next++]=std::uint16_t(Count);
    if (!k.Current(w,c)) return {};
    return k;
}

inline std::optional<Signal> Read(const World& w,const Canopy& c,const Key& k,std::uint64_t id)
{
    using namespace Sector;
    if (!k.Current(w,c) || (id>>32)!=204 || Col(id)>=Side || Row(id)>=Side) return {};
    const unsigned x=Col(id),y=Row(id);
    const auto seek=[&](unsigned col,unsigned row){
        unsigned lo=k.Begin[row],hi=k.Begin[row+1];
        while (lo<hi)
        {
            const auto mid=(lo+hi)/2;
            const auto candidate=c.Parent(mid);
            if (!candidate) return Count;
            if (Col(candidate->Id)<col) lo=mid+1;
            else hi=mid;
        }
        return lo;
    };
    const auto p=c.Parent(seek(x,y));
    if (!p || p->Id!=id) return {};
    auto s=Start(*p,k.Stamp);
    for (unsigned j=y>4 ? y-4 : 0;j<=std::min(y+4,Side-1);++j)
        for (unsigned i=seek(x>4 ? x-4 : 0,j);i<k.Begin[j+1];++i)
        {
            const auto q=c.Parent(i);
            if (!q) return {};
            if (Col(q->Id)>x+4) break;
            Add(s,*p,*q);
        }
    if (!k.Current(w,c)) return {};
    return s;
}

// A maple-only pass validates the identical 101 display and ordinal
// sequence, but does not consume spruce light or free-space samples.
struct RosterOnly {};

// Validate the join to the owner's admission order and the six existing
// 101 groups. The visitor stages only. Discard every choice on false.
template<class Match,class Visit>
bool ForEach101(const World& w,const Canopy& c,const Key& k,const BeltMix& plan,
                unsigned displayCount,const Match& match,const Visit& visit)
{
    const auto rows=plan.Rows();
    if (!k.Current(w,c) || displayCount!=Count || rows.size()!=Count) return false;
    unsigned counts[2][3]{};
    for (unsigned i=0;i<Count;++i)
    {
        const auto& row=rows[i];
        const auto& t=row.Tree;
        const auto a=c.Parent(i);
        if (!a || !Sector::Same(*a,t)) return false;
        if (t.Form!=101)
        {
            const auto* crown=TreeArt::CrownFor(t.Form,t.Id);
            if (!match(i,t.Id,row.Slope ? 11000u+t.Form : 4*t.Form+(crown?crown->Slot:0u))) return false;
            continue;
        }
        const double e=row.Growth.Exposure,m=row.Growth.Maturity;
        if (!(e>=0. && e<=1. && m>=0. && m<=1.)) return false;
        const auto* tip=TreeArt::SpireFor(t.Form,t.Id,e,m);
        const unsigned slot=tip ? tip->Slot : 0;
        if (slot>=3) return false;
        const unsigned display=row.Slope ? (slot ? 10000+slot : 407) : 404+slot;
        if (!match(i,t.Id,display)) return false;
        const auto ordinal=counts[row.Slope][slot]++;
        if constexpr (!std::is_same_v<Visit,RosterOnly>)
        {
            const auto site=Read(w,c,k,t.Id);
            if (!site || !visit(Entry{*site,t,slot,ordinal,i,display,row.Slope,e,m})) return false;
        }
        else
        {
            (void)ordinal;
            (void)visit;
        }
    }
    constexpr unsigned expected[2][3]={{399,396,388},{1327,1524,1468}};
    for (unsigned i=0;i<2;++i) for (unsigned j=0;j<3;++j)
        if (counts[i][j]!=expected[i][j]) return false;
    return k.Current(w,c);
}
}
