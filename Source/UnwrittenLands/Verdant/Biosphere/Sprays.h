#pragma once
#include "EventRights.h"
#include "../Arbor/ShootBands.h"

namespace Verdant::Biosphere::Woodland
{
// New, upright decorative cohorts in a fresh mixed forest. Insert after
// the approved event and A35 prefix and BEFORE deriving any new herbs.
// Never modify a granted plant or reduce an earlier footprint. Retain
// the full padded discs for all subsequent growth and external consumers.
class Sprays
{
    using Plan=GapSaplings;
    using Row=Plan::Row;
    using Profile=Arbor::Compact::Profile;
    using Bands=Arbor::ShootBands::Profile;
    using Right=Plan::Right;
    static constexpr unsigned Attempts=8,StationCount=16,MaxGroup=6;
    static constexpr double HeightPad=.02,CorePad=.005;
    static_assert(Plan::Cells*Plan::Cells<(1u<<17) && Attempts*StationCount==128);
    static_assert(Ecoregions::Revision==1);

public:
    struct Ticket
    {
        std::uint64_t First,Owner,Survey,Events;
        std::size_t Parts;
        bool Fresh,MatchingArt,FlexibleTips;
        bool operator==(const Ticket&) const=default;
    };
    struct Counts
    {
        unsigned Families{},Tests{},Terrain{},Grade{},Habitat{},FirstHold{},Adult{},Closed{},
                 Collision{},Small{},Groups{};
    };
    static const Profile* Form(unsigned code)
    {
        if (code==113 || code==314) return Arbor::Compact::Find(code);
        if (code==114 || code==315) return Arbor::Pocket::Find(code);
        return nullptr;
    }
private:
    const CanopyLayer& Initial;
    Ticket Frozen{};
    Counts Count{};
    Plan Plot;
    std::size_t Limit{},Checked{};
    EventRights::Receipt Original;
    static constexpr const auto& Edge=Arbor::Compact::EdgesM;

    static bool Verified(unsigned code)
    {
        const auto* p=Form(code);
        const auto* b=Arbor::ShootBands::Find(code);
        if (!p || !b || !p->Decorative || p->StemClass!=1 || p->StemRadiusM>.028 ||
            p->Code!=code || b->Code!=code || p->RadiusM!=.60 || p->RootM!=.34 ||
            p->MinScale!=.90 || p->MaxScale!=1.06 || p->MaxGrade!=.52 || p->ReliefM!=.1768 ||
            p->BranchM<.46 || p->DepthM!=-Edge.front() || p->HeightM!=Edge.back() ||
            b->FullM!=p->BandRadiusM) return false;
        for (std::size_t i=0;i<b->FullM.size();++i)
            if (!(0.<b->HardM[i] && b->HardM[i]<=b->FullM[i] && b->FullM[i]<=p->RadiusM)) return false;
        return true;
    }

