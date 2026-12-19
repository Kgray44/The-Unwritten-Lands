#pragma once
#include "Landscape.h"
#include "Ford.h"
#include "DuneEdge.h"
#include "MixedStand.h"
#include "Retained.h"
#include <vector>
#include <bit>

namespace Verdant::Biosphere
{
// Half-open route in metres, exactly six Meadow columns on both shoulders.
// One frozen stock index, never insert new plants back into it. Every tile
// sees the same prior exclusions even when inspected in reverse.
inline constexpr int WalkTiles=12;
inline constexpr int WalkLimit=768;
inline Request WalkTile(const Coast::Field& field,int n)
{
    if (n<0 || n>=WalkTiles) return {};
    return {field,7,n/2,n%2-1,1,1};
}

class WalkRoots
{
    // The query never extends past 5 m (3.5 m retained + 1.23 m proposal).
    // Include 10 m beyond every outside edge for competing halo members.
    static constexpr int Columns=26,Rows=12;
    bool Banks,Edge=false;
    DuneHalo Halo;
    int Extra=0;
    bool Complete=true;
    static constexpr int Limit=4096;
    struct Node { RetainedRoot Root; int Next; };
    std::array<int,Columns*Rows> Heads{};
    std::vector<Node> Data;
    int Group=5,Cursor=0;
    bool Broken=false;
public:
    explicit WalkRoots(bool banks=false):Banks(banks) {}
    void EnableEdge() {Edge=true;}
    const DuneHalo& EdgeMask() const {return Halo;}
    bool CompleteHalo() const {return Complete;}
    bool HasBanks() const {return Banks;}
    bool Ready() const {return Group==31 && !Broken;}
    int Count() const {return int(Data.size());}
    std::size_t Bytes() const {return Data.capacity()*sizeof(Node);}
    template<class Stand>
    bool Scan(const Stand& scene,int budget=2048)
    {
        static_assert(std::extent_v<decltype(scene.Plants)> == 31);
        if (Broken || budget<1 || budget>2048) return false;
        while (Group<31 && budget>0)
        {
            const auto& batch=scene.Plants[Group];
            if (Group==21 || Group==22 || Cursor==batch.Num()) {++Group;Cursor=0;continue;}
            if (batch.Num()>8192 || Cursor>batch.Num()) {Broken=true;return false;}
            const auto& t=batch[Cursor++];
            --budget;
            const auto v=t.GetLocation()*.01;
            if (v.X>(Edge ? 94. : 82.) || v.Y>22. || v.X<(Banks ? -34. : -10.) || v.Y<(Banks ? -34. : -22.)) continue;
            const double radius=RetainedRadius(Group,t.GetScale3D().GetAbs());
            const bool invalid=t.ContainsNaN() || !(radius>0. && radius<=3.5);
            if (v.X>82.)
            {
                if (invalid || Extra>=1024) {Complete=false;continue;}
                ++Extra;
            }
            else if (invalid || Count()-Extra>=Limit) {Broken=true;return false;}
            if (Edge) Halo.Include(v.X,v.Y,radius);
            const int i=int((v.X+34.)/5.),j=int((v.Y+34.)/5.);
            auto& head=Heads[j*Columns+i];
            Data.push_back({{v.X,v.Y,radius},head});
            head=Count();
        }
        return true;
    }

