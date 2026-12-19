#pragma once
#include "CanopyLayer.h"
#include "PlantContact.h"
#include "../Arbor/Pocket.h"
#include "../Arbor/MoorMaple.h"
#include "../Ecoregions/Community.h"
#include "../Terra/Woodland.h"

namespace Verdant::Biosphere::Woodland
{
// Additive, decorative generation only. The caller owns the final Nurse and
// midstory receipts. No plant below is a source of further regeneration.
// Take one frozen pass before display. Edits or a different world invalidate
// the whole pass, including any unconsumed rows. No live pointers are owned.
class Recruits
{
public:
    using Row=GapSaplings::Row;
    using Right=GapSaplings::Right;
    using Id=std::uint64_t;
    static constexpr unsigned Revision=1,WideRevision=2,Stations=28,Limit=6,MaxFamilies=2048;
    static constexpr double Gap=GapSaplings::Gap+PlantContact::PairM;
    struct Permit
    {
        // Epoch is a unique owner grant for this world, build, mask set
        // and display. Renew even if the same terrain is loaded again.
        Id Epoch,Token,Canopy,Nursery,Midstory;
        unsigned Seed,Producer,Digest,Recipe;
        bool Complete,MatchingCrowns,PriorPackingCertified;
        bool CertifiedMaple=false; // edition 2 only, never silently substitute or fall back
        bool operator==(const Permit&) const=default;
    };
    struct Shoot {Row Site; unsigned Index; Id Family;};
    struct Counts
    {
        unsigned Families{},Rest{},Attempts{},Space{},Terrain{},Cover{},RightsVeto{},ContactVeto{},Singles{},Patches{};
    };

    // Pass the unabridged FNursePlan::Rows (including hidden plants),
    // accepted IDs in FNursery::Advance order, and the final A35 span.
    // The BeltMix storage must outlive this plan. Release on cancellation,
    // load or travel before the caller releases the parents.
    template<class Draft>
    bool Begin(const Permit& key,const Rights& rights,const BeltMix& mixed,
               const Draft& draft,std::span<const Id> accepted,std::span<const Row> leaders)
    {
        static_assert(Ecoregions::Revision==1 && Terra::Woodland::Revision==1);
        static_assert(Wildwood::Limit*Wildwood::Limit*4<(1<<17));
        if (Used || !key.Epoch || !key.Complete || !key.MatchingCrowns || !key.PriorPackingCertified ||
            (key.Recipe!=Revision && key.Recipe!=WideRevision) || key.CertifiedMaple!=(key.Recipe==WideRevision) ||
            !key.Nursery || !key.Midstory || !key.Canopy || !Terra::Woodland::Supported(rights.Land) ||
            draft.empty() || draft.size()>8192 || accepted.empty() || accepted.size()>draft.size() ||
            leaders.empty() || leaders.size()>1024) return Fail();
        Used=true;
        Key=key;
        WorldRef=&rights.Land;
        Stand=mixed.Rows();
        if (!Current(key,rights) || Stand.empty() || Stand.size()!=rights.Trees.Count()) return Fail();
        for (size_t i=0;i<Stand.size();++i)
        {
            const auto b=rights.Trees.Parent(i);
            const auto& a=Stand[i].Tree;
            if (!b || a.Id!=b->Id || a.X!=b->X || a.Y!=b->Y || a.Z!=b->Z ||
                a.Scale!=b->Scale || a.Form!=b->Form || a.Yaw!=b->Yaw) return Fail();
        }
        Heads.assign(Side*Side,-1);
        const size_t bound=std::min<size_t>(MaxFamilies,accepted.size()/2);
        Holds.reserve(draft.size()+leaders.size()+bound*Limit);
        Islands.reserve(bound);
        Plants.reserve(bound*Limit);
        Id mid=Basis,nurse=Basis;
        for (const auto& q:leaders)
        {
            const auto* art=Arbor::Midstory::Find(q.Plant.Form);
            if (!Valid(q) || !art || q.Crown!=art->RadiusM*q.Plant.Scale) return Fail();
            mid=Stamp(mid,q);
            Hold(q);
        }
        size_t cursor=0;
        int group=-1;
        Id lastArc=0,lastParent=0;
        for (size_t i=0;i<draft.size();)
        {
            if (draft[i].Group!=++group) return Fail();
            Patch patch{};
            const size_t first=i;
            unsigned survivors=0;
            const Id parent=draft[i].Row.Parent;
            const auto cell=ParentCell(parent);
            if (!Find(parent) || !cell) return Fail();
            const Id arc=(draft[i].Row.Plant.Id>>24)&255u;
            if (arc<0xc3 || arc>0xc5 || arc<lastArc || (arc==lastArc && parent<=lastParent)) return Fail();
            lastArc=arc;
            lastParent=parent;
            patch.Base=(parent&0xffffffff00000000ull)|(key.CertifiedMaple ? 0xc7000000ull : 0xc6000000ull)|(*cell<<7)|((arc-0xc3)<<5);
            patch.Parent=parent;
            while (i<draft.size() && draft[i].Group==group)
            {
                const auto& shot=draft[i++];
                const auto& q=shot.Row;
                const auto& b=q.Plant;
                if (i-first>Limit || !Valid(q) || q.Parent!=parent || shot.Index<0 || shot.Index>=4 ||
                    Form(unsigned(shot.Index)).Code!=b.Form || q.Crown!=.60*b.Scale ||
                    b.Id!=((parent&0xffffffff00000000ull)|(arc<<24)|(*cell<<6)|(b.Id&63)) ||
                    (b.Id&63)>=36 || (i>first+1 && b.Id<=draft[i-2].Row.Plant.Id)) return Fail();
                Hold(q);
                // Keep every station tied to a draft address. A sibling
                // veto must not reassign its survivors to a new pivot.
                const bool retained=cursor<accepted.size() && b.Id==accepted[cursor];
                patch.P[patch.N++]={b.X,b.Y,retained};
                if (!retained) continue;
                nurse=Stamp(nurse,q);
                ++cursor;
                ++survivors;
            }
            if (survivors==1 || i-first<2) return Fail();
            if (survivors)
            {
                if (Islands.size()>=bound) return Fail();
                Islands.push_back(patch);
            }
        }
        if (cursor!=accepted.size() || mid!=key.Midstory || nurse!=key.Nursery) return Fail();
        Seed=Coast::Scramble(key.Seed^key.Producer^key.Digest^0x7ad0482fu);
        Tally.Families=unsigned(Islands.size());
        return true;
    }