    // Bounds include every tier and all class-1 motion. Both directions
    // matter. A rigid twig can never enter another shoot's flexible band.
    static bool Apart(const Row& a,const Row& b,bool tips)
    {
        const auto& u=a.Plant;
        const auto& v=b.Plant;
        const double d=std::hypot(u.X-v.X,u.Y-v.Y);
        if (d>a.Crown+b.Crown+CorePad) return true;
        if (d<=std::max(a.Root+b.Crown,b.Root+a.Crown)+Plan::Gap) return false;
        const Bands& m=*Arbor::ShootBands::Find(u.Form);
        const Bands& n=*Arbor::ShootBands::Find(v.Form);
        for (std::size_t i=0;i<m.FullM.size();++i)
        {
            const double lo=u.Z+Edge[i]*u.Scale-HeightPad,hi=u.Z+Edge[i+1]*u.Scale+HeightPad;
            for (std::size_t j=0;j<n.FullM.size();++j)
            {
                if (v.Z+Edge[j]*v.Scale>hi) break;
                if (v.Z+Edge[j+1]*v.Scale<lo) continue;
                const auto hard=std::max(m.HardM[i]*u.Scale+n.FullM[j]*v.Scale,
                                         m.FullM[i]*u.Scale+n.HardM[j]*v.Scale);
                if (d<=CorePad+(tips ? hard : m.FullM[i]*u.Scale+n.FullM[j]*v.Scale)) return false;
            }
        }
        return true;
    }
    bool ClearOfAdults(const Row& q,double edge) const
    {
        const auto& t=q.Plant;
        const auto& bands=*Arbor::ShootBands::Find(t.Form);
        return Rights::Space(Initial.Trees,t.X,t.Y,edge,[&](const Stem& held)->std::optional<bool>{
            const auto* old=Initial.Lookup(held);
            if (!old) return false;
            const double d=std::hypot(held.X-t.X,held.Y-t.Y);
            for (const auto& slab:old->Bands)
            {
                const double lo=held.Z+slab.LowM*held.Scale-HeightPad;
                const double hi=held.Z+slab.HighM*held.Scale+HeightPad;
                for (std::size_t j=0;j<bands.FullM.size();++j)
                {
                    if (t.Z+Edge[j]*t.Scale>hi) break;
                    if (t.Z+Edge[j+1]*t.Scale>=lo &&
                        d<=slab.RadiusM*held.Scale+bands.FullM[j]*t.Scale+Plan::Gap) return false;
                }
            }
            return true;
        }).value_or(false);
    }
    static double Draw(unsigned key,unsigned n)
    {
        return Coast::Scramble(key+n*0x9e3779b9u)*(1./4294967296.);
    }

