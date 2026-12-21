#pragma once
#include "ReiterationCells.h"
#include "BankStand.h"

// Portable fresh-edition experiment. The complete old canopy is input.
// No stock grant, save, occupancy, actor or mesh is modified by this reader.
namespace Verdant::Biosphere::Woodland::ReiterationTrial
{
inline constexpr std::uint64_t Rule=0x5633413131320001ull,Palmar=0x5633413131320002ull;
struct Ticket
{
    std::uint64_t Recipe{},Generation{},Claims{},Surface{},Water{},Habitat{},Assets{};
    unsigned Edition{};
    bool SurveyOnly{};
    bool operator==(const Ticket&) const=default;
    bool Valid() const
    {
        return (Recipe==Rule || Recipe==Palmar) && Edition>2 && Generation && Claims && Surface && Water && Habitat && Assets;
    }
};
enum class Phase { Nomination,Registered,Packed };
inline std::string_view SeatSource(unsigned group)
{
    return group==SugarStand::Group ? "SM_Bankwood_Vault" : "SM_Scaffold_Reach";
}
enum class Result { Opening,Ground,Rights,Unknown,Offered,Contested,Selected };
struct Stats
{
    unsigned Directions{},Stem{},Head{},Lower{},Candidates{},Open{},Ground{},Rights{},Unknown{},Contested{},Selected{};
};
// Only the unchanged A30+A34 trial can use all original direction planes.
// In the A109 trial every Vault, including non-winners, needs radial tests.
inline bool OriginalProfile(const Ticket& k,unsigned group,C::Span& model)
{
    if (!k.Valid()) return false;
    if (group==ShoulderStand::Group) return model.Mesh=="SM_Scaffold_Reach";
    if (group!=SugarStand::Group) return true;
    if (model.Mesh!="SM_Bankwood_Vault") return false;
    if (k.Recipe==Palmar)
    {
        model.Mesh="SM_Palmate_Vault";
        model.Planes=nullptr;
    }
    return true;
}
inline bool Pose(const Offer& a,const PlantContact::Readback& pose)
{
    using M=PlantContact;
    const auto& t=a.Tree;
    if (!M::Fits(t,pose,ReachM,2.,a.Art.Head.HighM)) return false;
    const double angle=t.Yaw*C::Degrees,u=t.Scale*std::cos(angle),v=t.Scale*std::sin(angle);
    const double dx=M::Norm(M::Delta(pose.X,{u,v,0.})),dy=M::Norm(M::Delta(pose.Y,{-v,u,0.}));
    const double dz=M::Norm(M::Delta(pose.Z,{0.,0.,t.Scale}));
    const double shift=M::Norm(M::Delta(pose.Pivot,{t.X,t.Y,t.Z}));
    return shift+ReachM*std::hypot(dx,dy)+a.Art.Head.HighM*dz<=C::ReadbackM;
}
struct Reading
{
    Ticket Key;
    unsigned Row,Carrier,Group,Sector;
    std::string_view Mesh,Parent,Seats;
    bool SameMotion;
    BankStand::Mounted Body;
};

class Plan
{
    static constexpr int Side=L::Sector::Side;
    Ticket Key{};
    std::optional<Baseline> Base;
    std::optional<L::Key> Frozen;
    std::vector<std::uint16_t> Grid;
    std::vector<C::Span> Shapes;
    std::vector<Donor> Donors;
    std::vector<Offer> Candidates,Winners;
    Stats Counts{};
    unsigned Cursor=0,Checked=0;
    bool Failed=false,Sealed=false;
    bool Stop(){Failed=true;return false;}