    // Contact(site,fullEdge) must query the complete live owner's dry cone,
    // water, oversized prior holds, stones, wildlife lanes, pending V6
    // parts and any additional gameplay rights. Never infer Open on absence.
    template<class Contact>
    bool Step(const Permit& key,const Rights& rights,const Contact& contact,unsigned budget)
    {
        if (!Current(key,rights) || !budget) return Fail();
        while (budget-- && Cursor<Islands.size())
        {
            const auto& patch=Islands[Cursor];
            if (!K)
            {
                Mark=Plants.size();
                if (!Select(patch,rights)) {++Tally.Rest; ++Cursor; continue;}
            }
            if (!Try(patch,rights,contact,K++)) return Fail();
            if (K==Stations || Plants.size()==Mark+Limit)
            {
                if (Plants.size()==Mark+1)
                {
                    // Rejected singles never cast a shadow over later patches.
                    const auto& b=Plants.back().Site.Plant;
                    Heads[Cell(b.X,b.Y)]=Holds.back().Next;
                    Holds.pop_back();
                    Plants.pop_back();
                    ++Tally.Singles;
                }
                else if (Plants.size()>Mark) ++Tally.Patches;
                K=0;
                ++Cursor;
            }
        }
        return Current(key,rights);
    }

    bool Ready() const {return Used && !Invalid && Cursor==Islands.size();}
    std::optional<std::span<const Shoot>> Resolve(const Permit& key,const Rights& rights) const
    {
        if (!Ready() || !Current(key,rights)) return {};
        return std::span<const Shoot>(Plants);
    }
    // Parallel rows in canonical order. The owning writer maps its granted
    // instance groups back by Id. A failure never discards just one plant.
    template<class Verified>
    bool CheckPacked(const Permit& key,const Rights& rights,
                     std::span<const PlantContact::Readback> packed,const Verified& ground) const
    {
        if (!Resolve(key,rights) || packed.size()!=Plants.size()) return false;
        for (size_t i=0;i<Plants.size();++i)
        {
            const auto& q=Plants[i].Site;
            const auto fits=[&](const auto& a){
                return a.Code==q.Plant.Form &&
                    PlantContact::Fits(q.Plant,packed[i],a.RadiusM,a.DepthM,a.HeightM);
            };
            const unsigned index=Plants[i].Index;
            if (!(index==4 ? fits(Arbor::MoorMaple::Maple) : fits(Form(index))) ||
                ground(q,packed[i],q.Crown+Gap)!=Right::Open) return false;
        }
        return Current(key,rights);
    }