    bool Free(double x,double y,double space) const
    {
        if (!Ready() || !(x>=(Banks ? -29. : -5.) && x<=(Edge ? 89. : 77.) && y>=(Banks ? -29. : -17.) && y<=17. && space>0. && space<=1.23))
            return false;
        const int a=int((x+34.)/5.),b=int((y+34.)/5.);
        for (int j=b-1;j<=std::min(b+1,Rows-1);++j)
        for (int i=a-1;i<=std::min(a+1,Columns-1);++i)
            for (int n=Heads[j*Columns+i];n;n=Data[n-1].Next)
            {
                const auto& r=Data[n-1].Root;
                const double dx=x-r.X,dy=y-r.Y,d=space+r.Radius;
                if (dx*dx+dy*dy<d*d) return false;
            }
        return true;
    }
};

// Reserve the largest A2 mature root at each qualified stock cell even
// when only the original fir is rendered. No dependency on palette or LOD.
inline bool OutsideMapleRoots(double x,double y,double pad)
{
    for (const auto& a:MapleAnchors)
    {
        const double sy=a.Scale*(.83+.34*Coast::Unit(1166,a.I,a.J,22));
        if (std::hypot(x-a.X,y-a.Y)<std::max(a.Scale,sy)+.01+pad) return false;
    }
    return true;
}

template<class Edits>
struct WalkMasks
{
    const WalkRoots& Roots;
    const Bank& Channel;
    const Edits& Snapshot;
    bool DeferCuts=false;
    bool Current() const {return Snapshot.Current();}
    bool Covers(const Request& r) const {return Snapshot.Covers(r);}
    std::optional<Distances> DistancesAt(double x,double y) const
    {
        return Distances{Channel.Distance(x,y),{}};
    }
    std::optional<bool> Clear(double x,double y,double pad) const
    {
        const double outer=Channel.Distance(x,y);
        if (!TrialClear(Roots.HasBanks() ? ShelfMargin(x,y,outer) : outer,x,y,pad) ||
            !OutsideMapleRoots(x,y,pad) || !Roots.Free(x,y,pad)) return false;
        return Snapshot.Clear(x,y,pad);
    }
    std::optional<bool> Removed(Key id) const
    {
        if (DeferCuts) return false;
        return Snapshot.Removed(id);
    }
};

// A moist conifer floor is not necessarily a marsh. Off the channel,
// favour open sedge pockets only in poorly drained, concave ground.
// Keep moisture itself for bryophytes, fungi and shaded fern margins.
template<class Stand,class Edits>
struct WalkFloor:Landscape<Stand,WalkMasks<Edits>>
{
    Site Read(double x,double y) const
    {
        auto s=Landscape<Stand,WalkMasks<Edits>>::Read(x,y);
        if (!s.Valid()) return {};
        auto& p=s.Patch;
        const double hollow=Ramp(-.04,.13,-p.Crest)*(1.-Ramp(.10,.35,p.Drainage));
        const double open=Ramp(.16,.64,s.Sun);
        p.Bog*=std::max(s.Bank,open*hollow*Ramp(.62,.92,p.Water));
        p.Wood=Sat(p.Wood+.38*p.Soil*p.Canopy*(1.-open)*(1.-p.Stone));
        return s;
    }
};

template<class Stand>
bool IndexBank(const Request& r,const Stand& scene,Bank& channel)
{
    if (scene.Course.Num()<2 || scene.Course.Num()>2048) return false;
    Bank fresh{};
    auto a=scene.Origin.InverseTransformPosition(scene.Course[0])*.01;
    for (int k=1;k<scene.Course.Num();++k)
    {
        const auto b=scene.Origin.InverseTransformPosition(scene.Course[k])*.01;
        if (!fresh.Include(r,a.X,a.Y,b.X,b.Y)) return false;
        a=b;
    }
    channel=fresh;
    return true;
}

// Filter after arbitration, so a larger exclusion cannot cause a dormant
// neighbour to reappear. Keep the native PathCover taper in Prepare. Leave
// the inner 2.28 m for short growth, the path itself for retained turf.
class WalkSurvey
{
    Bank Channel;
    TileRows Work;
public:
    void Reset() { Work.Reset(); Channel.Count=0; }
    template<class Stand,class Edits>
    Status Advance(const Request& r,const Stand& scene,const WalkRoots& roots,
                   const Edits& snapshot,Tile& tile,int rows,std::vector<Plant>* cuts=nullptr);
};

template<class Stand,class Edits>
Status WalkSurvey::Advance(const Request& r,const Stand& scene,const WalkRoots& roots,
                           const Edits& snapshot,Tile& tile,int rows,std::vector<Plant>* cuts)
{
    tile.Count=0;
    tile.Mix={};
    const bool bankTile=roots.HasBanks() && r.X>=-2 && r.X<0 && r.Y>=-2 && r.Y<0;
    const bool walkTile=r.X>=0 && r.X<6 && r.Y>=-1 && r.Y<1;
    if (!roots.Ready() || !r.Valid() || (!bankTile && !walkTile) ||
        r.Field.Seed!=1166 || r.Field.Radius!=512. || r.Field.Relief!=84. ||
        scene.Field.Seed!=r.Field.Seed || scene.Field.Radius!=r.Field.Radius ||
        scene.Field.Relief!=r.Field.Relief || !snapshot.Covers(r)) return Status::Incomplete;
    if (!Work.Started())
    {
        if (!IndexBank(r,scene,Channel)) return Status::Incomplete;
    }
    WalkMasks<Edits> masks{roots,Channel,snapshot,cuts!=nullptr};
    WalkFloor<Stand,Edits> land{{scene,masks}};
    const auto result=Work.Advance(r,land,tile,rows);
    if (result!=Status::Ready) return result;
    const int count=tile.Count;
    tile.Count=0;
    tile.Mix={};
    int kept=0;
    HerbMix mix{};
    for (int i=0;i<count;++i)
    {
        const auto& p=tile.Data[i];
        const bool low=p.Kind==Herb::Moss || p.Kind==Herb::Sorrel || p.Kind==Herb::Litter ||
                       p.Kind==Herb::Fungi || p.Kind==Herb::Fescue || p.Kind==Herb::Shale;
        if (bankTile && !BankOpening(scene,p,Channel.Distance(p.X,p.Y))) continue;
        if ((walkTile && std::abs(p.Y)<(low ? 1.45 : 2.28)+p.Space) || !Access(p.X,p.Y,p.Space)) continue;
        const auto free=land.Clear(p.X,p.Y,p.Space);
        if (!free) return Status::Incomplete;
        if (!*free) continue;
        if (cuts)
        {
            // A harvested walk plant still excludes its old footprint from
            // the later seed drift. Cutting it cannot grow a new neighbour.
            const auto removed=snapshot.Removed(p.Id);
            if (!removed) return Status::Incomplete;
            if (*removed)
            {
                if (cuts->size()>=WalkLimit) return Status::Incomplete;
                cuts->push_back(p);
                continue;
            }
        }
        ++mix.Counts[int(p.Kind)];
        tile.Data[kept++]=p;
    }
    if (!snapshot.Current()) return Status::Cancelled;
    mix.Revision=1;
    tile.Mix=mix;
    tile.Count=kept;
    return Status::Ready;
}

// One writer, one immutable pre-append snapshot. A quantum examines at
// most 2048 original transforms, two rows, or 12 placement checks.
// The optional bank follows all 12 validated walk tiles. It can be
// withheld as a unit on a bad contact without losing the original walk.
inline Key PlacementDigest(Key hash,const Plant& p)
{
    const auto add=[&](Key word){ hash=(hash^word)*1099511628211ull; };
    add(p.Id);
    add(Key(p.Kind));
    for (double v:{p.X,p.Y,p.Z,p.East,p.North,p.YawDegrees,p.Scale,p.Height,p.Pad,p.Space,p.Suitability})
        add(std::bit_cast<Key>(v));
    return hash;
}

enum class WalkStage { Index, Grow, Validate, Ready, Rejected, Offered, Drifts, Thin, CheckDrifts };
class WalkPlan
{
    WalkRoots Roots;
    WalkSurvey Survey;
    std::vector<Plant> Plants;
    std::array<int,31> Original{};
    bool Started=false;
    WalkStage Stage=WalkStage::Index;
    int Next=0,Verified=0;
    HerbMix Totals{};
    std::array<HerbMix,WalkTiles+FordTiles+EdgeTiles> Accepted{};
    std::optional<DuneHalo> Required;
    int EdgeStart=-1;
    DriftStop EdgeStop=DriftStop::None;
    int WalkCount=0;
    bool BankRejected=false;
    bool Meadow;
    DriftThinning Thinning;
    int Prefix=0,Cell=0;
    std::vector<Prospect> Proposals;
    std::vector<Plant> Cuts;
    WalkStage FinishBase()
    {
        Prefix=Count();
        return Stage=Meadow ? WalkStage::Drifts : WalkStage::Ready;
    }
    WalkStage WithholdDrifts(DriftStop why)
    {
        if (EdgeStart>=0)
        {
            Plants.resize(EdgeStart);
            Verified=EdgeStart;
            EdgeStop=why;
            Thinning.Reason=DriftStop::None;
            return Stage=WalkStage::Ready;
        }
        Plants.resize(Prefix);
        Verified=Prefix;
        Thinning.Reason=why;
        return Stage=WalkStage::Ready;
    }
    // This partition is optional only once every original walk root
    // has passed validation. Current and Stable are rechecked at OfferAll.
    WalkStage WithholdBank()
    {
        Plants.resize(WalkCount);
        Verified=WalkCount;
        Next=WalkTiles;
        BankRejected=true;
        return FinishBase();
    }
    template<class Stand>
    bool Stable(const Stand& s) const
    {
        for (int i=5;i<31;++i)
            if (Original[i]!=s.Plants[i].Num()) return false;
        return true;
    }
public:
    explicit WalkPlan(bool banks=false,bool meadow=false):Roots(banks),Meadow(meadow) {}
    bool EnableEdge(const DuneHalo& required)
    {
        if (Started || !Meadow || Required || required.Count<=0) return false;
        Required=required;
        Roots.EnableEdge();
        return true;
    }
    bool EdgeRequested() const {return Required.has_value();}
    const DuneHalo& EdgeMask() const {return Roots.EdgeMask();}
    bool InEdge() const {return EdgeStart>=0;}
    int EdgeCount() const {return InEdge() && Stage==WalkStage::Offered ? Count()-EdgeStart : 0;}
    DriftStop EdgeFailure() const {return EdgeStop;}
    int BankCount() const {return Next>WalkTiles && Prefix>=WalkCount ? Prefix-WalkCount : 0;}
    int MeadowCount() const {return Meadow && Stage==WalkStage::Offered ? Count()-EdgeCount()-Prefix : 0;}
    bool WithheldDrifts() const {return Thinning.Reason!=DriftStop::None;}
    DriftStop DriftFailure() const {return Thinning.Reason;}
    bool Withheld() const {return BankRejected;}
    WalkStage State() const {return Stage;}
    int Count() const {return int(Plants.size());}
    int Checked() const {return Verified;}
    int Indexed() const {return Roots.Count();}
    std::size_t Bytes() const {return sizeof(*this)+Roots.Bytes()+Plants.capacity()*sizeof(Plant)+Proposals.capacity()*sizeof(Prospect)+Cuts.capacity()*sizeof(Plant);}
    const HerbMix* Mix(int tile) const
    {
        if (Stage!=WalkStage::Offered || tile<0 || tile>=int(Accepted.size())) return nullptr;
        return (tile<Next || tile>=WalkTiles+FordTiles) && Accepted[tile].Revision==1 ? &Accepted[tile] : nullptr;
    }
    WalkStage Reject() {return Stage=WalkStage::Rejected;}
    template<class Stand,class Edits,class Check>
    WalkStage Advance(const Stand& s,const Edits& edits,const Check& validate)
    {
        if (Stage==WalkStage::Rejected || Stage==WalkStage::Offered) return Stage;
        if (!edits.Current() || s.Course.Num()<2 || s.Course.Num()>2048) return Reject();
        if (!Started)
        {
            for (int i=5;i<31;++i) Original[i]=s.Plants[i].Num();
            Started=true;
        }
        if (!Stable(s)) return Reject();
        if (Stage==WalkStage::Index)
        {
            if (!Roots.Scan(s)) return Reject();
            if (Roots.Ready())
            {
                Plants.reserve(WalkLimit);
                Stage=WalkStage::Grow;
            }
        }
        else if (Stage==WalkStage::Grow)
        {
            const auto r=Next<WalkTiles ? WalkTile(s.Field,Next) : FordTile(s.Field,Next-WalkTiles);
            Tile tile;
            const auto status=Survey.Advance(r,s,Roots,edits,tile,2,Meadow && Next<WalkTiles ? &Cuts : nullptr);
            if (status==Status::Pending) return Stage;
            if (status!=Status::Ready || Count()+tile.Count>WalkLimit)
            {
                if (status==Status::Cancelled || !edits.Current() || Next<WalkTiles) return Reject();
                return WithholdBank();
            }
            Survey.Reset();
            for (int k=0;k<SpeciesCount;++k)
            {
                Totals.Counts[k]+=tile.Mix.Counts[k];
                if (Original[5+k]+Totals.Counts[k]>8192)
                    return Next<WalkTiles ? Reject() : WithholdBank();
            }
            for (const auto& p:tile.Plants()) Plants.push_back(p);
            Accepted[Next++]=tile.Mix;
            if (Next==WalkTiles) WalkCount=Count();
            if (Next==WalkTiles || Next==WalkTiles+FordTiles) Stage=WalkStage::Validate;
        }
        else if (Stage==WalkStage::Validate)
        {
            const int end=std::min(Count(),Verified+(Next>WalkTiles ? 1 : 12));
            for (;Verified<end;++Verified)
            {
                if (validate(Plants[Verified])) continue;
                if (Next<=WalkTiles || !edits.Current()) return Reject();
                return WithholdBank();
            }
            if (Verified==Count())
            {
                if (Next==WalkTiles && Roots.HasBanks()) Stage=WalkStage::Grow;
                else return FinishBase();
            }
        }
        else if (Stage==WalkStage::Drifts)
        {
            // One parent per quantum. The same frozen walk supplies
            // competition for both shoulders, regardless of the ford trial.
            if (Cell==0) Proposals.reserve(DriftLimit);
            const int i=InEdge() ? 18+Cell%3 : 7+Cell%5;
            const int j=InEdge() ? Cell/3-3 : Cell/5-2;
            const auto r=InEdge() ? EdgeTile(s.Field,int(j>=0)) : WalkTile(s.Field,2*(i/2)+int(j>=0));
            Bank channel;
            if (!edits.Covers(r) || !IndexBank(r,s,channel)) return WithholdDrifts(DriftStop::Coverage);
            WalkMasks<Edits> masks{Roots,channel,edits};
            WalkFloor<Stand,Edits> land{{s,masks}};
            const auto result=InEdge() ? SurveyEdge(i,j,s.Field,land,Plants,Cuts,Proposals)
                                       : SurveyDrift(i,j,s.Field,land,Plants,Cuts,Proposals);
            if (result!=Status::Ready)
                return WithholdDrifts(DriftStop::Survey);
            if (++Cell==(InEdge() ? EdgeCells : DriftCells)) Stage=WalkStage::Thin;
        }
        else if (Stage==WalkStage::Thin)
        {
            const auto status=Thinning.Advance(Proposals,edits,Plants,Original,WalkLimit);
            if (status==Status::Pending) return Stage;
            if (status==Status::Cancelled) return Reject();
            if (status!=Status::Ready) return WithholdDrifts(Thinning.Reason);
            Stage=WalkStage::CheckDrifts;
        }
        else if (Stage==WalkStage::CheckDrifts)
        {
            const int end=std::min(Count(),Verified+(InEdge() ? 1 : 12));
            for (;Verified<end;++Verified)
                if (!validate(Plants[Verified])) return edits.Current() ? WithholdDrifts(DriftStop::Validation) : Reject();
            if (Verified==Count())
            {
                constexpr int edgeBase=WalkTiles+FordTiles;
                if (InEdge())
                    for (int t=0;t<EdgeTiles;++t) Accepted[edgeBase+t].Revision=1;
                for (int n=InEdge() ? EdgeStart : Prefix;n<Count();++n)
                {
                    const auto& p=Plants[n];
                    const int owner=(InEdge() ? edgeBase : 2*int(p.X/TileM))+int(p.Y>=0.);
                    ++Accepted[owner].Counts[int(p.Kind)];
                }
                if (Required && !InEdge())
                {
                    EdgeStart=Count();
                    if (!Roots.CompleteHalo() || Roots.EdgeMask()!=*Required) return WithholdDrifts(DriftStop::Coverage);
                    Cell=0;
                    Thinning={};
                    Proposals.clear();
                    return Stage=WalkStage::Drifts;
                }
                Stage=WalkStage::Ready;
            }
        }
        return Stage;
    }
    template<class Stand,class Edits,class Append>
    bool OfferAll(Stand& s,const Edits& edits,const Append& append)
    {
        if (Stage!=WalkStage::Ready) return false;
        if (!edits.Current() || !Stable(s)) {Reject();return false;}
        for (const auto& p:Plants) append(p);
        Stage=WalkStage::Offered;
        return true;
    }
};
}