    template<class Host>
    bool Current(const Ticket& k,const Host& host) const
    {
        return !Failed && k==Key && Base && Frozen && host.Current(k,*Base) &&
            Base->Habitat.Ready() && Frozen->Current(Base->Land,Base->Parents);
    }
    // Each grid entry is first an original index, then (only after every
    // nomination) an index into the immutable set of contenders.
    static unsigned Address(const Stem& t)
    {
        return L::Sector::Row(t.Id)*Side+L::Sector::Col(t.Id);
    }
    template<class Visit>
    bool Nearby(const Stem& t,const Visit& visit) const
    {
        const int x=int(L::Sector::Col(t.Id)),y=int(L::Sector::Row(t.Id));
        for (int j=std::max(0,y-Halo);j<=std::min(Side-1,y+Halo);++j)
        for (int i=std::max(0,x-Halo);i<=std::min(Side-1,x+Halo);++i)
            if (const auto n=Grid[j*Side+i];n && !visit(unsigned(n-1))) return false;
        return true;
    }
    template<class Host>
    bool Nominate(const Donor& owner,const Host& host)
    {
        const auto& base=*Base;
        const auto rows=base.Belt.Rows();
        const auto& r=rows[owner.Row];
        const Stem& p=r.Tree;
        const auto site=L::Read(base.Land,base.Parents,*Frozen,p.Id);
        if (!site || site->Snapshot!=SugarStand::Snapshot || !std::isfinite(r.Growth.Maturity+r.Growth.Exposure) ||
            !(r.Growth.Maturity>=0. && r.Growth.Maturity<=1. && r.Growth.Exposure>=0. && r.Growth.Exposure<=1.))
            return false;
        std::optional<Offer> best;
        // The offline replay records even sectors which lose the first
        // overlap check. The live reader needs cells only on the best sector.
        bool allCells=Key.SurveyOnly;
        if constexpr (requires{host.IncludeBlockedCells();})
            allCells=allCells && host.IncludeBlockedCells();
        Cells census;
        Cover shape;
        for (unsigned k=0;k<8;++k)
        {
            ++Counts.Directions;
            const auto fork=Key.Recipe==Palmar ?
                P::Bind(owner.Group,k,Shapes[owner.Row].Mesh,P::Revision) : A::Resolve(owner.Group,k);
            if (!fork || Shapes[owner.Row].Mesh!=fork->Parent) return false;
            const double score=Light(*site,p.Yaw,k);
            const Offer a{owner,p,k,*fork,score,.65*r.Growth.Maturity-.17*r.Growth.Exposure+.18*score};
            if (!std::isfinite(score) || !shape.Set(a)) return false;
            // Retain every tip sample in the survey, including failed sectors.
            if (allCells)
            {
                if (!census.Sample(base,shape)) return false;
                host.CellsAt(Key,a,census.Read());
            }
            Contact reason=Contact::Clear;
            std::uint64_t blocker=0;
            Nearby(p,[&](unsigned i){
                if (i!=owner.Row) reason=Old(shape,rows[i].Tree,Shapes[i]);
                if (reason!=Contact::Clear) blocker=rows[i].Tree.Id;
                return reason==Contact::Clear;
            });
            if (Key.SurveyOnly && blocker) host.Blocked(Key,a,blocker);
            if (reason==Contact::Axis) {++Counts.Stem;continue;}
            if (reason==Contact::Head) {++Counts.Head;continue;}
            // Existing lower sweeps participate before scoring. Unknown is
            // never permission to try a different heading.
            const std::optional<bool> prior=host.Lower(Key,a,shape.Read());
            if (!prior) return false;
            if (!*prior)
            {
                if (Key.SurveyOnly) host.Blocked(Key,a,0);
                ++Counts.Lower;
                continue;
            }
            if (!best || score>best->Score) best=a;
        }
        if (!best) return true;
        ++Counts.Candidates;
        const auto& a=*best;
        if (!shape.Set(a) || !census.Sample(base,shape)) return false;
        if (!allCells) host.CellsAt(Key,a,census.Read());
        // Freeze one direction before the opening, relief and host vetoes.
        // A declined branch neither retries nor displaces the next tree.
        if (census.Open) {++Counts.Open;host.Report(Key,a,Result::Opening);return true;}
        if (!Headroom(base.Land,shape)) {++Counts.Ground;host.Report(Key,a,Result::Ground);return true;}
        const std::optional<bool> ok=host.Screen(Key,a,shape.Read(),Phase::Nomination);
        if (!ok)
        {
            ++Counts.Unknown;
            host.Report(Key,a,Result::Unknown);
            if (!Key.SurveyOnly) return false;
        }
        else if (!*ok) {++Counts.Rights;host.Report(Key,a,Result::Rights);return true;}
        // Detached unknowns can compete as optical upper bounds only.
        Candidates.push_back(a);
        host.Report(Key,a,Result::Offered);
        return true;
    }
    template<class Host>
    bool Contest(const Offer& a,const Host& host)
    {
        Cover cover,other;
        if (!cover.Set(a)) return false;
        bool lost=false;
        const bool valid=Nearby(a.Tree,[&](unsigned i){
            const auto& b=Candidates[i];
            if (!Beats(b,a) || std::hypot(a.Tree.X-b.Tree.X,a.Tree.Y-b.Tree.Y)>
                ReachM*(a.Tree.Scale+b.Tree.Scale)+Guard+1.e-8) return true;
            if (!other.Set(b)) return false;
            lost|=Touch(cover,other);
            return true;
        });
        if (!valid) return false;
        if (lost) {++Counts.Contested;host.Report(Key,a,Result::Contested);}
        else {++Counts.Selected;Winners.push_back(a);host.Report(Key,a,Result::Selected);}
        return true;
    }
public:
    // Keep the original immutable data alive for the whole transaction.
    // Current must bind that data, all claims and the fresh identity. Memory
    // at the same address is not a generation. Never use a save as a trial.
    template<class Host>
    bool Begin(const Ticket& k,const Baseline& b,const Host& host)
    {
        if (Base || Failed || !k.Valid() || !host.Current(k,b) || !b.Habitat.Ready()) return Stop();
        Base.emplace(b);
        Key=k;
        Frozen=L::Bind(b.Land,b.Parents,b.Version,b.Display);
        if (!Frozen || b.Parents.Snapshot()!=SugarStand::Snapshot) return Stop();
        Grid.assign(Side*Side,0);
        Shapes.reserve(L::Count);
        Donors.reserve(Hosts);
        const auto rows=b.Belt.Rows();
        const auto match=[&](unsigned i,std::uint64_t id,unsigned group)
        {
            if (i!=Shapes.size() || i>=rows.size()) return false;
            const auto& r=rows[i];
            auto model=C::Measure(r);
            if (r.Tree.Id!=id || !model || !OriginalProfile(k,group,*model) ||
                !host.Original(k,i,r,group,model->Mesh)) return false;
            const unsigned cell=Address(r.Tree);
            if (cell>=Grid.size() || Grid[cell]) return false;
            Grid[cell]=std::uint16_t(i+1);
            Shapes.push_back(*model);
            return true;
        };
        const auto stage=[&](const Stem& p,unsigned i,unsigned body,unsigned n)
        {
            if (Donors.size()>=Hosts || (!Donors.empty() && Donors.back().Row>=i)) return false;
            Donors.push_back({i,body,n,11000u+p.Form});
            return true;
        };
        if (!ShoulderStand::Bind(b.Land,b.Parents,b.Belt,b.Version,b.Display,unsigned(rows.size()),
                b.Belt.Stats().Physical,match,stage) || Donors.size()!=Hosts ||
            Shapes.size()!=L::Count || !Current(k,host)) return Stop();
        return true;
    }
    bool Ready() const {return !Failed && Sealed;}
    Stats Totals() const {return Counts;}