    const Counts& Stats() const {return Tally;}
    size_t Bytes() const
    {
        return sizeof(*this)+Heads.capacity()*sizeof(int)+Holds.capacity()*sizeof(Disc)+
            Islands.capacity()*sizeof(Patch)+Plants.capacity()*sizeof(Shoot);
    }
private:
    using Community=Ecoregions::Community;
    using Family=Ecoregions::Family;
    static constexpr int Side=128;
    static constexpr Id Basis=14695981039346656037ull;
    struct Point {double X,Y; bool Live;};
    struct Patch {Id Base,Parent; std::array<Point,Limit> P; unsigned N;};
    struct Disc {double X,Y,Edge; int Next;};
    std::vector<int> Heads;
    std::vector<Disc> Holds;
    std::vector<Patch> Islands;
    std::vector<Shoot> Plants;
    Permit Key{};
    const World* WorldRef=nullptr;
    std::span<const Belt::Row> Stand;
    size_t Cursor=0,Mark=0;
    unsigned Seed=0,K=0;
    bool Used=false,Invalid=false;
    Counts Tally{};
    Community Cover{};
    double Angle=0.,Pulse=0.;
    unsigned Offset=0;

    bool Fail(){Invalid=true;return false;}
    bool Current(const Permit& key,const Rights& rights) const
    {
        return Used && !Invalid && key==Key && key.Token==rights.Token && WorldRef==&rights.Land &&
            rights.Current() && rights.Trees.Snapshot()==key.Canopy && key.Seed==rights.Land.Field.Seed &&
            key.Producer==rights.Land.Producer && key.Digest==rights.Land.Digest;
    }
    static Id Stamp(Id h,const Row& q)
    {
        return ((h^q.Plant.Id)*1099511628211ull^q.Plant.Form)*1099511628211ull;
    }
    static std::optional<Id> ParentCell(Id parent)
    {
        const Id u=parent&65535u,v=(parent>>16)&65535u;
        constexpr Id n=Wildwood::Limit*2;
        if (!u || !v || u>n || v>n) return {};
        return (v-1)*n+u-1;
    }
    const Belt::Row* Find(Id id) const
    {
        const auto it=std::lower_bound(Stand.begin(),Stand.end(),id,
            [](const auto& a,Id b){return a.Tree.Id<b;});
        return it!=Stand.end() && it->Tree.Id==id ? &*it : nullptr;
    }
    static const Arbor::Compact::Profile& Form(unsigned i)
    {
        return i<2 ? Arbor::Compact::Forms[i] : Arbor::Pocket::Forms[i-2];
    }
    bool Valid(const Row& q) const
    {
        const auto& b=q.Plant;
        return (b.Id>>32)==Key.Seed && std::abs(b.X)<492. && std::abs(b.Y)<492. &&
            std::isfinite(b.Z+b.Yaw) && b.Scale>=.90 && b.Scale<=1.06 && q.Crown>0. && q.Crown<=2.;
    }
    static int Bin(double x){return int((x+512.)*.125);}
    static int Cell(double x,double y){return Bin(x)+Side*Bin(y);}
    void Hold(const Row& q)
    {
        const auto& p=q.Plant;
        auto& first=Heads[Cell(p.X,p.Y)];
        Holds.push_back({p.X,p.Y,q.Crown+Gap,first});
        first=int(Holds.size()-1);
    }
    bool Room(double x,double y,double edge) const
    {
        // Keep approach, landing and saved walk clear through full sweep.
        if (std::hypot(x,y)<=6.71+edge ||
            (x>=-edge && x<=68.+edge && std::abs(y)<=3.55+edge) ||
            (x>=43.-edge && x<=61.+edge && y>=-edge && y<=7.+edge)) return false;
        for (int j=Bin(y)-1;j<=Bin(y)+1;++j)
        for (int i=Bin(x)-1;i<=Bin(x)+1;++i)
        for (int n=Heads[j*Side+i];n>=0;n=Holds[n].Next)
        {
            const auto& a=Holds[n];
            const double dx=x-a.X,dy=y-a.Y,r=edge+a.Edge;
            if (dx*dx+dy*dy<=r*r) return false;
        }
        return true;
    }

