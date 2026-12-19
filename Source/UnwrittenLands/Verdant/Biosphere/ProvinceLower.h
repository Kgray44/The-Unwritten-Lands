#pragma once
#include "ThicketAccess.h"
#include "../Terra/ProvinceContact.h"
#include "../../Landscape/LowerPlants.h"

namespace Verdant::Biosphere::ForestTiles::Lower
{
namespace Mix=Living::LowerPlants;
namespace U=Thickets;
namespace R=Registered;
inline constexpr unsigned Revision=1, Attempts=6;
static_assert(Mix::Revision==1);
struct Key
{
    U::Key Upper;
    std::uint64_t Colonies{}; // includes sealed thicket manifests and art
    unsigned Tag{}; // nonzero byte assigned exclusively by Core
    bool operator==(const Key&) const=default;
    bool Valid() const {return Upper.Valid() && Colonies && Tag && Tag<256 && Tag!=0x51 && Tag!=0x52 && Tag!=0x56;}
};
struct Plant
{
    U::Shoot Stem;
    double Tall,East,North,ReliefM;
    int StemClass;
};
struct Measurement
{
    std::uint64_t Id;
    unsigned Code;
    int StemClass;
    R::Frame Visual;
    bool HasBody;
};
struct Counts
{
    unsigned Centres{},Sheltered{},Nursed{},AttemptsMade{},Prior{},Unsupported{},Thin{},Lost{},Accepted{};
};
inline R::Frame FrameOf(const Plant& p)
{
    const auto& t=p.Stem.Tree;
    const double inv=1./std::hypot(p.East,p.North,1.),d=1./std::hypot(1.,p.East);
    const R::Vector z{-p.East*inv,-p.North*inv,inv},x{d,0.,p.East*d};
    const auto cross=[](R::Vector a,R::Vector b)
    {
        return R::Vector{a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};
    };
    const auto y=cross(z,x);
    const double angle=t.Yaw*.017453292519943295;
    const double a=std::cos(angle)*t.Scale,b=std::sin(angle)*t.Scale;
    const R::Vector forward{a*x.X+b*y.X,b*y.Y,a*x.Z+b*y.Z};
    return {{t.X,t.Y,t.Z},forward,cross(z,forward),{z.X*p.Tall,z.Y*p.Tall,z.Z*p.Tall}};
}

namespace Colony
{
inline constexpr double Reach=3.20, MaxHoldM=1.16*1.08+GuardM;
inline constexpr unsigned Visits=U::Pocket::Visits, Decisions=U::Pocket::Decisions;
inline constexpr int Side=U::Pocket::Side,Limit=U::Pocket::Limit,Width=U::Pocket::N;
static_assert(Side==8 && Width==12 && Limit==128 && 2.*(Reach+MaxHoldM)<10.);
inline std::uint64_t Address(const Key& k,int i,int j)
{
    return (std::uint64_t(k.Upper.Forest.Seed)<<32)|(std::uint64_t(k.Tag)<<24)|(unsigned((j+Limit)*2*Limit+i+Limit)<<3);
}
inline double Size(unsigned code,double u)
{
    const int lo=code<500 ? 840 : code>520 ? 800 : 750;
    const int hi=code<500 ? 1120 : code>520 ? 1080 : code==518 ? 1000 : 1400;
    return (lo+std::floor(u*(hi-lo)))/1000.;
}
struct Group
{
    std::array<Plant,Attempts> Rows{};
    std::uint64_t Id{};
    unsigned Count{},Priority{};
};
inline bool Conflict(const Group& a,const Group& b)
{
    for (unsigned i=0;i<a.Count;++i)
    for (unsigned j=0;j<b.Count;++j)
        if (U::Pocket::Touch(a.Rows[i].Stem,b.Rows[j].Stem)) return true;
    return false;
}

// Use the one immutable adult, event and thicket snapshot. Never grant
// space from the absence of a display or from a missing neighbour.
template<class Source,class Adults,class Shrubs,class Rights>
std::optional<bool> Clear(const Key& k,const Source& src,const Adults& adults,const Shrubs& shrubs,
                          const Rights& rights,const U::Shoot& q)
{
    const auto& t=q.Tree;
    if (std::hypot(src.Chart.Start.X-t.X,src.Chart.Start.Y-t.Y)<=8.+q.HoldM()) return false;
    const auto occupied=U::Occupied(k.Upper,t.X,t.Y,q.HoldM(),shrubs);
    if (!occupied) return {};
    if (*occupied) return false;
    bool missing=false,hit=false;
    if (!Nearby(k.Upper.Forest,t.X,t.Y,LargestSweepM+q.HoldM(),adults,[&](const Row& r)
    {
        const auto clear=U::Pocket::AdultClear(k.Upper,rights,r,q);
        if (!clear) missing=true;
        else if (!*clear) hit=true;
    }) || missing) return {};
    if (hit) return false;
    return rights.Clear(k,q);
}

template<class Source>
std::optional<bool> SeatAt(const Source& src,const Plant& plant,double gradeLimit)
{
    const auto& q=plant.Stem;
    const auto& t=q.Tree;
    const auto contact=Terra::Province::Tangent(src.Land,t.X,t.Y,q.RootM+GuardM);
    const auto disk=src.Footprint(t.X,t.Y,q.RootM+GuardM);
    if (!contact || !disk || !Detail::Valid(*disk,t.Z)) return {};
    const auto& face=contact->Face;
    if (!(std::isfinite(contact->AboveM+contact->BelowM+contact->MaxGrade) &&
          contact->AboveM>=0. && contact->BelowM>=0. && contact->MaxGrade>=0.)) return {};
    return std::abs(face.Height(t.X,t.Y)-t.Z)<=.0001 &&
        std::abs((face.B-face.A)*face.Step-plant.East)<=1.e-8 &&
        std::abs((face.C-face.A)*face.Step-plant.North)<=1.e-8 &&
        std::max(disk->MaxGrade,contact->MaxGrade)<=gradeLimit &&
        std::max(contact->AboveM,contact->BelowM)+.002<=plant.ReliefM &&
        disk->MinSoil>=.17 && disk->MaxBedrock<=.69 && disk->MinBankM>0. && disk->MinCoastM>0.;
}

template<class Source,class Adults,class Shrubs,class Rights>
bool Grow(const Key& k,const Source& src,const Adults& adults,const Shrubs& shrubs,const Rights& rights,
          int i,int j,Group& g,Counts& stats)
{
    if (i< -Limit || j< -Limit || i>=Limit || j>=Limit) return true;
    const auto& world=k.Upper.Forest;
    const auto salt=Coast::Scramble(world.Seed^unsigned(world.Layout)^0x53001001u);
    const auto pick=[&](unsigned lane){return Coast::Unit(salt,i,j,26600u+lane);};
    const double cx=8.*i+1.+6.*pick(0),cy=8.*j+1.+6.*pick(1);
    if (std::max(std::abs(cx),std::abs(cy))>=1019.) return true;
    g.Id=Address(k,i,j);
    ++stats.Centres;
    double east=0.,north=0.,span=0.;
    for (unsigned n=0;n<Attempts;++n)
    {
        const auto draw=[&](unsigned lane){return pick(10u+n*10u+lane);};
        const double sign=(n&1u) ? 1. : -1.;
        const double along=n ? sign*span*(.55+.49*draw(0)+(n>=3 ? 1.05 : 0.)) : 0.;
        const double across=n ? (draw(1)-.5)*1.30+(n==5 ? -1. : 0.) : 0.;
        // Keep the farthest companion inside the two-cell halo.
        const double length=std::hypot(along,across);
        const double factor=length>Reach ? Reach/length : 1.;
        const double x=cx+factor*(east*along-north*across);
        const double y=cy+factor*(north*along+east*across);
        if (std::max(std::abs(x),std::abs(y))>=1019.) continue;
        auto p=src.Land.Sample(x,y);
        if (!p) return false;
        if (p->ElevationM<=0. || p->BankM<=0. || p->CoastM<=0. || p->Grade>.61 ||
            p->Soil<.18 || p->Bedrock>.68)
        {
            if (!n) return true;
            continue;
        }
        const auto site=D::At(*p,D::Context{src.Chart.Affinity(x,y)});
        const auto c=D::Sample(site);
        if (!c) return false;
        p->Soil=Detail::Unit(p->Soil);
        const auto floor=Detail::Read(world,*p,x,y,adults);
        if (!floor) return false;
        const auto plants=D::Understory(*c,*floor);
        const auto shape=k.Upper.Fringe ? Living::Understory::Response<true>(*p,*floor,plants) :
            Living::Understory::Response(*p,*floor,plants);
        if (!shape) return false;
        if (!n)
        {
            const std::optional<double> nurse=rights.Nurse(k,x,y);
            if (!nurse || !(*nurse>=0. && *nurse<=1.)) return false;
            const double frontier=Coast::Ramp(.05,.50,floor->Regrowth+floor->Breakage);
            const double lee=(1.-p->Exposure)*p->Soil;
            const double room=Detail::Unit(.85*shape->Fronds+.58*shape->Bush+.48*shape->Leader+
                .60*shape->Bank+.16*shape->Short+.35*frontier*lee+.55*(*nurse)*lee);
            if (pick(2)>=room) return true;
            ++stats.Sheltered;
            stats.Nursed+=unsigned(*nurse>0.);
            g.Priority=unsigned(1000000.*(.68*pick(3)+.14*frontier+.18*(*nurse)));
            east=-p->SmoothY+.35*(pick(4)-.5);north=p->SmoothX+.35*(pick(5)-.5);
            const double norm=std::hypot(east,north);
            if (norm<.0001) {east=1.;north=0.;}
            else {east/=norm;north/=norm;}
            span=.78+.59*pick(6);
        }
        ++stats.AttemptsMade;
        // A shared draw creates patches of related plants. A minority
        // of younger recruits compete under the local soil at each tip.
        const auto code=Mix::Choice(*p,*floor,plants,*shape,draw(2)<.62 ? pick(7) : draw(3));
        if (!code) return false;
        if (!*code) continue;
        const auto pose=Mix::Fit(*code,Size(*code,draw(4)),*shape);
        if (!pose || !(pose->RadiusM>0. && pose->RadiusM+GuardM<=MaxHoldM &&
            pose->SupportM>0. && pose->SupportM<=pose->RadiusM && pose->HalfExtentM>0.)) return false;
        const double z=p->ElevationM;
        const Plant row{{{g.Id|n,*code,x,y,z,pose->Size,.1*std::floor(3600.*draw(5))},
            pose->SupportM,pose->RadiusM,z-pose->HalfExtentM,z+pose->HalfExtentM,0,n},
            pose->Tall,-p->NormalX/p->NormalZ,-p->NormalY/p->NormalZ,pose->ReliefM,pose->StemClass};
        bool clash=false;
        for (unsigned h=0;h<g.Count;++h) if (U::Pocket::Touch(row.Stem,g.Rows[h].Stem)) clash=true;
        if (clash) continue;
        const auto clear=Clear(k,src,adults,shrubs,rights,row.Stem);
        if (!clear) return false;
        if (!*clear) {++stats.Prior;continue;}
        const auto fitted=SeatAt(src,row,pose->MaxGrade);
        if (!fitted) return false;
        if (!*fitted) {++stats.Unsupported;continue;}
        g.Rows[g.Count++]=row;
    }
    if (g.Count<2) {++stats.Thin;g.Count=0;}
    return true;
}
} // Colony

// The competition radius is one 8 m cell. One further cell covers all
// companions whose centres could lie across an ownership boundary.
inline constexpr unsigned MaxRows=Colony::Decisions*Attempts;
class Plan
{
    Key Stamp{};
    Counts Count{};
    int X{},Y{};
    bool Started{},Bad{};
    unsigned Cursor{};
    std::array<Colony::Group,Colony::Visits> Groups{};
    std::array<Plant,MaxRows> Out{};
    bool Stop(){Bad=true;return false;}
    bool Take(int a,int b)
    {
        const auto& g=Groups[b*Colony::Width+a];
        if (!g.Count) return true;
        for (int j=b-1;j<=b+1;++j)
        for (int i=a-1;i<=a+1;++i)
        {
            const auto& h=Groups[j*Colony::Width+i];
            if (!h.Count || h.Priority<g.Priority || (h.Priority==g.Priority && h.Id>=g.Id)) continue;
            if (Colony::Conflict(g,h)) {++Count.Lost;return true;}
        }
        for (unsigned m=0;m<g.Count;++m)
        {
            auto p=g.Rows[m];
            if (std::floor(p.Stem.Tree.X/TileM)!=X || std::floor(p.Stem.Tree.Y/TileM)!=Y) continue;
            if (Count.Accepted>=MaxRows) return false;
            p.Stem.Count=g.Count;
            Out[Count.Accepted++]=p;
        }
        return true;
    }
public:
    static constexpr unsigned Steps=Colony::Visits+Colony::Decisions;
    bool Begin(const Key& k,int x,int y)
    {
        if (Bad || Started || !Inside(x,y) || !k.Valid()) return Stop();
        Started=true;Stamp=k;X=x;Y=y;
        return true;
    }
    void Cancel(){Bad=true;}
    bool Ready() const {return !Bad && Started && Cursor==Steps;}
    int TileX() const {return X;}
    int TileY() const {return Y;}
    const Counts& Stats() const {return Count;}
    std::optional<std::span<const Plant>> Resolve(const Key& k) const
    {
        if (!Ready() || !(Stamp==k)) return {};
        return std::span<const Plant>(Out.data(),Count.Accepted);
    }
    template<class Source,class Adults,class Shrubs,class Rights>
    bool Step(const Key& k,const Source& src,const Adults& adults,const Shrubs& shrubs,
              const Rights& rights,unsigned budget)
    {
        const auto current=[&](){return src.Current(k.Upper.Forest) && rights.Current(k);};
        if (Bad || !Started || !(Stamp==k) || !current()) return Stop();
        while (budget && Cursor<Steps)
        {
            --budget;
            if (Cursor<Colony::Visits)
            {
                const int i=X*Colony::Side+int(Cursor%Colony::Width)-U::Pocket::Pad;
                const int j=Y*Colony::Side+int(Cursor/Colony::Width)-U::Pocket::Pad;
                if (!Colony::Grow(k,src,adults,shrubs,rights,i,j,Groups[Cursor],Count)) return Stop();
            }
            else
            {
                const int n=int(Cursor-Colony::Visits);
                if (!Take(1+n%(Colony::Width-2),1+n/(Colony::Width-2))) return Stop();
            }
            ++Cursor;
        }
        if (!current()) return Stop();
        return true;
    }
};
static_assert(sizeof(Plan)<=256*1024);

// Caller returns only completed manifests, signed to this key. Missing
// sides, duplicate ordinals, mixed counts and touching holds all veto.
template<class Reader>
bool Complete(const Key& k,int x,int y,const Reader& read)
{
    if (!k.Valid() || !Inside(x,y)) return false;
    const auto rows=read(k,x,y);
    if (!rows || rows->size()>MaxRows) return false;
    std::uint64_t last=0;
    const auto tile=[](double a){return int(std::floor(a/TileM));};
    for (const auto& p:*rows)
    {
        const auto& a=p.Stem;
        const auto& t=a.Tree;
        if (!(std::abs(t.X)<=1024. && std::abs(t.Y)<=1024. && a.HoldM()<=Colony::MaxHoldM) ||
            t.Id<=last || (t.Id>>32)!=k.Upper.Forest.Seed || ((t.Id>>24)&255)!=k.Tag ||
            (t.Id&0xffffffu)>=256u*256u*8u || a.Ordinal>=Attempts || a.Ordinal!=(t.Id&7u) ||
            a.Count<2 || a.Count>Attempts || tile(t.X)!=x || tile(t.Y)!=y) return false;
        last=t.Id;
        unsigned count=0,mask=0;
        constexpr double r=2.*Colony::Reach+1.e-8;
        for (int j=tile(t.Y-r);j<=tile(t.Y+r);++j)
        for (int i=tile(t.X-r);i<=tile(t.X+r);++i)
        {
            if (!Inside(i,j)) continue;
            const auto source=read(k,i,j);
            if (!source || source->size()>MaxRows) return false;
            for (const auto& other:*source)
            {
                const auto& b=other.Stem;
                if (t.Id!=b.Tree.Id && U::Pocket::Touch(a,b)) return false;
                if ((t.Id>>3)!=(b.Tree.Id>>3)) continue;
                if (b.Ordinal>=Attempts || (b.Tree.Id&7u)!=b.Ordinal || b.Count!=a.Count ||
                    (mask&(1u<<b.Ordinal)) || std::hypot(t.X-b.Tree.X,t.Y-b.Tree.Y)>r) return false;
                mask|=1u<<b.Ordinal;
                ++count;
            }
        }
        if (count!=a.Count || !(mask&(1u<<a.Ordinal))) return false;
    }
    return true;
}

// Only a trusted, resolved row is passed in. The entire fitted family is
// withheld on failure. Validate motion, contact and rights again after
// the host reads the actual tangent axes back from the hidden component.
template<class Source,class Adults,class Shrubs,class Rights>
bool Validate(const Key& k,const Source& src,const Adults& adults,const Shrubs& shrubs,
              const Rights& rights,const Plant& row,const Measurement& actual)
{
    const auto& t=row.Stem.Tree;
    if (!k.Valid() || !src.Current(k.Upper.Forest) || !rights.Current(k) || actual.HasBody ||
        t.Id!=actual.Id || t.Form!=actual.Code || actual.StemClass!=row.StemClass ||
        !(t.Scale>0. && row.Tall>=t.Scale)) return false;
    const auto expected=FrameOf(row);
    const auto& m=actual.Visual;
    const double span=(row.Stem.HighM-row.Stem.LowM)*.5/t.Scale;
    const double error=R::Distance(m.Pivot,expected.Pivot)+span*(R::Distance(m.X,expected.X)+
        R::Distance(m.Y,expected.Y)+R::Distance(m.Z,expected.Z));
    if (!(error<=.001)) return false;
    Plant seen=row;
    seen.Stem.Tree.X=m.Pivot.X;seen.Stem.Tree.Y=m.Pivot.Y;seen.Stem.Tree.Z=m.Pivot.Z;
    seen.Stem.LowM+=m.Pivot.Z-t.Z;seen.Stem.HighM+=m.Pivot.Z-t.Z;
    const auto profile=Mix::Fit(t.Form,t.Scale,{});
    if (!profile || profile->SupportM!=row.Stem.RootM || profile->RadiusM!=row.Stem.SweepM ||
        profile->ReliefM!=row.ReliefM || profile->StemClass!=row.StemClass) return false;
    return Colony::SeatAt(src,seen,profile->MaxGrade)==true &&
        Colony::Clear(k,src,adults,shrubs,rights,seen.Stem)==true &&
        src.Current(k.Upper.Forest) && rights.Current(k);
}
}
