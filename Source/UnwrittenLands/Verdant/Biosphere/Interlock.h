#pragma once
#include "CrownContest.h"
#include "BeltMix.h"
#include "../Terra/Woodland.h"

// New, isolated 4 m valley populations only. No saved grant or camera
// input. The host must reject a non-fresh ticket, revoke uncommitted
// registrations on failure, and build dependent rights from scratch.
namespace Verdant::Biosphere::Woodland
{
class Interlock
{
public:
    using Rule=CrownContest::Rule;
    using Meeting=CrownContest::Meeting;
    using Span=CrownContest::Span;
    using Row=Belt::Row;
    enum class Phase { Offer, Registered, Packed };
    enum class Answer { Unknown, Blocked, Clear };
    struct Ticket
    {
        Rule Policy{};
        unsigned Seed{},Producer{},Digest{};
        std::uint64_t Generation{},Claims{},Art{};
        bool operator==(const Ticket&) const=default;
    };
    struct Tally
    {
        unsigned Sites{},Unsuitable{},Open{},Lane{},Support{},Masks{},Young{},Seedless{},Adults{},Slopes{};
        unsigned Proxy{},Root{},Spacing{},Structure{},Slot{},Height{},Direction{},Tips{},Overflow{};
        unsigned SlotPairs{},VerticalPairs{},DirectionalPairs{},LeafPairs{},AdultVertical{},AdultDirectional{},AdultLeaf{};
    };
    struct Winner
    {
        Row Plant;
        Span Shape;
        std::uint64_t Source; // parent of the young family, zero for a primary stem
    };
    struct Sample
    {
        Answer Result=Answer::Unknown;
        // Certified maximum displacement over root, full swept mesh and body
        // relative to the proposal. Zero at offer only. Missing has no fit.
        double ErrorM=-1.;
    };
    static constexpr unsigned MaxRows=Belt::MaxRows;
    static constexpr int N=Wildwood::Limit,Side=2*N,Cells=Side*Side,Reach=4;
    static constexpr double SeedM=10.,Pad=CrownContest::Pad;
    static_assert(N==154 && MaxRows<65535);
    static_assert(3.08*(Reach+1.-.92)-.00002>2.*(4.40*1.06+Pad));
    static_assert(3.08*(Reach+1.-.92)-.00002>SeedM);
private:
    const World* Land=nullptr;
    Ticket Stamp{};
    Tally Counts{};
    std::vector<std::uint64_t> Order;
    std::vector<std::uint16_t> Index;
    std::vector<Winner> Stand;
    unsigned Salt{},Cursor{},Deferred{},Audit{};
    bool YoungPass=false,Failed=false,Complete=false,Verified=false;
    bool Stop(){Failed=true;return false;}
    static bool Ridge(const World& w){return w.Producer==0x54530116u;}
    template<class Host>
    bool Current(const Ticket& k,const World& w,const Host& host) const
    {
        return !Failed && Land==&w && Stamp==k && k.Seed==w.Field.Seed &&
            k.Digest==w.Digest && k.Producer==w.Producer && host.Current(k,w);
    }
    static bool Route(const Stem& p,double r)
    {
        return std::hypot(p.X,p.Y)<=6.71+r ||
            (p.X>=-r && p.X<=68.+r && std::abs(p.Y)<=3.55+r) ||
            (p.X>=43.-r && p.X<=61.+r && p.Y>=-r && p.Y<=7.+r);
    }
    template<class Visit>
    void Nearby(unsigned cell,const Visit& visit) const
    {
        const int i=int(cell%Side),j=int(cell/Side);
        for (int y=std::max(0,j-Reach);y<=std::min(Side-1,j+Reach);++y)
        for (int x=std::max(0,i-Reach);x<=std::min(Side-1,i+Reach);++x)
        {
            const auto pos=Index[y*Side+x];
            if (pos && !visit(Stand[pos-1])) return;
        }
    }
    struct Pairs {unsigned Slot{},Height{},Axes{},Tips{},High{},Interleaved{},Soft{};};
    bool Separate(unsigned cell,const Winner& a,Pairs& pairs)
    {
        bool clear=true;
        Nearby(cell,[&](const Winner& b)
        {
            const Meeting m=CrownContest::Compare(a.Plant.Tree,a.Shape,b.Plant.Tree,b.Shape,
                Stamp.Policy==Rule::Oriented || Stamp.Policy==Rule::Distal);
            if (CrownContest::Allows(Stamp.Policy,m))
            {
                const bool both=a.Shape.Body && b.Shape.Body;
                pairs.Slot+=m==Meeting::Slot;
                pairs.Height+=m==Meeting::Vertical;
                pairs.Axes+=m==Meeting::Directional;
                pairs.Interleaved+=both && m==Meeting::Directional;
                pairs.Tips+=m==Meeting::Foliage;
                pairs.High+=both && m==Meeting::Vertical;
                pairs.Soft+=both && m==Meeting::Foliage;
                return true;
            }
            switch (m)
            {
                case Meeting::Proxy:++Counts.Proxy;break;
                case Meeting::Root:++Counts.Root;break;
                case Meeting::Spacing:++Counts.Spacing;break;
                case Meeting::Slot:++Counts.Slot;break;
                case Meeting::Vertical:++Counts.Height;break;
                case Meeting::Directional:++Counts.Direction;break;
                case Meeting::Foliage:++Counts.Tips;break;
                default:++Counts.Structure;break;
            }
            clear=false;
            return false;
        });
        return clear;
    }
    // Live seed supply at the edge of a stand. Young rows never seed
    // one another. Same-species decline with distance and parent age.
    std::uint64_t Parent(unsigned cell,const Row& row,double draw) const
    {
        double best=0.;
        std::uint64_t id=0;
        const auto& p=row.Tree;
        Nearby(cell,[&](const Winner& q)
        {
            const auto& b=q.Plant.Tree;
            if (!q.Shape.Body || b.Form/100!=p.Form/100) return true;
            const double dist=std::hypot(p.X-b.X,p.Y-b.Y);
            if (dist>=SeedM) return true;
            const double score=(.50+.50*q.Plant.Growth.Maturity)*(1.-Coast::Ramp(4.,SeedM,dist));
            if (score>best || (score==best && b.Id<id)){id=b.Id;best=score;}
            return true;
        });
        return draw<best ? id : 0;
    }
    // Screen the complete root support with the larger physical hold.
    // Original grade/relief controls apply on the relevant art radius.
    // No art substitution once a stem enters the competition.
    template<bool Independent>
    bool Prepare(const World& w,const Site& s,Row& row) const
    {
        auto& p=row.Tree;
        const auto& a=*TreeArt::Find(p.Form);
        const bool body=a.Intent==TreeArt::Collision::ExistingProxy;
        const double hold=(body ? std::max(a.RootM,1.15) : a.RootM)*p.Scale+Pad;
        const auto disk=Terra::Woodland::Footprint(w,p.X,p.Y,hold);
        if (!disk || disk->Z!=p.Z || disk->Grade>Belt::SlopeLimit) return false;
        const auto fits=[&](const TreeArt::Profile& art)
        {
            const auto root=art.RootM*p.Scale+Pad==hold ? disk :
                Terra::Woodland::Footprint(w,p.X,p.Y,art.RootM*p.Scale+Pad);
            return root && root->Z==p.Z && root->Grade<=std::min(art.MaxGrade,art.ReliefM/art.RootM) &&
                std::max(root->Above,root->Below)+CrownContest::ReadbackM<art.ReliefM*p.Scale;
        };
        if (fits(a)) return true;
        if (!body) return false;
        row.Slope=true;
        p.Form=101;
        p.Form=BeltMix::Choose<Independent>(w,s,row,Salt^0x95ade351u);
        if (p.Form==101) return fits(Arbor::Hillside::Spire);
        const auto* hill=Arbor::Hillside::BankFor(p.Form);
        return hill && fits(hill->Limits);
    }

