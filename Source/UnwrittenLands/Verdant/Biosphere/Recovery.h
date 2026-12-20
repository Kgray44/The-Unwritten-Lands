#pragma once
#include "PlantContact.h"
#include "../Arbor/Nursery.h"
#include "../Relics/Survivor.h"

// Fresh V08 only. Read existing survivors from real Underwood admissions.
// No scatter, model swap, invented canopy gap, rights or standing tree edit.
namespace Verdant::Biosphere::Woodland::Recovery
{
namespace Host=Relics::Survivor;
using Sites=Relics::FirstGrowth::Candidates;
using IdType=std::uint64_t;
inline constexpr unsigned Limit=128,Slots=64;
inline constexpr double ReachM=4.;
struct Row
{
    std::uint64_t Id;
    unsigned Code;
    double X,Y,RadiusM; // original full tilted radius, not a new grant
};
struct View
{
    std::uint64_t Generation,Event;
    std::span<const Row> Rows; // borrowed until consumer returns
};
struct Entry
{
    Bud Plant;
    Fit Ground;
    unsigned Slot,Item; // GT ordinal only
};
struct Poses {PlantContact::Readback Registered,Packed;};
struct Count {unsigned Screened{},Close{},Withheld{},Ready{};};
inline bool Selected(unsigned code)
{
    return (code>=411 && code<=414) || code==503 || code==504;
}
inline double Distance(const Relics::Event& log,double x,double y)
{
    const auto& a=log.Keel.front().Floor;
    const auto& b=log.Keel.back().Floor;
    const double u=b.X-a.X,v=b.Y-a.Y,d2=u*u+v*v;
    if (!(d2>0. && std::isfinite(d2+x+y))) return -1.;
    const auto t=std::clamp(((x-a.X)*u+(y-a.Y)*v)/d2,0.,1.);
    return std::hypot(x-a.X-t*u,y-a.Y-t*v);
}

namespace Detail
{
inline bool Profile(const Bud& b)
{
    if (!Selected(b.Code) || (b.Id>>32)!=204 || (b.Parent>>32)!=204 ||
        !std::isfinite(b.X+b.Y+b.Yaw) || !(b.Size>0. && b.Size<=1.4384)) return false;
    const auto equal=[](double a,double d){return std::abs(a-d)<1.e-12;};
    if (const auto* a=Arbor::Nursery::Find(b.Code))
    {
        const double tilt=a->MaxGrade/std::hypot(1.,a->MaxGrade);
        return b.Size>=a->MinScale && b.Size<=a->MaxScale && b.StemClass==a->StemClass &&
            equal(b.RadiusM,(a->RadiusM+a->HeightM*tilt)*b.Size) &&
            equal(b.SupportM,a->RootM*b.Size) && equal(b.MaxGrade,a->MaxGrade) &&
            equal(b.ReliefM,a->ReliefM*b.Size);
    }
    const auto* a=Vale::Find(b.Code);
    return a && b.Size>=.54 && b.StemClass==a->StemClass &&
        equal(b.RadiusM,a->TiltedRadiusM*b.Size) && equal(b.SupportM,a->SupportM*b.Size) &&
        equal(b.MaxGrade,.61) && equal(b.ReliefM,.18*a->BuriedM*b.Size);
}

// Match FRotationMatrix::MakeFromZX(normal,horizontal heading), not the
// separate province tangent convention. Test the whole flexible enclosure.
// The host still proves the actual contact and masks at both poses.
inline bool Aligned(const Entry& e,const PlantContact::Readback& obs)
{
    using V=PlantContact::Vector;
    const auto& b=e.Plant;
    const auto& g=e.Ground;
    if (!Profile(b) || obs.Id!=b.Id || obs.Form!=b.Code ||
        !PlantContact::Valid(obs.Pivot) || !PlantContact::Valid(obs.X) ||
        !PlantContact::Valid(obs.Y) || !PlantContact::Valid(obs.Z) ||
        !(g.Residual>=0. && g.Residual<=b.ReliefM && std::hypot(g.East,g.North)<=b.MaxGrade)) return false;
    const auto unit=[](V v){
        const double n=PlantContact::Norm(v);
        for (auto& x:v) x/=n;
        return v;
    };
    const auto cross=[](const V& a,const V& c){
        return V{a[1]*c[2]-a[2]*c[1],a[2]*c[0]-a[0]*c[2],a[0]*c[1]-a[1]*c[0]};
    };
    const double angle=b.Yaw*.017453292519943295;
    const auto z=unit({-g.East,-g.North,1.});
    const auto y=unit(cross(z,{std::cos(angle),std::sin(angle),0.}));
    const auto x=cross(y,z);
    const auto error=[&](V a,const V& got){
        for (double& v:a) v*=b.Size;
        return PlantContact::Norm(PlantContact::Delta(a,got));
    };
    const double pivot=PlantContact::Norm(PlantContact::Delta({b.X,b.Y,g.Z},obs.Pivot));
    // Certified models must fit inside two local metres including motion.
    return pivot<=.00025 && pivot+2.*std::hypot(error(x,obs.X),error(y,obs.Y),
        error(z,obs.Z))<=PlantContact::MotionErrorM;
}
}

class Capture
{
    using Totals=std::array<unsigned,Slots>;
    Totals Seen{};
    std::array<Entry,Limit> List{};
    unsigned N=0;
    IdType Epoch=0;
    Relics::Event Log{};
    bool Invalid=false;
    bool Stop(){Invalid=true; return false;}
public:
    bool Begin(const Sites& sites,IdType token,IdType event=Host::StormLog)
    {
        if (Epoch || Invalid || !Host::Detail::Exact(sites) || token<=sites.Token) return Stop();
        const auto it=std::find_if(sites.Logs.begin(),sites.Logs.end(),[&](const auto& p){return p.Id==event;});
        if (it==sites.Logs.end() || it->Token!=sites.Token) return Stop();
        Log=*it;
        Epoch=token;
        return true;
    }
    // Call immediately after each successful Fit or StoreExtra insertion.
    // Count distant rows as well so skipped GT ordinals cannot silently
    // erase a neighbour. Failure withholds this optional layer only.
    bool Record(IdType token,unsigned slot,unsigned item,const Bud& b,const Fit& g)
    {
        if (!Epoch || token!=Epoch || Invalid || slot>=Slots) return Stop();
        if (!Selected(b.Code)) return true;
        if (item!=Seen[slot]++) return Stop();
        const double d=Distance(Log,b.X,b.Y);
        if (!(d>=0.)) return Stop();
        if (d>ReachM) return true;
        if (N==Limit || !Detail::Profile(b)) return Stop();
        List[N++]={b,g,slot,item};
        return true;
    }

