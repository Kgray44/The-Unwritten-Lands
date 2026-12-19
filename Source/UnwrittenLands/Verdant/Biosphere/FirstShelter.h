#pragma once
#include "EventRights.h"

namespace Verdant::Biosphere::Woodland
{
// Pure two-stage proposal for a fresh forest only. A survey contains the
// full original tentative candidates, including those which might yield.
// Core must supply each eligibility decision before ANY of those herbs
// is committed. A published, edited, persistent or active hold never yields.
class FirstShelter
{
    friend class GapSaplings;
    using Plan=GapSaplings;
    using Row=Plan::Row;
    using Choice=Plan::Choice;
    const CanopyLayer& First;
    const World& Land;
    const Canopy& Trees;
    Plan Young;
    std::uint64_t Prefix{},Survey{},Permissions{};
    std::size_t Read{},Lost{};
    bool Started=false;
    // Original immutable survey order. No indexing by display group order.
    enum class State:std::uint8_t { Fixed, Pending, Superseded };
    std::vector<State> Decisions;

    auto Nearby(double x,double y) const {return First.Nearby(x,y);}
    auto Separated(const Row& q,double edge) const {return First.Separated(q,edge);}
    bool OpenFloor(double x,double y,double edge) const
    {
        return !Thicket::Corridor(x,y,edge) && First.Plan.Free(x,y,edge) &&
            Thicket::PriorFree(First.Prior,x,y,edge,[&](std::size_t i){return Decisions[i]!=State::Fixed;});
    }
    static std::optional<Choice> Select(const World& w,const Site& s,const Stem& tree,const Floor& f,
                                      unsigned adults,double x,double y,double admit,double pick)
    {
        using F=Ecoregions::Family;
        using Coast::Ramp;
        const auto c=Ecoregions::Sample(w,x,y,s,f.Shade);
        if (!c) return {};
        if (c->Flood>.67 || c->Salt>.2 || c->TemperatureC<2. || s.Soil<.34 || f.Shade>.965) return Choice{};
        const double preserve=c->Weight(F::Meadow)+c->Weight(F::Clearing)+c->Weight(F::RockyCoast)+
                              c->Weight(F::Dune)+c->Weight(F::Alpine)+c->Weight(F::Marsh);
        const double target=Ramp(.37,.63,c->Closure)*Ramp(.24,.51,c->Density)*(1.-Unit(preserve));
        if (target<=0.) return Choice{};
        const double juvenile=c->Weight(F::Young)+c->Weight(F::Storm)+.47*f.Breakage;
        const double old=c->Weight(F::OldGrowth)+.32*c->Weight(F::Mossy);
        const unsigned salt=Coast::Scramble(w.Producer^0x15af8de9u);
        const double ridge=w.Field.Noise(x,y,34.,salt);
        const double pocket=w.Field.Noise(x+ridge*6.,y,10.,salt+1);
        const double patch=Ramp(-.54,-.08,.63*ridge+.37*pocket+.41*juvenile-.44*old+.18*f.Regrowth);
        const double chance=patch*Unit(target*(.85+.51*c->Shrub+.32*Ramp(1.,5.,adults)));
        if (admit>=chance) return Choice{};

        // Deep humid pockets favour curtain branches, released gaps favour
        // light-demanding birch. Keep the original A35 uniform scale range.
        const double conifer=c->Conifer+.32*f.Needles+.18*(tree.Form/100==1);
        const double light=.72*f.Sun+.28*c->Solar;
        const double fir=.16+.67*conifer+.23*(1.-s.Moisture)+.21*c->Exposure;
        const double hemlock=(.22+.46*conifer+.48*old+.84*s.Moisture)*(.35+c->Shelter)*(.4+f.Shade);
        const double birch=(.18+.93*c->Hardwood+.57*juvenile+.43*c->Wetwood+.19*(tree.Form/100==3))*
                           (.16+light)*(.43+s.Moisture);
        const double sample=Unit(.82*pick+.18*(.5+.5*w.Field.Noise(x,y,16.,salt+2)))*(fir+hemlock+birch);
        const auto* a=Arbor::Midstory::Find(sample<fir?111u:sample<fir+hemlock?112u:311u);
        if (!a || !a->Decorative || a->StemRadiusM>.028 || a->BranchM<=0.) return {};
        return Choice{a->Code,a->MinScale,std::min(a->MaxScale,.96+.07*Unit(juvenile)+.03*light),
                      a->RootM,a->RadiusM,a->MaxGrade,a->ReliefM,a->BranchM};
    }
public:
    explicit FirstShelter(const CanopyLayer& first):First(first),Land(first.Land),Trees(first.Trees){}
    FirstShelter(const FirstShelter&)=delete;
    FirstShelter& operator=(const FirstShelter&)=delete;