    // Clearing and meadow potential protect openings even near a parent.
    // In a disturbed patch, intermittent light releases several neighbours
    // at once. High old growth keeps stretches of open forest floor.
    template<class Community>
    static double Supply(const Community& c,const Floor& f,const World& w,double x,double y)
    {
        using F=Ecoregions::Family;
        using Coast::Ramp;
        const auto salt=Coast::Scramble(w.Producer^0xe8ae80b9u);
        const double ridge=w.Field.Noise(x,y,31.,salt);
        const double pocket=w.Field.Noise(x+6.*ridge,y,11.,salt+1);
        const double disturbance=c.Weight(F::Storm)+c.Weight(F::Young)+.4*f.Breakage;
        const double gap=Unit(c.Weight(F::Clearing)+c.Weight(F::Meadow)+c.Weight(F::Marsh)+
                              c.Weight(F::Alpine)+c.Weight(F::Dune)+c.Weight(F::RockyCoast));
        const double ecology=Ramp(.31,.58,c.Closure)*Ramp(.15,.46,c.Density)*(1.-gap);
        const double phase=.51*ridge+.49*pocket+.27*disturbance-.49*c.Weight(F::OldGrowth);
        return Unit(ecology*(.68+.42*c.Shrub+.31*f.Regrowth)*Ramp(-.53,-.07,phase));
    }
    template<class Community>
    static unsigned Species(const Community& c,const Floor& f,const Site& s,const Stem& parent,double seed)
    {
        const double conifer=c.Conifer+.26*(parent.Form/100==1)+.44*f.Needles;
        const double shade=.72*f.Shade+.28*(1.-c.Solar);
        const double fir=(.22+.86*conifer+.24*s.Moisture)*(.49+.77*shade);
        const double pine=(.17+.63*conifer+.45*c.Exposure)*(.17+f.Sun);
        const double birch=(.25+.65*c.Pioneer+.62*c.Wetwood+.47*f.Breakage)*(.31+f.Sun)*(.51+s.Moisture);
        const double beech=(.12+.9*c.Hardwood+.6*f.Leaves)*(.24+shade)*(.45+c.Shelter);
        const double p=seed*(fir+pine+birch+beech);
        return p<fir?113u:p<fir+pine?114u:p<fir+pine+birch?314u:315u;
    }
    template<class Contact>
    bool Recruit(const Stem& parent,const Contact& contact)
    {
        if (TreeArt::Find(parent.Form)->Intent!=TreeArt::Collision::ExistingProxy) return true;
        const auto& w=Initial.Land;
        const auto source=Coast::Scramble(unsigned(parent.Id)^w.Digest^Coast::Scramble(w.Producer));
        const double bearing=6.283185307179586*Draw(source,0);
        const auto cell=std::uint64_t(((parent.Id>>16)&65535u)-1)*Plan::Cells+((parent.Id&65535u)-1);
        if (cell>=Plan::Cells*Plan::Cells) return false;
        ++Count.Families;
        // The same parent-level opportunity applies to all eight alternatives.
        // Sampling more dry spots cannot bypass the local habitat gate.
        const auto threshold=Draw(source,1);
        for (unsigned trial=0;trial<Attempts;++trial)
        {
            const auto key=Coast::Scramble(source^((trial+1)*0x7aa45b75u));
            const double a=bearing+2.39996323*trial+.51*(Draw(key,0)-.5);
            const double d=2.68+4.86*Draw(key,1);
            const auto cx=Plan::Snap(parent.X+d*std::cos(a));
            const auto cy=Plan::Snap(parent.Y+d*std::sin(a));
            const auto orientation=6.283185307179586*Draw(key,2);
            const auto family=Draw(key,3);
            std::array<Row,MaxGroup> group{};
            unsigned n=0;
            for (unsigned k=0;k<StationCount && n<MaxGroup;++k)
            {
                if (k && !n) break;
                ++Count.Tests;
                // A broken collar of younger shoots, with a few farther
                // offsets along the brighter side. Never key on survival.
                const unsigned address=16u+k*8u;
                const double turn=orientation+2.39996323*k+.34*(Draw(key,address)-.5);
                const double span=k==0?0.:k<=9?1.028+.147*Draw(key,address+1):
                                        1.59+.52*Draw(key,address+1);
                const double x=Plan::Snap(cx+span*std::cos(turn)),y=Plan::Snap(cy+span*std::sin(turn));
                if (std::abs(x)>=477. || std::abs(y)>=477.) {++Count.Terrain;continue;}
                const auto s=w.At(x,y);
                if (!s || !Usable(*s)) return false;
                if (s->ElevationM<=3. || s->ElevationM>=79. || s->ChannelM<19. || s->CoastM<16. ||
                    s->Bedrock>.64 || s->Soil<.32 || s->Exposure>.72 || s->Moisture<.155 ||
                    s->Moisture>.82 || s->Substrate==Terra::Cover::Strand || s->Substrate==Terra::Cover::Scree)
                    {++Count.Terrain;continue;}
                const double size=Plan::Snap(.90+.16*(.28*Draw(key,4)+.72*Draw(key,address+2)));
                const double crown=.60*size,edge=crown+Plan::Gap;
                if (!Initial.OpenFloor(x,y,edge) || !Initial.Plan.Free(x,y,edge) || !Plot.Free(x,y,edge))
                    {++Count.FirstHold;continue;}
                const double grade=Belt::Grade(w,x,y,crown);
                if (!(grade<=.52 && grade*.34<=.1768 && grade*.60+.02<=.46)) {++Count.Grade;continue;}
                const auto stand=Initial.Nearby(x,y);
                if (!stand) return false;
                if (stand->RootRoom<=edge || stand->Adults<2) {++Count.Adult;continue;}
                const auto floor=Initial.Trees.At(w,x,y);
                if (!floor) return false;
                const auto c=Ecoregions::Sample(w,x,y,*s,floor->Shade);
                if (!c) return false;
                const double target=Supply(*c,*floor,w,x,y);
                if (target<.08 || (!k && threshold>=target) || c->Salt>.2 || c->Flood>.66 ||
                    c->TemperatureC<2. || floor->Shade>.985) {++Count.Habitat;continue;}
                const auto code=Species(*c,*floor,*s,parent,
                    Draw(key,address+3)<.67?family:Draw(key,address+4));
                const auto id=(parent.Id&0xffffffff00000000ull)|0xc4000000ull|(cell<<7)|(trial<<4)|k;
                const Row q{{id,code,x,y,s->ElevationM,size,360.*Draw(key,address+5)},parent.Id,
                             .34*size,crown};
                if (stand->Room<=edge && !ClearOfAdults(q,edge)) {++Count.Adult;continue;}
                bool apart=true,joined=!n;
                for (unsigned i=0;i<n;++i)
                {
                    if (!Apart(group[i],q,Frozen.FlexibleTips)) {apart=false;break;}
                    joined|=std::hypot(x-group[i].Plant.X,y-group[i].Plant.Y)<1.48;
                }
                if (!apart || !joined) {++Count.Collision;continue;}
                const auto decision=contact(q,edge);
                if (decision==Right::Closed) {++Count.Closed;continue;}
                if (decision!=Right::Open) return false;
                group[n++]=q;
            }
            if (n<3) {Count.Small+=n>0;continue;}
            if (Plot.Rows.size()+n>Limit) return false;
            // Only a complete thicket occupies space. Unrelated groups
            // remain separated by both full discs plus their original gaps.
            for (unsigned k=0;k<n;++k)
            {
                const auto& q=group[k];
                auto& head=Plot.Head[Plan::Bin(q.Plant.Y)*Plan::Side+Plan::Bin(q.Plant.X)];
                Plot.Next.push_back(head);
                head=std::int16_t(Plot.Rows.size());
                Plot.Rows.push_back(q);
            }
            ++Count.Groups;
            break;
        }
        return true;
    }

public:
    explicit Sprays(const CanopyLayer& first):Initial(first){}
    Sprays(const Sprays&)=delete;
    Sprays& operator=(const Sprays&)=delete;

