#pragma once
#include "BeltMix.h"
#include "PlantContact.h"
#include "../Ecoregions/StandPressure.h"
#include "../../CoastRill.h"

namespace Verdant::Biosphere::Woodland
{
// Fresh edition only, after mixed adults but BEFORE Freeze or any derived
// layer. Never remove an adult, reuse a stock transform, spawn an object,
// or grant an exception to an unavailable mask. All distances island SI.
class BankStand
{
public:
    using Id=std::uint64_t;
    static constexpr unsigned Revision=1,MaxTrials=4096;
    static constexpr double Reserve=PlantContact::PairM;
    struct Permit
    {
        // The owner binds world identity, masks, edit revision, actual bed,
        // crown library and immutable source order through a unique Epoch.
        Id Epoch,Parents;
        unsigned Seed,Producer,Digest,ScatterSeed,Edition;
        bool Fresh,Complete,SlopeArt;
        bool operator==(const Permit&) const=default;
    };
    struct Reach
    {
        double X,Y,Along,Distance;  // nearest fitted centreline, metres
        int Side;                    // +1 left looking downstream
    };
    struct Seat
    {
        // Dry includes upper stage, all touched root faces, floodplain,
        // coast and route. Clear includes stone, all external and oversized
        // reservations, saved edits, geometry and trunk proxy suitability.
        bool Dry{},Clear{};
        double Z{},Grade{},Above{},Below{},CrownRise{},WaterM{};
    };
    struct Offer
    {
        Belt::Row Row;
        Reach Section;
        Seat Ground;
    };
    struct Mounted
    {
        // Island metres, actual packed display columns and the physical
        // capsule's principal axis, full tip-to-tip height and radius.
        PlantContact::Readback Display;
        PlantContact::Vector Center,Axis;
        double Radius,Height;
    };
    struct Counts
    {
        unsigned Trials{},Existing{},Habitat{},Spacing{},Closed{},Support{},Water{},ChangedZ{};
    };

    // Ascending source order. Freeze hashes in the opposite direction.
    static Id ParentStamp(std::span<const Belt::Row> parents)
    {
        Id h=14695981039346656037ull;
        for (const auto& a:parents)
        {
            const auto& p=a.Tree;
            auto word=[&](Id n){h=(h^n)*1099511628211ull;};
            word(p.Id);word(p.Form);
            for (double v:{p.X,p.Y,p.Z,p.Scale,p.Yaw}) word(std::bit_cast<Id>(v));
        }
        return h;
    }