    template<class Host>
    bool Step(const Ticket& k,unsigned budget,const Host& host)
    {
        if (!budget || !Current(k,host)) return Stop();
        while (budget && Cursor<Hosts)
        {
            if (!Nominate(Donors[Cursor],host)) return Stop();
            --budget;
            if (++Cursor==Hosts)
            {
                std::fill(Grid.begin(),Grid.end(),std::uint16_t(0));
                for (unsigned i=0;i<Candidates.size();++i)
                    Grid[Address(Candidates[i].Tree)]=std::uint16_t(i+1);
            }
        }
        while (budget && Cursor<Hosts+Candidates.size())
        {
            if (!Contest(Candidates[Cursor-Hosts],host)) return Stop();
            --budget;
            ++Cursor;
        }
        if (!Current(k,host)) return Stop();
        Sealed=Cursor==Hosts+Candidates.size();
        return true;
    }

    // Staging only. A survey can inspect its proposals but cannot certify.
    template<class Host>
    std::optional<std::span<const Offer>> Preview(const Ticket& k,const Host& host) const
    {
        if (!Ready() || !Current(k,host)) return {};
        return std::span<const Offer>(Winners);
    }

    // Two distinct observations of the same mounted composite, never an
    // assumed HISM ordinal. The host verifies the authored prefix, motion,
    // tiers, canonical four seats and unchanged carrier under the new key.
    template<class Host>
    bool Verify(const Ticket& k,unsigned budget,const Host& host)
    {
        if (!budget || !Ready() || k.SurveyOnly || !Current(k,host) || Counts.Unknown) return Stop();
        Cover shape;
        Cells cells;
        while (budget && Checked<Winners.size())
        {
            const auto& a=Winners[Checked];
            if (!shape.Set(a) || !cells.Sample(*Base,shape) || cells.Open ||
                !Headroom(Base->Land,shape) || !host.Lower(k,a,shape.Read()).value_or(false)) return Stop();
            for (const auto phase:{Phase::Registered,Phase::Packed})
            {
                const std::optional<Reading> r=host.Read(k,a,phase);
                if (!r || r->Key!=k || r->Row!=a.Owner.Row || r->Carrier!=a.Owner.Carrier ||
                    r->Group!=a.Owner.Group || r->Sector!=a.Sector || r->Mesh!=a.Art.Mesh ||
                    r->Parent!=a.Art.Parent || r->Seats!=SeatSource(a.Owner.Group) ||
                    !r->SameMotion || !BankStand::Aligned(a.Tree,r->Body) ||
                    !Pose(a,r->Body.Display) ||
                    !host.Screen(k,a,shape.Read(),phase).value_or(false)) return Stop();
            }
            --budget;
            ++Checked;
        }
        if (!Current(k,host)) return Stop();
        return true;
    }
    template<class Host>
    bool Certified(const Ticket& k,const Host& host) const
    {
        return !k.SurveyOnly && Ready() && !Winners.empty() && !Counts.Unknown &&
            Checked==Winners.size() && Current(k,host);
    }
};
}