    // Diagnostic only. The final installation still has to prove both
    // transforms, support and occupancy. Never grant an edit from this list.
    std::span<const Entry> Nearby(const Host::Pair& pair,const Totals& counts) const
    {
        if (Invalid || !Epoch || Epoch!=pair.Generation || !(pair.Fallen==Log) ||
            counts!=Seen) return {};
        return {List.data(),N};
    }
    // Complete checks every selected GT slot, including empty ones.
    // Read returns optional<Poses> for the same installed asset or empty
    // on unknown, stale or unregistered. Clear verifies support, all masks
    // and rights except this exact instance. A known veto withholds just
    // that decoration, never its existing physical or visual grant.
    template<class Ground,class Live,class Complete,class Read,class Clear,class Consume>
    std::optional<Count> Visit(const World& w,const Canopy& trees,const Sites& sites,
        const Host::Pair& pair,const Ground& ground,const Live& live,const Complete& complete,
        const Read& read,const Clear& clear,const Consume& consume) const
    {
        const auto current=[&](){
            return !Invalid && Epoch && pair.Generation==Epoch && pair.Fallen==Log &&
                Host::Current(w,trees,sites,pair,ground,live) && complete(pair,Seen)==true;
        };
        if (!current()) return {};
        std::array<Row,Limit> out{};
        std::array<IdType,Limit> ids{};
        Count totals{N};
        for (unsigned i=0;i<N;++i)
        {
            const auto& e=List[i];
            const auto& b=e.Plant;
            if (std::find(ids.begin(),ids.begin()+i,b.Id)!=ids.begin()+i) return {};
            ids[i]=b.Id;
            const auto fit=DryContact(w,b,e.Ground.Z,true);
            if (!fit || *fit!=e.Ground) return {};
            const std::optional<Poses> obs=read(pair,e);
            if (!obs || !Detail::Aligned(e,obs->Registered) || !Detail::Aligned(e,obs->Packed)) return {};
            const double r=b.RadiusM+PlantContact::PairM;
            bool held=false;
            for (const auto& v:{PlantContact::Vector{b.X,b.Y,e.Ground.Z},
                               obs->Registered.Pivot,obs->Packed.Pivot})
            {
                const auto margin=Host::Margin(sites,pair,v[0],v[1],r);
                if (!margin) return {};
                held|=*margin<=0.;
            }
            if (held) {++totals.Close; continue;}
            bool blocked=false;
            for (const auto* pose:{&obs->Registered,&obs->Packed})
            {
                const std::optional<bool> ok=clear(pair,e,*pose,r);
                if (!ok) return {};
                blocked|=!*ok;
            }
            if (blocked) {++totals.Withheld; continue;}
            out[totals.Ready++]={b.Id,b.Code,b.X,b.Y,b.RadiusM};
        }
        std::sort(out.begin(),out.begin()+totals.Ready,[](const Row& a,const Row& b){return a.Id<b.Id;});
        if (!current()) return {};
        // Synchronous read, no activation. Discard staged work unless
        // the call returns a count and the public owner is still current.
        const View view{Epoch,Log.Id,{out.data(),totals.Ready}};
        if (consume(view)!=true || !current()) return {};
        return totals;
    }
};
}
