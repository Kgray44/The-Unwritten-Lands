#pragma once
#include "PilotWork.h"
#include "PilotProof.h"

namespace Verdant::Biosphere::Regional
{
// Core grants the original unmodified Cove only. The grant covers the
// closed west block and its entire 17 m halo, including the shared edge.
// No changed terrain, pending structure, external population or edit may
// be represented as a known clearance. Retire before any footprint edit.
struct WestPermit
{
    Ticket Input{};
    Key BuildToken{},FootprintRevision{};
    bool CompleteStock{},Unmodified{};
    bool operator==(const WestPermit&) const=default;
    bool Valid() const
    {
        return BuildToken && FootprintRevision && CompleteStock && Unmodified && Input.Valid() &&
            Input.TerrainRevision==EastCove && Input.Terrain==0x13780f7cu &&
            Input.Tile.Field.Seed==1166 && Input.Forms==Palette::Expanded &&
            Input.Serial==1 && Input.Edits==1 && Input.Epoch==1 && !Input.Tile.X && !Input.Tile.Y;
    }
    bool Current(const Ticket& t) const
    {
        if (!Valid()) return false;
        if (t==Input) return true;
        const Key start=Input.Serial+RouteTiles;
        if (t.Serial<start || t.Serial>=start+ExtensionTiles) return false;
        return ExtensionTile(Input,int(t.Serial-start))==t;
    }
    bool Covers(const Ticket& t,int halo) const
    {
        return halo==RequiredHalo && Current(t) && InsideContactWindow(t);
    }
    // PilotMasks still checks each rock, retained group, bank and stock
    // trunk. Only the additional Core exclusions may be attested empty.
    std::optional<bool> Clear(double x,double y,double r) const
    {
        if (!Valid() || !(r>0. && x-r>=-48*ExtensionColumns-RequiredHalo && x+r<=RequiredHalo &&
                          y-r>=-48-RequiredHalo && y+r<=48+RequiredHalo)) return {};
        return true;
    }
    std::optional<bool> Removed(Key) const
    {
        if (!Valid()) return {};
        return false;
    }
};

// Receipts from the 110 menu entry and cold return. Require a live
// resolved original batch as well. Never synthesize it from these values.
inline bool Opening110(const PilotBatch& batch)
{
    if (batch.IsExtension() || batch.Physical!=23 || batch.Trees().size()!=28 ||
        batch.Plants().size()!=872) return false;
    for (const auto& mix:batch.HabitatMix) if (mix.Revision!=1) return false;
    const PilotProof proof(batch);
    return proof.Ids==0x2a6aa01eb9609e6aull && proof.Trunks==0x0f41108fc0a7ac08ull &&
        proof.Full==0xb3740891b6d0247aull;
}

// Reuse Pilot, its cooperative row budget, stock occupancy and patch
// cache. Region membership changes ownership only. The same pre-thinning
// competitors are evaluated on BOTH sides of x=0. Do not feed committed
// pilot herbs back through the stock masks.
class WestStand
{
    Pilot Work;
    WestPermit Bound{};
    Hold Rejected=Hold::None;
    Phase Stop(Hold why=Hold::Stale) {Rejected=why;return Phase::Fallback;}

    // Independent final rejection for an inconsistent seam. Never remove
    // an opening root, reroll a lost slot, or submit a partial addition.
    template<class Row>
    static bool FitsOpening(const PilotBatch& opening,const Row& p)
    {
        if (!ExtensionPoint(p.X,p.Y)) return false;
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

public:
    explicit WestStand(bool reverse=false):Work(reverse,PilotArea::West) {}
    Phase State() const {return Rejected!=Hold::None ? Phase::Fallback : Work.State();}
    int CompletedTiles() const {return Work.CompletedTiles();}
    int Indexed() const {return Work.Indexed();}
    std::size_t Bytes() const {return sizeof(*this)-sizeof(Work)+Work.Bytes();}
    Hold Failure() const {return Rejected!=Hold::None ? Rejected : Work.Failure();}
    Admission ContactFailure() const {return Work.ContactFailure();}

    template<class Stand>
    const PilotBatch* Resolve(const WestPermit& live,const PilotBatch* opening,const Stand& s) const
    {
        if (State()!=Phase::Ready || Bound!=live || !opening || opening->Input!=live.Input ||
            !Opening110(*opening)) return nullptr;
        return Work.Resolve(live.Input,s,live);
    }

    // One call per quantum with the original FPilot::Resolve result.
    template<class Stand,class Validate>
    Phase Advance(const WestPermit& live,const PilotBatch* opening,const Terra::Valley::World& world,
                  const Stand& s,const Validate& validate)
    {
        if (State()==Phase::Fallback) return Phase::Fallback;
        if (!live.Valid() || !opening || opening->IsExtension() || opening->Input!=live.Input) return Stop();
        if (!Bound.BuildToken)
        {
            if (!Opening110(*opening)) return Stop();
            Bound=live;
        }
        if (Bound!=live) return Stop();
        const auto checked=[&](const Ticket& t,const auto& p){
            if (!FitsOpening(*opening,p)) return Admission::Profile;
            return validate(t,p);
        };
        const auto phase=Work.Advance(live.Input,world,s,live,checked);
        if (phase!=Phase::Ready) return phase;
        const auto* batch=Resolve(live,opening,s);
        if (!batch) return Stop();
        std::array<int,SpeciesCount> added{};
        for (const auto& p:opening->Plants()) ++added[int(p.Kind)];
        for (const auto& p:batch->Plants()) ++added[int(p.Kind)];
        for (int k=0;k<SpeciesCount;++k)
            if (s.Plants[5+k].Num()+added[k]>8192) return Stop(Hold::Capacity);
        return Phase::Ready;
    }
};
}
