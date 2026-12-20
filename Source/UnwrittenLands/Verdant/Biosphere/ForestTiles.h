#pragma once
#include "../Wildwood.h"
#include "../Arbor/Bankwood.h"
#include "../Arbor/Escarpment.h"
#include <array>
#include <optional>
#include <span>
#include <type_traits>

namespace Verdant::Biosphere::ForestTiles
{
// New 2,048 m province edition only. No old save, v8 Canopy or display owner.
// Signed half-open ownership, including at zero. All lengths are metres.
inline constexpr unsigned Revision=1;
inline constexpr int Extent=16, Cells=20, Halo=3, Width=Cells+2*Halo, Side=2*Extent*Cells;
inline constexpr double TileM=64.,Pitch=TileM/Cells,GuardM=.024,WaterGapM=1.60;
inline constexpr unsigned MaxRows=Cells*Cells, MaxVisits=Width*Width;
inline constexpr unsigned MaxSteps=MaxVisits+MaxRows;
namespace Art=Verdant::Arbor::Stand;
namespace Hill=Verdant::Arbor::Hillside;
namespace Steep=Verdant::Arbor::Escarpment;
struct Ticket
{
    std::uint32_t Seed{};
    std::uint64_t Layout{},Terrain{},Water{},Occupancy{},Ecology{};
    bool operator==(const Ticket&) const=default;
    bool Valid() const {return Layout && Terrain && Water && Occupancy && Ecology;}
};
struct Site
{
    double Z,Grade,CoastM,BankM,Soil,Rock,Moisture,Exposure,Solar,Drainage;
    double Salt,TemperatureC,TreelineM,Enclosure,Open,Pioneer,Lee,Evergreen,Mature,Fallen,Density;
};
struct Disk
{
    double ElevationM,MaxGrade,RiseM,DropM,MinSoil,MaxBedrock,MinBankM,MinCoastM;
};
enum class Seat : unsigned char { Ordinary,Canopy101,Bankwood,Escarpment };
struct Row
{
    Wildwood::Stem Tree{};
    Wildwood::DisplayGrowth Growth{};
    double RootM{},CrownM{},HeightM{},Grade{};
    Seat Mount{};
    unsigned Slot{};
    bool Solid{},Bank{};
    double HoldM() const {return RootM+GuardM;}
    double SweepM() const {return CrownM+GuardM;}
};
struct Counts
{
    // First row includes the halo. Second row includes owned cells only.
    unsigned Visited{},Sampled{},Supported{},Cleared{};
    unsigned Habitat{},Gap{},Support{},Blocked{},Lost{},Accepted{},Bodies{},Banks{},Slopes{},SteepSoil{};
};
// Authority checks closed swept geometry against all fixed rights. Query is
// read-only and deterministic. No proposals from the in-progress tile may
// enter this predicate. Unknown is distinct from blocked.
struct Query
{
    const Row& Candidate;
    double HighWaterRadiusM;
};
inline constexpr bool Inside(int x,int y)
{
    return x>=-Extent && x<Extent && y>=-Extent && y<Extent;
}
inline constexpr std::uint64_t Id(std::uint32_t seed,int i,int j)
{
    return (std::uint64_t(seed)<<32)|0x51000000ull|unsigned((j+Side/2)*Side+i+Side/2);
}
static_assert(Side*Side<1<<24);

// Local centre jitter is an integer number of mm. No per-tile phase.
// At offsets >=4 the closest possible pair is 10.048 m. Even full
// exclusion against the steep mesh (and guard on each) fits the halo.
inline double Position(std::uint32_t seed,int i,int j,bool north)
{
    const int mm=int(Coast::Unit(seed,i,j,north ? 26401u : 26400u)*2752.);
    return .001*((north ? j : i)*3200+224+mm);
}
static_assert(2.*(4.40*1.06+GuardM)<10.048);
inline bool Conflict(const Row& a,const Row& b)
{
    const double x=a.Tree.X-b.Tree.X,y=a.Tree.Y-b.Tree.Y;
    const bool both=a.Solid && b.Solid;
    const double wood=a.HoldM()+b.HoldM()+.14;
    const double aisle=both ? 1.80+.205*(a.Tree.Scale+b.Tree.Scale)+2.*GuardM : 0.;
    const double reach=(a.Mount==Seat::Escarpment || b.Mount==Seat::Escarpment) ?
        a.SweepM()+b.SweepM() :
        std::max(both ? 2.46 : 1.63,(both ? .46 : .36)*(a.CrownM+b.CrownM))+2.*GuardM;
    const double required=std::max(wood,std::max(aisle,reach));
    return x*x+y*y<=required*required;
}

namespace Detail
{
inline double Unit(double x){return std::clamp(x,0.,1.);}
inline bool Valid(const Site& s)
{
    if (!std::isfinite(s.Z+s.Grade+s.CoastM+s.BankM+s.TemperatureC+s.TreelineM) ||
        s.Grade<0. || s.TreelineM<=0.) return false;
    for (double x:{s.Soil,s.Rock,s.Moisture,s.Exposure,s.Solar,s.Drainage,s.Salt,s.Enclosure,s.Open,
                   s.Pioneer,s.Lee,s.Evergreen,s.Mature,s.Fallen,s.Density})
        if (!(x>=0. && x<=1.)) return false;
    return true;
}
inline bool Valid(const Disk& d,double z)
{
    return std::isfinite(d.ElevationM+d.MaxGrade+d.RiseM+d.DropM+d.MinBankM+d.MinCoastM) &&
        std::abs(d.ElevationM-z)<=.0001 && d.MaxGrade>=0. && d.RiseM>=0. && d.DropM>=0. &&
        d.MinSoil>=0. && d.MinSoil<=1. && d.MaxBedrock>=0. && d.MaxBedrock<=1.;
}
struct Offer {Row Value{}; unsigned Rank{};};
enum class Result { Missing,Habitat,Gap,Support,Blocked,Fit };

// A shared community sets the forest/open balance. Continuous stand-scale
// establishment years and wind damage create local cohorts inside it.
inline Result Choose(const Site& s,const Coast::Field& f,std::uint32_t seed,int i,int j,double x,double y,Offer& o)
{
    using Coast::Ramp;
    if (s.CoastM<=1. || s.BankM<=WaterGapM || s.Z<=0. || s.Grade>.95 ||
        s.Rock>=.70 || s.Soil<.21 || s.Open>=.90 || s.Z>=s.TreelineM+5. ||
        s.Moisture>=.97 || s.Density<=0.) return Result::Habitat;
    const auto pick=[&](unsigned k){return Coast::Unit(f.Seed,i,j,26402u+k);};
    const double ridge=f.Noise(x,y,44.,26420);
    const double young=f.Noise(x+8.*ridge,y-4.*ridge,16.,26421);
    const double patch=f.Noise(x+5.*young,y,8.,26422);
    const double seam=1.-Ramp(2.,16.,s.BankM);
    const double bench=seam*Ramp(.32,.72,s.Moisture)*s.Lee;
    const double soil=Ramp(.21,.56,s.Soil)*(1.-Ramp(.39,.70,s.Rock));
    const double belt=1.-Ramp(s.TreelineM-18.,s.TreelineM+5.,s.Z+6.*s.Exposure);
    const double closed=Ramp(.10,.80,.49*s.Enclosure+.54*s.Density+.16*s.Lee+
        .27*ridge+.23*young+.14*patch+.16*bench-.52*s.Open);
    const double take=(.10+.88*closed)*soil*belt*(1.-Ramp(.30,.90,s.Open))*
        (1.-Ramp(.84,.97,s.Moisture))*Ramp(.01,.22,s.Density);
    if (pick(0)>=take) return Result::Gap;
    const double age=Unit(.17+.74*s.Mature+.18*ridge-.31*young-.15*s.Fallen+.24*(pick(1)-.5));
    const double cold=1.-Ramp(1.,12.,s.TemperatureC);
    const double pioneer=Unit(.69*s.Pioneer+.16*s.Solar+.27*young+.14*patch+.28*bench);
    const double conifer=Unit(.79*s.Evergreen+.29*cold+.25*s.Exposure+.26*ridge-
                               .18*bench-.12*pioneer);
    const double birch=Unit(.20+.64*pioneer+.25*s.Solar+.19*seam+.12*s.Drainage-.21*age);
    const bool juvenile=pick(2)<.025+.34*(1.-age)*(1.-closed+.44)+.12*pioneer;
    unsigned form;
    if (s.Grade>.52) form=101;
    else if (juvenile && s.Grade<.18) form=pick(3)<birch ? 301 : 201;
    else if (pick(4)<conifer)
        form=s.Grade<.20 && pick(5)<.035+.36*s.Fallen ? 103 :
            pick(6)<Unit(.06+.81*s.Exposure+.26*age-.36*s.Lee) ? 102 : 101;
    else form=pick(3)<birch ? 302 : pick(7)<.16+.43*(1.-closed) ? 203 : 202;
    if (s.Salt>Art::Find(form)->MaxSalt) return Result::Habitat;
    const double scale=(900.+std::floor(160.*(.49*age+.51*pick(8))))*.001;
    o.Value.Tree={Id(seed,i,j),form,x,y,s.Z,scale,std::floor(3600.*pick(9))*.1};
    o.Value.Growth={s.Exposure,age};
    o.Value.Bank=s.BankM<13.;
    // Stage and vigour bias the local contest. Resolve exact ties by cell.
    o.Rank=unsigned(1000000.*(.64*pick(10)+.20*age+.11*closed+.05*soil));
    return Result::Fit;
}

template<class Source,class Models=void>
Result Prepare(const Source& src,const Ticket& key,const Coast::Field& f,int i,int j,
               Offer& o,Counts& count,[[maybe_unused]] Models* models=nullptr)
{
    if (i< -Side/2 || i>=Side/2 || j< -Side/2 || j>=Side/2) return Result::Habitat;
    const double x=Position(f.Seed,i,j,false),y=Position(f.Seed,i,j,true);
    ++count.Sampled;
    const auto site=src.Sample(x,y);
    if (!site || !Valid(*site)) return Result::Missing;
    const auto selection=Choose(*site,f,key.Seed,i,j,x,y,o);
    if (selection!=Result::Fit) return selection;
    // Fresh procedural geometry is resolved on the immutable offer, before
    // the first root, clearance or competitor test (including the halo).
    if constexpr (!std::is_void_v<Models>)
        if (!models->Observe(src,*site,o.Value,i,j)) return Result::Missing;
    auto& r=o.Value;
    auto& t=r.Tree;
    const auto* base=Art::Find(t.Form);
    const double k=t.Scale;
    r.Solid=base->Intent==Art::Collision::ExistingProxy;
    r.RootM=k*(r.Solid ? std::max(1.15,base->RootM) : base->RootM);
    const double distance=std::max(std::abs(x),std::abs(y));
    if (distance+r.HoldM()+WaterGapM>=1024.) return Result::Support;
    ++count.Supported;
    const auto bed=src.Footprint(x,y,r.HoldM());
    if (!bed || !Valid(*bed,t.Z)) return Result::Missing;
    if (bed->MinCoastM<=0. || bed->MinBankM<=0. || bed->MinSoil<.18 ||
        bed->MaxBedrock>=.72) return Result::Support;
    r.Grade=bed->MaxGrade;
    const auto* limit=base;
    if (r.Solid && r.Grade>.52)
    {
        // Only the distinct deep collar gets the steeper soil licence.
        if (bed->MinSoil<.40 || bed->MaxBedrock>=.60 || site->Moisture>=.94 ||
            site->Salt>Steep::Spire.MaxSalt) return Result::Support;
        t.Form=101;
        limit=&Steep::Spire;
        r.Mount=Seat::Escarpment;
    }
    else if (t.Form==101)
    {
        limit=&Hill::Spire;
        r.Mount=Seat::Canopy101;
    }
    else if (const auto* bank=Hill::BankFor(t.Form))
    {
        limit=&bank->Limits;
        r.Mount=Seat::Bankwood;
    }
    if (k<limit->MinScale || k>limit->MaxScale || r.Grade>limit->MaxGrade ||
        std::max(bed->RiseM,bed->DropM)+.001>limit->ReliefM*k ||
        limit->Intent==Art::Collision::RequiresAuthority) return Result::Support;
    r.CrownM=limit->CrownM*k;
    if (distance+r.SweepM()>=1024.) return Result::Support;
    const auto sweep=src.Footprint(x,y,r.SweepM());
    if (!sweep || !Valid(*sweep,t.Z)) return Result::Missing;
    if (r.Mount==Seat::Escarpment && (sweep->MaxGrade>limit->MaxGrade ||
        sweep->RiseM+1.92+.002>=limit->ClearanceM*k)) return Result::Support;
    if (sweep->RiseM+.002>=limit->ClearanceM*k) return Result::Support;
    if (t.Form==101)
    {
        const auto* split=Art::SpireFor(101,t.Id,r.Growth.Exposure,r.Growth.Maturity);
        r.Slot=split ? split->Slot : 0u;
    }
    const int top=r.Mount==Seat::Escarpment ? Steep::MaxCm[2] :
                  t.Form==101 ? Art::CanopyMaxCm[2] : Art::MeshFor(t.Form)->MaxCm[2];
    r.HeightM=.01*top*k;
    ++count.Cleared;
    const std::optional<bool> open=src.Clear(key,Query{r,r.HoldM()+WaterGapM});
    if (!open) return Result::Missing;
    return *open ? Result::Fit : Result::Blocked;
}
} // Detail

// One-round local maxima on the complete viable field. A losing rival can
// suppress another site. This intentional gap bounds dependency to one halo
// and avoids recursive acceptance, traversal-order changes or seam repair.
namespace Individuals {class Plan;}
namespace MixedModels {class Plan;}
namespace BirchCohort {class Plan;}
class Plan
{
    Ticket Key{};
    int X{},Y{};
    Coast::Field Field{};
    Counts Count{};
    unsigned Cursor{};
    bool Started{},Bad{};
    std::array<Detail::Offer,MaxVisits> FieldRows{};
    std::array<Row,MaxRows> Accepted{};
    bool Stop(){Bad=true;return false;}

