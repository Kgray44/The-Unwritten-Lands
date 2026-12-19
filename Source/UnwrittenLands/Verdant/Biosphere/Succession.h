#pragma once
#include "Regional.h"

namespace Verdant::Biosphere::Regional
{
// The authority supplies a frozen snapshot for the tile and halo. Ground
// returns final carved metres (nonfinite on failure). Clear and Support
// cover closed disks, all edits, water, structures, stones and protected
// routes. Support also checks the entire root and collision envelope.
// An unknown answer invalidates the tile. A known obstruction just loses
// that candidate. Neither a pending tile nor a stale one owns a body.
template<class Owner>
struct Floor
{
    const Ticket& KeyIn;
    const Terra::Valley::World& Valley;
    const Owner& Authority;
    std::span<const Candidate> Stand;
    bool Regional(const Request& r) const
    {
        const auto& a=KeyIn.Tile;
        return KeyIn.Valid() && a.Uses(r.Field) && r.X==a.X && r.Y==a.Y &&
               r.Profile==a.Profile && r.Library==a.Library && r.Recipe==a.Recipe;
    }
    bool Current() const {return Authority.Current(KeyIn);}
    bool Covers(const Request& r) const {return Regional(r) && Authority.Covers(KeyIn,RequiredHalo);}
    double Ground(double x,double y) const {return Authority.Ground(x,y);}
    std::optional<bool> Removed(Key id) const {return Authority.Removed(id);}
    std::optional<bool> Clear(double x,double y,double radius) const
    {
        for (const auto& n:Stand)
        {
            const auto& t=n.Value;
            const double a=x-t.X,b=y-t.Y,d=radius+t.Root;
            if (a*a+b*b<d*d) return false;
        }
        return Authority.Clear(x,y,radius);
    }
    Habitat At(double x,double y) const
    {
        const auto soil=Valley.At(x,y);
        if (!soil || !(soil->NormalZ>0.)) return {};
        double cover=0.;
        if constexpr (requires {Authority.Shade(x,y);})
        {
            cover=Authority.Shade(x,y);
            if (!(cover>=0. && cover<=1.)) return {};
        }
        for (const auto& n:Stand)
        {
            const auto& t=n.Value;
            const double a=t.X-x,b=t.Y-y,r2=a*a+b*b;
            if (r2<t.Crown*t.Crown)
            {
                const double opacity=t.Class==Age::Sapling ? .27 : t.Form==103 ? .49 : .83;
                cover+=(1.-cover)*opacity*(1.-Ramp(.16,1.,r2/(t.Crown*t.Crown)));
            }
        }
        const auto habitat=Describe(Valley.Field,x,y,FromValley(*soil),Ground(x,y),cover);
        if constexpr (requires {Authority.Refine(x,y,habitat);})
            return Authority.Refine(x,y,habitat);
        else return habitat;
    }
    Site Read(double x,double y) const {return At(x,y).Ground;}
};

inline double BorderDistance(const Request& r,double x,double y)
{
    return std::max({0.,TileM*r.X-x,x-TileM*(r.X+1),TileM*r.Y-y,y-TileM*(r.Y+1)});
}

// Optional per-job storage for one Terra 48 m patch. Cache only complete
// pre-competition slots in the same immutable snapshot. A miss, eviction,
// different observer or different scheduling order cannot affect thinning.
// One writer per cache. No global lifetime and no reference to live actors.
class PatchSlots
{
    static constexpr int Across=4*Side+2*Halo;
    Ticket Bound{};
    int FirstI=0,FirstJ=0;
    std::array<unsigned char,Across*Across> State{};
    std::array<Candidate,Across*Across> Entries{};
public:
    int Hits=0,Misses=0;
    void Reset() {Bound={};State.fill(0);Hits=Misses=0;}
    void Bind(Ticket t)
    {
        // An owner serial identifies one tile submission. The world,
        // terrain, rules, edits, epoch and palette identify the snapshot.
        t.Tile.X=int(std::floor(t.Tile.X/4.));
        t.Tile.Y=int(std::floor(t.Tile.Y/4.));
        t.Serial=1;
        if (t==Bound) return;
        State.fill(0);
        Bound=t;
        FirstI=t.Tile.X*(4*Side)-Halo;
        FirstJ=t.Tile.Y*(4*Side)-Halo;
    }
    int Index(int i,int j) const {return i-FirstI+(j-FirstJ)*Across;}
    bool Get(int index,Candidate& candidate,int& count)
    {
        if (!State[index]) {++Misses;return false;}
        ++Hits;
        if (State[index]==2) {candidate=Entries[index];++count;}
        return true;
    }
    void Put(int index,const Candidate* candidate)
    {
        State[index]=candidate ? 2 : 1;
        if (candidate) Entries[index]=*candidate;
    }
};

// Grow a bounded neighbourhood, arbitrate against every eligible rival,
// then reuse the existing understory generator under accepted crowns.
// An eligible herb competitor can be 2.46 m outside the tile, its
// parent up to Spread farther out. Include all crowns shading either
// site plus the immediate rivals of those crowns.
class Plan
{
    static constexpr double Influence=Spread+2.*MaxScale*1.06+ShadeReach;
    Ticket Bound{};
    int Row=0,Count=0,Kept=0;
    std::array<Candidate,Width*Width> All{};
    std::array<Candidate,Width*Width> Winners{};
    TileRows Herbs;
    Status State=Status::Off;
    Result Output{};
    template<class Owner>
    Status Propose(int i,int j,double x,double y,const Floor<Owner>& land)
    {
        const auto& r=Bound.Tile;
        const auto& f=r.Field;
        const auto roll=[&](int n){return Coast::Unit(f.Seed,i,j,9200+n);};
        if (std::max(std::abs(x),std::abs(y))>f.Radius-2. ||
            std::hypot(x,y)<6. || (x>=0. && std::abs(y)<2.28)) return Status::Ready;
        const auto h=land.At(x,y);
        const auto& s=h.Ground;
        if (!s.Valid()) return Status::Incomplete;
        if (roll(2)>=h.Grove*(1.-.85*s.Patch.Canopy) || s.Z<1.5) return Status::Ready;
        const auto* form=[&]{
            if constexpr (requires {land.Authority.Cohort(Bound,i,j,x,y,h);})
                return land.Authority.Cohort(Bound,i,j,x,y,h);
            else return Select(Bound,i,j,x,y,h);
        }();
        if (!form) return Status::Ready;
        const double scale=Coast::Mix(form->MinScale,form->MaxScale,.63*roll(3)+.37*h.Maturity);
        const double root=form->RootM*scale,crown=form->CrownM*scale;
        if (!(root>0. && root<=1.25 && crown>0. && crown<=ShadeReach)) return Status::Unsupported;
        const Tree p{TrunkId(i,j),i,j,form->Code,form->Class,form->Intent,x,y,s.Z,
            360.*roll(4),scale,root,crown,scale*form->TrunkRadiusM,scale*form->TrunkHeightM,
            scale*form->ClearanceM,scale*form->ReliefM,form->MaxGrade,h.Maturity,h.Grove};
        if (!Approach(p)) return Status::Ready;
        const auto ok=land.Authority.Support(p);
        if (!ok) return Status::Incomplete;
        if (!*ok) return Status::Ready;
        // A higher rank suppresses lower ranks even when it too loses.
        // This limits dependencies to one competition radius.
        All[Count++]={p,roll(5)+.26*h.Grove+.12*h.Maturity};
        return Status::Ready;
    }
    template<class Owner>
    Status Thin(const Floor<Owner>& land)
    {
        const auto& r=Bound.Tile;
        for (int i=0;i<Count;++i)
        {
            const auto& a=All[i];
            const auto& p=a.Value;
            if (BorderDistance(r,p.X,p.Y)>Influence) continue;
            bool keep=true;
            for (int j=0;j<Count;++j)
            {
                const auto& b=All[j];
                if ((b.Rank>a.Rank || (b.Rank==a.Rank && b.Value.Id<p.Id)) && Compete(p,b.Value))
                {keep=false;break;}
            }
            if (!keep) continue;
            // Removed stems still reserve their historic light and ground
            // for seed generation. A cut never rerolls an adjacent tile.
            Winners[Kept++]=a;
            if (p.I<r.X*Side || p.I>=(r.X+1)*Side || p.J<r.Y*Side || p.J>=(r.Y+1)*Side) continue;
            const auto removed=land.Removed(p.Id);
            if (!removed) return Status::Incomplete;
            if (*removed) continue;
            Output.Trunks[Output.Count++]=p;
            if (p.Intent==Collision::ExistingProxy) ++Output.Physical;
        }
        return Status::Ready;
    }
public:
    // One row per quantum, followed by thinning then five herb rows.
    // Reuse storage only after Reset. Results live until the next reset.
    void Reset() {Count=Kept=Row=0;State=Status::Off;Herbs.Reset();Output.Count=Output.Physical=0;Output.Layer.Mix={};}
    int Proposed() const {return Count;}
    template<class Owner>
    Status Advance(const Ticket& input,const Terra::Valley::World& world,const Owner& owner,PatchSlots* cache=nullptr)
    {
        if (State!=Status::Pending && State!=Status::Off) return State;
        if (!input.Valid()) return State=Status::Unsupported;
        // Never silently apply the original rules on a future terrain.
        if constexpr (!requires {owner.Refine(0.,0.,Habitat{});})
            if (input.Rules!=Revision) return State=Status::Unsupported;
        if (State==Status::Off) {Bound=input;State=Status::Pending;}
        if (Bound!=input || !owner.Current(input)) return State=Status::Cancelled;
        const auto& r=input.Tile;
        if (!world.Valid() || world.Digest!=input.Terrain || ProducerOf(world)!=input.TerrainRevision || !r.Uses(world.Field) ||
            !owner.Covers(input,RequiredHalo)) return State=Status::Incomplete;
        const Floor<Owner> land{Bound,world,owner,{Winners.data(),std::size_t(Kept)}};
        if (Row<Width)
        {
            if (cache) cache->Bind(input);
            const int j=r.Y*Side-Halo+Row;
            for (int i=r.X*Side-Halo;i<(r.X+1)*Side+Halo;++i)
            {
                const double x=Pitch*(i+.09+.82*Coast::Unit(r.Field.Seed,i,j,9200));
                const double y=Pitch*(j+.09+.82*Coast::Unit(r.Field.Seed,i,j,9201));
                // Relevance is tile-specific and must never enter the cache.
                if (BorderDistance(r,x,y)>Influence+Conflict) continue;
                const int slot=cache ? cache->Index(i,j) : 0;
                if (cache && cache->Get(slot,All[Count],Count)) continue;
                const int before=Count;
                const auto status=Propose(i,j,x,y,land);
                if (status!=Status::Ready) return State=status;
                if (cache) cache->Put(slot,Count>before ? &All[before] : nullptr);
            }
            ++Row;
        }
        else if (Row==Width)
        {
            const auto status=Thin(land);
            if (status!=Status::Ready) return State=status;
            ++Row;
        }
        else
        {
            State=Herbs.Advance(r,land,Output.Layer,1);
            if (State==Status::Ready)
            {
                // Habitat reflects a cleared canopy now. Seed generation
                // above retains the original shade for stable survivors.
                int live=0;
                for (int k=0;k<Kept;++k)
                {
                    const auto removed=land.Removed(Winners[k].Value.Id);
                    if (!removed) return State=Status::Incomplete;
                    if (!*removed) Winners[live++]=Winners[k];
                }
                const Floor<Owner> current{Bound,world,owner,{Winners.data(),std::size_t(live)}};
                const double x=std::clamp(TileM*(r.X+.5),-512.,512.);
                const double y=std::clamp(TileM*(r.Y+.5),-512.,512.);
                Output.Center=current.At(x,y);
                if (!Output.Center.Ground.Valid()) return State=Status::Incomplete;
                Output.Input=Bound;
            }
        }
        if (!owner.Current(input)) return State=Status::Cancelled;
        return State;
    }
    template<class Owner>
    const Result* Resolve(const Ticket& current,const Owner& owner) const
    {
        return State==Status::Ready && Output.Ready(current) && owner.Current(current) ? &Output : nullptr;
    }
};
}