    double Draw(const Patch& patch,unsigned key) const
    {
        // Hold the common random sample fixed between treatment arms.
        return Coast::Unit(Seed,int(patch.Base&65535u),int(((patch.Base>>16)&255u)|0xc600u),49000+key);
    }
    // A lee-side seed shadow grows from a successful family. Leave breaks
    // through the shadow on exposed benches and in open community cores.
    bool Select(const Patch& patch,const Rights& rights)
    {
        const auto& land=rights.Land;
        Offset=std::min(patch.N-1,unsigned(Draw(patch,1)*patch.N));
        // A dormant sibling may supply a climate sample but cannot seed.
        const auto& b=patch.P[Offset];
        const auto floor=rights.Trees.At(land,b.X,b.Y);
        if (!floor) return false;
        const auto sample=Ecoregions::Sample(land,b.X,b.Y,floor->Shade);
        if (!sample) return false;
        Cover=*sample;
        const double open=Cover.Weight(Family::Clearing)+Cover.Weight(Family::Meadow)+
            Cover.Weight(Family::Marsh)+Cover.Weight(Family::Alpine);
        const double young=Cover.Weight(Family::Young)+.55*Cover.Weight(Family::Storm);
        const double wave=land.Field.Noise(b.X,b.Y,22.,Seed^0x8a7cd124u);
        Pulse=Unit(.39+.52*Cover.Shrub+.34*Cover.Shelter+.27*Cover.Density+
                   .77*young+.35*wave-.68*open-.37*Cover.Exposure);
        if (wave<-.65+.25*open-.28*young || Draw(patch,0)>=Pulse) return false;
        const auto& climate=land.Digest==CoveSelection::Wildwood.Digest ? Ecoregions::Defaults.Wildwood :
            land.Digest==CoveSelection::Corrie.Digest ? Ecoregions::Defaults.Corrie : Ecoregions::Defaults.Ridge;
        Angle=std::atan2(climate.WindY,climate.WindX)+2.8*(Draw(patch,2)-.5);
        return true;
    }
    // Real under-canopy light and the local parent mix modify the regional
    // climate. The common seed draw keeps siblings near a shared species.
    unsigned Choose(const Patch& patch,const Floor& f,const Site& s,double pick) const
    {
        const double cool=1.-Coast::Ramp(9.,13.,Cover.TemperatureC);
        const double damp=Unit(.5*s.Moisture+.5*Cover.Moisture);
        const double disturbed=Cover.Weight(Family::Young)+Cover.Disturbance;
        const double fir=(.06+Cover.Conifer+f.Needles)*(.22+f.Shade+damp)*(.28+2.4*cool);
        const double birch=(.10+Cover.Pioneer+disturbed)*(.15+damp+f.Duff)*(.36+1.9*damp);
        const double pine=(.08+Cover.Conifer+Cover.Exposure)*(.12+1.45*f.Sun)*
            (.14+2.8*Coast::Ramp(.20,.70,1.-damp))*Coast::Ramp(6.,12.,Cover.TemperatureC);
        const double beech=(.12+Cover.Hardwood+f.Leaves)*(.35+f.Shade+Cover.Shelter)*
            (.05+2.8*Coast::Ramp(10.,14.,Cover.TemperatureC));
        const double draw=(pick<.70 ? Draw(patch,3) : (pick-.70)/.30)*(fir+birch+pine+beech);
        return draw<fir ? 0u : draw<fir+birch ? 1u : draw<fir+birch+pine ? 2u : 3u;
    }
    // Mirror the immutable FNursePlan closed-slab test. No tip relaxation,
    // no new authorizations from an unavailable model or a mismatched parent.
    template<class Profile,class Bounds>
    bool Fits(const Rights& rights,const Row& q,const Profile& art,const Bounds& edges) const
    {
        const auto& b=q.Plant;
        const auto clear=rights.ClearLow(b.X,b.Y,q.Crown+Gap,[&](const Stem& tree)->std::optional<bool>{
            const auto* r=Find(tree.Id);
            if (!r) return {};
            const auto* shape=Arbor::CrownBands::Find(tree.Form,tree.Id,r->Growth.Exposure,r->Growth.Maturity,r->Slope);
            if (!shape) return false;
            const double distance=std::hypot(b.X-tree.X,b.Y-tree.Y);
            for (const auto& part:shape->Bands)
            {
                const double lo=tree.Z+part.LowM*tree.Scale-PlantContact::PairM,
                             hi=tree.Z+part.HighM*tree.Scale+PlantContact::PairM;
                for (size_t i=0;i<art.BandRadiusM.size();++i)
                {
                    if (b.Z+edges[i]*b.Scale>hi) break;
                    if (b.Z+edges[i+1]*b.Scale<lo) continue;
                    if (distance<=part.RadiusM*tree.Scale+art.BandRadiusM[i]*b.Scale+Gap) return false;
                }
            }
            return true;
        });
        return clear.value_or(false);
    }
    template<class Contact>
    bool Try(const Patch& patch,const Rights& rights,const Contact& contact,unsigned k)
    {
        ++Tally.Attempts;
        const unsigned start=8+6*k;
        const auto& b=patch.P[(k+Offset)%patch.N];
        if (!b.Live) {++Tally.Space;return true;}
        const double angle=Angle+2.39996323*(k/patch.N)+.47*double(k%patch.N)+.58*Draw(patch,start);
        // A short, spreading stool takes the outer edge of the family.
        // Keep some narrow, multi-height siblings even on its best ground.
        // These are alternatives within the 28 attempts, never extra passes.
        const bool broad=Key.CertifiedMaple && k<12 && Cover.Shelter>.29 &&
            Cover.Moisture>.27 && Cover.Moisture<.78 && Cover.Exposure<.56 &&
            Draw(patch,4)<.29+.43*Cover.Shrub+.40*Cover.Hardwood+.30*Cover.Disturbance;
        const double radius=broad ? 2.55+.81*Draw(patch,start+1) : 1.52+.78*Draw(patch,start+1);
        const double x=.001*std::round(1000.*(b.X+radius*std::cos(angle)));
        const double y=.001*std::round(1000.*(b.Y+radius*std::sin(angle)));
        const double scale=.001*std::round(900.+160.*(.74*Draw(patch,start+2)+.26*Pulse));
        const double edge=(broad ? Arbor::MoorMaple::Maple.RadiusM : .60)*scale+Gap;
        if (std::abs(x)>=477. || std::abs(y)>=477. || !Room(x,y,edge)) {++Tally.Space;return true;}
        const auto& land=rights.Land;
        const auto s=land.At(x,y);
        if (!s || !Usable(*s) || s->ElevationM<3. || s->ElevationM>79. || s->ChannelM<18.+edge ||
            s->CoastM<8.+edge || s->NormalZ<.887 || s->Soil<.29 || s->Moisture<.15 || s->Moisture>.80 ||
            s->Exposure>.73 || s->Bedrock>.62 || s->Substrate==Terra::Cover::Scree ||
            s->Substrate==Terra::Cover::Strand) {++Tally.Terrain;return true;}
        const auto floor=rights.Trees.At(land,x,y);
        if (!floor || floor->Sun<.025 || (floor->Duff<.10 && floor->Shade<.08) ||
            floor->Shade>.975) {++Tally.Cover;return true;}
        if (broad)
        {
            if (s->Moisture<.27 || s->Soil<.45 || floor->Sun<.10 || floor->Shade<.07)
                {++Tally.Cover;return true;}
            return Seat(patch,rights,contact,k,x,y,scale,s->ElevationM,4,
                        Arbor::MoorMaple::Maple,Arbor::MoorMaple::EdgesM);
        }
        const unsigned index=Choose(patch,*floor,*s,Draw(patch,start+3));
        return Seat(patch,rights,contact,k,x,y,scale,s->ElevationM,index,Form(index),Arbor::Compact::EdgesM);
    }
    template<class Contact,class Profile,class Bounds>
    bool Seat(const Patch& patch,const Rights& rights,const Contact& contact,unsigned k,
              double x,double y,double scale,double z,unsigned index,const Profile& art,const Bounds& edges)
    {
        const unsigned start=8+6*k;
        const Row q{{patch.Base|k,art.Code,x,y,z,scale,Draw(patch,start+4)*360.},
                    patch.Parent,art.RootM*scale,art.RadiusM*scale};
        if (!Fits(rights,q,art,edges)) {++Tally.RightsVeto;return true;}
        const auto seat=Terra::Woodland::Footprint(rights.Land,x,y,q.Crown+PlantContact::MotionErrorM);
        if (!seat || seat->Grade>art.MaxGrade || seat->Grade*art.RootM>art.ReliefM ||
            seat->Above+.02+PlantContact::MotionErrorM>art.BranchM*scale) {++Tally.Terrain;return true;}
        const Right vote=contact(q,q.Crown+Gap);
        if (vote==Right::Unknown) return false;
        if (vote!=Right::Open) {++Tally.ContactVeto;return true;}
        Hold(q);
        Plants.push_back({q,index,patch.Base});
        return true;
    }
};
}