    bool Wins(int a,int b) const
    {
        const auto& here=FieldRows[b*Width+a];
        for (int j=b-Halo;j<=b+Halo;++j)
        for (int i=a-Halo;i<=a+Halo;++i)
        {
            const auto& other=FieldRows[j*Width+i];
            if (!other.Value.Tree.Id || other.Rank<here.Rank ||
                (other.Rank==here.Rank && other.Value.Tree.Id>=here.Value.Tree.Id)) continue;
            if (Conflict(here.Value,other.Value)) return false;
        }
        return true;
    }
public:
    bool Begin(const Ticket& key,int x,int y)
    {
        if (Bad || Started || !key.Valid() || !Inside(x,y)) return Stop();
        Started=true;
        Key=key;X=x;Y=y;
        const auto salt=key.Seed^unsigned(key.Layout)^Coast::Scramble(unsigned(key.Layout>>32));
        // Only Noise and Unit use this field. Terrain belongs to Ground.
        Field.Seed=Coast::Scramble(salt^0x511e0101u);
        return true;
    }
    void Cancel(){Bad=true;}
    bool Ready() const {return !Bad && Started && Cursor==MaxSteps;}
    const Counts& Stats() const {return Count;}
    int TileX() const {return X;}
    int TileY() const {return Y;}
    unsigned Work() const {return Cursor;}
    std::optional<std::span<const Row>> Resolve(const Ticket& key) const
    {
        if (!Ready() || !(key==Key)) return {};
        return std::span<const Row>(Accepted.data(),Count.Accepted);
    }
    template<class Source>
    bool Step(const Ticket& key,const Source& src,unsigned budget)
    {
        return Advance<Source,void>(key,src,budget,nullptr);
    }
private:
    friend class Individuals::Plan;
    friend class MixedModels::Plan;
    friend class BirchCohort::Plan;
    template<class Source,class Models>
    bool Advance(const Ticket& key,const Source& src,unsigned budget,Models* models)
    {
        if (Bad || !Started || !(key==Key) || !src.Current(key)) return Stop();
        while (budget && Cursor<MaxSteps)
        {
            --budget;
            if (Cursor<MaxVisits)
            {
                const int a=int(Cursor%Width)-Halo,b=int(Cursor/Width)-Halo;
                auto& offer=FieldRows[Cursor];
                ++Count.Visited;
                using R=Detail::Result;
                const auto result=Detail::Prepare(src,key,Field,X*Cells+a,Y*Cells+b,offer,Count,models);
                if (result==R::Missing) return Stop();
                if (result!=R::Fit) offer={};
                if (a>=0 && b>=0 && a<Cells && b<Cells)
                {
                    Count.Habitat+=unsigned(result==R::Habitat);
                    Count.Gap+=unsigned(result==R::Gap);
                    Count.Support+=unsigned(result==R::Support);
                    Count.Blocked+=unsigned(result==R::Blocked);
                }
            }
            else
            {
                const int p=int(Cursor-MaxVisits),a=p%Cells+Halo,b=p/Cells+Halo;
                const auto& r=FieldRows[b*Width+a].Value;
                if (r.Tree.Id)
                {
                    if (!Wins(a,b)) ++Count.Lost;
                    else
                    {
                        if (Count.Accepted>=MaxRows) return Stop();
                        if constexpr (!std::is_void_v<Models>)
                            if (!models->Keep(r,unsigned(p),Count.Accepted)) return Stop();
                        Accepted[Count.Accepted++]=r;
                        Count.Bodies+=unsigned(r.Solid);
                        Count.Banks+=unsigned(r.Bank);
                        Count.Slopes+=unsigned(r.Grade>.22);
                        Count.SteepSoil+=unsigned(r.Mount==Seat::Escarpment);
                    }
                }
            }
            ++Cursor;
        }
        if (!src.Current(key)) return Stop();
        return true;
    }
};
static_assert(sizeof(Plan)<=192*1024);
}
