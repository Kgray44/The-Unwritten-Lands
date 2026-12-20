#pragma once
#include "ForestSurface.h"
#include "ProvinceFloor.h"
#include "../Arbor/YoungBands.h"
#include "../Arbor/Pocket.h"
#include "../Arbor/MoorMaple.h"
#include "../../Landscape/Understory.h"

namespace Verdant::Biosphere::ForestTiles::Thickets
{
// After adult and complete Relics reservations, before optional floor
// offers. A separate stamp binds the original adult ticket to that phase.
struct Key
{
    Ticket Forest;
    std::uint64_t Events{},Lower{};
    bool Fringe{}; // separate Lower revision, never inferred from loaded art
    bool Flank{}; // requires the paired A55 reader and a distinct Lower stamp
    bool Spread{}; // requires Flank and an independent Lower stamp
    bool Release{}; // same-species succession on rising ground, separate stamp
    bool operator==(const Key&) const=default;
    bool Valid() const {return Forest.Valid() && Events && Lower && (!Spread || Flank) && (!Release || Spread);}
};
struct Shoot
{
    Wildwood::Stem Tree{};
    double RootM{},SweepM{},LowM{},HighM{}; // scaled. Z limits are absolute
    unsigned Count{},Ordinal{}; // surviving family size, original slot
    double HoldM() const {return SweepM+GuardM;}
};
inline constexpr unsigned Attempts=5, MaxRows=10*10*Attempts;
inline constexpr unsigned Revision=1;
static_assert(Living::Understory::Revision==1 && Living::Understory::FringeRevision==1);
struct Counts
{
    unsigned Patches{},Opening{},Attempted{},Unsupported{},Prior{},Thin{},Rival{},Accepted{};
    unsigned UphillReads{},Successors{},Seated{};
};

namespace Pocket
{
struct Limits
{
    double Root,Radius,Grade,Relief,Depth,Height,Branch;
};
template<class Profile>
constexpr Limits From(const Profile& a)
{
    return {a.RootM,a.RadiusM,a.MaxGrade,a.ReliefM,a.DepthM,a.HeightM,a.BranchM};
}
inline constexpr Limits Form(unsigned code)
{
    if (const auto* p=Arbor::MoorMaple::Find(code)) return From(*p);
    if (const auto* p=Arbor::Midstory::Find(code)) return From(*p);
    if (const auto* p=Arbor::Compact::Find(code)) return From(*p);
    if (const auto* p=Arbor::Pocket::Find(code)) return From(*p);
    return {};
}
static_assert(Form(206).Radius==1.48 && Form(112).Radius==1.25 && Form(113).Radius==.60);
constexpr int Side=8,Pad=2,N=Side+2*Pad,Limit=Side*Extent;
constexpr unsigned Visits=N*N,Decisions=(Side+2)*(Side+2);
constexpr double Reach=3.15;
static_assert(2.*(Reach+1.48*1.06+GuardM)<10.); // two 8m cells apart, centres inset 1m
inline std::uint64_t Family(std::uint32_t seed,int i,int j)
{
    return (std::uint64_t(seed)<<32)|0x52000000ull|(unsigned((j+Limit)*2*Limit+i+Limit)<<3);
}
inline bool Touch(const Shoot& a,const Shoot& b)
{
    return std::hypot(a.Tree.X-b.Tree.X,a.Tree.Y-b.Tree.Y)<=a.HoldM()+b.HoldM();
}
struct Group
{
    std::array<Shoot,Attempts> Rows{};
    unsigned Size{},Rank{};
    std::uint64_t Id{};
};
inline bool Intersects(const Group& a,const Group& b)
{
    for (unsigned i=0;i<a.Size;++i)
    for (unsigned j=0;j<b.Size;++j)
        if (Touch(a.Rows[i],b.Rows[j])) return true;
    return false;
}

// Only the owner may certify an exact signed profile. Preserve all hard
// roots. A different visual or uncertified stack retains the full disk.
template<class Rights>
std::optional<bool> AdultClear(const Key& key,const Rights& rights,const Row& p,const Shoot& q)
{
    const double d=std::hypot(p.Tree.X-q.Tree.X,p.Tree.Y-q.Tree.Y);
    if (d<=p.HoldM()+q.HoldM()) return false;
    if (d>p.SweepM()+q.HoldM()) return true;
    if (p.Mount==Seat::Escarpment || (key.Flank && p.Mount==Seat::Canopy101)) return false;
    const auto* a=p.Solid ? Arbor::CrownBands::Find(p.Tree.Form,p.Tree.Id,p.Growth.Exposure,
        p.Growth.Maturity,p.Mount==Seat::Bankwood) : Arbor::YoungBands::Find(p.Tree.Form);
    if (!a || a->Code!=p.Tree.Form || a->Bands.empty()) return false;
    const std::optional<bool> signedMesh=rights.Bands(key,p,*a);
    if (!signedMesh || !*signedMesh) return signedMesh;
    for (const auto& b:a->Bands)
    {
        const double low=p.Tree.Z+p.Tree.Scale*b.LowM,high=p.Tree.Z+p.Tree.Scale*b.HighM;
        if (q.HighM+2.*GuardM<low || q.LowM-2.*GuardM>high) continue;
        if (d<=p.Tree.Scale*b.RadiusM+GuardM+q.HoldM()) return false;
    }
    return true;
}

// A signed optional growth bias. Never a source of poses, reservations
// or physical permissions. Distance is free radial space from the centre
// to the nearest adult sweep before testing this family.
struct Margin
{
    double Room{},Edge{},TowardX{},TowardY{},Distance{},Nurse{};
};
// A young stand at the foot of a stony rise can release one established
// fir or yellow birch. Use a local uphill sample, not an observer. This
// only changes an offer before the adult, terrain and external tests.
inline double Response(double rise,double rock,double soil,double grade,double exposure,
                       double moisture,double sunlight,double clearing,double renewal,double nurse)
{
    using Coast::Ramp;
    const double incline=Ramp(.075,.24,rise/8.)*(1.-Ramp(.47,.52,grade));
    const double base=Ramp(.31,.65,soil)*(1.-Ramp(.34,.60,rock))*
        Ramp(.18,.39,moisture)*(1.-Ramp(.76,.94,moisture));
    const double sheltered=(1.-Ramp(.33,.70,exposure))*(1.-Ramp(.29,.62,clearing));
    const double light=Ramp(.10,.54,sunlight);
    return incline*base*sheltered*Detail::Unit(.23+.37*light+.34*renewal+.26*nurse);
}

template<class Ground,class SiteType>
std::optional<double> Rise(const Ground& ground,const SiteType& p,Counts& tally)
{
    // SmoothX,Y are the normal's downhill components, not dz/dx.
    const double n=std::hypot(p.SmoothX,p.SmoothY);
    if (!std::isfinite(n)) return {};
    if (n<=.05) return 0.;
    const double x=p.X-8.*p.SmoothX/n,y=p.Y-8.*p.SmoothY/n;
    if (std::max(std::abs(x),std::abs(y))>1024.) return 0.;
    ++tally.UphillReads;
    const auto up=ground.Sample(x,y);
    if (!up || up->X!=x || up->Y!=y ||
        !std::isfinite(up->ElevationM+up->CoastM+up->BankM+up->Bedrock)) return {};
    if (up->CoastM<=1. || up->BankM<=WaterGapM) return 0.;
    // A rock outcrop can favour the soil at its foot, never its own face.
    const double weight=(.65+.35*Coast::Ramp(.17,.58,up->Bedrock))*Coast::Ramp(.05,.16,n);
    return std::max(0.,up->ElevationM-p.ElevationM)*weight;
}

inline unsigned Successor(unsigned code)
{
    return code==113 ? 111u : code==314 ? 311u : 0u;
}

// A stool on one side of an established centre and a taller successor
// on the other. The existing two long-axis offers move along the contour.
// No added candidate, retried placement, smaller footprint or distant read.
inline bool Extend(const Margin& rim,double opening,double soil,double light,
                   double renewal,double draw)
{
    if (rim.Edge<=.075 || opening>=.62) return false;
    const double pressure=Coast::Ramp(.075,.40,rim.Edge)*Coast::Ramp(.31,.65,soil)*
        (1.-Coast::Ramp(.25,.62,opening));
    return draw<pressure*Detail::Unit(.29+.27*light+.29*renewal+.36*rim.Nurse);
}

struct CompanionOffset
{
    double Along,Across;
};
inline CompanionOffset Offset(unsigned m,double first,double second)
{
    const double sign=m==1 ? 1. : -1.;
    return {sign*(2.94+.14*first),.10+.45*second};
}
static_assert(3.08*3.08+.55*.55<Reach*Reach);

inline bool FitsPlane(unsigned code,double scale,double grade,double available)
{
    const auto a=Form(code);
    if (!(scale>=.90 && scale<=1.06 && a.Root>0. && grade>=0. && grade<=a.Grade)) return false;
    return (a.Radius*scale+GuardM)*grade+.02*scale<a.Branch*scale &&
        (a.Root*scale+GuardM)*grade+.001<=a.Relief*scale &&
        a.Radius*scale+GuardM<available;
}

inline unsigned Companion(unsigned compact,bool stool,bool fir,bool light,double grade,double size,
                          double dz,double shelter,double soil,double moisture,double available)
{
    // Give the light-facing shoulder a broad shrub. The lower limb of
    // that shrub cannot clear a planar .22 incline at minimum scale.
    // Downhill, restore the vertical reach with a releasing tree.
    if (stool && dz>=-.40 && shelter>.24 && soil>=.43 && moisture>=.23 && moisture<.84 &&
        FitsPlane(206,size,grade,available)) return 206;
    if (dz>.47) return compact;
    const unsigned leader=fir ? (!light && grade<.37 ? 112u : 111u) : 311u;
    return FitsPlane(leader,size,grade,available) ? leader : compact;
}

template<class Source,class Reader,class Rights>
bool Grow(const Key& key,int i,int j,Group& g,Counts& tally,
          const Source& src,const Reader& read,const Rights& rights)
{
    if (i< -Limit || j< -Limit || i>=Limit || j>=Limit) return true;
    ++tally.Patches;
    const auto& k=key.Forest;
    const auto salt=Coast::Scramble(k.Seed^unsigned(k.Layout)^0x52001001u);
    const auto draw=[&](unsigned lane){return Coast::Unit(salt,i,j,26500u+lane);};
    const double cx=8.*i+1.+6.*draw(0),cy=8.*j+1.+6.*draw(1);
    double east=0.,north=0.;
    Margin rimGrowth{};
    bool extend=false,assessed=false;
    unsigned released=0;
    g.Id=Family(k.Seed,i,j);
    g.Rank=unsigned(draw(2)*16777216.);
    for (unsigned m=0;m<Attempts;++m)
    {
        if (m && !g.Size) return true; // siblings require a fitted centre
        // A successful long shoot already holds this shoulder. Preserve
        // its access break instead of filling the same side with a third.
        if (extend && m>2 && (released&(1u<<(m-2)))) continue;
        const auto unit=[&](unsigned n){return draw(10+m*10+n);};
        // Offsets follow local contour, with independent bends on each side.
        const double sign=(m&1u) ? 1. : -1.;
        const bool side=extend && (m==1 || m==2);
        const auto offset=side ? Offset(m,unit(0),unit(1)) : CompanionOffset{};
        const double along=side ? offset.Along : m ? sign*(m<=2 ? 2.19+.53*unit(0) : 1.46+.58*unit(0)) : 0.;
        const double across=side ? offset.Across : m>2 && rimGrowth.Edge>0. ? 1.79+.48*unit(1) :
            m ? (m<=2 ? .96*(unit(1)-.5) : sign*(1.83+.46*unit(1))) : 0.;
        const double x=cx+along*east-across*north,y=cy+along*north+across*east;
        if (std::hypot(x-cx,y-cy)>Reach) return false;
        if (std::max(std::abs(x),std::abs(y))>1021.)
        {
            if (!m) return true;
            continue;
        }
        ++tally.Attempted;
        auto p=src.Land.Sample(x,y);
        if (!p) return false;
        if (p->CoastM<1. || p->BankM<=WaterGapM || p->ElevationM<=0. || p->Soil<.28 ||
            p->Bedrock>.61 || p->Grade>.52)
        {
            if (!m) return true;
            continue;
        }
        const auto s=D::At(*p,D::Context{src.Chart.Affinity(x,y)});
        const auto c=D::Sample(s);
        if (!c) return false;
        // Ground fields are barycentric. District checked the domain
        // before normalization for the strict Living response reader.
        p->Soil=Detail::Unit(p->Soil);p->Bedrock=Detail::Unit(p->Bedrock);
        p->Exposure=Detail::Unit(p->Exposure);p->Moisture=Detail::Unit(p->Moisture);
        const auto f=Detail::Read(k,*p,x,y,read);
        if (!f) return false;
        const auto plants=D::Understory(*c,*f);
        const auto shape=key.Fringe ? Living::Understory::Response<true>(*p,*f,plants) :
            Living::Understory::Response(*p,*f,plants);
        if (!shape) return false;
        const double gap=D::Pressure(*c).Open;
        const double rim=Coast::Ramp(.08,.52,c->Closure)*(1.-gap)*p->Soil;
        double room=Detail::Unit(.50*shape->Layers+.64*shape->Bush+.58*shape->Leader+
            .50*shape->Bank+.34*rim*plants.Regrowth+.30*rim*f->Breakage);
        if (key.Flank && !m && gap<.78 && c->Salt<=.12)
        {
            if constexpr (requires {rights.Flank(key,*p,*f,plants,room,gap,read);})
            {
                const auto h=rights.Flank(key,*p,*f,plants,room,gap,read);
                if (!h) return false;
                rimGrowth=*h;
                room=h->Room;
            }
            else return false;
        }
        // Carry recruitment a few metres into the light even when a
        // companion has no overhead shade. Re-evaluate its own substrate.
        if (m && rimGrowth.Edge>0.)
            room=std::max(room,rimGrowth.Edge*p->Soil*(1.-gap)*
                (1.-Coast::Ramp(.35,.61,p->Bedrock))*Coast::Ramp(.16,.48,p->Moisture));
        if (gap>=.78 || c->Salt>.12 || (m ? room<.028 : draw(3)>=room))
        {
            if (!m) {++tally.Opening;return true;}
            continue;
        }
        if (!m)
        {
            extend=key.Spread && Extend(rimGrowth,gap,p->Soil,f->Sun,plants.Regrowth,draw(6));
            east=-p->SmoothY+.38*(draw(4)-.5);
            north=p->SmoothX+.38*(draw(5)-.5);
            const double d=std::hypot(east,north);
            if (d<.0001) {east=1.;north=0.;}
            else {east/=d;north/=d;}
            if (rimGrowth.Edge>0.)
            {
                // +across points out of the stand. Blend the local tangent
                // with the contour, retaining the random bends on both axes.
                const double u=-rimGrowth.TowardY,v=rimGrowth.TowardX;
                if (east*u+north*v<0.) {east=-east;north=-north;}
                const double blend=.35+.5*rimGrowth.Edge;
                east+=blend*(u-east);
                north+=blend*(v-north);
                const double length=std::hypot(east,north);
                if (!(length>0.)) return false;
                east/=length;north/=length;
            }
        }
        // Rare spreading stool or taller leader, shorter companions.
        const bool fir=unit(2)<c->Conifer+.23*f->Needles;
        const bool light=unit(3)<f->Sun;
        unsigned code=!m && unit(4)<.22+.65*shape->Bush ? 206 :
            !m && unit(5)<.46+shape->Leader ? (fir ? (light ? 111 : 112) : 311) :
            fir ? (light ? 114 : 113) : (light ? 314 : 315);
        if (rimGrowth.Edge>0.)
        {
            // Concentrate broad, low foliage in sheltered openings and
            // reserve the small-stem forms for the narrower shoulders.
            // Predict uphill contact on one continuous plane only to
            // choose a form. The exact whole-disc veto below still runs.
            const auto broad=Form(206);
            const bool shoulder=p->Grade*(broad.Radius+GuardM/.90)+.02>=broad.Branch;
            if (!m && !shoulder && unit(4)<.22+.65*shape->Bush+.59*rimGrowth.Edge)
                code=206;
            if (!m && ((code==206 && shoulder) || unit(8)<rimGrowth.Nurse*.42))
                code=fir ? (p->Grade>.39 || light ? 111 : 112) : 311;
            if (!m && rimGrowth.Distance<=Form(code).Radius*1.06+GuardM)
                code=fir ? (light ? 114 : 113) : (light ? 314 : 315);
            if (m && unit(8)<rimGrowth.Nurse*.62) code=light ? 314 : 113;
        }
        const double sizeDraw=rimGrowth.Edge>0. && m>2 ? .63*unit(6) : unit(6);
        const double scale=.001*(900.+std::floor(160.*sizeDraw));
        if (side)
        {
            const auto& centre=g.Rows[0];
            const double space=std::hypot(x-cx,y-cy)-centre.HoldM();
            code=Companion(code,(m==1)==(draw(7)<.5),fir,light,p->Grade,scale,
                p->ElevationM-centre.Tree.Z,1.-p->Exposure,p->Soil,p->Moisture,space);
        }
        bool changed=false;
        if (key.Release && m && !assessed && Successor(code) && gap<.62 &&
            (rimGrowth.Edge>0. || rimGrowth.Nurse>0. || f->Regrowth>.25))
        {
            const auto leader=Successor(code);
            double space=Reach;
            for (unsigned u=0;u<g.Size;++u)
            {
                const auto& b=g.Rows[u];
                space=std::min(space,std::hypot(b.Tree.X-x,b.Tree.Y-y)-b.HoldM());
            }
            if (FitsPlane(leader,scale,p->Grade,space))
            {
                assessed=true;
                const auto rise=Rise(src.Land,*p,tally);
                if (!rise) return false;
                if (unit(9)<Response(*rise,p->Bedrock,p->Soil,p->Grade,p->Exposure,
                    p->Moisture,f->Sun,gap,plants.Regrowth,rimGrowth.Nurse))
                {
                    code=leader;
                    changed=true;
                    ++tally.Successors;
                }
            }
        }
        const auto a=Form(code);
        const double r=a.Root*scale,b=a.Radius*scale;
        if (!(r>0. && b<=1.48*1.06)) return false;
        const Shoot q{{g.Id|m,code,x,y,p->ElevationM,scale,.1*std::floor(3600.*unit(7))},
            r,b,p->ElevationM-a.Depth*scale,p->ElevationM+a.Height*scale,0,m};
        bool overlap=false;
        for (unsigned u=0;u<g.Size;++u) if (Touch(g.Rows[u],q)) overlap=true;
        if (overlap || std::hypot(x-src.Chart.Start.X,y-src.Chart.Start.Y)<=8.+q.HoldM()) continue;
        bool missing=false;
        if (!Nearby(k,x,y,q.HoldM()+LargestSweepM,read,[&](const Row& adult)
        {
            const auto clear=AdultClear(key,rights,adult,q);
            if (!clear) missing=true;
            else if (!*clear) overlap=true;
        }) || missing) return false;
        if (overlap) {++tally.Prior;continue;}
        const std::optional<bool> allowed=rights.Clear(key,q);
        if (!allowed) return false;
        if (!*allowed) {++tally.Prior;continue;}
        const auto root=src.Footprint(x,y,r+GuardM),sweep=src.Footprint(x,y,q.HoldM());
        if (!root || !sweep || !Detail::Valid(*root,p->ElevationM) ||
            !Detail::Valid(*sweep,p->ElevationM)) return false;
        if (root->MinSoil<.22 || root->MaxBedrock>.68 || root->MinBankM<=0. ||
            root->MinCoastM<=0. || sweep->MaxGrade>a.Grade ||
            std::max(root->RiseM,root->DropM)+.001>a.Relief*scale ||
            sweep->RiseM+.02*scale>=a.Branch*scale)
        {++tally.Unsupported;continue;}
        tally.Seated+=unsigned(changed);
        g.Rows[g.Size++]=q;
        if (side && a.Radius>.60) released|=1u<<m;
    }
    if (g.Size<2) {++tally.Thin;g.Size=0;}
    return true;
}
} // Pocket

class Plan
{
    Key Stamp{};
    Counts Count{};
    int X{},Y{};
    bool Started{},Bad{};
    unsigned Cursor{};
    std::array<Pocket::Group,Pocket::Visits> Groups{};
    std::array<Shoot,MaxRows> Out{};
    bool Stop(){Bad=true;return false;}
    bool Take(int a,int b)
    {
        const auto& g=Groups[b*Pocket::N+a];
        if (!g.Size) return true;
        for (int j=b-1;j<=b+1;++j)
        for (int i=a-1;i<=a+1;++i)
        {
            const auto& h=Groups[j*Pocket::N+i];
            if (!h.Size || h.Rank<g.Rank || (h.Rank==g.Rank && h.Id>=g.Id)) continue;
            if (Pocket::Intersects(g,h)) {++Count.Rival;return true;}
        }
        for (unsigned m=0;m<g.Size;++m)
        {
            auto q=g.Rows[m];
            if (std::floor(q.Tree.X/TileM)!=X || std::floor(q.Tree.Y/TileM)!=Y) continue;
            if (Count.Accepted>=MaxRows) return false;
            q.Count=g.Size;
            Out[Count.Accepted++]=q;
        }
        return true;
    }
public:
    static constexpr unsigned Steps=Pocket::Visits+Pocket::Decisions;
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
    std::optional<std::span<const Shoot>> Resolve(const Key& k) const
    {
        if (!Ready() || !(Stamp==k)) return {};
        return std::span<const Shoot>(Out.data(),Count.Accepted);
    }
    // One quantum prepares at most five proposals, or decides one group.
    // The caller owns all claims, including the complete adjacent tiles.
    template<class Source,class Reader,class Rights>
    bool Step(const Key& k,const Source& src,const Reader& read,const Rights& rights,unsigned budget)
    {
        const auto current=[&](){return src.Current(k.Forest) && rights.Current(k);};
        if (Bad || !Started || !(Stamp==k) || !current()) return Stop();
        if (k.Flank)
        {
            if constexpr (requires {rights.Paired(k,read);})
            {
                if (!rights.Paired(k,read)) return Stop();
            }
            else return Stop();
        }
        while (budget && Cursor<Steps)
        {
            --budget;
            if (Cursor<Pocket::Visits)
            {
                const int i=X*Pocket::Side+int(Cursor%Pocket::N)-Pocket::Pad;
                const int j=Y*Pocket::Side+int(Cursor/Pocket::N)-Pocket::Pad;
                if (i>=-Pocket::Limit && j>=-Pocket::Limit && i<Pocket::Limit && j<Pocket::Limit &&
                    !Pocket::Grow(k,i,j,Groups[Cursor],Count,src,read,rights)) return Stop();
            }
            else
            {
                const int n=int(Cursor-Pocket::Visits);
                if (!Take(1+n%(Pocket::N-2),1+n/(Pocket::N-2))) return Stop();
            }
            ++Cursor;
        }
        if (!current()) return Stop();
        return true;
    }
};
static_assert(sizeof(Plan)<=192*1024);
}
