#pragma once
#include "Forest.h"
#include "Watershed.h"

namespace Odyssey
{
// Natural benches only. All fields are geometric or ecological
// observations. A static freeboard is not the flood return level.
struct Parcel
{
    Point Centre{};
    int Access=-1,Arm=-1;
    double Radius{},Grade{},Relief{},Freeboard{},BankM{},GroundM{},Solar{},Exposure{};
    double Soil{},Rock{},NearestTree=-1.,WaterDepth{},WalkM{},ToIntakeM{},ExpansionM{};
    std::optional<double> FloodMargin;
};
struct Choice
{
    std::vector<Parcel> Sites;
    int Examined{},Occupied{},Unlevel{},Unknown{};
    bool RejectPool{};
};
inline bool Distinct(const std::vector<Parcel>& sites,Point p)
{
    for(const auto& s:sites) if(Path::Range(s.Centre,p)<96.) return false;
    return true;
}
inline bool Level(const Land::Support& s)
{
    return Path::Firm(s) && s.MaxGrade<=.20 && s.RiseM+s.DropM<=1.25;
}

// Use actual standing nodes, retaining the entire two-way access prefix.
// 10 m diameter, optionally expand to 15 m. Ground support is continuous
// across every clipped triangle. Check wind and sun on the same revision.
inline Choice Homes(const Ground& g,const Route& r,const Forest& forest,
                    const Land::Landing::Approach& a,const std::atomic_bool& cancel)
{
    Choice out{};
    if(!r.Ready() || r.Id.Source.Terrain!=g.Digest() || a.Terrain!=g.Digest() ||
       r.Id.Forest!=forest.Signature()) return out;
    const auto line=g.Course(a.Reach);
    const auto& intake=line[a.Drop.Upper-1];
    const auto& pool=line[a.Drop.Pool];
    const auto control=g.Footprint(pool.X,pool.Y,5.);
    out.RejectPool=control && !Level(*control);
    std::vector<Parcel> candidates;
    double travel=0.;
    for(int i=0;i<int(r.Feet.size()) && out.Examined<2048;++i)
    {
        if(cancel) return {};
        const auto p=r.Feet[i];
        if(i) travel+=Path::Range(r.Feet[i-1],p);
        ++out.Examined;
        if(!forest.Known(p,9.)){++out.Unknown;continue;}
        if(!forest.Clear(p,p,5.)){++out.Occupied;continue;}
        const auto pad=g.Footprint(p.X,p.Y,5.);
        const auto site=g.Sample(p.X,p.Y);
        if(!pad || !site || !Level(*pad)) {++out.Unlevel;continue;}
        Parcel s{};
        s.Access=i;s.Centre=p;s.Radius=5.;s.WalkM=travel;
        s.Grade=pad->MaxGrade;s.Relief=pad->RiseM+pad->DropM;
        s.Freeboard=pad->ElevationM-pad->DropM-site->StageM;
        s.BankM=site->BankM;s.Arm=site->Reach;s.GroundM=site->ElevationM;
        s.Solar=site->Solar;s.Exposure=site->Exposure;
        s.Soil=pad->MinSoil;s.Rock=pad->MaxBedrock;
        s.ToIntakeM=Path::Range(p,{intake.X,intake.Y});
        if(forest.Known(p,11.5) && forest.Clear(p,p,7.5))
            if(const auto ext=g.Footprint(p.X,p.Y,7.5);ext && Level(*ext)) s.ExpansionM=7.5;
        const auto channel=g.Course(s.Arm);
        const auto nearest=std::lower_bound(channel.begin(),channel.end(),site->AlongM,
            [](const Land::Station& t,double d){return t.AlongM<d;});
        if(nearest!=channel.end())
        {
            const auto f=g.Face(nearest->X,nearest->Y);
            if(f) s.WaterDepth=std::max(0.,nearest->StageM-f->Height(nearest->X,nearest->Y));
        }
        forest.Each(p,32.,[&](const Stem& t){
            const double d=Path::Range(p,t.Position);
            if(d<=32. && (s.NearestTree<0. || d<s.NearestTree)) s.NearestTree=d;
            return true;});
        candidates.push_back(s);
    }
    // Keep three separate trade-offs, not a universal ranking.
    const auto select=[&](auto eligible,auto cost){
        const Parcel* best=nullptr;
        for(const auto& s:candidates)
            if(eligible(s) && Distinct(out.Sites,s.Centre) && (!best || cost(s)<cost(*best))) best=&s;
        if(best) out.Sites.push_back(*best);
    };
    select([&](const Parcel& s){return s.Arm==a.Reach && s.ToIntakeM<100.;},
           [](const Parcel& s){return s.ToIntakeM;});
    select([](const Parcel& s){return s.BankM<32.;},[](const Parcel& s){return s.BankM;});
    select([](const Parcel& s){return s.Freeboard>=2.;},
           [](const Parcel& s){return -s.Freeboard;});
    if(cancel) return {};
    return out;
}

struct WheelSeat
{
    Point Pad{};
    int Step=-1;
    double ReliefM{},Grade{},InletM{},OutletM{},ClearAboveTailM{};
};
// Screen a 4 m diameter machinery base beside the actual lower reach.
// Both connections have to remain short and on the same bank. These
// are lengths in plan. They do not certify a penstock or a tailrace.
inline std::optional<WheelSeat> MachineSpace(const Ground& g,const Water& w,
                                            const Forest& forest,const Route& r)
{
    if(!r.Ready() || !w.Connected || w.Site.Terrain!=g.Digest() ||
       r.Id.Source.Terrain!=g.Digest() || r.Id.Forest!=forest.Signature()) return {};
    const auto line=g.Course(w.Site.Arm);
    if(w.Site.Intake<0 || w.Site.Return<=w.Site.Intake || w.Site.Return>=int(line.size())) return {};
    const auto& inlet=line[w.Site.Intake];const auto& outlet=line[w.Site.Return];
    std::optional<WheelSeat> best;
    for(int j=0;j<int(r.Feet.size());++j)
    {
        const Point p=r.Feet[j];
        const double in=Path::Range(p,{inlet.X,inlet.Y}),out=Path::Range(p,{outlet.X,outlet.Y});
        if(in>64. || out>24. || !forest.Known(p,6.) || !forest.Clear(p,p,2.)) continue;
        const auto support=g.Footprint(p.X,p.Y,2.);
        const auto s=g.Sample(p.X,p.Y);
        if(!support || !s || !Level(*support) || s->Reach!=w.Site.Arm ||
           s->ElevationM-support->DropM<=outlet.StageM || s->ElevationM>=inlet.StageM) continue;
        if(!best || in+out<best->InletM+best->OutletM)
            best=WheelSeat{p,j,support->RiseM+support->DropM,support->MaxGrade,in,out,
                           s->ElevationM-support->DropM-outlet.StageM};
    }
    return best;
}

struct Branch
{
    int Fork=-1,Rejoin=-1;
    double TravelM{},SeparationM{};
    std::vector<Point> Feet;
};
// Try bypassing a natural bend. The separation test is against the
// complete original segment, not the distance from a single waypoint.
inline Branch Alternative(const Ground& g,const Forest& forest,const Route& r,const std::atomic_bool& cancel)
{
    if(!r.Ready() || r.Id.Forest!=forest.Signature() || r.Id.Source.Terrain!=g.Digest()) return {};
    for(int attempt=0;attempt<6;++attempt)
    {
        const int end=r.Entry-12-attempt*70,begin=end-64;
        if(begin<1 || cancel) return {};
        if(begin<=r.Bank) continue;
        const auto p=r.Feet[begin+32];
        Branch b{begin,end,0.,0.,{r.Feet[begin]}};
        const auto free=[&](Point x,Point y){
            return Gap(x,y,p)>24. && forest.Covered(x,y) && forest.Clear(x,y);};
        Path::Effort work{};
        if(!Join(g,r.Feet[end],cancel,free,work,b.Feet,4800)) continue;
        bool ok=true;
        double divergent=0.;
        for(size_t i=1;i<b.Feet.size();++i)
        {
            const auto x=b.Feet[i-1],y=b.Feet[i];
            const auto clear=[&](Point u,Point v,const Land::Support&){return free(u,v);};
            if(cancel || !Path::Chord(g,x,y,clear) || !Path::Chord(g,y,x,clear)){ok=false;break;}
            const double d=Path::Range(x,y);
            b.TravelM+=d;
            double near=4096.;
            for(int j=begin;j<end;++j) near=std::min(near,Gap(r.Feet[j],r.Feet[j+1],y));
            b.SeparationM=std::max(b.SeparationM,near);
            if(near>=14.) divergent+=d;
        }
        if(ok && divergent>=35. && b.SeparationM>=22.) return b;
    }
    return {};
}

// Stage both options against the same new grid. The branch replaces
// only its fork interval for measurement. Shared sections count once.
inline std::optional<Route> IncludeBranch(const Ground& g,const Chart& c,const Route& main,
                                          const Branch& b,Grid& draft)
{
    if(!main.Ready() || b.Fork<=main.Bank || b.Fork>=b.Rejoin || b.Rejoin>=main.Entry ||
       main.Entry>=int(main.Feet.size()) || b.Feet.size()<2 ||
       b.Feet.front()!=main.Feet[b.Fork] || b.Feet.back()!=main.Feet[b.Rejoin]) return {};
    Route alt=main;
    alt.Feet.erase(alt.Feet.begin()+b.Fork,alt.Feet.begin()+b.Rejoin+1);
    alt.Feet.insert(alt.Feet.begin()+b.Fork,b.Feet.begin(),b.Feet.end());
    alt.Entry+=int(b.Feet.size())-(b.Rejoin-b.Fork+1);
    alt.PeakGrade=alt.LengthM=alt.NearWaterM=0.;
    alt.FirstMissing={};
    for(size_t i=1;i<alt.Feet.size();++i)
        if(!Path::Chord(g,alt.Feet[i-1],alt.Feet[i],[&](Point x,Point y,const Land::Support& s){
            const double length=Path::Range(x,y);
            alt.LengthM+=length;
            if(s.MinBankM<20.) alt.NearWaterM+=length;
            alt.PeakGrade=std::max(alt.PeakGrade,s.MaxGrade);
            return true;})) return {};
    Path::Trail trail{};
    trail.Layout=c.Signature();trail.Terrain=g.Digest();trail.Finish=Path::End::Pool;
    trail.Bank=alt.Bank;trail.Entry=alt.Entry;trail.Pool=int(alt.Feet.size())-1;trail.Points=alt.Feet;
    if(!Path::Include(g,c,trail,draft)) return {};
    alt.NewFine=draft.Fine;
    return alt;
}
}