    bool Begin(const Permit& key,const World& w,const BeltMix& adults,
               std::span<const Coast::RillPoint> fitted)
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (w.TrialFloor) return Fail();
#endif
        if (Used || !key.Fresh || !key.Complete || !key.SlopeArt || !key.Epoch || !key.Parents ||
            !key.ScatterSeed || key.Edition!=Revision || !w.Valid() || !KeyMatches(key,w) ||
            !CoveSelection::MatchesProducer(w.Field,Terra::Valley::Recipe,w.Producer,w.Digest) ||
            !CoveSelection::ForestSeed(w.Field.Seed) || fitted.size()<2 || fitted.size()>Coast::BendCapacity)
            return Fail();
        Used=true;
        Key=key;
        Land=&w;
        Parents=adults.Rows();
        if (Parents.empty() || Parents.size()>Belt::MaxRows || ParentStamp(Parents)!=key.Parents) return Fail();
        Index.assign(Side*Side,0u);
        Id last=0;
        for (unsigned n=0;n<Parents.size();++n)
        {
            const auto& p=Parents[n].Tree;
            const int u=int(p.Id&65535u)-1,v=int((p.Id>>16)&65535u)-1;
            if (p.Id<=last || (p.Id>>32)!=key.Seed || u<0 || v<0 || u>=Side || v>=Side ||
                !TreeArt::Find(p.Form)) return Fail();
            const auto point=Wildwood::Scatter(key.ScatterSeed,u-N,v-N);
            // MSVC can reassociate Scatter in a cooked build. A second
            // evaluation can differ by a few low bits even for the same
            // cell. Keep the original pose and exact ParentStamp throughout.
            if (!(std::abs(point.X-p.X)<=1.e-12 && std::abs(point.Y-p.Y)<=1.e-12)) return Fail();
            Index[u+Side*v]=n+1;
            last=p.Id;
        }
        Seed=Coast::Scramble(key.ScatterSeed^key.Producer^key.Digest^0xf15cb073u);
        Trials.reserve(768);
        // Rasterise only the fitted path halo. Each cell is enumerated
        // once. Include cells overlapping multiple bends, resolve nearest
        // along-stream distance before giving any of them a vote.
        for (std::size_t k=1;k<fitted.size();++k)
        {
            const auto& a=fitted[k-1];const auto& b=fitted[k];
            const double dx=b.X-a.X,dy=b.Y-a.Y,l2=dx*dx+dy*dy;
            if (!(l2>0. && l2<=256. && b.Along>a.Along && a.Along>=0. && b.Along<=4096. &&
                  std::abs(a.X)<=512. && std::abs(a.Y)<=512. && std::abs(b.X)<=512. && std::abs(b.Y)<=512.))
                return Fail();
            for (int j=Bin(std::min(a.Y,b.Y)-Span);j<=Bin(std::max(a.Y,b.Y)+Span);++j)
            for (int i=Bin(std::min(a.X,b.X)-Span);i<=Bin(std::max(a.X,b.X)+Span);++i)
            {
                const unsigned cell=Cell(i,j);
                const auto p=Wildwood::Scatter(key.ScatterSeed,i,j);
                const double x=p.X-a.X,y=p.Y-a.Y,t=std::clamp((x*dx+y*dy)/l2,0.,1.);
                const double d2=(x-t*dx)*(x-t*dx)+(y-t*dy)*(y-t*dy);
                if (d2>Span*Span) continue;
                auto& flag=Index[cell];
                if (flag && !(flag&Marked)) continue;
                const Reach r{a.X+t*dx,a.Y+t*dy,a.Along+t*(b.Along-a.Along),
                              std::sqrt(d2),dx*y-dy*x>=0.?1:-1};
                if (flag)
                {
                    auto& prior=Trials[flag&~Marked].Near;
                    if (prior.Distance>r.Distance) prior=r;
                }
                else
                {
                    if (Trials.size()>=MaxTrials) return Fail();
                    flag=Marked|unsigned(Trials.size());
                    Trials.push_back({cell,Coast::Scramble(Seed^cell),r});
                }
            }
        }
        for (const auto& t:Trials) Index[t.Cell]=0;
        std::sort(Trials.begin(),Trials.end(),[](const auto& a,const auto& b){
            return a.Rank!=b.Rank ? a.Rank<b.Rank : a.Cell<b.Cell;
        });
        Tally.Existing=unsigned(Parents.size());
        Added.reserve(std::min<std::size_t>(Trials.size(),Belt::MaxRows-Parents.size()));
        return true;
    }
    // probe(x,y,root,crown,form,scale) must distinguish known veto (Seat{})
    // from unknown coverage (nullopt). The latter cancels the transaction.
    template<class Probe>
    bool Step(const Permit& key,const World& w,const Probe& probe,unsigned budget)
    {
        if (!budget || !Current(key,w)) return Fail();
        while (budget-- && Cursor<Trials.size())
            if (!Try(w,Trials[Cursor++],probe)) return Fail();
        return Current(key,w);
    }
    bool Ready() const {return Used && !Invalid && Cursor==Trials.size();}
    const Counts& Stats() const {return Tally;}
    std::size_t Bytes() const
    {
        return sizeof(*this)+Index.capacity()*sizeof(unsigned)+
            Added.capacity()*sizeof(Offer)+Trials.capacity()*sizeof(Trial);
    }
    std::optional<std::span<const Offer>> Resolve(const Permit& key,const World& w) const
    {
        if (!Current(key,w) || !Ready()) return {};
        return std::span<const Offer>(Added);
    }
    // The stock sequence must already be verified independently. Only this
    // owner may add fitted anchors. Seal the exact sorted union once so the
    // bodies, display groups, seed parents and later shade all agree.
    bool Merge(const Permit& key,const World& w,BeltMix& mixed,Canopy& canopy)
    {
        if (!Resolve(key,w) || Added.empty() || canopy.Count() || Parents.data()!=mixed.Rows().data() ||
            Parents.size()!=mixed.Rows().size() || ParentStamp(Parents)!=key.Parents) return false;
        std::sort(Added.begin(),Added.end(),[](const Offer& a,const Offer& b){return a.Row.Tree.Id<b.Row.Tree.Id;});
        const auto first=mixed.Stand.size();
        Parents={};
        for (const auto& q:Added)
        {
            mixed.Stand.push_back(q.Row);
            ++mixed.Tally.Added; ++mixed.Tally.Physical; ++mixed.Tally.Slopes;
            switch(q.Row.Tree.Form)
            {
            case 102: ++mixed.Tally.Gale; break;
            case 202: ++mixed.Tally.Vault; break;
            case 302: ++mixed.Tally.Lantern; break;
            case 101: break;
            default: return Fail();
            }
        }
        std::inplace_merge(mixed.Stand.begin(),mixed.Stand.begin()+first,mixed.Stand.end(),
            [](const Belt::Row& a,const Belt::Row& b){return a.Tree.Id<b.Tree.Id;});
        for (const auto& row:mixed.Stand) if (!canopy.Add(row.Tree)) return Fail();
        return canopy.Seal<false>(w,[&](const Stem& p){
            const auto* q=Find(p.Id);
            return q && q->Ground.Z==p.Z && q->Row.Tree.X==p.X && q->Row.Tree.Y==p.Y &&
                q->Row.Tree.Form==p.Form && q->Row.Tree.Scale==p.Scale && q->Row.Tree.Yaw==p.Yaw;
        });
    }
    // Sorted after Merge, for physical and visual readback only.
    const Offer* Find(Id id) const
    {
        const auto q=std::lower_bound(Added.begin(),Added.end(),id,[](const Offer& a,Id b){return a.Row.Tree.Id<b;});
        return q!=Added.end() && q->Row.Tree.Id==id ? &*q : nullptr;
    }
    // One pose check for the stock axis and projected forms using that
    // same proxy. Never infer a valid mesh, bed or physics registration
    // from a matrix. The caller certifies those separately per row.
    static bool Aligned(const Stem& p,const Mounted& m)
    {
        const auto* form=TreeArt::Find(p.Form);
        if (!form || form->Intent!=TreeArt::Collision::ExistingProxy) return false;
        const auto& a=*form;
        // 20 m above and 2 m below pivot are conservative ceilings for
        // these parent profiles. Reject any larger library in Proof.
        if (!PlantContact::Fits(p,m.Display,a.CrownM,2.,20.) ||
            !PlantContact::Valid(m.Center) || !PlantContact::Valid(m.Axis) ||
            !PlantContact::Finite(m.Radius) || !PlantContact::Finite(m.Height)) return false;
        const double yaw=p.Yaw*.017453292519943295;
        const double u=std::cos(yaw)*p.Scale,v=std::sin(yaw)*p.Scale;
        const PlantContact::Vector target{p.X+.04*u+.02*v,p.Y+.04*v-.02*u,p.Z+1.99*p.Scale};
        const double error=PlantContact::Norm(PlantContact::Delta(m.Center,target))+
            .5*m.Height*PlantContact::Norm(PlantContact::Delta(m.Axis,{0.,0.,1.}))+
            .5*std::abs(m.Height-a.TrunkHeightM*p.Scale)+2.*std::abs(m.Radius-a.TrunkRadiusM*p.Scale);
        return m.Height>0. && m.Radius>0. && error<=.001;
    }
    // Resolve returns a proposal only. Pack and register offscreen, then
    // ask the actual owner to certify these readbacks in proposal order.
    // The callback binds the displayed mesh and maximum motion envelope,
    // actual gameplay body, support, crossings and all current exclusions.
    template<class Proof>
    bool CheckPacked(const Permit& key,const World& w,std::span<const Mounted> mounts,
                     const Proof& confirmed) const
    {
        if (!Resolve(key,w) || mounts.size()!=Added.size()) return false;
        for (std::size_t n=0;n<mounts.size();++n)
        {
            const auto& q=Added[n];
            const auto& p=q.Row.Tree;
            const auto& m=mounts[n];
            if (!Aligned(p,m)) return false;
            const std::optional<bool> ok=confirmed(q,m);
            if (!ok.value_or(false)) return false;
        }
        return Current(key,w);
    }
private:
    static constexpr int N=Wildwood::Limit,Side=2*N;
    static constexpr double Span=15.;
    static constexpr unsigned Marked=1u<<31;
    struct Trial {unsigned Cell,Rank;Reach Near;};
    std::vector<Trial> Trials;
    std::vector<unsigned> Index;
    std::vector<Offer> Added;
    std::span<const Belt::Row> Parents;
    const World* Land=nullptr;
    Permit Key{};
    Counts Tally{};
    unsigned Seed=0;
    std::size_t Cursor=0;
    bool Used=false,Invalid=false;
    static int Bin(double x){return std::clamp(int(std::floor(x/3.08)),-N,N-1);}
    static unsigned Cell(int i,int j){return unsigned((j+N)*Side+i+N);}
    bool Fail(){Invalid=true;return false;}
    static bool KeyMatches(const Permit& key,const World& w)
    {
        return key.Seed==w.Field.Seed && key.Producer==w.Producer && key.Digest==w.Digest;
    }
    bool Current(const Permit& key,const World& w) const
    {
        return Used && !Invalid && Land==&w && Key==key && KeyMatches(key,w);
    }
    // Same hard-root, proxy and crown competition as Belt. Include the
    // original 1.15 m slope support before any broadleaf substitution.
    bool Room(int i,int j,double x,double y,double radius,double crown,double size) const
    {
        if (std::hypot(x,y)<=6.71+radius ||
            (x>=-radius && x<=68.+radius && std::abs(y)<=3.55+radius) ||
            (x>=43.-radius && x<=61.+radius && y>=-radius && y<=7.+radius)) return false;
        for (int v=std::max(-N,j-2);v<=std::min(N-1,j+2);++v)
        for (int u=std::max(-N,i-2);u<=std::min(N-1,i+2);++u)
        {
            const auto at=Index[Cell(u,v)];
            if (!at) continue;
            const auto& row=at<=Parents.size() ? Parents[at-1] : Added[at-1-Parents.size()].Row;
            const auto& p=row.Tree;
            const auto& a=*TreeArt::Find(p.Form);
            const bool body=a.Intent==TreeArt::Collision::ExistingProxy;
            const double d=std::hypot(x-p.X,y-p.Y);
            if (d<=radius+(row.Slope?1.15:a.RootM)*p.Scale+.14 ||
                (body && d<=1.8+.205*(size+p.Scale)+Reserve) ||
                d<=std::max(body?2.46:1.63,(body?.46:.36)*(crown+a.CrownM*p.Scale))+Reserve)
                return false;
        }
        return true;
    }
    template<class Probe>
    bool Try(const World& w,const Trial& t,const Probe& probe)
    {
        ++Tally.Trials;
        const int i=int(t.Cell)%Side-N,j=int(t.Cell)/Side-N;
        const auto point=Wildwood::Scatter(Key.ScatterSeed,i,j);
        const auto x=point.X,y=point.Y;
        if (std::abs(x)>475. || std::abs(y)>475.) {++Tally.Habitat;return true;}
        const auto site=w.At(x,y);
        if (!site || !Usable(*site)) return false;
        const auto& s=*site;
        // The raw TraceCreek distance can disagree with the fitted bed.
        // Use the actual section here, and exact upper water in the probe.
        if (t.Near.Distance<2.5 || s.CoastM<9. || s.ElevationM<2.9 || s.ElevationM>78. ||
            s.Soil<.25 || s.Bedrock>.65 || s.Substrate==Terra::Cover::Strand ||
            s.Substrate==Terra::Cover::Scree)
            {++Tally.Habitat;return true;}
        const auto community=Ecoregions::Sample(w,x,y,s);
        if (!community) return false;
        using F=Ecoregions::Family;
        const auto& c=*community;
        const auto habitat=Ecoregions::Regional::Pressure(w,x,y,s,c);
        if (!habitat) return false;
        const bool ridge=w.Digest==CoveSelection::Ridge.Digest;
        const bool broad=w.Digest==CoveSelection::Wildwood.Digest;
        auto roll=[&](unsigned k){return Coast::Unit(Seed,i,j,52000u+k);};
        const double mineral=Coast::Ramp(.025,.25,s.SedimentM);
        const double wet=Unit(.56*s.Moisture+.24*c.Moisture+.2*mineral);
        const double light=c.Weight(F::Meadow)+c.Weight(F::Clearing)+c.Weight(F::Marsh);
        const double side=double(t.Near.Side);
        const double group=w.Field.Noise(x+side*8.,y,22.,Seed^0xebdf1a9du);
        const double lee=.37*c.Shelter+.63*habitat->Lee;
        const double patch=Coast::Ramp(-.58,.33,group+.42*lee+.21*wet+.24*mineral+
            .35*habitat->Enclosure-.26*habitat->Open-.44*light);
        const double capacity=Coast::Ramp(.25,.54,s.Soil)*(1.-Coast::Ramp(.46,.66,s.Bedrock));
        if (light>.78 || c.Salt>.12 || roll(0)>=capacity*(.18+.81*patch))
            {++Tally.Habitat;return true;}
        // A sheltered hardwood bank, broken spruce ribs and a more open
        // glacial birch margin share the same hard clearance tests. A
        // continuous field ties the leading species across adjacent bends.
        const double cohort=Coast::Ramp(-.42,.46,w.Field.Noise(
            x+.53*t.Near.Along,y+side*11.,33.,Seed^0x9213717bu));
        const double maple=Unit((broad?.38:.045)+.48*c.Hardwood+.31*habitat->Mature-.27*cohort)*
            Coast::Ramp(.08,.53,lee)*(1.-Coast::Ramp(.59,.78,wet))*(1.-Coast::Ramp(24.,64.,s.ElevationM));
        const double pioneer=Unit((ridge?.05:broad?.22:.39)+.35*mineral+.28*habitat->Pioneer+
            .34*wet+.41*cohort-.45*habitat->Evergreen-.27*c.Exposure);
        const double wind=Unit((ridge?.32:.05)+.67*c.Exposure+.37*habitat->Fallen+
            .32*habitat->Evergreen-.31*lee);
        const unsigned code=roll(1)<maple ? 202u : roll(2)<pioneer ? 302u : roll(3)<wind ? 102u : 101u;
        const auto& form=*TreeArt::Find(code);
        const double maturity=Unit(.30+.28*c.Age+.31*habitat->Mature+.2*group+.23*(roll(4)-.5));
        const double scale=.001*std::round(900.+160.*(.76*roll(5)+.24*maturity));
        // Retain the prior 1.15 m deep-root right even for a 1 m hardwood.
        const double root=scale*1.15+Reserve,crown=scale*form.CrownM+Reserve;
        if (crown>4.5 || !Room(i,j,x,y,root,crown,scale)) {++Tally.Spacing;return true;}
        const std::optional<Seat> contact=probe(x,y,root,crown,code,scale);
        if (!contact) return false;
        const auto& a=*contact;
        if (!a.Dry || !a.Clear) {++Tally.Closed;return true;}
        if (!(a.Grade>=0. && a.Above>=0. && a.Below>=0. && a.CrownRise>=0. &&
              a.WaterM>=0. && std::isfinite(a.Z+a.Grade+a.Above+a.Below+a.CrownRise+a.WaterM))) return false;
        // Leave the shingle and the low A36 shoulder. The protected root
        // edge, not just the stem, must clear the maximum wetted contour.
        if (a.WaterM<=1.60+root || a.Z<2.90) {++Tally.Water;return true;}
        if (a.Grade>Belt::SlopeLimit || std::max(a.Above,a.Below)>.598*scale ||
            a.CrownRise+Reserve+.12>=form.ClearanceM*scale)
            {++Tally.Support;return true;}
        if (Parents.size()+Added.size()>=Belt::MaxRows) return false;
        const Id id=(Id(Key.Seed)<<32)|(Id(j+N+1)<<16)|Id(i+N+1);
        if (std::abs(a.Z-s.ElevationM)>.00001) ++Tally.ChangedZ;
        Added.push_back({{{id,code,x,y,a.Z,scale,360.*roll(6)},{s.Exposure,maturity},false,true},t.Near,a});
        Index[t.Cell]=unsigned(Parents.size()+Added.size());
        return true;
    }
};
}