    bool Begin(const Ticket& t)
    {
        if (Plot.Failed || Plot.Token || !t.Fresh || !t.MatchingArt || !t.Owner || !t.Events ||
            t.Owner==t.First || !t.Survey || !t.Parts || t.Parts>512 || Initial.Retained ||
            !Initial.Resolve(t.First) || !Verified(113) || !Verified(114) || !Verified(314) || !Verified(315))
            return Plot.Stop();
        const auto n=Thicket::PrefixRows(Initial.Prior).size();
        const auto kept=n+t.Parts+Initial.Plan.Rows.size();
        if (kept>=Regeneration::MaxPrior) return Plot.Stop();
        Frozen=t;
        Original.Word(n);
        Limit=Regeneration::MaxPrior-kept;
        static_assert(Regeneration::MaxPrior<=32768);
        Plot.Token=t.Owner;
        Plot.Head.assign(Plan::Side*Plan::Side,-1);
        Plot.Rows.reserve(Limit);
        Plot.Next.reserve(Limit);
        Plot.Count=Initial.Stems.size();
        return true;
    }
    bool Current(const Ticket& t) const
    {
        return !Plot.Failed && Plot.Token && t==Frozen && Initial.Ready() && Initial.Current(Frozen.First);
    }
    bool Ready() const {return Plot.Token && !Plot.Failed && Plot.Cursor==Plot.Count;}
    // The owner certifies the immutable event packet, all edits, wildlife
    // lanes, ground, water and external rights on this exact ticket. One
    // work unit verifies 64 survey discs or processes one adult family.
    template<class Contact>
    bool Step(const Ticket& t,const Contact& contact,unsigned budget)
    {
        if (!Current(t) || !budget) return Plot.Stop();
        const auto& prior=Thicket::PrefixRows(Initial.Prior);
        while (Checked<prior.size() && budget)
        {
            const auto end=std::min(prior.size(),Checked+64);
            for (;Checked<end;++Checked)
            {
                const auto& d=prior[Checked];
                Original.Disc(d.X,d.Y,d.R);
            }
            --budget;
        }
        if (Checked<prior.size()) return true;
        if (Original.Value!=Frozen.Survey) return Plot.Stop();
        for (;budget && Plot.Cursor<Plot.Count;--budget,++Plot.Cursor)
            if (!Recruit(Initial.Stems[Plot.Cursor].Tree,contact)) return Plot.Stop();
        return true;
    }
    std::optional<std::span<const Row>> Resolve(const Ticket& t) const
    {
        if (!Ready() || !Current(t)) return {};
        return std::span<const Row>(Plot.Rows);
    }
    const Counts& Report() const {return Count;}
    std::size_t Bytes() const {return sizeof(*this)-sizeof(Plot)+Plot.Bytes();}
};
}