    template<bool Independent,class Host>
    bool Try(const World& w,unsigned cell,const Host& host)
    {
        const int i=int(cell%Side)-N,j=int(cell/Side)-N;
        const auto field=Independent ? Lineage::EcologyField(w) : w.Field;
        const auto [x,y,rank]=Wildwood::Scatter(field.Seed,i,j);
        const auto site=w.At(x,y);
        if (!site || !Usable(*site)) return Stop();
        const auto& s=*site;
        if (!YoungPass)
        {
            ++Counts.Sites;
            if (s.ElevationM<2.9 || s.ElevationM>=89. || s.ChannelM<13. || s.CoastM<5. ||
                s.NormalZ<.887 || s.Soil<=.12 || s.Moisture>=.94 || s.Bedrock>=.87 ||
                s.Substrate==Terra::Cover::Strand)
                {++Counts.Unsuitable;return true;}
        }
        const auto h=Belt::Habitat<Independent>(w,x,y,s);
        if (!YoungPass)
        {
            // Keep meadow cores. Smoothly varying shelter and a finer
            // pioneer patch break up the edge, independently of the walk.
            const auto local=Wildwood::Habitat(field,x,y,s.ElevationM,std::tan(s.SlopeRad),s.Moisture);
            const double gap=Coast::Ramp(.36,.80,local.Meadow)*(1.-Coast::Ramp(.10,.62,h.Grove));
            const double pocket=Coast::Ramp(-.36,.28,field.Noise(x,y,11.,24784)+.21*h.Shelter-.18*h.Pioneer);
            const double cover=h.Cover*(1.-gap)*(.46+.54*pocket);
            if (!(cover>=0. && cover<=1.)) return Stop();
            if (Coast::Unit(Salt,i,j,24670)>=cover){++Counts.Open;return true;}
        }
        Row row=Belt::Recruit<Independent>(w,s,h,i,j,x,y,rank,Salt);
        const auto* art=TreeArt::Find(row.Tree.Form);
        if (!art || Index[cell]) return Stop();
        const bool young=art->Intent==TreeArt::Collision::Decorative;
        if (young && !YoungPass)
        {
            // Only overwrite a consumed index. Deferred cells are
            // replayed from the same counter address on either region.
            Order[Deferred++]=cell;
            return true;
        }
        if (young!=YoungPass) return Stop();
        const auto parent=young ? Parent(cell,row,Coast::Unit(Salt,i,j,24785)) : 0;
        if (young && !parent){++Counts.Seedless;return true;}
        if (!Prepare<Independent>(w,s,row)){++Counts.Support;return true;}
        const auto& p=row.Tree;
        const auto shape=CrownContest::Measure(row);
        if (!shape) return Stop();
        if (Route(p,shape->Root+Pad)){++Counts.Lane;return true;}
        Pairs pairs;
        Winner entry{row,*shape,parent};
        if (!Separate(cell,entry,pairs)) return true;
        const auto top=Terra::Woodland::CrownFootprint(w,x,y,shape->Radius+Pad);
        const auto* full=TreeArt::Find(p.Form);
        if (!top || top->Z!=p.Z || top->Above+Pad>=full->ClearanceM*p.Scale)
            {++Counts.Support;return true;}
        const Sample live=host.Check(Stamp,w,static_cast<const Winner&>(entry),Phase::Offer);
        if (!Current(Stamp,w,host)) return Stop();
        if (live.Result==Answer::Blocked){++Counts.Masks;return true;}
        if (live.Result!=Answer::Clear || live.ErrorM!=0.) return Stop();
        if (Stand.size()>=MaxRows){++Counts.Overflow;return Stop();}
        Stand.push_back(entry);
        Index[cell]=std::uint16_t(Stand.size());
        if (young) ++Counts.Young; else ++Counts.Adults;
        Counts.Slopes+=row.Slope;
        Counts.SlotPairs+=pairs.Slot;
        Counts.VerticalPairs+=pairs.Height;
        Counts.DirectionalPairs+=pairs.Axes;
        Counts.AdultDirectional+=pairs.Interleaved;
        Counts.LeafPairs+=pairs.Tips;
        Counts.AdultVertical+=pairs.High;
        Counts.AdultLeaf+=pairs.Soft;
        return true;
    }

public:
    // Host.Current checks a separate fresh recipe, immutable generation,
    // exact authored meshes, complete signed rights and authority. Offer
    // is read-only. Unknown is a failure, never a gap to fill or skip.
    template<class Host>
    bool Begin(const Ticket& k,const World& w,const Host& host)
    {
        if (Land || Failed || !k.Generation || !k.Claims || !k.Art ||
            !CrownContest::Allows(k.Policy,Meeting::Apart) || !Belt::Control(w) ||
            !Terra::Woodland::Supported(w) || (Ridge(w) && !Lineage::Eligible(w))) return Stop();
        Stamp=k;Land=&w;
        if (!Current(k,w,host)) return Stop();
        const auto seed=Ridge(w) ? Lineage::EcologyField(w).Seed : w.Field.Seed;
        Salt=Coast::Scramble(seed^w.Producer^w.Digest^0x56334337u);
        Index.assign(Cells,0);
        Order.reserve(Cells);
        Stand.reserve(MaxRows);
        for (unsigned cell=0;cell<Cells;++cell)
            Order.push_back((std::uint64_t(Coast::Scramble(Salt^cell))<<32)|cell);
        std::sort(Order.begin(),Order.end());
        return Current(k,w,host) || Stop();
    }
    // Worker only. Budget counts cell probes. Do not expose the temporary
    // index, whose ordinals expire when the last step sorts by identity.
    template<class Host>
    bool Step(const Ticket& k,const World& w,unsigned budget,const Host& host)
    {
        if (!Current(k,w,host) || !budget || Complete) return Stop();
        while (budget-- && !Complete)
        {
            const unsigned cell=std::uint32_t(Order[Cursor++]);
            if (!(Ridge(w) ? Try<true>(w,cell,host) : Try<false>(w,cell,host))) return false;
            if (!YoungPass && Cursor==Cells){Cursor=0;YoungPass=true;}
            if (YoungPass && Cursor==Deferred)
            {
                if (!Counts.Adults || Counts.Sites!=Cells) return Stop();
                std::sort(Stand.begin(),Stand.end(),[](const Winner& a,const Winner& b){
                    return a.Plant.Tree.Id<b.Plant.Tree.Id;
                });
                Complete=true;
            }
        }
        return Current(k,w,host) || Stop();
    }
    const Tally& Stats() const {return Counts;}
    template<class Host>
    std::optional<std::span<const Winner>> Stage(const Ticket& k,const World& w,const Host& host) const
    {
        if (!Complete || !Current(k,w,host)) return {};
        return std::span<const Winner>(Stand);
    }
    // Used only on a detached empty canopy. No retained children, V2
    // snapshots, variant substitutions or preexisting claim handles.
    template<class Host>
    bool Freeze(const Ticket& k,const World& w,const Host& host,Canopy& trees)
    {
        if (trees.Count() || !Stage(k,w,host) || Frozen) return Stop();
        for (const auto& a:Stand) if (!trees.Add(a.Plant.Tree)) return Stop();
        if (!(Ridge(w) ? trees.Freeze<true>(w) : trees.Freeze(w)) || !Current(k,w,host)) return Stop();
        Frozen=&trees;Signature=trees.Snapshot();
        return Signature!=0 || Stop();
    }
    // Host.Check at both phases certifies the actual instance and body by
    // identity, full axes, registered mask, ground, route, water and swept
    // limbs, with the final native and packed frames independently. Pairwise
    // guards cover the aggregate displacement, not just a pivot difference.
    template<class Host>
    bool Inspect(const Ticket& k,const World& w,const Host& host,const Canopy& trees,unsigned budget)
    {
        if (!budget || Verified || !Matches(k,w,host,trees)) return Stop();
        for (;budget && Audit<Stand.size();--budget,++Audit)
        {
            const auto& a=Stand[Audit];
            const auto& q=a.Plant.Tree;
            const auto p=trees.Parent(Audit);
            if (!p || p->Id!=q.Id || p->Form!=q.Form || p->X!=q.X || p->Y!=q.Y || p->Z!=q.Z ||
                p->Yaw!=q.Yaw || p->Scale!=q.Scale) return Stop();
            for (const auto phase:{Phase::Registered,Phase::Packed})
            {
                const Sample check=host.Check(k,w,a,phase);
                if (check.Result!=Answer::Clear || !(check.ErrorM>=0. && check.ErrorM<=CrownContest::ReadbackM) ||
                    !Matches(k,w,host,trees)) return Stop();
            }
        }
        Verified=Audit==Stand.size();
        return true;
    }
    template<class Host>
    bool Ready(const Ticket& k,const World& w,const Host& host,const Canopy& trees) const
    {
        return Verified && Matches(k,w,host,trees);
    }
private:
    const Canopy* Frozen=nullptr;
    std::uint64_t Signature{};
    template<class Host>
    bool Matches(const Ticket& k,const World& w,const Host& host,const Canopy& trees) const
    {
        return Complete && Frozen==&trees && Current(k,w,host) && trees.Current(w) &&
            trees.Snapshot()==Signature && trees.Count()==Stand.size();
    }
};
}