    // Native 133B ordinals. The owner additionally certifies matching slot
    // semantics, full original prefix, complete site approvals, actual art
    // and no earlier grant on this row. Default is always a retained row.
    static constexpr bool Herb(unsigned slot)
    {
        return slot==5 || slot==6 || (slot>=13 && slot<=16) ||
               (slot>=31 && slot<=42) || slot==47 || slot==48;
    }
    // The prior disc receipt alone cannot distinguish an active right
    // from an ungranted herb at exactly the same position. The owner
    // freezes a second stamp in survey order, before any proposals.
    static EventRights::Receipt StartPolicy(std::uint64_t firstToken,std::uint64_t token,
                                            std::uint64_t originalReceipt,std::uint64_t events)
    {
        EventRights::Receipt r;
        r.Word(0xc3000001u);
        r.Word(firstToken);r.Word(token);
        r.Word(originalReceipt);r.Word(events);
        return r;
    }
    static void AppendPolicy(EventRights::Receipt& r,unsigned slot,bool uncommittedHerb)
    {
        r.Word(slot);r.Word(uncommittedHerb?1u:0u);
    }
    bool Begin(std::uint64_t firstToken,std::uint64_t token,std::uint64_t originalReceipt,
               std::uint64_t events,std::uint64_t policy,bool fresh)
    {
        if (!fresh || !token || token==firstToken || !originalReceipt || Young.Token || Young.Failed ||
            !events || !policy || First.Retained || !First.Resolve(firstToken)) return Young.Stop();
        Prefix=firstToken;
        Young.Token=token;
        Survey=originalReceipt;
        Permissions=policy;
        Policy=StartPolicy(firstToken,token,originalReceipt,events);
        Young.Recipe=Select;
        Young.Allocate(Trees.Count());
        Decisions.assign(Thicket::PrefixRows(First.Prior).size(),State::Fixed);
        Hash.Word(Decisions.size());
        return true;
    }
    bool Current(std::uint64_t token) const
    {
        return token && Young.Token==token && !Young.Failed && First.Ready() && First.Current(Prefix);
    }
    bool Consider(std::uint64_t token,double x,double y,double radius,unsigned slot,bool uncommittedHerb=false)
    {
        if (!Current(token) || Started || Read>=Decisions.size()) return Young.Stop();
        const auto& d=Thicket::PrefixRows(First.Prior)[Read];
        if (x!=d.X || y!=d.Y || radius!=d.R) return Young.Stop();
        if (uncommittedHerb && !Herb(slot)) return Young.Stop();
        Hash.Disc(x,y,radius);
        AppendPolicy(Policy,slot,uncommittedHerb);
        if (uncommittedHerb && radius<=1.5 && !Thicket::Corridor(x,y,radius))
        {
            const auto s=Land.At(x,y);
            if (s && Usable(*s) && s->CoastM>=16.+radius && s->ChannelM>=18.+radius &&
                s->ElevationM>=3. && s->Substrate!=Terra::Cover::Strand) Decisions[Read]=State::Pending;
        }
        ++Read;
        return true;
    }
    // The contact callback must check V6 in full, all wildlife lanes,
    // original hard and large holds, fitted water and live ground.
    template<class Contact>
    bool Step(std::uint64_t token,const Contact& external,unsigned budget)
    {
        if (!budget || !Current(token) || Read!=Decisions.size() ||
            Hash.Value!=Survey || Policy.Value!=Permissions) return Young.Stop();
        Started=true;
        for (;budget && Young.Cursor<Young.Count;--budget,++Young.Cursor)
        {
            const auto n=Young.Rows.size();
            if (!Young.Family<true>(*this,First.Stems[Young.Cursor].Tree,external)) return Young.Stop();
            for (std::size_t k=n;k<Young.Rows.size();++k)
            {
                const auto& q=Young.Rows[k];
                if (!Thicket::PriorFree(First.Prior,q.Plant.X,q.Plant.Y,q.Crown+Plan::Gap,[&](std::size_t j){
                    if (Decisions[j]==State::Fixed) return false;
                    if (Decisions[j]==State::Pending) {Decisions[j]=State::Superseded;++Lost;}
                    return true;
                })) return Young.Stop();
            }
        }
        return true;
    }
    bool Ready() const {return Started && !Young.Failed && Young.Cursor==Young.Count;}
    std::optional<std::span<const Row>> Resolve(std::uint64_t token) const
    {
        if (!Ready() || !Current(token)) return {};
        return std::span<const Row>(Young.Rows);
    }
    std::optional<bool> Retain(std::uint64_t token,std::size_t surveyOrdinal) const
    {
        if (!Ready() || !Current(token) || surveyOrdinal>=Decisions.size()) return {};
        return Decisions[surveyOrdinal]!=State::Superseded;
    }
    std::size_t Displaced() const {return Lost;}
    const auto& Stats() const {return Young.Stats();}
    std::size_t Bytes() const {return sizeof(*this)-sizeof(Young)+Young.Bytes()+Decisions.capacity()*sizeof(State);}
private:
    EventRights::Receipt Hash,Policy;
};
}
