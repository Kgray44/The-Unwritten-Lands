#pragma once
#include "Connected.h"

namespace Verdant::Biosphere::Regional
{
// Borrow until the next Advance or Next. Physical means a proposal for
// the existing carrier, never a created body. The habitat mix follows
// Terra row-major tile order even when prepared in reverse.
struct RegionalBatch
{
    static constexpr int Tiles=AcrossPatch*AcrossPatch;
    Ticket Input{};
    Terra::Valley::PatchKey Patch{};
    std::array<HerbMix,Tiles> HabitatMix{};
    std::array<Habitat,Tiles> Centers{};
    int Physical=0;
    std::vector<Tree> Stems;
    std::vector<Plant> Herbs;
    std::array<PilotGroup,16> Families{};
    int Used=0;
    std::span<const Tree> Trees() const {return Stems;}
    std::span<const Plant> Plants() const {return Herbs;}
    std::span<const PilotGroup> Groups() const {return {Families.data(),std::size_t(Used)};}
};

namespace ConnectedDetail
{
using Section=Terra::Valley::PatchKey;

// Keep one immutable stock index across the connected run. The owner
// supplies its frozen stock before any regional submissions. No HISM,
// save, permission inference, actor pointers or borrowed spans here.
template<class Grant>
class Work
{
    Grant Bound{};
    RootIndex<true> Stock;
    Plan Growth;
    PatchSlots Cache;
    RegionalBatch Output;
    // All batches in this run share one stock prefix. Do not spend a
    // species' remaining capacity again at the next patch boundary.
    std::array<int,SpeciesCount> Added{};
    static constexpr int PatchSide=2*Terra::Valley::Limit;
    std::array<bool,PatchSide*PatchSide> Staged{};
    static constexpr int Index(const Section& p)
    {
        return (p.Y+PatchSide/2)*PatchSide+p.X+PatchSide/2;
    }
    Phase Step=Phase::Index;
    Hold Reason=Hold::None;
    Admission ContactResult=Admission::Ready;
    int Course=0,Done=0,Cursor=0;
    bool Backward;
    Phase Stop(Hold why)
    {
        Reason=why;
        return Step=Phase::Fallback;
    }
    static bool Fits(const Ticket& t,const Section& p)
    {
        for (int slot:{0,RegionalBatch::Tiles-1})
        {
            const auto test=PatchTile(t,p,slot);
            if (!test || !InsideContactWindow(*test)) return false;
        }
        return t.Serial<=std::numeric_limits<Key>::max()-RegionalBatch::Tiles*4*
                         Terra::Valley::Limit*Terra::Valley::Limit;
    }
    Ticket TileTicket(int slot) const
    {
        const auto& p=Output.Patch;
        auto t=*PatchTile(Bound.Base,p,slot);
        t.Serial+=SerialOffset(p,slot);
        return t;
    }
    template<class Stand,class Owner>
    bool Current(const Grant& live,const Stand& s,const Owner& owner) const
    {
        if constexpr (requires {s.Digest;})
            if (s.Digest!=live.Base.Terrain) return false;
        return live==Bound && live.Valid() && live.Base.Tile.Uses(s.Field) &&
            s.Course.Num()==Course && owner.Current(live.Base) &&
            (Step==Phase::Index || Stock.Stable(s));
    }
    Phase Finish()
    {
        auto& trees=Output.Stems;
        std::sort(trees.begin(),trees.end(),[](const Tree& a,const Tree& b){
            return a.Form==b.Form ? a.Id<b.Id : a.Form<b.Form;
        });
        std::sort(Output.Herbs.begin(),Output.Herbs.end(),[](const Plant& a,const Plant& b){
            return a.Kind==b.Kind ? a.Id<b.Id : a.Kind<b.Kind;
        });
        for (int n=0;n<int(trees.size());++n)
        {
            if (!n || trees[n].Form!=trees[n-1].Form)
            {
                if (Output.Used==int(Output.Families.size())) return Stop(Hold::Capacity);
                Output.Families[Output.Used++]={trees[n].Form,n,0};
            }
            ++Output.Families[Output.Used-1].Count;
        }
        Staged[Index(Output.Patch)]=true;
        return Step=Phase::Ready;
    }
public:
    static constexpr int SerialOffset(const Section& p,int slot)
    {
        return Index(p)*RegionalBatch::Tiles+slot;
    }
    explicit Work(bool reverse=false):Backward(reverse) {}
    Work(const Work&)=delete;
    Work& operator=(const Work&)=delete;
    Phase State() const {return Step;}
    Hold Failure() const {return Reason;}
    Admission ContactFailure() const {return ContactResult;}
    int CompletedTiles() const {return Done;}
    int Indexed() const {return Stock.Count();}
    std::size_t Bytes() const
    {
        return sizeof(*this)+Stock.Bytes()+Output.Stems.capacity()*sizeof(Tree)+Output.Herbs.capacity()*sizeof(Plant);
    }
    // The caller copies a complete result before requesting another.
    // A changed snapshot or a failed job needs a fresh index.
    bool Next(const Section& p)
    {
        if (Step!=Phase::Ready || !Fits(Bound.Base,p) || Staged[Index(p)]) return false;
        Output.Patch=p;
        Output.Stems.clear();
        Output.Herbs.clear();
        Output.Used=Output.Physical=Done=Cursor=0;
        Step=Phase::Grow;
        return true;
    }
    template<class Stand,class Owner>
    const RegionalBatch* Resolve(const Grant& live,const Section& p,const Stand& s,const Owner& owner) const
    {
        if (Step!=Phase::Ready || p!=Output.Patch || !Current(live,s,owner)) return nullptr;
        for (int n=0;n<RegionalBatch::Tiles;++n)
        {
            const auto t=TileTicket(n);
            if (!owner.Current(t) || !owner.Covers(t,RequiredHalo)) return nullptr;
        }
        return &Output;
    }
    // Validate must use the existing live contact and asset checks. One
    // quantum handles <=256 retained transforms, one Plan row, a single
    // live root, or grouping of a single bounded patch.
    template<class Stand,class Owner,class Validate>
    Phase Advance(const Grant& live,const Section& p,const Terra::Valley::World& w,
                  const Stand& s,const Owner& owner,const Validate& validate)
    {
        if (Step==Phase::Fallback) return Step;
        const auto& t=live.Base;
        if (!live.Valid() || !w.Valid() || t.Terrain!=w.Digest || t.TerrainRevision!=ProducerOf(w) ||
            !t.Tile.Uses(w.Field) || s.Course.Num()<2 || s.Course.Num()>2048) return Stop(Hold::Input);
        if (!Course)
        {
            if (!Fits(t,p)) return Stop(Hold::Input);
            Bound=live;
            Course=s.Course.Num();
            Output.Input=t;
            Output.Patch=p;
            Output.Stems.reserve(RegionalBatch::Tiles*Slots);
            Output.Herbs.reserve(RegionalBatch::Tiles*Capacity);
        }
        if (p!=Output.Patch || !Current(live,s,owner)) return Stop(Hold::Stale);
        if (Step==Phase::Index)
        {
            const auto status=Stock.Advance(s);
            if (status==Status::Pending) return Step;
            if (status!=Status::Ready) return Stop(Hold::Occupancy);
            return Step=Phase::Grow;
        }
        if (Step==Phase::Ready) return Step;
        if (Step==Phase::Group) return Finish();
        const int slot=Backward ? RegionalBatch::Tiles-1-Done : Done;
        const auto ticket=TileTicket(slot);
        const MosaicMasks<Stand,Owner> masks{{s,Stock,owner}};
        if (!masks.Current(ticket) || !masks.Covers(ticket,RequiredHalo)) return Stop(Hold::Stale);
        if (Step==Phase::Grow)
        {
            const auto status=Growth.Advance(ticket,w,masks,&Cache);
            if (status==Status::Pending) return Step;
            if (status!=Status::Ready) return Stop(status==Status::Cancelled ? Hold::Stale : Hold::Preparation);
            Cursor=0;
            return Step=Phase::Trees;
        }
        const auto* result=Growth.Resolve(ticket,masks);
        if (!result) return Stop(Hold::Stale);
        if (Step==Phase::Trees)
        {
            if (Cursor<result->Count)
            {
                const auto& row=result->Trees()[Cursor++];
                ContactResult=validate(ticket,row);
                if (ContactResult!=Admission::Ready) return Stop(Hold::Live);
                Output.Stems.push_back(row);
                Output.Physical+=int(row.Intent==Collision::ExistingProxy);
                return Step;
            }
            Cursor=0;
            Step=Phase::Herbs;
        }
        if (Cursor<result->Layer.Count)
        {
            const auto& row=result->Layer.Plants()[Cursor++];
            const int k=int(row.Kind);
            if (Stock.Stock(5+k)+ ++Added[k]>8192) return Stop(Hold::Capacity);
            ContactResult=validate(ticket,row);
            if (ContactResult!=Admission::Ready) return Stop(Hold::Live);
            Output.Herbs.push_back(row);
            return Step;
        }
        Output.HabitatMix[slot]=result->Layer.Mix;
        Output.Centers[slot]=result->Center;
        ++Done;
        Growth.Reset();
        return Step=Done==RegionalBatch::Tiles ? Phase::Group : Phase::Grow;
    }
};
}

using ConnectedPlan=ConnectedDetail::Work<RegionalGrant>;
}
