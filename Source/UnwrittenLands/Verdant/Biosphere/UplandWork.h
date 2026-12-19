#pragma once
#include "UplandStand.h"

namespace Verdant::Biosphere::Regional
{
// The opening ticket belongs to FPilot. Only its copy in Grant() changes
// rules. Core certifies the whole unedited patch plus its 17 m halo, with
// no other populations or pending edits. Retire on same-count moves too.
struct UplandPermit
{
    Ticket Input{};
    Key BuildToken{},FootprintRevision{};
    bool CompleteStock{},Unmodified{};
    bool operator==(const UplandPermit&) const=default;
    RegionalGrant Grant() const
    {
        Ticket next=Input;
        next.Rules=ConnectedRevision;
        return {next,BuildToken,FootprintRevision,Unmodified && Input.Rules==Revision,CompleteStock,Unmodified};
    }
    bool Valid() const
    {
        const auto g=Grant();
        return Input.Valid() && g.Valid() && Upland205(g.Base);
    }
    bool Current(const Ticket& t) const
    {
        if (!Valid()) return false;
        auto expected=Grant().Base;
        if (t==expected) return true;
        const int x=t.Tile.X,y=t.Tile.Y;
        if (x< -AcrossPatch || x>=0 || y< -AcrossPatch || y>=0) return false;
        expected.Tile.X=x;
        expected.Tile.Y=y;
        const int slot=(y+AcrossPatch)*AcrossPatch+x+AcrossPatch;
        expected.Serial+=ConnectedPlan::SerialOffset(UplandPatch,slot);
        return t==expected;
    }
    bool Covers(const Ticket& t,int halo) const
    {
        return Current(t) && halo==RequiredHalo && InsideContactWindow(t);
    }
    std::optional<bool> Removed(Key) const
    {
        if (!Valid()) return {};
        return false;
    }
    // Only extra author exclusions. PilotMasks still checks the island.
    std::optional<bool> Clear(double x,double y,double r) const
    {
        const auto inside=[&](double v){return v-r>=-48-RequiredHalo && v+r<=RequiredHalo;};
        if (!Valid() || !(r>0.) || !inside(x) || !inside(y)) return {};
        return true;
    }
};

inline bool UplandOpeningReady(const PilotBatch& opening)
{
    if (opening.Input.Rules!=Revision || opening.IsExtension() || opening.TileCount()!=96 ||
        opening.Trees().size()!=55 || opening.Physical!=48 || opening.Plants().size()!=1010 ||
        opening.Groups().size()!=5) return false;
    for (const auto& mix:opening.HabitatMix) if (mix.Revision!=1) return false;
    const PilotProof proof(opening);
    return proof.Ids==0xa9003f56c38e9b49ull && proof.Trunks==0xa013381e8894b023ull &&
        proof.Full==0x01d4c212a12331f8ull;
}

// Counts are for the full stock prefix, including any early uploads. A
// match supplements Core's snapshot grant and never substitutes for it.
template<class Stand>
bool UplandStock(const Stand& s)
{
    constexpr int held[]={0,0,0,0,0,946,1155,192,962,1303,25,117,73,646,471,872,
                          2623,77,107,575,370,0,0,5,1200,11,9,10,65,67,67};
    static_assert(std::size(held)==std::extent_v<decltype(s.Plants)>);
    for (int k=0;k<31;++k) if (s.Plants[k].Num()!=held[k]) return false;
    return s.Course.Num()==162;
}

// Check the resolved cross-boundary neighbours as well as normal halo
// thinning. Reject the whole extra patch on a conflict with the opening.
template<class Row>
bool UplandSeam(const PilotBatch& opening,const Row& p)
{
    if (!UplandPoint(p.X,p.Y)) return false;
    if (p.X< -Conflict) return true;
    for (const auto& t:opening.Trees())
    {
        if constexpr (std::is_same_v<Row,Tree>)
        {
            if (Compete(p,t)) return false;
        }
        else if (std::hypot(p.X-t.X,p.Y-t.Y)<p.Space+t.Root) return false;
    }
    for (const auto& h:opening.Plants())
    {
        if (h.X>Conflict) continue;
        if constexpr (std::is_same_v<Row,Tree>)
        {
            if (std::hypot(p.X-h.X,p.Y-h.Y)<p.Root+h.Space) return false;
        }
        else if (Overlap(p,h)) return false;
    }
    return true;
}

class UplandWork
{
    ConnectedPlan Work;
    UplandPermit Bound{};
    std::optional<UplandReceipt> Completed;
    Hold Rejected=Hold::None;
    Phase Stop(Hold why) {Rejected=why;return Phase::Fallback;}
public:
    explicit UplandWork(bool reverse=false):Work(reverse) {}
    Phase State() const {return Rejected!=Hold::None ? Phase::Fallback : Work.State();}
    const UplandReceipt* Receipt() const {return State()==Phase::Ready && Completed ? &*Completed : nullptr;}
    Hold Failure() const {return Rejected!=Hold::None ? Rejected : Work.Failure();}
    Admission ContactFailure() const {return Work.ContactFailure();}
    int Indexed() const {return Work.Indexed();}
    int CompletedTiles() const {return Work.CompletedTiles();}
    std::size_t Bytes() const {return sizeof(*this)-sizeof(Work)+Work.Bytes();}

    template<class Stand>
    const RegionalBatch* Resolve(const UplandPermit& live,const PilotBatch* opening,const Stand& s) const
    {
        if (State()!=Phase::Ready || Bound!=live || !opening || opening->Input!=live.Input ||
            !UplandStock(s) || !UplandOpeningReady(*opening)) return nullptr;
        const auto* b=Work.Resolve(live.Grant(),UplandPatch,s,live);
        return b && UplandBatch(*b) ? b : nullptr;
    }

    template<class Stand,class Validate>
    Phase Advance(const UplandPermit& live,const PilotBatch* opening,const Terra::Valley::World& world,
                  const Stand& s,const Validate& validate)
    {
        if (State()==Phase::Fallback) return Phase::Fallback;
        if (!live.Valid() || !opening || opening->Input!=live.Input) return Stop(Hold::Input);
        if (!Bound.BuildToken)
        {
            if (!UplandStock(s)) return Stop(Hold::Occupancy);
            if (!UplandOpeningReady(*opening)) return Stop(Hold::Input);
            Bound=live;
        }
        if (Bound!=live) return Stop(Hold::Stale);
        const auto check=[&](const Ticket& t,const auto& row){
            if (!UplandSeam(*opening,row)) return Admission::Profile;
            return validate(t,row);
        };
        const auto phase=Work.Advance(live.Grant(),UplandPatch,world,s,live,check);
        if (phase!=Phase::Ready) return phase;
        // Snapshot only the finished counts and proof for telemetry. The
        // owner still calls Resolve with the current opening at handoff.
        const auto* b=Work.Resolve(live.Grant(),UplandPatch,s,live);
        if (!b || !UplandStock(s) || !UplandOpeningReady(*opening)) return Stop(Hold::Stale);
        Completed=InspectUpland(*b);
        if (!Completed) return Stop(Hold::Preparation);
        std::array<int,SpeciesCount> added{};
        for (const auto& h:opening->Plants()) ++added[int(h.Kind)];
        for (const auto& h:b->Plants()) ++added[int(h.Kind)];
        for (int k=0;k<SpeciesCount;++k)
            if (s.Plants[5+k].Num()+added[k]>8192) return Stop(Hold::Capacity);
        return Phase::Ready;
    }
};
}
